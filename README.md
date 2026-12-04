# sushi-os

where this idiot tries to build an os

## Details

- Language - C and Assembly
- Kernel arch - Monolithic
- Bootloader - Limine

**`tree` layout:**
```
.
├── boot
│   └── limine.conf
├── build
│   ├── iso_root
│   │   ├── boot
│   │   │   ├── limine
│   │   │   │   ├── limine-bios-cd.bin
│   │   │   │   ├── limine-bios.sys
│   │   │   │   ├── limine.conf
│   │   │   │   └── limine-uefi-cd.bin
│   │   │   └── sushi-kernel
│   │   └── EFI
│   │       └── BOOT
│   │           ├── BOOTIA32.EFI
│   │           └── BOOTX64.EFI
│   ├── kernel
│   │   ├── arch
│   │   │   └── x86_64
│   │   │       ├── gdt
│   │   │       │   ├── gdt.asm.o
│   │   │       │   └── gdt.c.o
│   │   │       ├── idt
│   │   │       │   └── idt.c.o
│   │   │       └── interrupts
│   │   │           ├── isr.asm.o
│   │   │           └── isr.c.o
│   │   ├── drivers
│   │   │   ├── framebuffer.c.o
│   │   │   └── serial.c.o
│   │   ├── main.c.o
│   │   └── mm
│   │       ├── heap.c.o
│   │       ├── physical.c.o
│   │       └── virtual.c.o
│   ├── sushi-kernel
│   └── sushi-os.iso
├── CHANGELOG.md
├── kernel
│   ├── arch
│   │   └── x86_64
│   │       ├── gdt
│   │       │   ├── gdt.asm
│   │       │   ├── gdt.c
│   │       │   └── gdt.h
│   │       ├── idt
│   │       │   ├── idt.c
│   │       │   └── idt.h
│   │       ├── interrupts
│   │       │   ├── isr.asm
│   │       │   ├── isr.c
│   │       │   └── isr.h
│   │       └── io.h
│   ├── drivers
│   │   ├── framebuffer.c
│   │   ├── framebuffer.h
│   │   ├── serial.c
│   │   └── serial.h
│   ├── fs
│   ├── include
│   │   └── limine.h
│   ├── main.c
│   ├── mm
│   │   ├── heap.c
│   │   ├── heap.h
│   │   ├── physical.c
│   │   ├── physical.h
│   │   ├── virtual.c
│   │   └── virtual.h
│   ├── sched
│   └── syscall
├── libc
├── limine
│   ├── BOOTAA64.EFI
│   ├── BOOTIA32.EFI
│   ├── BOOTLOONGARCH64.EFI
│   ├── BOOTRISCV64.EFI
│   ├── BOOTX64.EFI
│   ├── install-sh
│   ├── LICENSE
│   ├── limine
│   ├── limine-bios-cd.bin
│   ├── limine-bios-hdd.h
│   ├── limine-bios-pxe.bin
│   ├── limine-bios.sys
│   ├── limine.c
│   ├── limine.exe
│   ├── limine.h
│   ├── limine-uefi-cd.bin
│   └── Makefile
├── linker.ld
├── Makefile
├── README.md
└── userspace

31 directories, 63 files
```
(git doesn't commit empty dirs so `tree` is helpful)

## Needed:
- `nasm` for assembling assembly
- `gcc` and `ld` for compiling C
- `xorriso` for packing the iso
- `git` for fetching limine on the first build
- `qemu-system-x86_64` as a VM (called by `make run`)