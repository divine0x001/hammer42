/*
 * hammer42 instrumentation header.
 * Force-included (-include) in every student source file and in the test
 * files: malloc/calloc/realloc/free (and read, when HM_WRAP_READ is set)
 * are routed through the tracker in hm_alloc.c.
 * Object-like macros so that `free` passed as a function pointer is
 * tracked too.
 */
#ifndef HM_ALLOC_H
# define HM_ALLOC_H

# include <stdlib.h>
# include <string.h>
# include <unistd.h>
# include <stddef.h>
# include <sys/types.h>

void	*hm_malloc(size_t n);
void	*hm_calloc(size_t count, size_t size);
void	*hm_realloc(void *p, size_t n);
void	hm_free(void *p);
ssize_t	hm_read(int fd, void *buf, size_t n);

# define malloc hm_malloc
# define calloc hm_calloc
# define realloc hm_realloc
# define free hm_free
# ifdef HM_WRAP_READ
#  define read hm_read
# endif

#endif
