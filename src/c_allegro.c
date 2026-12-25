#include "c_common.h"

bool c_allegro_initialize()
{
	if (!al_init())
	{
		fprintf(stderr, "failed to initialize Allegro!\n");
		return false;
	}
	
	if (!al_install_keyboard())
	{
		fprintf(stderr, "failed to install keyboard!\n");
		return false;
	}
	
	if (!al_install_mouse())
	{
		fprintf(stderr, "failed to install mouse!\n");
		return false;
	}

	if (!al_init_primitives_addon())
	{
		fprintf(stderr, "failed to initialize primitives addon!\n");
		return false;
	}
	
	if (!al_init_image_addon())
	{
		fprintf(stderr, "failed to initialize image addon!\n");
		return false;
	}
	
	if (!al_init_font_addon())
	{
		fprintf(stderr, "failed to initialize font addon!\n");
		return false;
	}

	return true;
}

void c_allegro_shutdown()
{
	if (al_is_font_addon_initialized())
	{
		al_shutdown_font_addon();
	}

	if (al_is_image_addon_initialized())
	{
		al_shutdown_image_addon();
	}

	if (al_is_primitives_addon_initialized())
	{
		al_shutdown_primitives_addon();
	}

	if (al_is_keyboard_installed())
	{
		al_uninstall_keyboard();
	}

	if (al_is_mouse_installed())
	{
		al_uninstall_mouse();
	}

	if (al_is_system_installed())
	{
		al_uninstall_system();
	}
}
