#ifndef FT_PRINTF_H
# define FT_PRINTF_H

# include <stdarg.h>
# include <unistd.h>

/* NULL %p prints like the system printf: "0x0" on macOS, "(nil)" on Linux */
# ifdef __APPLE__
#  define NULL_PTR "0x0"
# else
#  define NULL_PTR "(nil)"
# endif

typedef struct s_out
{
	int	count;
	int	err;
}	t_out;

int	ft_printf(const char *fmt, ...);

#endif
