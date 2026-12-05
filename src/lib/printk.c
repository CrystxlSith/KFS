#include <stdarg.h>
#include "printk.h"
#include "vga.h"
#include "types.h"

static int	print_base(uint32_t n, uint32_t base)
{
	const char	*digits = "0123456789abcdef";
	int			count;

	count = 0;
	if (n >= base)
		count = print_base(n / base, base);
	terminal_putchar(digits[n % base]);
	return (count + 1);
}

static int	print_int(int n)
{
	if (n < 0)
	{
		terminal_putchar('-');
		return (1 + print_base(-(uint32_t)n, 10));
	}
	return (print_base((uint32_t)n, 10));
}

static int	print_str(const char *s)
{
	int	count;

	if (!s)
		s = "(null)";
	count = 0;
	while (s[count])
		terminal_putchar(s[count++]);
	return (count);
}

static int	print_conv(char c, va_list *args)
{
	if (c == 'c')
	{
		terminal_putchar((char)va_arg(*args, int));
		return (1);
	}
	if (c == 's')
		return (print_str(va_arg(*args, const char *)));
	if (c == 'd' || c == 'i')
		return (print_int(va_arg(*args, int)));
	if (c == 'u')
		return (print_base(va_arg(*args, uint32_t), 10));
	if (c == 'x')
		return (print_base(va_arg(*args, uint32_t), 16));
	if (c == 'p')
		return (print_str("0x")
			+ print_base((uint32_t)va_arg(*args, void *), 16));
	if (c == '%')
	{
		terminal_putchar('%');
		return (1);
	}
	return (0);
}

int	printk(const char *fmt, ...)
{
	va_list	args;
	int		count;

	va_start(args, fmt);
	count = 0;
	while (*fmt)
	{
		if (*fmt == '%' && fmt[1])
			count += print_conv(*++fmt, &args);
		else
		{
			terminal_putchar(*fmt);
			count++;
		}
		fmt++;
	}
	va_end(args);
	return (count);
}
