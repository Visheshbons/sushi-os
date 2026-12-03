/* tell linker we want x86_64 ELF64 file */
OUTPUT_FORMAT(elf64-x86-64)
OUTPUT_ARCH(i386:x86-64)

/* where in kernel/main.c to start */
ENTRY(kmain)

/* program headers so page permissions are correct */
PHDRS
{
    requests PT_LOAD;
    text     PT_LOAD;
    rodata   PT_LOAD;
    data     PT_LOAD;
}

SECTIONS
{
    /* put kernel in top 2GB of virtual address space */
    . = 0xffffffff80000000;

    /* keep limine requests */
    .requests : {
        KEEP(*(.requests_start_marker))
        KEEP(*(.requests))
        KEEP(*(.requests_end_marker))
    } :requests

    /* make sure kernel is where it should be */
    . = ALIGN(CONSTANT(MAXPAGESIZE));

    .text : {
        *(.text .text.*)
    } :text

    /* make sure rodata is also where it should be */
    . = ALIGN(CONSTANT(MAXPAGESIZE));

    .rodata : {
        *(.rodata .rodata.*)
    } :rodata

    /* make sure data is also also where it should be */
    . = ALIGN(CONSTANT(MAXPAGESIZE));

    .data : {
        *(.data .data.*)
    } :data

    /* static/global variables for limine */
    .bss : {
        *(.bss .bss.*)
        *(COMMON)
    } :data

    /* remove debug info from binary */
    /DISCARD/ : {
        *(.eh_frame*)
        *(.note .note.*)
    }
}