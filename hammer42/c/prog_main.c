/*
 * hammer42 - wrapper for whole programs (push_swap). The student's main() is
 * renamed hm_student_main (-Dmain=hm_student_main); this main() calls it and
 * writes the tracker state to the file named by $HM_STATS:
 *   return live=N bytes=N badfree=N    main() returned normally
 *   exit live=N bytes=N badfree=N      exit() was called somewhere
 */
#include "hm.h"
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#undef main

int			hm_student_main(int argc, char **argv);
static int	g_reported;

static void	report(const char *how)
{
	const char	*path = getenv("HM_STATS");
	char		buf[160];
	int			fd;
	int			n;

	if (g_reported || !path)
		return ;
	g_reported = 1;
	fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
	if (fd < 0)
		return ;
	n = snprintf(buf, sizeof buf, "%s live=%zu bytes=%zu badfree=%zu\n",
			how, hm_live_count(), hm_live_bytes(), hm_bad_frees());
	(void)!write(fd, buf, (size_t)n);
	close(fd);
}

static void	at_exit(void)
{
	report("exit");
}

int	main(int argc, char **argv)
{
	int	r;

	hm_reset();
	atexit(at_exit);
	r = hm_student_main(argc, argv);
	report("return");
	return (r);
}
