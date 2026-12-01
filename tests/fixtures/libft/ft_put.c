#include "libft.h"

void	ft_putchar_fd(char c, int fd)
{
	(void)!write(fd, &c, 1);
}

void	ft_putstr_fd(char *s, int fd)
{
	if (s)
		(void)!write(fd, s, ft_strlen(s));
}

void	ft_putendl_fd(char *s, int fd)
{
	if (!s)
		return ;
	ft_putstr_fd(s, fd);
	ft_putchar_fd('\n', fd);
}

void	ft_putnbr_fd(int n, int fd)
{
	char	buf[12];
	int		i;
	long	v;

	v = n;
	if (v < 0)
		v = -v;
	i = 12;
	buf[--i] = (char)('0' + v % 10);
	while (v >= 10)
	{
		v /= 10;
		buf[--i] = (char)('0' + v % 10);
	}
	if (n < 0)
		buf[--i] = '-';
	(void)!write(fd, buf + i, (size_t)(12 - i));
}
