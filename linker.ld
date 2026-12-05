/*
 * linker.ld - our own linker script (the subject forbids the host's one).
 * Tells ld the entry point, the load address of the kernel, and the
 * order of the sections.
 */

/* Entry point: the first instruction executed (defined in boot.asm). */
ENTRY(_start)

SECTIONS
{
	/* "." = current address. The kernel is loaded at 1 MiB (0x100000):
	 * memory below is in use (BIOS, video memory at 0xB8000...). */
	. = 1M;

	/* Code. The Multiboot header goes FIRST so that GRUB finds it
	 * within the first 8 KiB of the file. */
	.text BLOCK(4K) : ALIGN(4K)
	{
		*(.multiboot)
		*(.text)
	}

	/* Read-only data (constants, strings like "42"). */
	.rodata BLOCK(4K) : ALIGN(4K)
	{
		*(.rodata)
	}

	/* Initialized global variables (e.g. int a = 5;). */
	.data BLOCK(4K) : ALIGN(4K)
	{
		*(.data)
	}

	/* Uninitialized variables (zeroed) and the stack. */
	.bss BLOCK(4K) : ALIGN(4K)
	{
		*(COMMON)
		*(.bss)
	}
}
