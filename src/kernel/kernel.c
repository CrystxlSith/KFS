#include "types.h"
#include "vga.h"
#include "printk.h"
#include "keyboard.h"

#if !defined(__i386__)
#error "Ce noyau doit être compilé pour i386 (gcc -m32)"
#endif

static void color_demo(void)
{
	int	i;

	terminal_setcolor(VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK);
	terminal_writestring("Texte : ");
	i = 0;
	while (i < 16)
	{
		terminal_setcolor((t_vga_color)i, VGA_COLOR_BLACK);
		terminal_putchar('#');
		i++;
	}
	terminal_setcolor(VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK);
	terminal_writestring("\nFond  : ");
	i = 0;
	while (i < 8)
	{
		terminal_setcolor(VGA_COLOR_WHITE, (t_vga_color)i);
		terminal_writestring("  ");
		i++;
	}
	terminal_setcolor(VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK);
	terminal_putchar('\n');
}

static void scroll_demo(void)
{
	int	i;

	i = 0;
	while (i < 15)
	{
		terminal_writestring("Ligne ");
		terminal_putchar('A' + i);
		terminal_putchar('\n');
		i++;
	}
}

static void printk_demo(void)
{
	int n;

	n = printk("printk : %c %s %d %i %u %%\n", 'A', "texte", 42, -42,
			   3000000000u);
	printk("limites : %d %d %s\n", -2147483647 - 1, 0, (char *)0);
	printk("hexa : %x  pointeur : %p  (chars ligne 1 : %d)\n", 0xB8000, &n, n);
}

void kernel_main(void)
{
	terminal_initialize();
	terminal_setcolor(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
	terminal_writestring("42\n\n");
	color_demo();
	scroll_demo();
	printk_demo();
	while (1)
		keyboard_handle();
}
