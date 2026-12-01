#include "libft.h"

void	*ft_calloc(size_t count, size_t size)
{
	void	*p;

	if (size && count > (size_t)-1 / size)
		return (NULL);
	p = malloc(count * size);
	if (p)
		ft_bzero(p, count * size);
	return (p);
}

char	*ft_strdup(const char *s1)
{
	size_t	len;
	char	*d;

	len = ft_strlen(s1);
	d = malloc(len + 1);
	if (!d)
		return (NULL);
	ft_memcpy(d, s1, len + 1);
	return (d);
}

char	*ft_substr(char const *s, unsigned int start, size_t len)
{
	size_t	slen;
	char	*r;

	if (!s)
		return (NULL);
	slen = ft_strlen(s);
	if (start >= slen)
		return (ft_strdup(""));
	if (len > slen - start)
		len = slen - start;
	r = malloc(len + 1);
	if (!r)
		return (NULL);
	ft_memcpy(r, s + start, len);
	r[len] = '\0';
	return (r);
}

char	*ft_strjoin(char const *s1, char const *s2)
{
	size_t	a;
	size_t	b;
	char	*r;

	if (!s1 || !s2)
		return (NULL);
	a = ft_strlen(s1);
	b = ft_strlen(s2);
	r = malloc(a + b + 1);
	if (!r)
		return (NULL);
	ft_memcpy(r, s1, a);
	ft_memcpy(r + a, s2, b + 1);
	return (r);
}

char	*ft_strtrim(char const *s1, char const *set)
{
	size_t	b;
	size_t	e;

	if (!s1 || !set)
		return (NULL);
	b = 0;
	e = ft_strlen(s1);
	while (b < e && ft_strchr(set, s1[b]))
		b++;
	while (e > b && ft_strchr(set, s1[e - 1]))
		e--;
	return (ft_substr(s1, (unsigned int)b, e - b));
}

static size_t	count_words(char const *s, char c)
{
	size_t	n;

	n = 0;
	while (*s)
	{
		while (*s && *s == c)
			s++;
		if (*s)
			n++;
		while (*s && *s != c)
			s++;
	}
	return (n);
}

char	**ft_split(char const *s, char c)
{
	char	**r;
	size_t	i;
	size_t	len;

	if (!s)
		return (NULL);
	r = malloc(sizeof(char *) * (count_words(s, c) + 1));
	if (!r)
		return (NULL);
	i = 0;
	while (*s)
	{
		while (*s && *s == c)
			s++;
		len = 0;
		while (s[len] && s[len] != c)
			len++;
		if (!len)
			break ;
		r[i] = ft_substr(s, 0, len);
		if (!r[i])
		{
			while (i)
				free(r[--i]);
			return (free(r), NULL);
		}
		i++;
		s += len;
	}
	r[i] = NULL;
	return (r);
}

char	*ft_itoa(int n)
{
	long	v;
	size_t	len;
	char	*r;

	v = n;
	len = (v <= 0);
	while (v)
	{
		v /= 10;
		len++;
	}
	r = malloc(len + 1);
	if (!r)
		return (NULL);
	r[len] = '\0';
	v = n;
	if (v < 0)
		v = -v;
	while (len--)
	{
		r[len] = (char)('0' + v % 10);
		v /= 10;
	}
	if (n < 0)
		r[0] = '-';
	return (r);
}

char	*ft_strmapi(char const *s, char (*f)(unsigned int, char))
{
	size_t	i;
	char	*r;

	if (!s || !f)
		return (NULL);
	r = malloc(ft_strlen(s) + 1);
	if (!r)
		return (NULL);
	i = 0;
	while (s[i])
	{
		r[i] = f((unsigned int)i, s[i]);
		i++;
	}
	r[i] = '\0';
	return (r);
}

void	ft_striteri(char *s, void (*f)(unsigned int, char *))
{
	size_t	i;

	if (!s || !f)
		return ;
	i = 0;
	while (s[i])
	{
		f((unsigned int)i, s + i);
		i++;
	}
}
