#include "c_common.h"

#define C_TREE_TRUNK_BARE 0.1f // fraction of the tree height left bare at the bottom so the trunk shows
#define C_TREE_MAX_DROP 0.05f // most a branch tip may sit below its start, as a fraction of the tree height

static const ALLEGRO_COLOR leaf_color = { 0.0f, 0.5f, 0.0f, 1.0f }; // green color for the leaves

static bool c_mesh_tree_add_triangle(c_vertex_t** vertices, int32_t* vertex_count, int32_t* vertex_capacity, int32_t** indices, int32_t* index_count, int32_t* index_capacity, c_vec3_t v0, c_vec3_t v1, c_vec3_t v2, ALLEGRO_COLOR color)
{
	if (!vertices || !vertex_count || !vertex_capacity || !indices || !index_count || !index_capacity)
	{
		return false;
	}
	c_vertex_t vert0 = { .m_position = v0, .m_color = color };
	c_vertex_t vert1 = { .m_position = v1, .m_color = color };
	c_vertex_t vert2 = { .m_position = v2, .m_color = color };

	if (!c_vertex_add(vertices, vertex_count, vertex_capacity, vert0) ||
		!c_vertex_add(vertices, vertex_count, vertex_capacity, vert1) ||
		!c_vertex_add(vertices, vertex_count, vertex_capacity, vert2))
	{
		return false;
	}

	int32_t base_index = *vertex_count - 3;
	if (!c_index_add(indices, index_count, index_capacity, base_index) ||
		!c_index_add(indices, index_count, index_capacity, base_index + 1) ||
		!c_index_add(indices, index_count, index_capacity, base_index + 2))
	{
		return false;
	}

	return true;
}

// two unit vectors perpendicular to axis (and to each other)
static void c_tree_basis(c_vec3_t axis, c_vec3_t* u, c_vec3_t* w)
{
	c_vec3_t helper = (fabsf(axis.m_y) < 0.99f) ? (c_vec3_t){ 0.0f, 1.0f, 0.0f } : (c_vec3_t){ 1.0f, 0.0f, 0.0f };
	*u = c_vec3_normalize(c_vec3_cross(axis, helper));
	*w = c_vec3_cross(axis, *u);
}

// adds a triangle whose face normal points away from ref, so the shader's back-face discard keeps it
static bool c_mesh_tree_add_facing_triangle(c_vertex_t** vertices, int32_t* vertex_count, int32_t* vertex_capacity, int32_t** indices, int32_t* index_count, int32_t* index_capacity, c_vec3_t v0, c_vec3_t v1, c_vec3_t v2, c_vec3_t ref, ALLEGRO_COLOR color)
{
	c_vec3_t normal = c_vec3_cross(c_vec3_sub(v1, v0), c_vec3_sub(v2, v0));
	c_vec3_t centroid = { (v0.m_x + v1.m_x + v2.m_x) / 3.0f, (v0.m_y + v1.m_y + v2.m_y) / 3.0f, (v0.m_z + v1.m_z + v2.m_z) / 3.0f };

	if (c_vec3_dot(normal, c_vec3_sub(centroid, ref)) < 0.0f)
	{
		c_vec3_t tmp = v1;
		v1 = v2;
		v2 = tmp;
	}

	return c_mesh_tree_add_triangle(vertices, vertex_count, vertex_capacity, indices, index_count, index_capacity, v0, v1, v2, color);
}

static bool c_mesh_generate_add_center_wood(c_vertex_t** vertices, int32_t* vertex_count, int32_t* vertex_capacity, int32_t** indices, int32_t* index_count, int32_t* index_capacity, float radius, float height, int32_t stump_count, float stump_radius, ALLEGRO_COLOR color)
{
	if (!vertices || !vertex_count || !vertex_capacity || !indices || !index_count || !index_capacity)
	{
		return false;
	}

	float angle_arc = 2.0f * (float)ALLEGRO_PI / (float)stump_count;

	c_vertex_t top_center = { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, color };

	// add 4 triangles to form a square pyramid (wooden trunk) that ends in the tree's apex
	for (int32_t i = 0; i < stump_count; ++i)
	{
		float angle0 = (float)i * angle_arc;
		float angle1 = (float)(i + 1) * angle_arc;

		c_vec3_t v0 = { stump_radius * cosf(angle0), -height, stump_radius * sinf(angle0) };
		c_vec3_t v1 = { stump_radius * cosf(angle1), -height, stump_radius * sinf(angle1) };

		// halfway up the trunk, so the faces point away from it
		c_vec3_t axis_point = { 0.0f, -height * 0.5f, 0.0f };

		if (!c_mesh_tree_add_facing_triangle(vertices, vertex_count, vertex_capacity, indices, index_count, index_capacity, v0, v1, top_center.m_position, axis_point, color))
		{
			return false;
		}
	}

	return true;
}

// a branch is a thin four-sided pyramid starting at base and tapering to a point at base + axis * length
static bool c_mesh_generate_add_branch(c_vertex_t** vertices, int32_t* vertex_count, int32_t* vertex_capacity, int32_t** indices, int32_t* index_count, int32_t* index_capacity, c_vec3_t base, c_vec3_t axis, float length, float thickness, ALLEGRO_COLOR color)
{
	if (!vertices || !vertex_count || !vertex_capacity || !indices || !index_count || !index_capacity)
	{
		return false;
	}

	c_vec3_t u, w;
	c_tree_basis(axis, &u, &w);
	c_vec3_t tip = c_vec3_add(base, c_vec3_scale(axis, length));

	for (int32_t i = 0; i < 4; ++i)
	{
		float angle0 = (float)i * ((float)ALLEGRO_PI / 2.0f);
		float angle1 = (float)(i + 1) * ((float)ALLEGRO_PI / 2.0f);

		c_vec3_t v0 = c_vec3_add(base, c_vec3_add(c_vec3_scale(u, thickness * cosf(angle0)), c_vec3_scale(w, thickness * sinf(angle0))));
		c_vec3_t v1 = c_vec3_add(base, c_vec3_add(c_vec3_scale(u, thickness * cosf(angle1)), c_vec3_scale(w, thickness * sinf(angle1))));

		// point on the branch axis level with this face, used to decide which way is outward
		c_vec3_t centroid = { (v0.m_x + v1.m_x + tip.m_x) / 3.0f, (v0.m_y + v1.m_y + tip.m_y) / 3.0f, (v0.m_z + v1.m_z + tip.m_z) / 3.0f };
		c_vec3_t axis_point = c_vec3_add(base, c_vec3_scale(axis, c_vec3_dot(c_vec3_sub(centroid, base), axis)));

		if (!c_mesh_tree_add_facing_triangle(vertices, vertex_count, vertex_capacity, indices, index_count, index_capacity, v0, v1, tip, axis_point, color))
		{
			return false;
		}
	}

	return true;
}

// adds 10-20 small triangles at random spots along a branch, each pointing off in a random direction
static bool c_mesh_generate_add_leaves(c_vertex_t** vertices, int32_t* vertex_count, int32_t* vertex_capacity, int32_t** indices, int32_t* index_count, int32_t* index_capacity, c_vec3_t base, c_vec3_t axis, float length, ALLEGRO_COLOR color)
{
	if (!vertices || !vertex_count || !vertex_capacity || !indices || !index_count || !index_capacity)
	{
		return false;
	}

	c_vec3_t u, w;
	c_tree_basis(axis, &u, &w);

	int32_t leaf_count = c_rand_int(40, 50);
	for (int32_t i = 0; i < leaf_count; ++i)
	{
		c_vec3_t attach = c_vec3_add(base, c_vec3_scale(axis, length * c_rand_float(0.1f, 1.0f)));

		// leaf direction: tilted away from the branch axis by pitch, spun around it by yaw
		float pitch = c_rand_float(0.35f, 1.2f);
		float yaw = c_rand_float(0.0f, 2.0f * (float)ALLEGRO_PI);
		c_vec3_t around = c_vec3_add(c_vec3_scale(u, cosf(yaw)), c_vec3_scale(w, sinf(yaw)));
		c_vec3_t dir = c_vec3_normalize(c_vec3_add(c_vec3_scale(axis, cosf(pitch)), c_vec3_scale(around, sinf(pitch))));

		// random roll of the leaf blade around its own direction
		float roll = c_rand_float(0.0f, (float)ALLEGRO_PI);
		c_vec3_t side0 = c_vec3_normalize(c_vec3_cross(dir, axis));
		c_vec3_t side1 = c_vec3_cross(dir, side0);
		c_vec3_t side = c_vec3_add(c_vec3_scale(side0, cosf(roll)), c_vec3_scale(side1, sinf(roll)));

		float leaf_length = length * c_rand_float(0.15f, 0.3f);
		float leaf_half_width = leaf_length * c_rand_float(0.15f, 0.25f);

		c_vec3_t a = c_vec3_add(attach, c_vec3_scale(side, leaf_half_width));
		c_vec3_t b = c_vec3_add(attach, c_vec3_scale(side, -leaf_half_width));
		c_vec3_t tip = c_vec3_add(attach, c_vec3_scale(dir, leaf_length));

		// both windings so the leaf is visible from either side
		if (!c_mesh_tree_add_triangle(vertices, vertex_count, vertex_capacity, indices, index_count, index_capacity, a, b, tip, color) ||
			!c_mesh_tree_add_triangle(vertices, vertex_count, vertex_capacity, indices, index_count, index_capacity, b, a, tip, color))
		{
			return false;
		}
	}

	return true;
}

bool c_mesh_generate_tree(c_mesh_t** mesh, ALLEGRO_VERTEX_DECL* decl, int32_t num_points, float scale, float height, int32_t stump_count, float stump_radius, ALLEGRO_COLOR color)
{
	c_vertex_t* vertices = NULL;
	int32_t* indices = NULL;
	c_mesh_t* result = NULL;
	int32_t vertex_count = 0;
	int32_t vertex_capacity = 0;
	int32_t index_count = 0;
	int32_t index_capacity = 0;
	int32_t mesh_vertex_count = 0;
	bool rv = false;
	float radius = 1.0f; // base radius of the tree, before scaling

	if (!mesh || !decl || num_points < 4 || stump_count < 3)
	{
		fprintf(stderr, "invalid tree mesh parameters!\n");
		return false;
	}

	*mesh = NULL;

	result = (c_mesh_t*)al_malloc(sizeof(c_mesh_t));
	if (!result)
	{
		fprintf(stderr, "failed to allocate memory for tree mesh!\n");
		return false;
	}
	*result = (c_mesh_t){ 0 };

	result->m_anchors = (c_vec3_t*)al_malloc(sizeof(c_vec3_t) * (size_t)num_points);
	if (!result->m_anchors)
	{
		goto cleanup;
	}
	result->m_anchor_count = num_points;

	// 1. Add the center wood trunk
	if (!c_mesh_generate_add_center_wood(&vertices, &vertex_count, &vertex_capacity, &indices, &index_count, &index_capacity, radius, height, stump_count, stump_radius, color))
	{
		goto cleanup;
	}

	// 2. Add num_points branches at random angles, spread evenly in height but shorter toward the top, each with leaves
	for (int32_t i = 0; i < num_points; ++i)
	{
		float t = ((float)i + c_rand_float(0.0f, 1.0f)) / (float)num_points; // 0 = bottom, 1 = top
		float azimuth = c_rand_float(0.0f, 2.0f * (float)ALLEGRO_PI);
		float length = radius * (1.0f - t) * c_rand_float(0.8f, 1.2f); // shrinks to nothing at the apex
		float thickness = radius * 0.06f * (1.0f - t);

		// droop slightly, but never let the tip sit more than C_TREE_MAX_DROP * height below where the branch starts
		float min_pitch = -0.35f;
		if (length > 1e-6f)
		{
			float limit = -asinf(fminf(1.0f, C_TREE_MAX_DROP * height / length));
			min_pitch = fmaxf(min_pitch, limit);
		}
		float pitch = c_rand_float(min_pitch, 0.1f);

		c_vec3_t base = { 0.0f, -height + (C_TREE_TRUNK_BARE + (1.0f - C_TREE_TRUNK_BARE) * t) * height, 0.0f };
		c_vec3_t axis = { cosf(azimuth) * cosf(pitch), sinf(pitch), sinf(azimuth) * cosf(pitch) };

		if (!c_mesh_generate_add_branch(&vertices, &vertex_count, &vertex_capacity, &indices, &index_count, &index_capacity, base, axis, length, thickness, color))
		{
			goto cleanup;
		}

		if (!c_mesh_generate_add_leaves(&vertices, &vertex_count, &vertex_capacity, &indices, &index_count, &index_capacity, base, axis, length, leaf_color))
		{
			goto cleanup;
		}

		// a spot near the end of the branch where an ornament can hang
		result->m_anchors[i] = c_vec3_add(base, c_vec3_scale(axis, length * c_rand_float(0.7f, 0.95f)));
	}

	c_vertex_calculate_normals(vertices, vertex_count, indices, index_count);

	// the anchors are appended as unused trailing vertices so they get the same centering and scaling as the mesh
	mesh_vertex_count = vertex_count;
	for (int32_t i = 0; i < num_points; ++i)
	{
		c_vertex_t anchor = { .m_position = result->m_anchors[i] };
		if (!c_vertex_add(&vertices, &vertex_count, &vertex_capacity, anchor))
		{
			goto cleanup;
		}
	}

	c_vertex_center_y_only(vertices, vertex_count);
	c_vertex_scale_to_fit(vertices, vertex_count, scale, height, scale);

	for (int32_t i = 0; i < num_points; ++i)
	{
		result->m_anchors[i] = vertices[mesh_vertex_count + i].m_position;
	}

	result->m_vertex_buffer = al_create_vertex_buffer(decl, vertices, mesh_vertex_count, ALLEGRO_PRIM_BUFFER_STATIC);
	if (!result->m_vertex_buffer)
	{
		goto cleanup;
	}
	result->m_index_buffer = al_create_index_buffer(sizeof(int32_t), indices, index_count, ALLEGRO_PRIM_BUFFER_STATIC);
	if (!result->m_index_buffer)
	{
		goto cleanup;
	}
	result->m_vertex_count = mesh_vertex_count;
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
		fprintf(stderr, "failed to generate sphere mesh!\n");
		c_mesh_destroy(result);
	}

	return rv;
}
