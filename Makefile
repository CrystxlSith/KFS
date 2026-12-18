# **************************************************************************** #
#                                   KFS_1                                      #
# **************************************************************************** #

# ---------------------------------------------------------------------------- #
#  Output files                                                                #
# ---------------------------------------------------------------------------- #
NAME		= kfs
BUILD		= build
BIN			= $(BUILD)/$(NAME).bin
ISO			= $(NAME).iso
ISODIR		= iso
GRUB_CFG	= $(ISODIR)/boot/grub/grub.cfg
LINKER		= linker.ld

# ---------------------------------------------------------------------------- #
#  Tools                                                                       #
# ---------------------------------------------------------------------------- #
AS			= nasm
CC			= gcc
LD			= ld

# GRUB tools are "grub-*" on Debian/Ubuntu and "grub2-*" on Fedora/RHEL
GRUB_FILE	:= $(shell command -v grub-file 2>/dev/null || command -v grub2-file 2>/dev/null)
GRUB_MKRESCUE	:= $(shell command -v grub-mkrescue 2>/dev/null || command -v grub2-mkrescue 2>/dev/null)

# ---------------------------------------------------------------------------- #
#  Flags                                                                       #
# ---------------------------------------------------------------------------- #
ASFLAGS		= -f elf32

CFLAGS		= -m32 -fno-pie -ffreestanding -fno-builtin -fno-exceptions -fno-stack-protector \
			  -nostdlib -nodefaultlibs \
			  -Wall -Wextra -Werror -Iinclude

LDFLAGS		= -m elf_i386 -T $(LINKER)

# QEMU display, chosen automatically:
#   - graphical session (DISPLAY or WAYLAND_DISPLAY set) -> "gtk": a real window
#   - no screen (e.g. over SSH) -> "curses": rendered in the terminal
# Force one: make run QEMU_DISPLAY=curses
ifneq ($(DISPLAY)$(WAYLAND_DISPLAY),)
QEMU_DISPLAY	?= gtk
else
QEMU_DISPLAY	?= curses
endif
QEMUFLAGS	= -display $(QEMU_DISPLAY)

# ---------------------------------------------------------------------------- #
#  Sources and objects                                                         #
# ---------------------------------------------------------------------------- #
SRCS_ASM	= src/boot/boot.asm
SRCS_C		= src/kernel/kernel.c \
			  src/drivers/vga.c \
			  src/drivers/keyboard.c \
			  src/lib/string.c \
			  src/lib/printk.c

OBJS		= $(SRCS_ASM:src/%.asm=$(BUILD)/%.o) \
			  $(SRCS_C:src/%.c=$(BUILD)/%.o)

# ---------------------------------------------------------------------------- #
#  Rules                                                                       #
# ---------------------------------------------------------------------------- #
all: $(ISO)

# Assemble a .asm into a .o
$(BUILD)/%.o: src/%.asm
	@mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) $< -o $@

# Compile a .c into a .o
$(BUILD)/%.o: src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

# Link all .o into one binary, then check the Multiboot header
$(BIN): $(OBJS) $(LINKER)
	$(LD) $(LDFLAGS) -o $@ $(OBJS)
	$(GRUB_FILE) --is-x86-multiboot $@

# Build the bootable ISO image with GRUB
$(ISO): $(BIN) $(GRUB_CFG)
	cp $(BIN) $(ISODIR)/boot/$(NAME).bin
	$(GRUB_MKRESCUE) -d /usr/lib/grub/i386-pc --compress=xz \
		--install-modules="multiboot normal boot" \
		--locales= --fonts= --themes= \
		-o $@ $(ISODIR)

# Run the kernel in QEMU, through GRUB
run: $(ISO)
	qemu-system-i386 $(QEMUFLAGS) -cdrom $(ISO)

# Run the kernel directly, without GRUB (faster during development)
run-kernel: $(BIN)
	qemu-system-i386 $(QEMUFLAGS) -kernel $(BIN)

clean:
	rm -rf $(BUILD)

fclean: clean
	rm -f $(ISO) $(ISODIR)/boot/$(NAME).bin

re: fclean all

.PHONY: all run run-kernel clean fclean re
