#include "c_common.h"

static const c_config_t C_CONFIG_DEFAULTS = 
{
	.m_ornament_count = 40,
	.m_tree_base_radius = 0.75f,
	.m_tree_stump_radius = 0.3f,
	.m_tree_stump_count = 8,
	.m_tree_height = 2.0f,
	.m_tree_points = 250,
	.m_ornament_scale = 0.1f,
	.m_ornament_points = 500,
	.m_star_scale = 0.1f,
	.m_star_thickness = 0.5f,
	.m_star_points = 5,
	.m_star_height = 1.0f,
	.m_star_clearance = 0.5f
};

static const c_config_element_t c_config_elements[] = {
	{ "tree", "ornament_count", C_CONFIG_VALUE_TYPE_INT, offsetof(c_config_t, m_ornament_count) },
	{ "tree", "base_radius", C_CONFIG_VALUE_TYPE_FLOAT, offsetof(c_config_t, m_tree_base_radius) },
	{ "tree", "stump_radius", C_CONFIG_VALUE_TYPE_FLOAT, offsetof(c_config_t, m_tree_stump_radius) },
	{ "tree", "stump_count", C_CONFIG_VALUE_TYPE_INT, offsetof(c_config_t, m_tree_stump_count) },
	{ "tree", "height", C_CONFIG_VALUE_TYPE_FLOAT, offsetof(c_config_t, m_tree_height) },
	{ "tree", "points", C_CONFIG_VALUE_TYPE_INT, offsetof(c_config_t, m_tree_points) },
	{ "ornament", "scale", C_CONFIG_VALUE_TYPE_FLOAT, offsetof(c_config_t, m_ornament_scale) },
	{ "ornament", "points", C_CONFIG_VALUE_TYPE_INT, offsetof(c_config_t, m_ornament_points) },
	{ "star", "scale", C_CONFIG_VALUE_TYPE_FLOAT, offsetof(c_config_t, m_star_scale) },
	{ "star", "thickness", C_CONFIG_VALUE_TYPE_FLOAT, offsetof(c_config_t, m_star_thickness) },
	{ "star", "points", C_CONFIG_VALUE_TYPE_INT, offsetof(c_config_t, m_star_points) },
	{ "star", "height", C_CONFIG_VALUE_TYPE_FLOAT, offsetof(c_config_t, m_star_height) },
	{ "star", "clearance", C_CONFIG_VALUE_TYPE_FLOAT, offsetof(c_config_t, m_star_clearance) }
};

bool c_config_load(c_config_t* config, const char* path)
{
	if (!path || !config)
	{
		return false;
	}

	memcpy(config, &C_CONFIG_DEFAULTS, sizeof(c_config_t));

	ALLEGRO_CONFIG* allegro_config = al_load_config_file(path);
	if (!allegro_config)
	{
		fprintf(stderr, "failed to load config file: %s\n", path);
		return false;
	}

	for (size_t i = 0; i < sizeof(c_config_elements) / sizeof(c_config_elements[0]); ++i)
	{
		const c_config_element_t* element = &c_config_elements[i];
		void* field_ptr = (void*)((uintptr_t)config + element->m_offset);

		switch (element->m_type)
		{
		case C_CONFIG_VALUE_TYPE_INT:
		{
			int32_t default_value = *(int32_t*)field_ptr;
			c_config_get_int(allegro_config, element->m_section, element->m_key, (int32_t*)field_ptr, default_value);
			break;
		}
		case C_CONFIG_VALUE_TYPE_FLOAT:
		{
			float default_value = *(float*)field_ptr;
			c_config_get_float(allegro_config, element->m_section, element->m_key, (float*)field_ptr, default_value);
			break;
		}
		default:
			fprintf(stderr, "unknown config value type for key: %s\n", element->m_key);
			break;
		}
	}

	al_destroy_config(allegro_config);
	
	return true;
}

bool c_config_save(const c_config_t* config, const char* path)
{
	if (!path || !config)
	{
		return false;
	}
	ALLEGRO_CONFIG* allegro_config = al_create_config();
	if (!allegro_config)
	{
		fprintf(stderr, "failed to create config object for saving\n");
		return false;
	}
	for (size_t i = 0; i < sizeof(c_config_elements) / sizeof(c_config_elements[0]); ++i)
	{
		const c_config_element_t* element = &c_config_elements[i];
		const void* field_ptr = (const void*)((uintptr_t)config + element->m_offset);
		switch (element->m_type)
		{
		case C_CONFIG_VALUE_TYPE_INT:
			c_config_set_int(allegro_config, element->m_section, element->m_key, *(const int32_t*)field_ptr);
			break;
		case C_CONFIG_VALUE_TYPE_FLOAT:
			c_config_set_float(allegro_config, element->m_section, element->m_key, *(const float*)field_ptr);
			break;
		default:
			fprintf(stderr, "unknown config value type for key: %s\n", element->m_key);
			break;
		}
	}
	if (!al_save_config_file(path, allegro_config))
	{
		fprintf(stderr, "failed to save config file: %s\n", path);
		al_destroy_config(allegro_config);
		return false;
	}
	al_destroy_config(allegro_config);
	return true;
}

bool c_config_get_int(const ALLEGRO_CONFIG* config, const char* section, const char* key, int32_t* value, int32_t default_value)
{
	if (!section || !key || !value)
	{
		return false;
	}

	const char* str_value = al_get_config_value(config, section, key);
	if (str_value)
	{
		char* endptr = NULL;

		long int parsed_value = strtol(str_value, &endptr, 10);

		if (endptr != str_value && *endptr == '\0' && parsed_value >= INT32_MIN && parsed_value <= INT32_MAX)
		{
			*value = (int32_t)parsed_value;
			return true;
		}
	}

	*value = default_value;

	return false;
}

bool c_config_get_float(const ALLEGRO_CONFIG* config, const char* section, const char* key, float* value, float default_value)
{
	if (!section || !key || !value)
	{
		return false;
	}
	
	const char* str_value = al_get_config_value(config, section, key);
	
	if (str_value)
	{
		char* endptr = NULL;
		float parsed_value = strtof(str_value, &endptr);
		if (endptr != str_value && *endptr == '\0' && isfinite(parsed_value))
		{
			*value = parsed_value;
			return true;
		}
	}

	*value = default_value;

	return false;
}

bool c_config_set_int(ALLEGRO_CONFIG* config, const char* section, const char* key, int32_t value)
{
	if (!section || !key)
	{
		return false;
	}

	char buffer[32];

	snprintf(buffer, sizeof(buffer), "%d", value);

	al_set_config_value(config, section, key, buffer);

	return true;
}

bool c_config_set_float(ALLEGRO_CONFIG* config, const char* section, const char* key, float value)
{
	if (!section || !key)
	{
		return false;
	}
	
	char buffer[32];
	
	snprintf(buffer, sizeof(buffer), "%f", value);

	al_set_config_value(config, section, key, buffer);

	return true;
}