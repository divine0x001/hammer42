#include <stdlib.h>
#include <unistd.h>

/* stacks as arrays, index 0 = top */
typedef struct s_ps
{
	int	*a;
	int	*b;
	int	na;
	int	nb;
}	t_ps;

static void	op(t_ps *s, const char *name)
{
	int	i;
	int	t;

	if (name[0] == 's' && s->na > 1)
	{
		t = s->a[0];
		s->a[0] = s->a[1];
		s->a[1] = t;
	}
	else if (name[0] == 'p' && name[1] == 'b' && s->na)
	{
		i = s->nb++;
		while (i-- > 0)
			s->b[i + 1] = s->b[i];
		s->b[0] = s->a[0];
		i = -1;
		while (++i < s->na - 1)
			s->a[i] = s->a[i + 1];
		s->na--;
	}
	else if (name[0] == 'p' && name[1] == 'a' && s->nb)
	{
		i = s->na++;
		while (i-- > 0)
			s->a[i + 1] = s->a[i];
		s->a[0] = s->b[0];
		i = -1;
		while (++i < s->nb - 1)
			s->b[i] = s->b[i + 1];
		s->nb--;
	}
	else if (name[0] == 'r' && name[1] == 'a' && s->na > 1)
	{
		t = s->a[0];
		i = -1;
		while (++i < s->na - 1)
			s->a[i] = s->a[i + 1];
		s->a[s->na - 1] = t;
	}
	else if (name[0] == 'r' && name[1] == 'r' && s->na > 1)
	{
		t = s->a[s->na - 1];
		i = s->na;
		while (--i > 0)
			s->a[i] = s->a[i - 1];
		s->a[0] = t;
	}
	i = 0;
	while (name[i])
		i++;
	(void)!write(1, name, (size_t)i);
	(void)!write(1, "\n", 1);
}

static void	die(t_ps *s, int err)
{
	if (err)
		(void)!write(2, "Error\n", 6);
	free(s->a);
	free(s->b);
	exit(err);
}

static int	parse(const char *str, int *out)
{
	long	v;
	int		sign;

	sign = 1;
	v = 0;
	if (*str == '+' || *str == '-')
		if (*str++ == '-')
			sign = -1;
	if (!*str)
		return (0);
	while (*str)
	{
		if (*str < '0' || *str > '9')
			return (0);
		v = v * 10 + (*str++ - '0');
		if (v > 2147483648L)
			return (0);
	}
	v *= sign;
	if (v > 2147483647L || v < -2147483648L)
		return (0);
	*out = (int)v;
	return (1);
}

static int	sorted(t_ps *s)
{
	int	i;

	i = 0;
	while (i + 1 < s->na)
	{
		if (s->a[i] > s->a[i + 1])
			return (0);
		i++;
	}
	return (1);
}

static void	sort3(t_ps *s)
{
	int	x;
	int	y;
	int	z;

	x = s->a[0];
	y = s->a[1];
	z = s->a[2];
	if (x > y && y < z && x < z)
		op(s, "sa");
	else if (x > y && y > z)
	{
		op(s, "sa");
		op(s, "rra");
	}
	else if (x > y && y < z && x > z)
		op(s, "ra");
	else if (x < y && y > z && x < z)
	{
		op(s, "sa");
		op(s, "ra");
	}
	else if (x < y && y > z && x > z)
		op(s, "rra");
}

static void	small(t_ps *s)
{
	int	i;
	int	m;

	while (s->na > 3)
	{
		m = 0;
		i = 0;
		while (++i < s->na)
			if (s->a[i] < s->a[m])
				m = i;
		while (m && m <= s->na / 2 && m--)
			op(s, "ra");
		while (m > s->na / 2 && m++ < s->na)
			op(s, "rra");
		op(s, "pb");
	}
	if (s->na == 2 && s->a[0] > s->a[1])
		op(s, "sa");
	else if (s->na == 3)
		sort3(s);
	while (s->nb)
		op(s, "pa");
}

static void	radix(t_ps *s)
{
	int	*rank;
	int	i;
	int	j;
	int	bit;
	int	n;

	n = s->na;
	rank = malloc(sizeof(int) * (size_t)n);
	if (!rank)
		die(s, 1);
	i = -1;
	while (++i < n)
	{
		rank[i] = 0;
		j = -1;
		while (++j < n)
			rank[i] += (s->a[j] < s->a[i]);
	}
	i = -1;
	while (++i < n)
		s->a[i] = rank[i];
	free(rank);
	bit = 0;
	while (!sorted(s))
	{
		i = -1;
		while (++i < n)
			op(s, ((s->a[0] >> bit) & 1) ? "ra" : "pb");
		while (s->nb)
			op(s, "pa");
		bit++;
	}
}

int	main(int ac, char **av)
{
	t_ps	s;
	int		i;
	int		j;

	if (ac < 2)
		return (0);
	s.na = ac - 1;
	s.nb = 0;
	s.a = malloc(sizeof(int) * (size_t)s.na);
	s.b = malloc(sizeof(int) * (size_t)s.na);
	if (!s.a || !s.b)
		die(&s, 1);
	i = -1;
	while (++i < s.na)
	{
		if (!parse(av[i + 1], &s.a[i]))
			die(&s, 1);
		j = -1;
		while (++j < i)
			if (s.a[j] == s.a[i])
				die(&s, 1);
	}
	if (!sorted(&s))
	{
		if (s.na <= 5)
			small(&s);
		else
			radix(&s);
	}
	die(&s, 0);
	return (0);
}
