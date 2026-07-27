#include "t_temp.h"

double	temp_convert(t_temp t)
{
	if (t.unit == 'F')
		return ((t.value - 32.0) * 5.0 / 9.0);
	return (t.value * 9.0 / 5.0 + 32.0);
}
