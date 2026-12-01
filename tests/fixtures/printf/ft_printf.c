#include "ft_printf.h"

static void	out(t_out *o, const char *s, size_t n)
{
	if (o->err || !n)
		return ;
	if (write(1, s, n) != (ssize_t)n)
		o->err = 1;
	o->count += (int)n;
}

static void	out_base(t_out *o, unsigned long v, const char *digits)
{
	char			buf[32];
	int				i;
	unsigned long	base;

	base = 0;
	while (digits[base])
		base++;
	i = 32;
	buf[--i] = digits[v % base];
	while (v >= base)
	{
		v /= base;
		buf[--i] = digits[v % base];
	}
	out(o, buf + i, (size_t)(32 - i));
}

static void	out_str(t_out *o, const char *s)
{
	size_t	n;

	if (!s)
		s = "(null)";
	n = 0;
	while (s[n])
		n++;
	out(o, s, n);
}

static void	convert(t_out *o, char c, va_list *ap)
{
	long	v;
	char	ch;
	void	*p;

	if (c == 'c')
	{
		ch = (char)va_arg(*ap, int);
		out(o, &ch, 1);
	}
	else if (c == 's')
		out_str(o, va_arg(*ap, const char *));
	else if (c == 'p')
	{
		p = va_arg(*ap, void *);
		if (!p)
			out_str(o, NULL_PTR);
		else
		{
			out(o, "0x", 2);
			out_base(o, (unsigned long)p, "0123456789abcdef");
		}
	}
	else if (c == 'd' || c == 'i')
	{
		v = va_arg(*ap, int);
		if (v < 0)
			out(o, "-", 1);
		out_base(o, (unsigned long)(v < 0 ? -v : v), "0123456789");
	}
	else if (c == 'u')
		out_base(o, va_arg(*ap, unsigned int), "0123456789");
	else if (c == 'x')
		out_base(o, va_arg(*ap, unsigned int), "0123456789abcdef");
	else if (c == 'X')
		out_base(o, va_arg(*ap, unsigned int), "0123456789ABCDEF");
	else if (c == '%')
		out(o, "%", 1);
}

int	ft_printf(const char *fmt, ...)
{
	va_list	ap;
	t_out	o;
	size_t	n;

	o.count = 0;
	o.err = 0;
	va_start(ap, fmt);
	while (*fmt)
	{
		n = 0;
		while (fmt[n] && fmt[n] != '%')
			n++;
		out(&o, fmt, n);
		fmt += n;
		if (*fmt == '%' && fmt[1])
		{
			convert(&o, fmt[1], &ap);
			fmt += 2;
		}
		else if (*fmt == '%')
			fmt++;
	}
	va_end(ap);
	if (o.err)
		return (-1);
	return (o.count);
}
