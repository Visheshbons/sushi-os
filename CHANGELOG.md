# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

## [0.18.0]

### Added

- Per-process VMM (`kernel/mm/virtual.{c,h}`): new address spaces (clone kernel higher-half), HHDM helpers, virt->phys, map user ranges
- ELF64 loader (`kernel/mm/elf.{c,h}`): validates/loads PT_LOAD segments into a new user address space, zeros BSS, maps user stack, sets up initial stack (argc/argv/envp/auxv)
- Anonymous `brk`/`mmap`/`munmap` support (`kernel/mm/mmap.{c,h}`) and page-fault handling for user stack growth / user faults
- Syscalls: `brk` (12), `mmap` (9, anonymous), `munmap` (11)
- Ring-3 smoke test now runs in its own per-process address space (CR3 switched by scheduler)

### Changed

- `task_t` extended with user stack/brk/mmap layout fields; `sched_create_user_process()` takes brk/stack bounds
- Page-fault handler handles user stack growth and kills on unhandled user faults

## [0.17.0]

### Added

- Process/task model (`kernel/sched/sched.{c,h}`): pid/ppid/state/name, kernel stack, saved context (`interrupt_frame`), CR3, user flag, sleep ticks, cwd/fd placeholders
- Preemptive context switching on PIT IRQ0: IRQ stub returns scheduler-selected `rsp`, switches CR3 and updates TSS.RSP0/syscall kernel stack
- Kernel task creation (`sched_create_kernel_task`) and user-process creation from a mapped user image (`sched_create_user_process`)
- Basic process syscalls: `getpid` (39), `yield` (24), `sleep` (35, ms ticks), and `exit` (60) wired into the scheduler
- Ring-3 smoke test scheduled as a real user process (exercises `write/getpid/yield/sleep/exit`)

### Changed

- Initial syscall ABI now handles getpid/yield/sleep as well
- IRQ path (`isr.asm`/`isr.c`) supports scheduler-driven stack/context switching on timer ticks
- `kmain` starts the scheduler (`sched_start`) and enables interrupts for preemptive multitasking

## [0.16.0]

### Added

- Ring 3 / usermode transition via `iretq` (`kernel/arch/x86_64/usermode.{c,h,asm}`) with a smoke-test userspace stub
- 64-bit TSS (RSP0) installed in the GDT and `tss_set_rsp0()` for ring3->ring0 stack switching (`kernel/arch/x86_64/gdt/*`)
- `syscall`/`sysret` MSR setup (EFER/STAR/LSTAR/SFMASK) and a syscall entry/dispatcher (`kernel/syscall/syscall_entry.asm`, `kernel/syscall/syscall.{c,h}`)
- Initial syscall ABI (write/read/exit) and a ring-3 smoke test invoked from `kmain`
- Suffered after having to relearn the entire codebase bc I didn't touch the code for a while

### Changed

- `syscall_init()` now enables real syscall/sysret handling (LSTAR) instead of being a stub

## [0.15.0]

### Added

- Kernel tty-style console (`kernel/drivers/console.c`/`.h`) with line-buffered input, echo, backspace, and a built-in shell
- Built-in shell commands: `help`, `clear`, `echo`, `ticks`, `uptime`, `mem`, `uname`, `halt`/`poweroff`/`exit`, `reboot`
- Framebuffer cursor helpers (`fb_putc_cursor`, `fb_backspace`, `fb_set_cursor`/`fb_get_cursor`) and basic screen scrolling
- Interrupt-driven PS/2 keyboard input with a ring buffer, plus shift/caps handling

### Fixed

- IRQ1 (keyboard) is now handled in the IRQ handler and feeds the keyboard buffer (was unmasked but ignored)
- `keyboard_getchar()` now blocks on interrupt-driven input instead of polling the PS/2 controller
- `kmain` initializes the console and drops into the kernel shell instead of the idle halt loop

## [0.14.0]

### Added

- String/Memory helpers (`memset`, `memcpy`, `memmove`, `memcmp`, `strlen`, `strcmp`, `strcpy`)
- `pic_unmask_irq()` so IRQ lines can be enabled explicitly

### Fixed

- Fixed off-by-one in `fb_putc` that was messing up the fb output (onscreen log)
- Fixed `printfb` not newlining at embedded `\n`
- Fixed out-of-bounds read from `kmalloc` not being nul-terminated
- Fixed alignment of PMM bitmap so it can't mark its own page as free
- `pmm_init` now actually tells us if it fails so we can kernel panic
- Timer and keybourd interrupts now are unmasked instead of BIOS masked
- Freshly allocated physical pages are now zeroed in `pmm_alloc_page`
- `tree` in `README.md`

### Changed

- Added `-MMD -MP` header dependency tracking so editing a header rebuilds the files that include it
- Added `-fno-tree-loop-distribute-patterns` so the string helpers are not rewritten into calls to themselves

## [0.13.0]

### Added

- Remapped 8259 PIC so the master and slave PICs dont interfere with CPU exceptions
- Added IRQ stubs to match the exception stubs
- Registered IRQs in `idt.c`
- Handled IRQs in `isr.c`

## [0.12.0]

### Added

- System Call Handler
- Task Scheduler

## [0.11.0]

### Added

- VFS

## [0.10.0]

### Added

- Clock

## [0.9.0]

### Added

- Keyboard drivers

## [0.8.0]

### Added

- Much cleaner logging to framebuffer (screen)
- Lot more logging
- Lots of commented-out code mess in `main.c` (all do the same thing, just diff layers of abstraction)

## [0.7.0]

### Added

- Framebuffer support for printint text to the screen
- Logs in the framebuffer (screen)

## [0.6.0]

### Added

- Virtual Memory Manager files:
    - `kernel/mm/virtual.h` and `.c`
- Heap Manager files:
    - `kernel/mm/heap.h` and `.c`
- Integration into `kernel/main.c`

### Fixed

- `tree` in README
- Bug where the heap start was trying to be written to non-existant pages of memory, triggering a kernel panic with exception `0x000000000000000E`.

## [0.5.0]

### Added
- Some depenancies in README
- Bitmap Physical Memory Manager files:
    - `kernel/mm/physical.h` and `.c`
- Integration of PMM into `kernel/main.c`

## [0.4.0]

### Added

- Exception handler files:
    - `kernel/arch/x86_64/gdt/gdt.c`, `.h`, and `.asm`
    - `kernel/arch/x86_64/idt/idt.c` and `.h`
    - `kernel/arch/x86_64/interrupts/isr.c`, `.h`, and `.asm`
- Exception handling added to `kernel/main.c`


### Fixed

- Fixed `tree` in README

## [0.3.0]

### Added

- Some files...
    - `kernel/arch/x86_64/io.h`
    - `kernel/drivers/framebuffer.h` and `.c`
    - `kernel/drivers/serial.h` and `.c`
- Serial output and framebuffer control
- Serial input (theoretically should work)

### Fixed

- iso now accessable

## [0.2.0]

### Added

#### General

- Sample `/kernel/main.c`
- `/kernel/include/limine.h` (credit: [limine-protocol](https://github.com/Limine-Bootloader/limine-protocol/tree/trunk))
- `/kernel/include` reference in `Makefile`
- Added data to `linker.ld`
- Rebuilt `Makefile`
- Created `.gitignore`
- also it boots now

#### Kernel

- Added limine implementation
- Added sanity check (draws line if the kernel loop is reached, AND if the framebuffer works)
- Added idle thread

## [0.1.0]

### Added

- README
- This CHANGELOG.md
- Basic file structure
- Empty files for:
    - `/boot/limine.conf`
    - `/kernel/mm/heap.c`, `physical.c`, and `virtual.c`
    - `/kernel/main.c`
    - `linker.ld`
    - The `Makefile`
- This [github repo](https://github.com/Visheshbons/sushi-os)

<hr>

[[unreleased](https://github.com/Visheshbons/sushi-os/compare/v0.18.0...HEAD)] \
[[0.18.0](https://github.com/Visheshbons/sushi-os/compare/v0.17.0...v0.18.0)] \
[[0.17.0](https://github.com/Visheshbons/sushi-os/compare/v0.16.0...v0.17.0)] \
[[0.16.0](https://github.com/Visheshbons/sushi-os/compare/v0.15.0...v0.16.0)] \
[[0.15.0](https://github.com/Visheshbons/sushi-os/compare/v0.14.0...v0.15.0)] \
[[0.14.0](https://github.com/Visheshbons/sushi-os/compare/v0.13.0...v0.14.0)] \
[[0.13.0](https://github.com/Visheshbons/sushi-os/compare/v0.12.0...v0.13.0)] \
[[0.12.0](https://github.com/Visheshbons/sushi-os/compare/v0.11.0...v0.12.0)]
[[0.11.0](https://github.com/Visheshbons/sushi-os/compare/v0.10.0...v0.11.0)]
[[0.10.0](https://github.com/Visheshbons/sushi-os/compare/v0.9.0...v0.10.0)]
[[0.9.0](https://github.com/Visheshbons/sushi-os/compare/v0.8.0...v0.9.0)] \
[[0.8.0](https://github.com/Visheshbons/sushi-os/compare/v0.7.0...v0.8.0)] \
[[0.7.0](https://github.com/Visheshbons/sushi-os/compare/v0.6.0...v0.7.0)] \
[[0.6.0](https://github.com/Visheshbons/sushi-os/compare/v0.5.0...v0.6.0)] \
[[0.5.0](https://github.com/Visheshbons/sushi-os/compare/v0.4.0...v0.5.0)] \
[[0.4.0](https://github.com/Visheshbons/sushi-os/compare/v0.3.0...v0.4.0)] \
[[0.3.0](https://github.com/Visheshbons/sushi-os/compare/v0.2.0...v0.3.0)] \
[[0.2.0](https://github.com/Visheshbons/sushi-os/compare/v0.1.0...v0.2.0)] \
[[0.1.0](https://github.com/Visheshbons/sushi-os/compare/5d504a5...v0.1.0)] \
[[SemVer](https://semver.org)] \
[[@Visheshbons](https://github.com/Visheshbons)]