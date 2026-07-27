#include <unistd.h>

static int	parse_positive(const char *s, int *out)
{
	int	v;

	if (!s || !*s)
		return (-1);
	v = 0;
	while (*s)
	{
		if (*s < '0' || *s > '9')
			return (-1);
		v = v * 10 + (*s - '0');
		s++;
	}
	if (v <= 0)
		return (-1);
	*out = v;
	return (0);
}

int	main(int argc, char **argv)
{
	int	w;
	int	h;
	int	x;
	int	y;

	if (argc != 3 || parse_positive(argv[1], &w) != 0
		|| parse_positive(argv[2], &h) != 0)
	{
		write(1, "\n", 1);
		return (0);
	}
	y = 0;
	while (y < h)
	{
		x = 0;
		while (x < w)
		{
			if (y == 0 || y == h - 1 || x == 0 || x == w - 1)
				write(1, "*", 1);
			else
				write(1, " ", 1);
			x++;
		}
		write(1, "\n", 1);
		y++;
	}
	return (0);
}
