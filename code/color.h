#ifndef COLOR_H
#define COLOR_H

#include "interval.h"

typedef vec3 Color;

internal u32
get_color_value(Color color){

	Interval intvl = create_interval(0.0f,1.0f);

	u32 red   = (u32)(255.0f * clamp_interval(intvl,color.r));
	u32 green = (u32)(255.0f * clamp_interval(intvl,color.g));
	u32 blue  = (u32)(255.0f * clamp_interval(intvl,color.b));

	u32 color_value =  red << 16 | green << 8 | blue;
	return color_value;
}
#endif
