#include "c_common.h"

static c_vertex_t* _c_generate_fibonacci_sphere(int32_t num_points, float radius, ALLEGRO_COLOR color)
{
    if (num_points <= 0) return NULL;

    c_vertex_t* vertices = (c_vertex_t*)al_malloc(sizeof(c_vertex_t) * (size_t)num_points);
    if (!vertices) return NULL;

    const float pi = 3.14159265358979323846f;
    const float golden_angle = pi * (3.0f - sqrtf(5.0f));

    for (int32_t i = 0; i < num_points; ++i)
    {
        /* y goes linearly from 1.0 (top) to -1.0 (bottom) */
        float y = (num_points == 1)
            ? 0.0f
            : 1.0f - ((float)i / (float)(num_points - 1)) * 2.0f;

        /* Radius of the horizontal circle slice at height y */
        float slice_sq = 1.0f - y * y;
        float slice_radius = (slice_sq > 0.0f) ? sqrtf(slice_sq) : 0.0f;

        /* Azimuthal angle increments by the golden angle */
        float theta = golden_angle * (float)i;

        /* Unit sphere coordinates (also serve directly as vertex normals) */
        float nx = cosf(theta) * slice_radius;
        float ny = y;
        float nz = sinf(theta) * slice_radius;

        /* Equirectangular UV mapping (0.0 to 1.0) */
        float u = fmodf(theta, 2.0f * pi) / (2.0f * pi);
        if (u < 0.0f) u += 1.0f;
        float v = (1.0f - y) * 0.5f;

        vertices[i].m_position.m_x = nx * radius;
        vertices[i].m_position.m_y = ny * radius;
        vertices[i].m_position.m_z = nz * radius;
        vertices[i].m_texcoord.m_x = u;
        vertices[i].m_texcoord.m_y = v;
        vertices[i].m_normal.m_x = nx;
        vertices[i].m_normal.m_y = ny;
        vertices[i].m_normal.m_z = nz;
        vertices[i].m_color = color;
    }

    return vertices;
}

/*
 * Computes outward-facing triangle indices for a Fibonacci sphere using an
 * incremental 3D Convex Hull algorithm.
 *
 * out_index_count: receives the total number of indices (num_triangles * 3).
 * Returns a al_malloc'd array of int32_t indices (caller must al_free), or NULL on failure.
 */
static int32_t* _c_generate_fibonacci_sphere_indices(const c_vertex_t* verts, int32_t num_points, int32_t* out_index_count)
{
    if (!verts || num_points < 4 || !out_index_count) return NULL;

    /* For N points on a sphere, Euler's formula gives exactly 2N - 4 triangles */
    int32_t max_faces = 2 * num_points - 4;
    c_triangle_t* faces = (c_triangle_t*)al_malloc(sizeof(c_triangle_t) * (size_t)max_faces);
    bool* visible = (bool*)al_malloc(sizeof(bool) * (size_t)max_faces);

    /* Horizon edge buffer: stores directed edges (u -> v) */
    int32_t max_edges = max_faces * 3;
    int32_t* edge_u = (int32_t*)al_malloc(sizeof(int32_t) * (size_t)max_edges);
    int32_t* edge_v = (int32_t*)al_malloc(sizeof(int32_t) * (size_t)max_edges);

    if (!faces || !visible || !edge_u || !edge_v) {
        al_free(faces); al_free(visible); al_free(edge_u); al_free(edge_v);
        return NULL;
    }

    /* 1. Build initial tetrahedron using points 0, 1, 2, and a non-coplanar point 3 */
    int32_t p0 = 0, p1 = 1, p2 = 2, p3 = 3;
    c_vec3_t v0 = { verts[p0].m_position.m_x, verts[p0].m_position.m_y, verts[p0].m_position.m_z };
    c_vec3_t v1 = { verts[p1].m_position.m_x, verts[p1].m_position.m_y, verts[p1].m_position.m_z };
    c_vec3_t v2 = { verts[p2].m_position.m_x, verts[p2].m_position.m_y, verts[p2].m_position.m_z };
    c_vec3_t n012 = c_vec3_cross(c_vec3_sub(v1, v0), c_vec3_sub(v2, v0));

    while (p3 < num_points) {
        c_vec3_t v3 = { verts[p3].m_position.m_x, verts[p3].m_position.m_y, verts[p3].m_position.m_z };
        if (fabsf(c_vec3_dot(n012, c_vec3_sub(v3, v0))) > 1e-5f) break;
        p3++;
    }
    if (p3 >= num_points) {
        al_free(faces); al_free(visible); al_free(edge_u); al_free(edge_v);
        return NULL;
    }

    /* Ensure initial tetrahedron faces point outward */
    c_vec3_t v3 = { verts[p3].m_position.m_x, verts[p3].m_position.m_y, verts[p3].m_position.m_z };
    if (c_vec3_dot(n012, c_vec3_sub(v3, v0)) > 0.0f) {
        int32_t tmp = p1; p1 = p2; p2 = tmp;
    }

    int32_t face_count = 0;
    faces[face_count++] = (c_triangle_t){ p0, p1, p2 };
    faces[face_count++] = (c_triangle_t){ p0, p3, p1 };
    faces[face_count++] = (c_triangle_t){ p1, p3, p2 };
    faces[face_count++] = (c_triangle_t){ p2, p3, p0 };

    /* 2. Incrementally add remaining points to the hull */
    for (int32_t i = 0; i < num_points; ++i) {
        if (i == p0 || i == p1 || i == p2 || i == p3) continue;

        c_vec3_t pt = { verts[i].m_position.m_x, verts[i].m_position.m_y, verts[i].m_position.m_z };
        int32_t visible_count = 0;

        for (int32_t f = 0; f < face_count; ++f) {
            visible[f] = c_vertex_is_face_visible(verts, faces[f], pt);
            if (visible[f]) visible_count++;
        }

        if (visible_count == 0) continue;

        /* Collect all directed edges of visible faces */
        int32_t edge_count = 0;
        for (int32_t f = 0; f < face_count; ++f) {
            if (!visible[f]) continue;
            int32_t tri[3] = { faces[f].m_a, faces[f].m_b, faces[f].m_c };
            for (int32_t e = 0; e < 3; ++e) {
                edge_u[edge_count] = tri[e];
                edge_v[edge_count] = tri[(e + 1) % 3];
                edge_count++;
            }
        }

        /* Remove visible faces by compacting the array */
        int32_t new_face_count = 0;
        for (int32_t f = 0; f < face_count; ++f) {
            if (!visible[f]) {
                faces[new_face_count++] = faces[f];
            }
        }
        face_count = new_face_count;

        /* Horizon edges are those whose reverse edge (v -> u) is NOT in the visible set */
        for (int32_t e = 0; e < edge_count; ++e) {
            int32_t u = edge_u[e];
            int32_t v = edge_v[e];
            bool shared = false;
            for (int32_t k = 0; k < edge_count; ++k) {
                if (edge_u[k] == v && edge_v[k] == u) {
                    shared = true;
                    break;
                }
            }
            if (!shared) {
                faces[face_count++] = (c_triangle_t){ u, v, i };
            }
        }
    }

    /* 3. Flatten triangles into a standard int32_t index array */
    *out_index_count = face_count * 3;
    int32_t* indices = (int32_t*)al_malloc(sizeof(int32_t) * (size_t)(*out_index_count));
    if (indices) {
        for (int32_t f = 0; f < face_count; ++f) {
            indices[f * 3 + 0] = faces[f].m_a;
            indices[f * 3 + 1] = faces[f].m_b;
            indices[f * 3 + 2] = faces[f].m_c;
        }
    }

    al_free(faces);
    al_free(visible);
    al_free(edge_u);
    al_free(edge_v);

    return indices;
}

void c_mesh_destroy(c_mesh_t* mesh)
{
    if (!mesh)
    {
        return;
    }

	if (mesh->m_vertex_buffer) 
    {
		al_destroy_vertex_buffer(mesh->m_vertex_buffer);
	}

	if (mesh->m_index_buffer) {
		al_destroy_index_buffer(mesh->m_index_buffer);
	}

	al_free(mesh->m_anchors);
	al_free(mesh);
}

bool c_mesh_generate_sphere(c_mesh_t** mesh, ALLEGRO_VERTEX_DECL* decl, size_t num_points, float radius, ALLEGRO_COLOR color)
{
	c_vertex_t* vertices = NULL;
	int32_t* indices = NULL;
	c_mesh_t* result = NULL;
	int32_t index_count = 0;
	bool rv = false;

	if (!mesh || !decl || num_points < 4)
	{
		fprintf(stderr, "invalid sphere mesh parameters!\n");
		return false;
	}

    *mesh = NULL;

	vertices = _c_generate_fibonacci_sphere((int32_t)num_points, radius, color);

    if (!vertices)
    {
		fprintf(stderr, "failed to generate sphere vertices!\n");
        goto cleanup;
    }

	indices = _c_generate_fibonacci_sphere_indices(vertices, (int32_t)num_points, &index_count);
	if (!indices)
	{
		fprintf(stderr, "failed to generate sphere indices!\n");
		goto cleanup;
	}

	c_vertex_calculate_normals(vertices, (int32_t)num_points, indices, index_count);

	result = (c_mesh_t*)al_malloc(sizeof(c_mesh_t));
	if (!result)
	{
		fprintf(stderr, "failed to allocate memory for sphere mesh!\n");
		goto cleanup;
	}

    c_vertex_calculate_normals(vertices, (int32_t)num_points, indices, index_count);
    c_vertex_center(vertices, (int32_t)num_points);
    c_vertex_scale_to_fit(vertices, (int32_t)num_points, C_ORNAMENT_SIZE, C_ORNAMENT_SIZE, C_ORNAMENT_SIZE);


	*result = (c_mesh_t){ 0 };
	result->m_vertex_buffer = al_create_vertex_buffer(decl, vertices, (int32_t)num_points, ALLEGRO_PRIM_BUFFER_STATIC);
	if (!result->m_vertex_buffer)
	{
		fprintf(stderr, "failed to create vertex buffer for sphere mesh!\n");
		goto cleanup;
	}
	result->m_index_buffer = al_create_index_buffer(sizeof(int32_t), indices, index_count, ALLEGRO_PRIM_BUFFER_STATIC);
	if (!result->m_index_buffer)
	{
		fprintf(stderr, "failed to create index buffer for sphere mesh!\n");
		goto cleanup;
	}
	result->m_vertex_count = (int32_t)num_points;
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
