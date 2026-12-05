#include "vga.h"
#include "string.h"
#include "io.h"

static t_vga_screen	 screens[VGA_SCREENS];
static t_vga_screen *cur;

static inline uint8_t vga_entry_color(t_vga_color fg, t_vga_color bg)
{
	return fg | bg << 4;
}

static inline uint16_t vga_entry(unsigned char c, uint8_t color)
{
	return (uint16_t)c | (uint16_t)color << 8;
}

static volatile uint16_t *terminal_buffer;

static void terminal_update_cursor(void)
{
	const uint16_t pos = cur->row * VGA_WIDTH + cur->column;

	outb(0x3D4, 0x0F);
	outb(0x3D5, (uint8_t)pos);
	outb(0x3D4, 0x0E);
	outb(0x3D5, (uint8_t)(pos >> 8));
}

void terminal_initialize(void)
{
	for (size_t i = 0; i < VGA_SCREENS; i++)
	{
		screens[i].row = 0;
		screens[i].column = 0;
		screens[i].color =
			vga_entry_color(VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK);
		for (size_t index = 0; index < VGA_WIDTH * VGA_HEIGHT; index++)
			screens[i].buffer[index] = vga_entry(' ', screens[i].color);
	}
	cur = &screens[0];
	terminal_buffer = (volatile uint16_t *)VGA_MEMORY;
	memcpy((void *)terminal_buffer, cur->buffer, sizeof(cur->buffer));
	terminal_update_cursor();
}

void terminal_setcolor(t_vga_color fg, t_vga_color bg)
{
	cur->color = vga_entry_color(fg, bg);
}

/* Writes a character at (x, y) without moving the cursor. */
static inline void terminal_putentryat(char c, uint8_t color, size_t x, size_t y)
{
	const size_t index = y * VGA_WIDTH + x;

	terminal_buffer[index] = vga_entry(c, color);
}

static void terminal_scroll(void)
{
	const size_t size = (VGA_HEIGHT - 1) * VGA_WIDTH * sizeof(uint16_t);

	memmove((void *)terminal_buffer,
		(const void *)(terminal_buffer + VGA_WIDTH), size);
	for (size_t x = 0; x < VGA_WIDTH; x++)
		terminal_putentryat(' ', cur->color, x, VGA_HEIGHT - 1);
}

static void terminal_newline(void)
{
	cur->column = 0;
	if (++cur->row == VGA_HEIGHT)
	{
		terminal_scroll();
		cur->row = VGA_HEIGHT - 1;
	}
}

void terminal_putchar(char c)
{
	if (c == '\n')
		terminal_newline();
	else
	{
		terminal_putentryat(c, cur->color, cur->column, cur->row);
		if (++cur->column == VGA_WIDTH)
			terminal_newline();
	}
	terminal_update_cursor();
}

void terminal_write(const char *data, size_t size)
{
	for (size_t i = 0; i < size; i++)
		terminal_putchar(data[i]);
}

void terminal_writestring(const char *data)
{
	terminal_write(data, strlen(data));
}

void terminal_switch(size_t n)
{
	if (n >= VGA_SCREENS)
		return;
	memcpy(cur->buffer, (void *)terminal_buffer, sizeof(cur->buffer));
	cur = &screens[n];
	memcpy((void *)terminal_buffer, cur->buffer, sizeof(cur->buffer));
	terminal_update_cursor();
}

void terminal_backspace(void)
{
	if (cur->column == 0)
		return;
	cur->column--;
	terminal_putentryat(' ', cur->color, cur->column, cur->row);
	terminal_update_cursor();
}
