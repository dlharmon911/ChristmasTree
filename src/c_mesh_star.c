#include "c_common.h"

bool c_mesh_generate_star(c_mesh_t** mesh, ALLEGRO_VERTEX_DECL* decl, size_t num_points, float scale, float star_thickness, ALLEGRO_COLOR color)
{
	c_vertex_t* vertices = NULL;
	int32_t* indices = NULL;
	c_mesh_t* result = NULL;
	int32_t index_count = 0;
	bool rv = false;
	float radius = 1.0f;
	float thickness = 0.5f;

	if (!mesh || !decl || num_points < 3 || num_points > INT32_MAX / 12 ||
		num_points > (SIZE_MAX / sizeof(c_vertex_t) - 2) / 2 ||
		num_points > SIZE_MAX / sizeof(int32_t) / 12 ||
		!isfinite(radius) || radius <= 0.0f || !isfinite(thickness) || thickness <= 0.0f)
	{
		fprintf(stderr, "invalid star mesh parameters!\n");
		return false;
	}

	float half_thickness = thickness * 0.5f;
	int32_t vertex_count = (int32_t)num_points * 2 + 2;
	int32_t index_capacity = (int32_t)num_points * 12;
	int32_t index = 0;
	float angle_arc = 2.0f * (float)ALLEGRO_PI / (float)num_points;
	float inner_angle_offset = angle_arc * 0.5f;

	vertices = (c_vertex_t*)al_malloc(sizeof(c_vertex_t) * (size_t)vertex_count);
	if (!vertices)
	{
		goto cleanup;
	}

	indices = (int32_t*)al_malloc(sizeof(int32_t) * (size_t)index_capacity);
	if (!indices)
	{
		goto cleanup;
	}

	c_vertex_t* center1 = &vertices[index++];

	center1->m_position = (c_vec3_t){ 0.0f, 0.0f, -half_thickness };
	center1->m_texcoord = (c_vec2_t){ 0.0f, 0.0f };
	center1->m_normal = (c_vec3_t){ 0.0f, 0.0f, 1.0f };
	center1->m_color = color;

	c_vertex_t* center2 = &vertices[index++];

	center2->m_position = (c_vec3_t){ 0.0f, 0.0f, half_thickness };
	center2->m_texcoord = (c_vec2_t){ 0.0f, 0.0f };
	center2->m_normal = (c_vec3_t){ 0.0f, 0.0f, 1.0f };
	center2->m_color = color;

	for (size_t i = 0; i < num_points; ++i)
	{
		float angle = (float)i * angle_arc + (0.5f * (float)ALLEGRO_PI);
		float x = radius * cosf(angle);
		float y = radius * sinf(angle);
		c_vertex_t* v = &vertices[index++];

		v->m_position = (c_vec3_t){ x, y, 0.0f };
		v->m_texcoord = (c_vec2_t){ 0.0f, 0.0f };
		v->m_normal = (c_vec3_t){ 0.0f, 0.0f, 1.0f };
		v->m_color = color;
	}

	float inner_radius = radius * 0.5f;

	for (size_t i = 0; i < num_points; ++i)
	{
		float angle = (float)i * angle_arc + inner_angle_offset + (0.5f * (float)ALLEGRO_PI);
		float x = inner_radius * cosf(angle);
		float y = inner_radius * sinf(angle);
		c_vertex_t* v = &vertices[index++];

		v->m_position = (c_vec3_t){ x, y, 0.0f };
		v->m_texcoord = (c_vec2_t){ 0.0f, 0.0f };
		v->m_normal = (c_vec3_t){ 0.0f, 0.0f, 1.0f };
		v->m_color = color;
	}

	int32_t outer_start = 2;
	int32_t inner_start = 2 + (int32_t)num_points;

	// Each perimeter edge joins both centers, with outward-facing winding.
	for (size_t i = 0; i < num_points; ++i)
	{
		int32_t outer_index = outer_start + (int32_t)i;
		int32_t inner_index = inner_start + (int32_t)i;
		int32_t next_outer_index = outer_start + (int32_t)((i + 1) % num_points);

		indices[index_count++] = 0;
		indices[index_count++] = inner_index;
		indices[index_count++] = outer_index;
		indices[index_count++] = 0;
		indices[index_count++] = next_outer_index;
		indices[index_count++] = inner_index;
		indices[index_count++] = 1;
		indices[index_count++] = outer_index;
		indices[index_count++] = inner_index;
		indices[index_count++] = 1;
		indices[index_count++] = inner_index;
		indices[index_count++] = next_outer_index;
	}

	c_vertex_calculate_normals(vertices, vertex_count, indices, index_count);
	c_vertex_center(vertices, vertex_count);
	c_vertex_scale(vertices, vertex_count, scale);

	result = (c_mesh_t*)al_malloc(sizeof(c_mesh_t));
	if (!result)
	{
		goto cleanup;
	}
	*result = (c_mesh_t){ 0 };
	result->m_vertex_buffer = al_create_vertex_buffer(decl, vertices, vertex_count, ALLEGRO_PRIM_BUFFER_STATIC);
	if (!result->m_vertex_buffer)
	{
		goto cleanup;
	}
	result->m_index_buffer = al_create_index_buffer(sizeof(int32_t), indices, index_count, ALLEGRO_PRIM_BUFFER_STATIC);
	if (!result->m_index_buffer)
	{
		goto cleanup;
	}
	result->m_vertex_count = vertex_count;
	result->m_index_count = index_count;
	*mesh = result;
	rv = true;

cleanup:

	if (vertices)
	{
		al_free(vertices);
	}

	if (indices)
	{
		al_free(indices);
	}

	if (!rv)
	{
		fprintf(stderr, "failed to generate star mesh!\n");
		c_mesh_destroy(result);
	}

	return rv;
}