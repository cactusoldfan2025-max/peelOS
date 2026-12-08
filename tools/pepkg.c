#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define PEPKG_MAX_ENTRIES 1024U
#define PEPKG_MAX_FILE_SIZE (128U * 1024U * 1024U)

static const unsigned char magic[8] = {'P', 'E', 'P', 'K', 'G', '0', '1', '\n'};

static uint16_t get_be16(const unsigned char *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}

static uint32_t get_be32(const unsigned char *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}

static uint64_t get_be64(const unsigned char *p)
{
    return ((uint64_t)get_be32(p) << 32) | get_be32(p + 4);
}

static void put_be16(unsigned char *p, uint16_t value)
{
    p[0] = (unsigned char)(value >> 8);
    p[1] = (unsigned char)value;
}

static void put_be32(unsigned char *p, uint32_t value)
{
    p[0] = (unsigned char)(value >> 24);
    p[1] = (unsigned char)(value >> 16);
    p[2] = (unsigned char)(value >> 8);
    p[3] = (unsigned char)value;
}

static void put_be64(unsigned char *p, uint64_t value)
{
    put_be32(p, (uint32_t)(value >> 32));
    put_be32(p + 4, (uint32_t)value);
}

static int read_exact(FILE *file, void *buffer, size_t size)
{
    return fread(buffer, 1U, size, file) == size;
}

static int write_exact(FILE *file, const void *buffer, size_t size)
{
    return fwrite(buffer, 1U, size, file) == size;
}

static uint32_t crc32_update(uint32_t crc, const unsigned char *bytes, size_t size)
{
    for (size_t i = 0U; i < size; ++i) {
        crc ^= bytes[i];
        for (unsigned bit = 0U; bit < 8U; ++bit) {
            crc = (crc >> 1) ^ (0xedb88320U & (uint32_t)-(int32_t)(crc & 1U));
        }
    }
    return crc;
}

static int valid_id(const char *text, size_t max_length)
{
    size_t length = strlen(text);
    if (length == 0U || length > max_length) {
        return 0;
    }
    for (size_t i = 0U; i < length; ++i) {
        char c = text[i];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.')) {
            return 0;
        }
    }
    return 1;
}

static int safe_relative_path(const char *path)
{
    if (path[0] == '\0' || path[0] == '/' || strlen(path) > 255U ||
        strchr(path, '\\') != NULL || strchr(path, ':') != NULL) {
        return 0;
    }
    const char *part = path;
    for (const char *p = path;; ++p) {
        if (*p == '/' || *p == '\0') {
            size_t length = (size_t)(p - part);
            if (length == 0U ||
                (length == 1U && part[0] == '.') ||
                (length == 2U && part[0] == '.' && part[1] == '.')) {
                return 0;
            }
            if (*p == '\0') {
                return 1;
            }
            part = p + 1;
        }
    }
}

static int write_package(const char *name, const char *version,
                         const char *output_path, int file_count,
                         char **file_paths)
{
    size_t name_length = strlen(name);
    size_t version_length = strlen(version);
    if (!valid_id(name, 64U) || !valid_id(version, 32U) ||
        file_count < 1 || (unsigned)file_count > PEPKG_MAX_ENTRIES) {
        fprintf(stderr, "pepkg: invalid package name, version, or file count\n");
        return 1;
    }

    FILE *output = fopen(output_path, "wb");
    if (output == NULL) {
        perror("pepkg: cannot create package");
        return 1;
    }

    unsigned char header[16] = {0};
    memcpy(header, magic, sizeof(magic));
    put_be16(header + 8, (uint16_t)name_length);
    put_be16(header + 10, (uint16_t)version_length);
    put_be32(header + 12, (uint32_t)file_count);
    int failed = !write_exact(output, header, sizeof(header)) ||
                 !write_exact(output, name, name_length) ||
                 !write_exact(output, version, version_length);

    for (int i = 0; i < file_count && !failed; ++i) {
        const char *path = file_paths[i];
        size_t path_length = strlen(path);
        if (!safe_relative_path(path) || path_length > UINT16_MAX) {
            fprintf(stderr, "pepkg: unsafe package path: %s\n", path);
            failed = 1;
            break;
        }

        FILE *input = fopen(path, "rb");
        if (input == NULL) {
            perror(path);
            failed = 1;
            break;
        }
        if (fseek(input, 0L, SEEK_END) != 0) {
            perror(path);
            fclose(input);
            failed = 1;
            break;
        }
        long file_length = ftell(input);
        if (file_length < 0L || (uint64_t)file_length > PEPKG_MAX_FILE_SIZE ||
            fseek(input, 0L, SEEK_SET) != 0) {
            fprintf(stderr, "pepkg: file too large or unreadable: %s\n", path);
            fclose(input);
            failed = 1;
            break;
        }

        size_t size = (size_t)file_length;
        unsigned char *contents = malloc(size == 0U ? 1U : size);
        if (contents == NULL || !read_exact(input, contents, size)) {
            fprintf(stderr, "pepkg: cannot read %s\n", path);
            free(contents);
            fclose(input);
            failed = 1;
            break;
        }
        fclose(input);

        uint32_t crc = ~crc32_update(0xffffffffU, contents, size);
        unsigned char entry_header[14];
        put_be16(entry_header, (uint16_t)path_length);
        put_be64(entry_header + 2, (uint64_t)size);
        put_be32(entry_header + 10, crc);
        failed = !write_exact(output, entry_header, sizeof(entry_header)) ||
                 !write_exact(output, path, path_length) ||
                 !write_exact(output, contents, size);
        free(contents);
    }

    if (fclose(output) != 0) {
        perror("pepkg: cannot finish package");
        failed = 1;
    }
    if (failed) {
        (void)remove(output_path);
        return 1;
    }
    printf("Packed %s %s (%d files) -> %s\n", name, version, file_count, output_path);
    return 0;
}

static int open_install_file(int root_fd, const char *path, char **copy_out)
{
    char *copy = strdup(path);
    char *walk = strdup(path);
    if (copy == NULL || walk == NULL) {
        free(copy);
        free(walk);
        return -1;
    }
    int directory = dup(root_fd);
    if (directory < 0) {
        free(copy);
        free(walk);
        return -1;
    }

    char *component = walk;
    for (char *separator = strchr(component, '/');
         separator != NULL;
         separator = strchr(component, '/')) {
        *separator = '\0';
        int next = openat(directory, component,
                          O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
        if (next < 0 && errno == ENOENT) {
            if (mkdirat(directory, component, 0755) == 0 || errno == EEXIST) {
                next = openat(directory, component,
                              O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
            }
        }
        if (next < 0) {
            close(directory);
            free(copy);
            free(walk);
            return -1;
        }
        close(directory);
        directory = next;
        component = separator + 1;
    }

    int file = openat(directory, component,
                      O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0644);
    close(directory);
    free(walk);
    if (file < 0) {
        free(copy);
        return -1;
    }
    *copy_out = copy;
    return file;
}

static int consume_file_data(FILE *input, uint64_t size, uint32_t expected_crc,
                             int output_fd)
{
    unsigned char buffer[8192];
    uint32_t crc = 0xffffffffU;
    uint64_t remaining = size;
    while (remaining != 0U) {
        size_t chunk = remaining < sizeof(buffer) ? (size_t)remaining : sizeof(buffer);
        if (!read_exact(input, buffer, chunk)) {
            return 0;
        }
        crc = crc32_update(crc, buffer, chunk);
        if (output_fd >= 0) {
            size_t written = 0U;
            while (written < chunk) {
                ssize_t result = write(output_fd, buffer + written, chunk - written);
                if (result < 0 && errno == EINTR) {
                    continue;
                }
                if (result <= 0) {
                    return 0;
                }
                written += (size_t)result;
            }
        }
        remaining -= chunk;
    }
    return ~crc == expected_crc;
}

static int read_package(const char *package_path, const char *destination,
                        int list_only)
{
    FILE *package = fopen(package_path, "rb");
    if (package == NULL) {
        perror(package_path);
        return 1;
    }

    unsigned char header[16];
    int failed = !read_exact(package, header, sizeof(header)) ||
                 memcmp(header, magic, sizeof(magic)) != 0;
    uint16_t name_length = failed ? 0U : get_be16(header + 8);
    uint16_t version_length = failed ? 0U : get_be16(header + 10);
    uint32_t entry_count = failed ? 0U : get_be32(header + 12);
    if (!failed && (name_length == 0U || name_length > 64U ||
                    version_length == 0U || version_length > 32U ||
                    entry_count == 0U || entry_count > PEPKG_MAX_ENTRIES)) {
        failed = 1;
    }

    char name[65] = {0};
    char version[33] = {0};
    if (!failed) {
        failed = !read_exact(package, name, name_length) ||
                 !read_exact(package, version, version_length);
        if (!failed) {
            failed = memchr(name, '\0', name_length) != NULL ||
                     memchr(version, '\0', version_length) != NULL ||
                     !valid_id(name, 64U) || !valid_id(version, 32U);
        }
    }

    int root_fd = -1;
    if (!failed && destination != NULL) {
        if (mkdir(destination, 0755) != 0 && errno != EEXIST) {
            perror("pepkg: cannot create install directory");
            failed = 1;
        } else {
            root_fd = open(destination, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
            if (root_fd < 0) {
                perror("pepkg: invalid install directory");
                failed = 1;
            }
        }
    }

    if (!failed) {
        printf("%s %s: %u file(s)\n", name, version, entry_count);
    }
    for (uint32_t index = 0U; index < entry_count && !failed; ++index) {
        unsigned char entry_header[14];
        if (!read_exact(package, entry_header, sizeof(entry_header))) {
            failed = 1;
            break;
        }
        uint16_t path_length = get_be16(entry_header);
        uint64_t file_size = get_be64(entry_header + 2);
        uint32_t expected_crc = get_be32(entry_header + 10);
        if (path_length == 0U || path_length > 255U ||
            file_size > PEPKG_MAX_FILE_SIZE) {
            failed = 1;
            break;
        }

        char path[256] = {0};
        if (!read_exact(package, path, path_length) ||
            memchr(path, '\0', path_length) != NULL ||
            !safe_relative_path(path)) {
            failed = 1;
            break;
        }

        int output_fd = -1;
        char *path_copy = NULL;
        if (root_fd >= 0) {
            output_fd = open_install_file(root_fd, path, &path_copy);
            if (output_fd < 0) {
                perror(path);
                failed = 1;
                break;
            }
        }

        int data_valid = consume_file_data(package, file_size, expected_crc, output_fd);
        if (output_fd >= 0) {
            if (close(output_fd) != 0) {
                data_valid = 0;
            }
            if (!data_valid) {
                (void)unlinkat(root_fd, path_copy, 0);
            }
            free(path_copy);
        }
        if (!data_valid) {
            fprintf(stderr, "pepkg: invalid data or CRC for %s\n", path);
            failed = 1;
            break;
        }
        printf("  %s (%llu bytes, CRC32 OK)\n", path,
               (unsigned long long)file_size);
    }

    if (!failed && fgetc(package) != EOF) {
        failed = 1;
    }
    if (!failed && ferror(package)) {
        failed = 1;
    }
    if (root_fd >= 0) {
        close(root_fd);
    }
    fclose(package);
    if (failed) {
        fprintf(stderr, "pepkg: malformed, unsafe, truncated, or corrupt package\n");
        return 1;
    }
    if (destination != NULL) {
        printf("Installed files under %s\n", destination);
    } else {
        (void)list_only;
        printf("Package verified.\n");
    }
    return 0;
}

static void usage(FILE *stream)
{
    fprintf(stream,
            "pepkg - peelOS package tool (PEPKG v1)\n"
            "Usage:\n"
            "  pepkg pack <name> <version> <output.pepkg> <relative-file>...\n"
            "  pepkg list <package.pepkg>\n"
            "  pepkg verify <package.pepkg>\n"
            "  pepkg install <package.pepkg> <destination-directory>\n");
}

int main(int argc, char **argv)
{
    if (argc < 2) {
        usage(stderr);
        return 2;
    }
    if (strcmp(argv[1], "pack") == 0 && argc >= 6) {
        return write_package(argv[2], argv[3], argv[4], argc - 5, argv + 5);
    }
    if (strcmp(argv[1], "list") == 0 && argc == 3) {
        return read_package(argv[2], NULL, 1);
    }
    if (strcmp(argv[1], "verify") == 0 && argc == 3) {
        return read_package(argv[2], NULL, 0);
    }
    if (strcmp(argv[1], "install") == 0 && argc == 4) {
        return read_package(argv[2], argv[3], 0);
    }
    usage(stderr);
    return 2;
}
