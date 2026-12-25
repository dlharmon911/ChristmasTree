#include "c_common.h"

bool c_index_add(int32_t** indices, int32_t* index_count, int32_t* index_capacity, int32_t index)
{
	if (!indices || !index_count || !index_capacity)
	{
		return false;
	}
	if (!*indices)
	{
		*index_capacity = 16;
		*indices = (int32_t*)al_malloc(sizeof(int32_t) * (*index_capacity));
		if (!*indices)
		{
			return false;
		}
	}
	if (*index_count >= *index_capacity)
	{
		*index_capacity *= 2;
		int32_t* new_indices = (int32_t*)al_realloc(*indices, sizeof(int32_t) * (*index_capacity));
		if (!new_indices)
		{
			return false;
		}
		*indices = new_indices;
	}
	(*indices)[*index_count] = index;
	(*index_count)++;

	return true;
}
