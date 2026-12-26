#include "c_common.h"

bool c_vertex_is_face_visible(const c_vertex_t* verts, c_triangle_t f, c_vec3_t p)
{
    c_vec3_t a = { verts[f.m_a].m_position.m_x, verts[f.m_a].m_position.m_y, verts[f.m_a].m_position.m_z };
    c_vec3_t b = { verts[f.m_b].m_position.m_x, verts[f.m_b].m_position.m_y, verts[f.m_b].m_position.m_z };
    c_vec3_t c = { verts[f.m_c].m_position.m_x, verts[f.m_c].m_position.m_y, verts[f.m_c].m_position.m_z };

    c_vec3_t normal = c_vec3_cross(c_vec3_sub(b, a), c_vec3_sub(c, a));
 
    return c_vec3_dot(normal, c_vec3_sub(p, a)) > 1e-6f;
}

ALLEGRO_VERTEX_DECL* c_vertex_declaration_create()
{
    ALLEGRO_VERTEX_ELEMENT vertex_elements[] = {
        { ALLEGRO_PRIM_POSITION, ALLEGRO_PRIM_FLOAT_3, offsetof(c_vertex_t, m_position) },
        { ALLEGRO_PRIM_TEX_COORD, ALLEGRO_PRIM_FLOAT_2, offsetof(c_vertex_t, m_texcoord) },
        { ALLEGRO_PRIM_USER_ATTR + 0, ALLEGRO_PRIM_FLOAT_3, offsetof(c_vertex_t, m_normal) },
        { ALLEGRO_PRIM_COLOR_ATTR, 0, offsetof(c_vertex_t, m_color) },
        { 0 }
    };

    ALLEGRO_VERTEX_DECL* decl = al_create_vertex_decl(vertex_elements, sizeof(c_vertex_t));

    if (!decl)
    {
        fprintf(stderr, "failed to create vertex declaration!\n");
        return NULL;
    }

    return decl;
}

// go through all the triangles and calculate the normals for each vertex based on the faces that share that vertex
void c_vertex_calculate_normals(c_vertex_t* vertices, int32_t vertex_count, const int32_t* indices, int32_t index_count)
{
	if (!vertices || vertex_count <= 0 || !indices || index_count <= 0)
	{
		return;
	}

	for (int32_t i = 0; i < vertex_count; ++i)
	{
		vertices[i].m_normal = (c_vec3_t){ 0.0f, 0.0f, 0.0f };
	}

	for (int32_t i = 0; i < index_count; i += 3)
	{
		int32_t a = indices[i];
		int32_t b = indices[i + 1];
		int32_t c = indices[i + 2];
		c_vec3_t edge1 = c_vec3_sub(vertices[b].m_position, vertices[a].m_position);
		c_vec3_t edge2 = c_vec3_sub(vertices[c].m_position, vertices[a].m_position);
		c_vec3_t face_normal = c_vec3_cross(edge1, edge2);

		vertices[a].m_normal.m_x += face_normal.m_x;
		vertices[a].m_normal.m_y += face_normal.m_y;
		vertices[a].m_normal.m_z += face_normal.m_z;
		vertices[b].m_normal.m_x += face_normal.m_x;
		vertices[b].m_normal.m_y += face_normal.m_y;
		vertices[b].m_normal.m_z += face_normal.m_z;
		vertices[c].m_normal.m_x += face_normal.m_x;
		vertices[c].m_normal.m_y += face_normal.m_y;
		vertices[c].m_normal.m_z += face_normal.m_z;
	}

	for (int32_t i = 0; i < vertex_count; ++i)
	{
		c_vec3_t normal = vertices[i].m_normal;

		float length = sqrtf(normal.m_x * normal.m_x + normal.m_y * normal.m_y + normal.m_z * normal.m_z);

		if (length > 1e-6f)
		{
			vertices[i].m_normal.m_x /= length;
			vertices[i].m_normal.m_y /= length;
			vertices[i].m_normal.m_z /= length;
		}
		else
		{
			vertices[i].m_normal = (c_vec3_t){ 0.0f, 0.0f, 1.0f };
		}
	}
}

bool c_vertex_add(c_vertex_t** vertices, int32_t* vertex_count, int32_t* vertex_capacity, c_vertex_t vertex)
{
	if (!vertices || !vertex_count || !vertex_capacity)
	{
		return false;
	}

	if (!*vertices)
	{
		*vertex_capacity = 16;
		*vertices = (c_vertex_t*)al_malloc(sizeof(c_vertex_t) * (*vertex_capacity));
		if (!*vertices)
		{
			return false;
		}
	}

	if (*vertex_count >= *vertex_capacity)
	{
		*vertex_capacity *= 2;
		c_vertex_t* new_vertices = (c_vertex_t*)al_realloc(*vertices, sizeof(c_vertex_t) * (*vertex_capacity));
		if (!new_vertices)
		{
			return false;
		}
		*vertices = new_vertices;
	}

	(*vertices)[*vertex_count] = vertex;
	(*vertex_count)++;

	return true;
}

void c_vertex_center(c_vertex_t* vertices, int32_t vertex_count)
{
	if (!vertices || vertex_count <= 0)
	{
		return;
	}

	float min_x = FLT_MAX;
	float max_x = -FLT_MAX;
	float min_y = FLT_MAX;
	float max_y = -FLT_MAX;

	for (int32_t i = 0; i < vertex_count; ++i)
	{
		if (vertices[i].m_position.m_x < min_x) min_x = vertices[i].m_position.m_x;
		if (vertices[i].m_position.m_x > max_x) max_x = vertices[i].m_position.m_x;
		if (vertices[i].m_position.m_y < min_y) min_y = vertices[i].m_position.m_y;
		if (vertices[i].m_position.m_y > max_y) max_y = vertices[i].m_position.m_y;
	}

	float center_x = (min_x + max_x) / 2.0f;
	float center_y = (min_y + max_y) / 2.0f;

	for (int32_t i = 0; i < vertex_count; ++i)
	{
		vertices[i].m_position.m_x -= center_x;
		vertices[i].m_position.m_y -= center_y;
	}
}

void c_vertex_center_x_only(c_vertex_t* vertices, int32_t vertex_count)
{
	if (!vertices || vertex_count <= 0)
	{
		return;
	}
	float min_x = FLT_MAX;
	float max_x = -FLT_MAX;
	for (int32_t i = 0; i < vertex_count; ++i)
	{
		if (vertices[i].m_position.m_x < min_x) min_x = vertices[i].m_position.m_x;
		if (vertices[i].m_position.m_x > max_x) max_x = vertices[i].m_position.m_x;
	}
	float center_x = (min_x + max_x) / 2.0f;
	for (int32_t i = 0; i < vertex_count; ++i)
	{
		vertices[i].m_position.m_x -= center_x;
	}
}

void c_vertex_center_y_only(c_vertex_t* vertices, int32_t vertex_count)
{
	if (!vertices || vertex_count <= 0)
	{
		return;
	}
	float min_y = FLT_MAX;
	float max_y = -FLT_MAX;
	for (int32_t i = 0; i < vertex_count; ++i)
	{
		if (vertices[i].m_position.m_y < min_y) min_y = vertices[i].m_position.m_y;
		if (vertices[i].m_position.m_y > max_y) max_y = vertices[i].m_position.m_y;
	}
	float center_y = (min_y + max_y) / 2.0f;
	for (int32_t i = 0; i < vertex_count; ++i)
	{
		vertices[i].m_position.m_y -= center_y;
	}
}

void c_vertex_center_z_only(c_vertex_t* vertices, int32_t vertex_count)
{
	if (!vertices || vertex_count <= 0)
	{
		return;
	}
	float min_z = FLT_MAX;
	float max_z = -FLT_MAX;
	for (int32_t i = 0; i < vertex_count; ++i)
	{
		if (vertices[i].m_position.m_z < min_z) min_z = vertices[i].m_position.m_z;
		if (vertices[i].m_position.m_z > max_z) max_z = vertices[i].m_position.m_z;
	}
	float center_z = (min_z + max_z) / 2.0f;
	for (int32_t i = 0; i < vertex_count; ++i)
	{
		vertices[i].m_position.m_z -= center_z;
	}
}

void c_vertex_scale(c_vertex_t* vertices, int32_t vertex_count, float scale)
{
	if (!vertices || vertex_count <= 0)
	{
		return;
	}

	for (int32_t i = 0; i < vertex_count; ++i)
	{
		vertices[i].m_position.m_x *= scale;
		vertices[i].m_position.m_y *= scale;
		vertices[i].m_position.m_z *= scale;
	}
}

void c_vertex_scale_to_fit(c_vertex_t* vertices, int32_t vertex_count, float sx, float sy, float sz)
{
	if (!vertices || vertex_count <= 0)
	{
		return;
	}
	float min_x = FLT_MAX;
	float max_x = -FLT_MAX;
	float min_y = FLT_MAX;
	float max_y = -FLT_MAX;
	float min_z = FLT_MAX;
	float max_z = -FLT_MAX;
	for (int32_t i = 0; i < vertex_count; ++i)
	{
		if (vertices[i].m_position.m_x < min_x) min_x = vertices[i].m_position.m_x;
		if (vertices[i].m_position.m_x > max_x) max_x = vertices[i].m_position.m_x;
		if (vertices[i].m_position.m_y < min_y) min_y = vertices[i].m_position.m_y;
		if (vertices[i].m_position.m_y > max_y) max_y = vertices[i].m_position.m_y;
		if (vertices[i].m_position.m_z < min_z) min_z = vertices[i].m_position.m_z;
		if (vertices[i].m_position.m_z > max_z) max_z = vertices[i].m_position.m_z;
	}
	float scale_x = sx / (max_x - min_x);
	float scale_y = sy / (max_y - min_y);
	float scale_z = sz / (max_z - min_z);
	for (int32_t i = 0; i < vertex_count; ++i)
	{
		vertices[i].m_position.m_x *= scale_x;
		vertices[i].m_position.m_y *= scale_y;
		vertices[i].m_position.m_z *= scale_z;
	}
}

void c_vertex_scale_x_only(c_vertex_t* vertices, int32_t vertex_count, float scale)
{
	if (!vertices || vertex_count <= 0)
	{
		return;
	}
	for (int32_t i = 0; i < vertex_count; ++i)
	{
		vertices[i].m_position.m_x *= scale;
	}
}

void c_vertex_scale_y_only(c_vertex_t* vertices, int32_t vertex_count, float scale)
{
	if (!vertices || vertex_count <= 0)
	{
		return;
	}
	for (int32_t i = 0; i < vertex_count; ++i)
	{
		vertices[i].m_position.m_y *= scale;
	}
}

void c_vertex_scale_z_only(c_vertex_t* vertices, int32_t vertex_count, float scale)
{
	if (!vertices || vertex_count <= 0)
	{
		return;
	}
	for (int32_t i = 0; i < vertex_count; ++i)
	{
		vertices[i].m_position.m_z *= scale;
	}
}
