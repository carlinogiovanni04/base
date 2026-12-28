#include "renderer.h"

Color renderer_color_from_hex(u32 hex)
{
	Color color;
	color.r = ((hex >> 16) & 0xFF) / 255.0f;
	color.g = ((hex >> 8) & 0xFF) / 255.0f;
	color.b = (hex & 0xFF) / 255.0f;
	color.a = ((hex >> 24) & 0xFF) / 255.0f; // Alpha channel in the highest byte
	return color;
}

u32 renderer_color_to_hex(Color color)
{
    u32 hex = 0;
    hex |= ((u32)(color.a * 255.0f) & 0xFF) << 24; // Alpha channel in the highest byte
    hex |= ((u32)(color.r * 255.0f) & 0xFF) << 16;
    hex |= ((u32)(color.g * 255.0f) & 0xFF) << 8;
    hex |= ((u32)(color.b * 255.0f) & 0xFF);
    return hex;
}