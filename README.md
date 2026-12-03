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
│   │       ├── idt
│   │       └── interrupts
│   ├── drivers
│   ├── fs
│   ├── include
│   │   └── limine.h
│   ├── main.c
│   ├── mm
│   │   ├── heap.c
│   │   ├── physical.c
│   │   └── virtual.c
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

25 directories, 40 files
```
(git doesn't commit empty dirs so `tree` is helpful)