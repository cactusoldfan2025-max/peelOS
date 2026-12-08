# PEPKG package format

`pepkg` is the peelOS package archive tool. Files use the `.pepkg` extension
and are portable byte streams with no compression or external library
dependency.

The v1 stream contains:

1. Eight-byte magic `PEPKG01\n`.
2. Big-endian 16-bit package-name and version lengths, then a big-endian
   32-bit file count.
3. Package name and version bytes.
4. For each file: big-endian 16-bit path length, 64-bit file size, 32-bit
   CRC-32, followed by a relative path and the file bytes.

Install paths must be relative and cannot contain `.` or `..` path components,
backslashes, or drive separators. The host installer refuses symlink traversal
and overwriting existing files.

The current kernel has no VFS or executable loader. PEPKG packages can be
built, listed, verified, and safely extracted on the development host; they
are not yet installable or executable from within the bare-metal OS.
