#![no_std]

use core::panic::PanicInfo;

const BACKGROUND: u32 = 0x00131a24;

extern "C" {
    fn hal_console_init();
    fn hal_console_write(text: *const u8);
    fn hal_fb_init() -> i32;
    fn hal_fb_clear(color: u32);
    fn gui_run();
}

#[no_mangle]
pub extern "C" fn kmain() -> ! {
    unsafe {
        hal_console_init();
        hal_console_write(b"\r\nNana Kernel \xe2\x80\x94 peelOS by Banana Bros\r\n\0".as_ptr());
        if hal_fb_init() != 0 {
            gui_run();
        } else {
            hal_fb_clear(BACKGROUND);
            hal_console_write(b"Framebuffer unavailable; continuing on serial console.\r\n\0".as_ptr());
        }
    }
    loop {
        unsafe { core::arch::asm!("wfe", options(nomem, nostack, preserves_flags)) };
    }
}

#[panic_handler]
fn panic(_info: &PanicInfo) -> ! {
    unsafe { hal_console_write(b"\r\nNana Kernel panic\r\n\0".as_ptr()) };
    loop {
        unsafe { core::arch::asm!("wfe", options(nomem, nostack, preserves_flags)) };
    }
}
