#ifndef _HEADER_GUARD_CHRISTMAS_TREE_COMMON_H_
#define _HEADER_GUARD_CHRISTMAS_TREE_COMMON_H_

#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_color.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_image.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <float.h>

enum C_MESH_TYPE
{
	C_MESH_TYPE_STAR,
	C_MESH_TYPE_SPHERE,
	C_MESH_TYPE_TREE,
    C_MESH_TYPE_COUNT
};

#define C_ORNAMENT_COUNT 20
#define C_TREE_BASE_RADIUS 0.5f
#define C_TREE_HEIGHT 2.0f
#define C_TREE_POINTS 250
#define C_ORNAMENT_RADIUS 1.0f
#define C_ORNAMENT_SIZE 0.1f // diameter of an ornament in tree space
#define C_ORNAMENT_POINTS 500
#define C_STAR_RADIUS 1.0f
#define C_STAR_POINTS 5

typedef struct c_vertex_t c_vertex_t;
typedef struct c_triangle_t c_triangle_t;
typedef struct c_vec3_t c_vec3_t;
typedef struct c_vec2_t c_vec2_t;
typedef struct c_mesh_t c_mesh_t;
typedef struct c_ornament_t c_ornament_t;
typedef struct c_app_t  c_app_t;
typedef struct c_data_t c_data_t;

struct c_mesh_t
{
	ALLEGRO_VERTEX_BUFFER* m_vertex_buffer;
	ALLEGRO_INDEX_BUFFER* m_index_buffer;
	int32_t m_vertex_count;
	int32_t m_index_count;
	c_vec3_t* m_anchors; // optional attachment points in mesh space (tree: spots where ornaments can hang)
	int32_t m_anchor_count;
};

struct c_triangle_t 
{
    int32_t m_a;
    int32_t m_b;
    int32_t m_c;
};

struct c_vec2_t
{
    float m_x;
    float m_y;
};

struct c_vec3_t
{
    float m_x;
    float m_y;
    float m_z;
};

struct c_vertex_t
{
    c_vec3_t m_position;
    c_vec2_t m_texcoord;
    c_vec3_t m_normal;
    ALLEGRO_COLOR m_color;
};

struct c_ornament_t
{
	c_vec3_t m_position;
	int32_t m_hue;
};

struct c_data_t
{
	ALLEGRO_VERTEX_DECL* m_vertex_decl;
	c_mesh_t* m_meshes[C_MESH_TYPE_COUNT];
	ALLEGRO_SHADER* m_shader;
	ALLEGRO_BITMAP* m_room_texture;
	c_ornament_t m_ornaments[C_ORNAMENT_COUNT];
    float m_angle;
};

struct c_app_t
{
    ALLEGRO_DISPLAY* m_display;
    ALLEGRO_EVENT_QUEUE* m_event_queue;
    ALLEGRO_TIMER* m_timer;
	c_data_t m_data;
	bool m_update_needed;
    bool m_running;
};

bool c_allegro_initialize();
void c_allegro_shutdown();
c_vec3_t c_vec3_sub(c_vec3_t a, c_vec3_t b);
c_vec3_t c_vec3_cross(c_vec3_t a, c_vec3_t b);
float c_vec3_dot(c_vec3_t a, c_vec3_t b);
bool c_vertex_is_face_visible(const c_vertex_t* verts, c_triangle_t f, c_vec3_t p);
void c_vertex_calculate_normals(c_vertex_t* vertices, int32_t vertex_count, const int32_t* indices, int32_t index_count);
bool c_vertex_add(c_vertex_t** vertices, int32_t* vertex_count, int32_t* vertex_capacity, c_vertex_t vertex);
void c_vertex_center(c_vertex_t* vertices, int32_t vertex_count);
void c_vertex_center_y_only(c_vertex_t* vertices, int32_t vertex_count);
void c_vertex_scale(c_vertex_t* vertices, int32_t vertex_count, float scale);
void c_vertex_scale_to_fit(c_vertex_t* vertices, int32_t vertex_count, float sx, float sy, float sz);
bool c_index_add(int32_t** indices, int32_t* index_count, int32_t* index_capacity, int32_t index);

ALLEGRO_VERTEX_DECL* c_vertex_declaration_create();

bool c_mesh_generate_star(c_mesh_t** mesh, ALLEGRO_VERTEX_DECL* decl, size_t num_points, float radius, float thickness, ALLEGRO_COLOR color);
bool c_mesh_generate_sphere(c_mesh_t** mesh, ALLEGRO_VERTEX_DECL* decl, size_t num_points, float radius, ALLEGRO_COLOR color);
bool c_mesh_generate_tree(c_mesh_t** mesh, ALLEGRO_VERTEX_DECL* decl, int32_t num_points, float radius, float height, ALLEGRO_COLOR color);
void c_mesh_destroy(c_mesh_t* mesh);
void c_mesh_draw(const c_mesh_t* mesh);

bool c_shader_build(ALLEGRO_SHADER** shader, const char* vertex_shader_text, const char* fragment_shader_text);
bool c_shader_load(ALLEGRO_SHADER** shader, const char* vertex_shader_path, const char* fragment_shader_path);

float c_rand_float(float lo, float hi);
int32_t c_rand_int(int32_t lo, int32_t hi);

#endif // !_HEADER_GUARD_CHRISTMAS_TREE_COMMON_H_
