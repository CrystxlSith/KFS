#include "keyboard.h"
#include "vga.h"
#include "printk.h"
#include "io.h"

#define KBD_DATA		0x60
#define KBD_STATUS		0x64
#define KBD_RELEASE		0x80
#define KBD_EXTENDED	0xE0
#define SC_BACKSPACE	0x0E
#define SC_LSHIFT		0x2A
#define SC_RSHIFT		0x36
#define SC_CAPSLOCK		0x3A
#define SC_F1			0x3B
#define SC_F5			0x3F
#define SC_F12			0x58

static const char	g_azerty[128] = {
	[0x02] = '&', [0x03] = '\x82', [0x04] = '"', [0x05] = '\'',
	[0x06] = '(', [0x07] = '-', [0x08] = '\x8A', [0x09] = '_',
	[0x0A] = '\x87', [0x0B] = '\x85', [0x0C] = ')', [0x0D] = '=',
	[0x10] = 'a', [0x11] = 'z', [0x12] = 'e', [0x13] = 'r', [0x14] = 't',
	[0x15] = 'y', [0x16] = 'u', [0x17] = 'i', [0x18] = 'o', [0x19] = 'p',
	[0x1A] = '^', [0x1B] = '$', [0x1C] = '\n',
	[0x1E] = 'q', [0x1F] = 's', [0x20] = 'd', [0x21] = 'f', [0x22] = 'g',
	[0x23] = 'h', [0x24] = 'j', [0x25] = 'k', [0x26] = 'l', [0x27] = 'm',
	[0x28] = '\x97', [0x29] = '\xFD', [0x2B] = '*',
	[0x2C] = 'w', [0x2D] = 'x', [0x2E] = 'c', [0x2F] = 'v', [0x30] = 'b',
	[0x31] = 'n', [0x32] = ',', [0x33] = ';', [0x34] = ':', [0x35] = '!',
	[0x37] = '*', [0x39] = ' ', [0x56] = '<',
};

static const char	g_azerty_shift[128] = {
	[0x02] = '1', [0x03] = '2', [0x04] = '3', [0x05] = '4', [0x06] = '5',
	[0x07] = '6', [0x08] = '7', [0x09] = '8', [0x0A] = '9', [0x0B] = '0',
	[0x0C] = '\xF8', [0x0D] = '+',
	[0x10] = 'A', [0x11] = 'Z', [0x12] = 'E', [0x13] = 'R', [0x14] = 'T',
	[0x15] = 'Y', [0x16] = 'U', [0x17] = 'I', [0x18] = 'O', [0x19] = 'P',
	[0x1B] = '\x9C', [0x1C] = '\n',
	[0x1E] = 'Q', [0x1F] = 'S', [0x20] = 'D', [0x21] = 'F', [0x22] = 'G',
	[0x23] = 'H', [0x24] = 'J', [0x25] = 'K', [0x26] = 'L', [0x27] = 'M',
	[0x28] = '%', [0x2B] = '\xE6',
	[0x2C] = 'W', [0x2D] = 'X', [0x2E] = 'C', [0x2F] = 'V', [0x30] = 'B',
	[0x31] = 'N', [0x32] = '?', [0x33] = '.', [0x34] = '/', [0x35] = '\x15',
	[0x37] = '*', [0x39] = ' ', [0x56] = '>',
};

static const char	g_qwerty[128] = {
	[0x02] = '1', [0x03] = '2', [0x04] = '3', [0x05] = '4', [0x06] = '5',
	[0x07] = '6', [0x08] = '7', [0x09] = '8', [0x0A] = '9', [0x0B] = '0',
	[0x0C] = '-', [0x0D] = '=',
	[0x10] = 'q', [0x11] = 'w', [0x12] = 'e', [0x13] = 'r', [0x14] = 't',
	[0x15] = 'y', [0x16] = 'u', [0x17] = 'i', [0x18] = 'o', [0x19] = 'p',
	[0x1A] = '[', [0x1B] = ']', [0x1C] = '\n',
	[0x1E] = 'a', [0x1F] = 's', [0x20] = 'd', [0x21] = 'f', [0x22] = 'g',
	[0x23] = 'h', [0x24] = 'j', [0x25] = 'k', [0x26] = 'l', [0x27] = ';',
	[0x28] = '\'', [0x29] = '`', [0x2B] = '\\',
	[0x2C] = 'z', [0x2D] = 'x', [0x2E] = 'c', [0x2F] = 'v', [0x30] = 'b',
	[0x31] = 'n', [0x32] = 'm', [0x33] = ',', [0x34] = '.', [0x35] = '/',
	[0x37] = '*', [0x39] = ' ', [0x56] = '\\',
};

static const char	g_qwerty_shift[128] = {
	[0x02] = '!', [0x03] = '@', [0x04] = '#', [0x05] = '$', [0x06] = '%',
	[0x07] = '^', [0x08] = '&', [0x09] = '*', [0x0A] = '(', [0x0B] = ')',
	[0x0C] = '_', [0x0D] = '+',
	[0x10] = 'Q', [0x11] = 'W', [0x12] = 'E', [0x13] = 'R', [0x14] = 'T',
	[0x15] = 'Y', [0x16] = 'U', [0x17] = 'I', [0x18] = 'O', [0x19] = 'P',
	[0x1A] = '{', [0x1B] = '}', [0x1C] = '\n',
	[0x1E] = 'A', [0x1F] = 'S', [0x20] = 'D', [0x21] = 'F', [0x22] = 'G',
	[0x23] = 'H', [0x24] = 'J', [0x25] = 'K', [0x26] = 'L', [0x27] = ':',
	[0x28] = '"', [0x29] = '~', [0x2B] = '|',
	[0x2C] = 'Z', [0x2D] = 'X', [0x2E] = 'C', [0x2F] = 'V', [0x30] = 'B',
	[0x31] = 'N', [0x32] = 'M', [0x33] = '<', [0x34] = '>', [0x35] = '?',
	[0x37] = '*', [0x39] = ' ', [0x56] = '|',
};

static bool	g_shift;
static bool	g_capslock;
static bool	g_extended;
static bool	g_qwerty_layout;

static uint8_t	keyboard_read(void)
{
	while (!(inb(KBD_STATUS) & 1))
		;
	return (inb(KBD_DATA));
}

static char	keyboard_to_ascii(uint8_t sc)
{
	const char	*normal;
	const char	*shifted;
	bool		upper;

	normal = g_qwerty_layout ? g_qwerty : g_azerty;
	shifted = g_qwerty_layout ? g_qwerty_shift : g_azerty_shift;
	upper = g_shift;
	if (g_capslock && normal[sc] >= 'a' && normal[sc] <= 'z')
		upper = !upper;
	return (upper ? shifted[sc] : normal[sc]);
}

void	keyboard_handle(void)
{
	uint8_t	sc;
	char	c;

	sc = keyboard_read();
	if (sc == KBD_EXTENDED)
	{
		g_extended = true;
		return ;
	}
	if (g_extended)
	{
		g_extended = false;
		return ;
	}
	if (sc & KBD_RELEASE)
	{
		sc &= ~KBD_RELEASE;
		if (sc == SC_LSHIFT || sc == SC_RSHIFT)
			g_shift = false;
		return ;
	}
	if (sc == SC_LSHIFT || sc == SC_RSHIFT)
		g_shift = true;
	else if (sc == SC_CAPSLOCK)
		g_capslock = !g_capslock;
	else if (sc == SC_BACKSPACE)
		terminal_backspace();
	else if (sc >= SC_F1 && sc <= SC_F5)
		terminal_switch(sc - SC_F1);
	else if (sc == SC_F12)
	{
		g_qwerty_layout = !g_qwerty_layout;
		printk("\n[clavier : %s]\n", g_qwerty_layout ? "QWERTY" : "AZERTY");
	}
	else
	{
		c = keyboard_to_ascii(sc);
		if (c)
			terminal_putchar(c);
	}
}
