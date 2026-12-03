# sidenote: ew python style comments (i feel like a @kekevids134)

# tools and output conf
CC := gcc
AS := nasm
LD := ld

BUILD_DIR := build
ISO_ROOT := $(BUILD_DIR)/iso_root
KERNEL := $(BUILD_DIR)/sushi-kernel # yes
ISO := $(BUILD_DIR)/sushi-os.iso




# compiler flags
CFLAGS := -std=gnu11 \
          -ffreestanding \
          -fno-stack-protector \
          -fno-stack-check \
          -fno-lto \
          -fno-pic \
          -fno-pie \
          -m64 \
          -march=x86-64 \
          -mno-80387 \
          -mno-mmx \
          -mno-sse \
          -mno-sse2 \
          -mno-red-zone \
          -mcmodel=kernel \
          -Wall -Wextra -O2 -g \
          -Ikernel -Ikernel/include

# ass flags lol
ASFLAGS := -f elf64 -g

LDFLAGS := -m elf_x86_64 \
           -nostdlib \
           -static \
           -z max-page-size=0x1000 \
           -T linker.ld




# find sources automatically
C_SOURCES   := $(shell find kernel -type f -name '*.c')
ASM_SOURCES := $(shell find kernel -type f \( -name '*.s' -o -name '*.asm' \))

OBJ := $(patsubst %.c, $(BUILD_DIR)/%.c.o, $(C_SOURCES)) \
       $(patsubst %.s, $(BUILD_DIR)/%.s.o, $(filter %.s, $(ASM_SOURCES))) \
       $(patsubst %.asm, $(BUILD_DIR)/%.asm.o, $(filter %.asm, $(ASM_SOURCES)))




# targets (not for assasination (probbably))
.PHONY: all clean run limine

all: $(ISO)

# get limine binary and plonk limine.h it into kernel/include
# limine:
# 	@if [ ! -d "limine" ]; then \
# 		git clone https://github.com/limine-bootloader/limine.git --branch=v8.x-binary --depth=1; \
# 		$(MAKE) -C limine; \
# 		mkdir -p kernel/include; \
# 		cp limine/limine.h kernel/include/; \
# 	fi
# use MY c compiler
limine:
	@if [ ! -d "limine" ]; then \
		git clone https://github.com/limine-bootloader/limine.git --branch=v8.x-binary --depth=1; \
		mkdir -p kernel/include; \
		cp limine/limine.h kernel/include/; \
	fi
	@if [ ! -f "limine/limine" ]; then \
		$(CC) -O2 limine/limine.c -o limine/limine; \
	fi

# link to santa's elf (all 64 of them)
# to future me: i meant elf64
$(KERNEL): limine $(OBJ) linker.ld
	@mkdir -p $(dir $@)
	$(LD) $(LDFLAGS) $(OBJ) -o $@

# compile the sea
$(BUILD_DIR)/%.c.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

# assemble the nasm (.asm and .s)
$(BUILD_DIR)/%.s.o: %.s
	@mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) $< -o $@

$(BUILD_DIR)/%.asm.o: %.asm
	@mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) $< -o $@

# build the iso
$(ISO): $(KERNEL) boot/limine.conf
	@rm -rf $(ISO_ROOT)
	@mkdir -p $(ISO_ROOT)/boot/limine
	@mkdir -p $(ISO_ROOT)/EFI/BOOT

	cp $(KERNEL) $(ISO_ROOT)/boot/sushi-kernel
	cp boot/limine.conf $(ISO_ROOT)/boot/limine/
	cp limine/limine-bios.sys limine/limine-bios-cd.bin limine/limine-uefi-cd.bin $(ISO_ROOT)/boot/limine/
	cp limine/BOOTX64.EFI $(ISO_ROOT)/EFI/BOOT/
	cp limine/BOOTIA32.EFI $(ISO_ROOT)/EFI/BOOT/

	xorriso -as mkisofs -b boot/limine/limine-bios-cd.bin \
		-no-emul-boot -boot-load-size 4 -boot-info-table \
		--efi-boot boot/limine/limine-uefi-cd.bin \
		-efi-boot-part --efi-boot-image --protective-msdos-label \
		$(ISO_ROOT) -o $(ISO)

	./limine/limine bios-install $(ISO)

# run in QEMU (and forward COM1 to terminal)
run: $(ISO)
	qemu-system-x86_64 -cdrom $(ISO) -serial stdio -m 512M -no-reboot -no-shutdown

# nuke the trash
clean:
	rm -rf $(BUILD_DIR)