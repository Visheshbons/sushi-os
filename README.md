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
├── kernel
│   ├── arch
│   │   └── x86_64
│   │       ├── gdt
│   │       ├── idt
│   │       └── interrupts
│   ├── drivers
│   ├── fs
│   ├── main.c
│   ├── mm
│   │   ├── heap.c
│   │   ├── physical.c
│   │   └── virtual.c
│   ├── sched
│   └── syscall
├── libc
├── linker.ld
├── Makefile
├── README.md
└── userspace

15 directories, 8 files
```
(git doesn't commit empty dirs so `tree` is helpful)