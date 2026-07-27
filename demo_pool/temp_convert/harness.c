#include <stdio.h>
#include "t_temp.h"

double	temp_convert(t_temp t);

int	main(void)
{
	t_temp	cases[] = {
		{0.0, 'C'}, {100.0, 'C'}, {37.0, 'C'}, {-40.0, 'C'},
		{32.0, 'F'}, {212.0, 'F'}, {98.6, 'F'}, {-40.0, 'F'}
	};
	size_t	i;

	i = 0;
	while (i < sizeof(cases) / sizeof(cases[0]))
	{
		printf("%.2f\n", temp_convert(cases[i]));
		i++;
	}
	return (0);
}
