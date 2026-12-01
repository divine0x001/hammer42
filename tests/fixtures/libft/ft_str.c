#include "libft.h"

size_t	ft_strlen(const char *s)
{
	size_t	i;

	i = 0;
	while (s[i])
		i++;
	return (i);
}

size_t	ft_strlcpy(char *dst, const char *src, size_t size)
{
	size_t	len;
	size_t	i;

	len = ft_strlen(src);
	if (!size)
		return (len);
	i = 0;
	while (i + 1 < size && src[i])
	{
		dst[i] = src[i];
		i++;
	}
	dst[i] = '\0';
	return (len);
}

size_t	ft_strlcat(char *dst, const char *src, size_t size)
{
	size_t	dlen;

	dlen = 0;
	while (dlen < size && dst[dlen])
		dlen++;
	if (dlen == size)
		return (size + ft_strlen(src));
	return (dlen + ft_strlcpy(dst + dlen, src, size - dlen));
}

char	*ft_strchr(const char *s, int c)
{
	while (*s && *s != (char)c)
		s++;
	if (*s == (char)c)
		return ((char *)s);
	return (NULL);
}

char	*ft_strrchr(const char *s, int c)
{
	const char	*last;

	last = NULL;
	while (*s)
	{
		if (*s == (char)c)
			last = s;
		s++;
	}
	if ((char)c == '\0')
		return ((char *)s);
	return ((char *)last);
}

int	ft_strncmp(const char *s1, const char *s2, size_t n)
{
	size_t	i;

	i = 0;
	while (i < n && (s1[i] || s2[i]))
	{
		if (s1[i] != s2[i])
			return ((unsigned char)s1[i] - (unsigned char)s2[i]);
		i++;
	}
	return (0);
}

char	*ft_strnstr(const char *h, const char *n, size_t len)
{
	size_t	nl;
	size_t	i;

	nl = ft_strlen(n);
	if (!nl)
		return ((char *)h);
	i = 0;
	while (i + nl <= len && h[i])
	{
		if (h[i] == n[0] && ft_strncmp(h + i, n, nl) == 0)
			return ((char *)h + i);
		i++;
	}
	return (NULL);
}

int	ft_atoi(const char *str)
{
	unsigned long	r;
	int				sign;

	r = 0;
	sign = 1;
	while (*str == ' ' || (*str >= '\t' && *str <= '\r'))
		str++;
	if (*str == '-' || *str == '+')
		if (*str++ == '-')
			sign = -1;
	while (*str >= '0' && *str <= '9')
	{
		if (r > 922337203685477580UL)
			r = 9223372036854775808UL;
		else
			r = r * 10 + (unsigned long)(*str - '0');
		str++;
	}
	if (sign > 0 && r > 9223372036854775807UL)
		return (-1);
	if (sign < 0 && r > 9223372036854775808UL)
		return (0);
	return ((int)(r * (unsigned long)sign));
}
