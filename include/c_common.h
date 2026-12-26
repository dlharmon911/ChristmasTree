#ifndef _HEADER_GUARD_CHRISTMAS_TREE_COMMON_H_
#define _HEADER_GUARD_CHRISTMAS_TREE_COMMON_H_

#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_color.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_image.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <float.h>

static const char* const C_APP_TITLE = "Christmas Tree";

enum C_MESH_TYPE
{
	C_MESH_TYPE_STAR,
	C_MESH_TYPE_SPHERE,
	C_MESH_TYPE_TREE,
    C_MESH_TYPE_COUNT
};

enum C_CONFIG_VALUE_TYPE
{
	C_CONFIG_VALUE_TYPE_INT,
	C_CONFIG_VALUE_TYPE_FLOAT
};

typedef struct c_vertex_t c_vertex_t;
typedef struct c_triangle_t c_triangle_t;
typedef struct c_vec3_t c_vec3_t;
typedef struct c_vec2_t c_vec2_t;
typedef struct c_mesh_t c_mesh_t;
typedef struct c_ornament_t c_ornament_t;
typedef struct c_app_t  c_app_t;
typedef struct c_data_t c_data_t;
typedef struct c_config_t c_config_t;
typedef struct c_config_element_t c_config_element_t;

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
	c_ornament_t* m_ornaments;
    float m_angle;
};

struct c_config_t
{
	int32_t m_ornament_count;
	float m_tree_base_radius;
	float m_tree_stump_radius;
	int32_t m_tree_stump_count;
	float m_tree_height;
	int32_t m_tree_points;
	float m_ornament_scale;
	int32_t m_ornament_points;
	float m_star_scale;
	float m_star_thickness;
	int32_t m_star_points;
	float m_star_height;
	float m_star_clearance;
};

struct c_config_element_t
{
	const char* m_section;
	const char* m_key;
	size_t m_type;
	size_t m_offset;
};

struct c_app_t
{
    ALLEGRO_DISPLAY* m_display;
    ALLEGRO_EVENT_QUEUE* m_event_queue;
    ALLEGRO_TIMER* m_timer;
	c_config_t m_config;
	c_data_t m_data;
	bool m_update_needed;
    bool m_running;
};

bool c_config_load(c_config_t* config, const char* path);
bool c_config_save(const c_config_t* config, const char* path);
bool c_config_get_int(const ALLEGRO_CONFIG* config, const char* section, const char* key, int32_t* value, int32_t default_value);
bool c_config_get_float(const ALLEGRO_CONFIG* config, const char* section, const char* key, float* value, float default_value);
bool c_config_set_int(ALLEGRO_CONFIG* config, const char* section, const char* key, int32_t value);
bool c_config_set_float(ALLEGRO_CONFIG* config, const char* section, const char* key, float value);
bool c_allegro_initialize();
void c_allegro_shutdown();
c_vec3_t c_vec3_sub(c_vec3_t a, c_vec3_t b);
c_vec3_t c_vec3_cross(c_vec3_t a, c_vec3_t b);
float c_vec3_dot(c_vec3_t a, c_vec3_t b);
c_vec3_t c_vec3_add(c_vec3_t a, c_vec3_t b);
c_vec3_t c_vec3_scale(c_vec3_t a, float s);
c_vec3_t c_vec3_normalize(c_vec3_t a);
bool c_vertex_is_face_visible(const c_vertex_t* verts, c_triangle_t f, c_vec3_t p);
void c_vertex_calculate_normals(c_vertex_t* vertices, int32_t vertex_count, const int32_t* indices, int32_t index_count);
bool c_vertex_add(c_vertex_t** vertices, int32_t* vertex_count, int32_t* vertex_capacity, c_vertex_t vertex);
void c_vertex_center(c_vertex_t* vertices, int32_t vertex_count);
void c_vertex_center_x_only(c_vertex_t* vertices, int32_t vertex_count);
void c_vertex_center_y_only(c_vertex_t* vertices, int32_t vertex_count);
void c_vertex_center_z_only(c_vertex_t* vertices, int32_t vertex_count);
void c_vertex_scale(c_vertex_t* vertices, int32_t vertex_count, float scale);
void c_vertex_scale_x_only(c_vertex_t* vertices, int32_t vertex_count, float scale);
void c_vertex_scale_y_only(c_vertex_t* vertices, int32_t vertex_count, float scale);
void c_vertex_scale_z_only(c_vertex_t* vertices, int32_t vertex_count, float scale);
void c_vertex_scale_to_fit(c_vertex_t* vertices, int32_t vertex_count, float sx, float sy, float sz);
bool c_index_add(int32_t** indices, int32_t* index_count, int32_t* index_capacity, int32_t index);

ALLEGRO_VERTEX_DECL* c_vertex_declaration_create();

bool c_mesh_generate_star(c_mesh_t** mesh, ALLEGRO_VERTEX_DECL* decl, size_t num_points, float scale, float thickness, ALLEGRO_COLOR color);
bool c_mesh_generate_sphere(c_mesh_t** mesh, ALLEGRO_VERTEX_DECL* decl, size_t num_points, float scale, ALLEGRO_COLOR color);
bool c_mesh_generate_tree(c_mesh_t** mesh, ALLEGRO_VERTEX_DECL* decl, int32_t num_points, float radius, float height, int32_t stump_count, float stump_radius, ALLEGRO_COLOR color);
void c_mesh_destroy(c_mesh_t* mesh);
void c_mesh_draw(const c_mesh_t* mesh);

bool c_shader_build(ALLEGRO_SHADER** shader, const char* vertex_shader_text, const char* fragment_shader_text);
bool c_shader_load(ALLEGRO_SHADER** shader, const char* vertex_shader_path, const char* fragment_shader_path);

float c_rand_float(float lo, float hi);
int32_t c_rand_int(int32_t lo, int32_t hi);

#endif // !_HEADER_GUARD_CHRISTMAS_TREE_COMMON_H_
