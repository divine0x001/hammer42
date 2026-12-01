#include "get_next_line.h"

static char	*drop(char **stash, char *buf)
{
	free(buf);
	free(*stash);
	*stash = NULL;
	return (NULL);
}

static int	fill(int fd, char **stash, char *buf)
{
	ssize_t	r;
	char	*tmp;

	r = 1;
	while (!gnl_strchr(*stash, '\n') && r > 0)
	{
		r = read(fd, buf, BUFFER_SIZE);
		if (r < 0)
			return (-1);
		if (r > 0)
		{
			tmp = gnl_join(*stash, buf, (size_t)r);
			if (!tmp)
				return (-1);
			free(*stash);
			*stash = tmp;
		}
	}
	return (0);
}

char	*get_next_line(int fd)
{
	static char	*stash;
	char		*buf;
	char		*line;
	char		*rest;
	size_t		len;

	if (fd < 0 || BUFFER_SIZE <= 0)
		return (NULL);
	buf = malloc((size_t)BUFFER_SIZE + 1);
	if (!buf || fill(fd, &stash, buf) < 0)
		return (drop(&stash, buf));
	free(buf);
	if (!stash || !*stash)
		return (drop(&stash, NULL));
	if (gnl_strchr(stash, '\n'))
		len = (size_t)(gnl_strchr(stash, '\n') - stash) + 1;
	else
		len = gnl_strlen(stash);
	line = gnl_sub(stash, 0, len);
	rest = NULL;
	if (line && stash[len])
		rest = gnl_sub(stash, len, gnl_strlen(stash) - len);
	if (!line || (stash[len] && !rest))
	{
		free(line);
		return (drop(&stash, NULL));
	}
	free(stash);
	stash = rest;
	return (line);
}
