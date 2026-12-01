#include "get_next_line.h"

size_t	gnl_strlen(const char *s)
{
	size_t	i;

	i = 0;
	while (s && s[i])
		i++;
	return (i);
}

char	*gnl_strchr(const char *s, int c)
{
	while (s && *s)
	{
		if (*s == (char)c)
			return ((char *)s);
		s++;
	}
	return (NULL);
}

/* new string = stash + n bytes of buf; stash is NOT freed here */
char	*gnl_join(char *stash, const char *buf, size_t n)
{
	size_t	a;
	size_t	i;
	char	*r;

	a = gnl_strlen(stash);
	r = malloc(a + n + 1);
	if (!r)
		return (NULL);
	i = 0;
	while (i < a)
	{
		r[i] = stash[i];
		i++;
	}
	i = 0;
	while (i < n)
	{
		r[a + i] = buf[i];
		i++;
	}
	r[a + n] = '\0';
	return (r);
}

char	*gnl_sub(const char *s, size_t start, size_t len)
{
	size_t	i;
	char	*r;

	r = malloc(len + 1);
	if (!r)
		return (NULL);
	i = 0;
	while (i < len)
	{
		r[i] = s[start + i];
		i++;
	}
	r[len] = '\0';
	return (r);
}
