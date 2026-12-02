/*
 * hammer42 - get_next_line driver. One scenario per process; the Python side
 * generates the files, computes the expected lines and parses this output:
 *   L <len>\n<bytes>\n   a returned line
 *   F <idx> <len>\n<bytes>\n   a line from file idx (multi / seq modes)
 *   N                    NULL returned (invalid mode)
 *   EXTRA <len>          non-NULL returned after the first NULL
 *   S key=value ...      tracker statistics at the end
 */
#include "get_next_line.h"
#include "hm.h"
#include <fcntl.h>
#include <sys/stat.h>
#include <stdio.h>
#include <string.h>

static void	out(const char *s)
{
	(void)!write(1, s, strlen(s));
}

static void	out_line(const char *tag, int idx, const char *line)
{
	char	hdr[64];
	size_t	n = strlen(line);

	if (idx >= 0)
		snprintf(hdr, sizeof hdr, "%s %d %zu\n", tag, idx, n);
	else
		snprintf(hdr, sizeof hdr, "%s %zu\n", tag, n);
	out(hdr);
	(void)!write(1, line, n);
	out("\n");
}

static void	stats(void)
{
	char	buf[256];
	size_t	rbytes;
	size_t	reach = hm_reachable(&rbytes);

	snprintf(buf, sizeof buf, "S live=%zu bytes=%zu badfree=%zu reads=%zu readbytes=%zu reach=%zu reachbytes=%zu\n",
		hm_live_count(), hm_live_bytes(), hm_bad_frees(), hm_read_calls(), hm_read_bytes(), reach, rbytes);
	out(buf);
}

static int	open_arg(const char *path)
{
	if (strcmp(path, "-") == 0)
		return (0);
	return (open(path, O_RDONLY));
}

/* A file of N bytes holds at most N lines: more means get_next_line never
 * reaches EOF (e.g. it keeps returning empty lines). Stop instead of looping. */
static long	max_lines(int fd)
{
	struct stat	st;

	const char	*env = getenv("GNL_MAX_LINES");
	long		cap = env ? atol(env) : 50000000L;

	if (fstat(fd, &st) == 0 && S_ISREG(st.st_mode) && st.st_size + 1 < cap)
		return ((long)st.st_size + 1);
	return (cap);
}

static int	drain(int fd, const char *tag)
{
	char	*l;
	int		n = 0;
	long	limit = max_lines(fd);

	while ((l = get_next_line(fd)) != NULL)
	{
		if (tag)
			out_line(tag, -1, l);
		free(l);
		if (++n > limit)
		{
			out("EXTRA 0\n");
			break ;
		}
	}
	return (n);
}

static void	extra_calls(int fd)
{
	char	buf[64];
	char	*l;

	for (int i = 0; i < 2; i++)
	{
		l = get_next_line(fd);
		if (l)
		{
			snprintf(buf, sizeof buf, "EXTRA %zu\n", strlen(l));
			out(buf);
			free(l);
		}
	}
}

int	main(int ac, char **av)
{
	int		fd;
	char	*l;

	if (ac < 2)
		return (2);
	hm_reset();
	if (!strcmp(av[1], "run") && ac >= 3)
	{
		fd = open_arg(av[2]);
		drain(fd, "L");
		extra_calls(fd);
		stats();
	}
	else if (!strcmp(av[1], "firstcall") && ac >= 3)
	{
		fd = open_arg(av[2]);
		l = get_next_line(fd);
		if (l)
			out_line("L", -1, l);
		stats();
		free(l);
		drain(fd, NULL);
	}
	else if (!strcmp(av[1], "multi") && ac >= 3)
	{
		int	fds[16];
		int	n = ac - 2 > 16 ? 16 : ac - 2;
		int	alive = n;
		long	budget = 0;

		for (int i = 0; i < n; i++)
		{
			fds[i] = open(av[i + 2], O_RDONLY);
			budget += max_lines(fds[i]);
		}
		while (alive && budget-- > 0)
		{
			alive = 0;
			for (int i = 0; i < n; i++)
			{
				if (fds[i] < 0)
					continue ;
				l = get_next_line(fds[i]);
				if (!l)
				{
					close(fds[i]);
					fds[i] = -1;
					continue ;
				}
				alive++;
				out_line("F", i, l);
				free(l);
			}
		}
		stats();
	}
	else if (!strcmp(av[1], "seq") && ac >= 3)
	{
		/* every file read to EOF, one after the other, in the same process */
		for (int i = 2; i < ac; i++)
		{
			long	n = 0;

			fd = open_arg(av[i]);
			long	limit = max_lines(fd);
			while ((l = get_next_line(fd)) != NULL)
			{
				out_line("F", i - 2, l);
				free(l);
				if (++n > limit)
					break ;
			}
			close(fd);
		}
		stats();
	}
	else if (!strcmp(av[1], "invalid"))
	{
		int	closed = open(ac >= 3 ? av[2] : "/dev/null", O_RDONLY);

		close(closed);
		int	bad[] = {-1, -42, 4242, closed};
		for (int i = 0; i < 4; i++)
		{
			l = get_next_line(bad[i]);
			if (l)
			{
				out_line("L", -1, l);
				free(l);
			}
			else
				out("N\n");
		}
		stats();
	}
	else if (!strcmp(av[1], "readerr") && ac >= 4)
	{
		fd = open_arg(av[2]);
		hm_read_fail_at((size_t)atoi(av[3]));
		drain(fd, "A");
		hm_read_fail_at(0);
		close(fd);
		fd = open_arg(av[2]);
		drain(fd, "L");
		stats();
	}
	else if (!strcmp(av[1], "mallocfail") && ac >= 4)
	{
		fd = open_arg(av[2]);
		hm_fail_at((size_t)atoi(av[3]));
		drain(fd, NULL);
		hm_fail_at(0);
		drain(fd, NULL);
		stats();
	}
	else if (!strcmp(av[1], "count") && ac >= 3)
	{
		/* number of allocations needed to read the whole file */
		char	buf[64];
		fd = open_arg(av[2]);
		drain(fd, NULL);
		snprintf(buf, sizeof buf, "C %zu\n", hm_alloc_calls());
		out(buf);
		stats();
	}
	else
		return (2);
	return (0);
}
