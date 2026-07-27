#include <unistd.h>

static int	is_digit(char c)
{
	return (c >= '0' && c <= '9');
}

static void	write_int(int n)
{
	char	c;

	if (n >= 10)
		write_int(n / 10);
	c = (char)('0' + n % 10);
	write(1, &c, 1);
}

int	main(int argc, char **argv)
{
	int	i;
	int	sum;

	if (argc != 2)
	{
		write(1, "\n", 1);
		return (0);
	}
	i = 0;
	sum = 0;
	while (argv[1][i])
	{
		if (!is_digit(argv[1][i]))
		{
			write(1, "\n", 1);
			return (0);
		}
		sum += argv[1][i] - '0';
		i++;
	}
	write_int(sum);
	write(1, "\n", 1);
	return (0);
}
