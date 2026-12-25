#include "c_common.h"

float c_rand_float(float lo, float hi)
{
	return lo + (hi - lo) * ((float)rand() / (float)RAND_MAX);
}

int32_t c_rand_int(int32_t lo, int32_t hi)
{
	return lo + rand() % (hi - lo + 1);
}
