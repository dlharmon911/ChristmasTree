#include "c_common.h"

bool c_shader_build(ALLEGRO_SHADER** shader, const char* vertex_shader_text, const char* fragment_shader_text)
{
	if (!shader || !vertex_shader_text || !fragment_shader_text)
	{
		return false;
	}

	*shader = al_create_shader(ALLEGRO_SHADER_GLSL);
	if (!*shader)
	{
		fprintf(stderr, "failed to create shader!\n");
		return false;
	}

	if (!al_attach_shader_source(*shader, ALLEGRO_VERTEX_SHADER, vertex_shader_text))
	{
		fprintf(stderr, "failed to attach vertex shader source text\n");
		goto error;
	}

	if (!al_attach_shader_source(*shader, ALLEGRO_PIXEL_SHADER, fragment_shader_text))
	{
		fprintf(stderr, "failed to attach fragment shader source text\n");
		goto error;
	}

	if (!al_build_shader(*shader))
	{
		fprintf(stderr, "failed to build shader!\n");
		goto error;
	}

error:

	if (*shader)
	{
		al_destroy_shader(*shader);
		*shader = NULL;
	}

	return false;
}


bool c_shader_load(ALLEGRO_SHADER** shader, const char* vertex_shader_path, const char* fragment_shader_path)
{
	if (!shader || !vertex_shader_path || !fragment_shader_path)
	{
		return false;
	}

	if (!al_filename_exists(vertex_shader_path))
	{
		fprintf(stderr, "vertex shader file does not exist: %s\n", vertex_shader_path);
		return false;
	}

	if (!al_filename_exists(fragment_shader_path))
	{
		fprintf(stderr, "fragment shader file does not exist: %s\n", fragment_shader_path);
		return false;
	}

	*shader = al_create_shader(ALLEGRO_SHADER_GLSL);
	if (!*shader)
	{
		fprintf(stderr, "failed to create shader!\n");
		return false;
	}

	if (!al_attach_shader_source_file(*shader, ALLEGRO_VERTEX_SHADER, vertex_shader_path))
	{
		fprintf(stderr, "failed to attach vertex shader source file: %s\n", vertex_shader_path);
		goto error;
	}

	if (!al_attach_shader_source_file(*shader, ALLEGRO_PIXEL_SHADER, fragment_shader_path))
	{
		fprintf(stderr, "failed to attach fragment shader source file: %s\n", fragment_shader_path);
		goto error;
	}

	if (!al_build_shader(*shader))
	{
		fprintf(stderr, "failed to build shader!\n");
		goto error;
	}
	
	return true;

error:

	if (*shader)
	{
		al_destroy_shader(*shader);
		*shader = NULL;
	}	

	return false;
}
