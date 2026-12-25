#include "c_common.h"

static bool c_app_initialize(c_app_t* app)
{
	if (NULL == app)
	{
		return false;
	}

	if (!c_allegro_initialize())
	{
		return false;
	}

    al_set_new_display_option(ALLEGRO_DEPTH_SIZE, 24, ALLEGRO_SUGGEST);// Enable depth buffer
    al_set_new_display_flags(ALLEGRO_WINDOWED | ALLEGRO_RESIZABLE | ALLEGRO_PROGRAMMABLE_PIPELINE | ALLEGRO_OPENGL | ALLEGRO_OPENGL_3_0);

	app->m_display = al_create_display(800, 600);
	if (NULL == app->m_display)
	{
		fprintf(stderr, "failed to create display!\n");
		return false;
	}

	app->m_event_queue = al_create_event_queue();
	if (NULL == app->m_event_queue)
	{
		fprintf(stderr, "failed to create event queue!\n");
		return false;
	}

	app->m_timer = al_create_timer(1.0 / 60.0);
	if (NULL == app->m_timer)
	{
		fprintf(stderr, "failed to create timer!\n");
		return false;
	}

	al_register_event_source(app->m_event_queue, al_get_display_event_source(app->m_display));
	al_register_event_source(app->m_event_queue, al_get_timer_event_source(app->m_timer));
	al_register_event_source(app->m_event_queue, al_get_keyboard_event_source());
	al_register_event_source(app->m_event_queue, al_get_mouse_event_source());


	app->m_data.m_vertex_decl = c_vertex_declaration_create();
	if (NULL == app->m_data.m_vertex_decl)
	{
		fprintf(stderr, "failed to create vertex declaration!\n");
		return false;
	}

	const char* fragment_Shader_file = "assets/shaders/fragment_shader.glsl";
	const char* vertex_Shader_file = "assets/shaders/vertex_shader.glsl";
	if (!c_shader_load(&app->m_data.m_shader, vertex_Shader_file, fragment_Shader_file))
	{
		fprintf(stderr, "failed to load shader!\n");
		return false;
	}

	srand((unsigned int)time(NULL));

	float star_thickness = C_STAR_RADIUS * 0.1f; // 10% of the star radius
	if (!c_mesh_generate_star(&app->m_data.m_meshes[C_MESH_TYPE_STAR], app->m_data.m_vertex_decl, (size_t)C_STAR_POINTS, C_STAR_RADIUS, star_thickness, al_map_rgb(255, 255, 255)))
    {
		fprintf(stderr, "failed to create star mesh!\n");
        return false;
    }

	if (!c_mesh_generate_sphere(&app->m_data.m_meshes[C_MESH_TYPE_SPHERE], app->m_data.m_vertex_decl, (size_t)C_ORNAMENT_POINTS, C_ORNAMENT_RADIUS, al_map_rgb(255, 255, 255)))
	{
		fprintf(stderr, "failed to create sphere mesh!\n");
		return false;
	}

	if (!c_mesh_generate_tree(&app->m_data.m_meshes[C_MESH_TYPE_TREE], app->m_data.m_vertex_decl, C_TREE_POINTS, C_TREE_BASE_RADIUS, C_TREE_HEIGHT, al_map_rgb(139, 69, 19)))
	{
		fprintf(stderr, "failed to create tree mesh!\n");
		return false;
	}

	app->m_data.m_room_texture = al_load_bitmap("assets/textures/room_texture.png");
	if (!app->m_data.m_room_texture)
	{
		fprintf(stderr, "failed to load room texture!\n");
		return false;
	}

	const c_mesh_t* tree = app->m_data.m_meshes[C_MESH_TYPE_TREE];

	// anchors are ordered bottom to top, so squaring a uniform value favors low indices (more ornaments near the bottom)
	for (size_t i = 0; i < C_ORNAMENT_COUNT; ++i)
	{
		float u = c_rand_float(0.0f, 1.0f);
		int32_t anchor = (int32_t)(u * u * (float)tree->m_anchor_count);
		if (anchor >= tree->m_anchor_count)
		{
			anchor = tree->m_anchor_count - 1;
		}

		c_vec3_t position = tree->m_anchors[anchor];

		position.m_y -= C_ORNAMENT_SIZE * 0.5f; // hang just below the branch
		app->m_data.m_ornaments[i].m_position = position;
		app->m_data.m_ornaments[i].m_hue = c_rand_int(0, 360);
	}

	app->m_data.m_angle = 0.0f;

	app->m_running = true;

	return true;
}

static void c_app_shutdown(c_app_t* app)
{
    if (NULL == app)
    {
        return;
    }

	if (app->m_data.m_room_texture)
	{
		al_destroy_bitmap(app->m_data.m_room_texture);
		app->m_data.m_room_texture = NULL;
	}

	for (int32_t i = 0; i < C_MESH_TYPE_COUNT; ++i)
	{
		if (app->m_data.m_meshes[i])
		{
			c_mesh_destroy(app->m_data.m_meshes[i]);
			app->m_data.m_meshes[i] = NULL;
		}
	}

	if (app->m_data.m_shader)
	{
		al_destroy_shader(app->m_data.m_shader);
		app->m_data.m_shader = NULL;
	}

	if (app->m_data.m_vertex_decl)
	{
		al_destroy_vertex_decl(app->m_data.m_vertex_decl);
		app->m_data.m_vertex_decl = NULL;
	}

	if (app->m_timer)
	{
		al_destroy_timer(app->m_timer);
		app->m_timer = NULL;
	}

	if (app->m_event_queue)
	{
		al_destroy_event_queue(app->m_event_queue);
		app->m_event_queue = NULL;
	}

	if (app->m_display)
	{
		al_destroy_display(app->m_display);
		app->m_display = NULL;
	}

	c_allegro_shutdown();
}

static void c_draw_tree(const ALLEGRO_TRANSFORM* model, const ALLEGRO_TRANSFORM* camera, const c_mesh_t* mesh, ALLEGRO_SHADER* shader)
{
	if (!model || !camera || !mesh || !shader)
	{
		return;
	}

	ALLEGRO_COLOR base_rgb = al_map_rgb_f(0.2f, 0.5f, 0.8f);
	ALLEGRO_COLOR shimmer_rgb = al_map_rgb_f(1.0f, 1.0f, 1.0f);
	float now = (float)al_get_time();
	ALLEGRO_COLOR tint = al_map_rgb_f(1.0f, 1.0f, 1.0f);//update_sphere_hue_scroll(now, 30.0f, 0.0f); // Hue scroll speed and wave scale
	float camera_pos[3] = { 0.0f, 0.0f, 0.0f };

	float light_dir[3] = { 0.4f, 0.8f, 0.6f }; // Normalize in C or shader

	ALLEGRO_TRANSFORM modelview;
	al_identity_transform(&modelview);
	al_compose_transform(&modelview, model);
	al_compose_transform(&modelview, camera);
	al_use_transform(&modelview);

	al_set_shader_float("time", al_get_time());
	al_set_shader_float_vector("viewPos", 3, camera_pos, 1);
	al_set_shader_float_vector("tint", 3, &tint.r, 1);
	al_set_shader_float_vector("baseColor", 3, &base_rgb.r, 1);
	al_set_shader_float_vector("shimmerColor", 3, &shimmer_rgb.r, 1);
	al_set_shader_float_vector("lightDir", 3, light_dir, 1);
	al_set_shader_matrix("model", model);

	// 1.0f = anodized soda can / metallic foil; 0.15f = tinted glass ornament
	al_set_shader_float("metallic", 0.85f);

	c_mesh_draw(mesh);
}


static void c_draw_star(const ALLEGRO_TRANSFORM* model, const ALLEGRO_TRANSFORM* camera, const c_mesh_t* mesh, ALLEGRO_SHADER* shader)
{
	if (!model || !camera || !mesh || !shader)
	{
		return;
	}

	ALLEGRO_COLOR base_rgb = al_map_rgb_f(1.0f, 1.0f, 0.0f);
	ALLEGRO_COLOR shimmer_rgb = al_map_rgb_f(1.0f, 1.0f, 1.0f);
	float now = (float)al_get_time();
	ALLEGRO_COLOR tint = al_map_rgb_f(1.0f, 1.0f, 0.0f);//update_sphere_hue_scroll(now, 30.0f, 0.0f); // Hue scroll speed and wave scale
	float camera_pos[3] = { 0.0f, 0.0f, 0.0f };

	float light_dir[3] = { 0.4f, 0.8f, 0.6f }; // Normalize in C or shader

	ALLEGRO_TRANSFORM star_model;
	al_identity_transform(&star_model);
	al_translate_transform_3d(&star_model, 0.0f, 1.0f, 0.0f); // Position the star on top of the tree
	al_compose_transform(&star_model, model);

	ALLEGRO_TRANSFORM modelview = star_model;
	al_compose_transform(&modelview, camera);
	al_use_transform(&modelview);

	al_set_shader_float("time", al_get_time());
	al_set_shader_float_vector("viewPos", 3, camera_pos, 1);
	al_set_shader_float_vector("tint", 3, &tint.r, 1);
	al_set_shader_float_vector("baseColor", 3, &base_rgb.r, 1);
	al_set_shader_float_vector("shimmerColor", 3, &shimmer_rgb.r, 1);
	al_set_shader_float_vector("lightDir", 3, light_dir, 1);
	al_set_shader_matrix("model", &star_model);

	// 1.0f = anodized soda can / metallic foil; 0.15f = tinted glass ornament
	al_set_shader_float("metallic", 0.85f);

	c_mesh_draw(mesh);
}

static void c_draw_ornaments(const c_ornament_t* ornaments, const ALLEGRO_TRANSFORM* model, const ALLEGRO_TRANSFORM* camera, const c_mesh_t* mesh, ALLEGRO_SHADER* shader)
{
	if (!ornaments || !model || !camera || !mesh || !shader)
	{
		return;
	}

	float camera_pos[3] = { 0.0f, 0.0f, 0.0f };
	float light_dir[3] = { 0.4f, 0.8f, 0.6f }; // Normalize in C or shader

	for (size_t i = 0; i < C_ORNAMENT_COUNT; ++i)
	{
		const c_ornament_t* ornament = &ornaments[i];
		ALLEGRO_COLOR tint = al_color_hsv((float)ornament->m_hue, 1.0f, 1.0f);

		ALLEGRO_TRANSFORM ornament_model;
		al_identity_transform(&ornament_model);
		al_translate_transform_3d(&ornament_model, ornament->m_position.m_x, ornament->m_position.m_y, ornament->m_position.m_z);
		al_compose_transform(&ornament_model, model);

		ALLEGRO_TRANSFORM modelview = ornament_model;
		al_compose_transform(&modelview, camera);
		al_use_transform(&modelview);

		al_set_shader_float("time", al_get_time());
		al_set_shader_float_vector("viewPos", 3, camera_pos, 1);
		al_set_shader_float_vector("tint", 3, &tint.r, 1);
		al_set_shader_float_vector("lightDir", 3, light_dir, 1);
		al_set_shader_matrix("model", &ornament_model);

		// 1.0f = anodized soda can / metallic foil; 0.15f = tinted glass ornament
		al_set_shader_float("metallic", 0.5f);
		c_mesh_draw(mesh);
	}
}

static void c_app_render(const c_data_t* data)
{
	ALLEGRO_BITMAP* target = al_get_target_bitmap();

	al_use_shader(data->m_shader);
	al_set_render_state(ALLEGRO_DEPTH_TEST, 1);

    al_clear_to_color(al_map_rgb(0, 0, 128)); // Clear background to blue
    al_clear_depth_buffer(1.); // Clear depth to infinitely far away

    al_set_blender(ALLEGRO_ADD, ALLEGRO_ALPHA, ALLEGRO_INVERSE_ALPHA);
    al_set_render_state(ALLEGRO_DEPTH_TEST, 1);
    al_set_render_state(ALLEGRO_WRITE_MASK, ALLEGRO_MASK_RGBA);

    // Set up projection matrix
    ALLEGRO_TRANSFORM projection;
    al_identity_transform(&projection);
    float aspect_ratio = (float)al_get_bitmap_height(target) / al_get_bitmap_width(target);
    al_perspective_transform(&projection, -1, aspect_ratio, 1, 1, -aspect_ratio, 1000);
    al_use_projection_transform(&projection);

    // Set up modelview matrix
    ALLEGRO_TRANSFORM model;
    al_identity_transform(&model);
    al_translate_transform_3d(&model, 0.0f, 0.0f, -1.75f); // Translate

    ALLEGRO_TRANSFORM camera;
    al_build_camera_transform(&camera,
        0.0f, 0.0f, 0.0f, // Camera pos, move side to side
        0.0f, 0.0f, -3.0f, // Look at
        0.0f, 1.0f, 0.0f // Up
    );

	c_draw_tree(&model, &camera, data->m_meshes[C_MESH_TYPE_TREE], data->m_shader);
	c_draw_star(&model, &camera, data->m_meshes[C_MESH_TYPE_STAR], data->m_shader);
	c_draw_ornaments(data->m_ornaments, &model, &camera, data->m_meshes[C_MESH_TYPE_SPHERE], data->m_shader);

	al_set_render_state(ALLEGRO_DEPTH_TEST, 0);
	al_use_shader(NULL);

    al_flip_display();
}

static void c_app_update(c_app_t* app)
{
	// Update logic here (e.g., animations, physics, etc.)
    app->m_data.m_angle += 0.01f; // Increment the angle for rotation

	for (size_t i = 0; i < C_ORNAMENT_COUNT; ++i)
	{
		app->m_data.m_ornaments[i].m_hue = (app->m_data.m_ornaments[i].m_hue + 1) % 360; // Increment hue for color cycling
	}
}

static void c_app_input(c_app_t* app)
{
	ALLEGRO_EVENT event;

	while (!al_is_event_queue_empty(app->m_event_queue))
	{
		al_get_next_event(app->m_event_queue, &event);

		if (event.type == ALLEGRO_EVENT_DISPLAY_CLOSE)
		{
			app->m_running = false;
		}
		else if (event.type == ALLEGRO_EVENT_TIMER)
		{
			app->m_update_needed = true;
		}
	}
}

int32_t main(int32_t argc, char** argv)
{
	c_app_t app = { 0 };

	if (c_app_initialize(&app))
	{
		al_start_timer(app.m_timer);

		while (app.m_running)
		{
			c_app_input(&app);

			if (app.m_update_needed)
			{
				c_app_update(&app);
				c_app_render(&app.m_data);
				app.m_update_needed = false;
			}

			al_rest(0.001); // Sleep for a short duration to reduce CPU usage
		}

		al_stop_timer(app.m_timer);
	}

	c_app_shutdown(&app);

	return 0;
}