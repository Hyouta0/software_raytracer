#include "defines.h"
#include "renderer.h"

API void
update_and_render(Viewport* viewport){
	u8* buffer = (u8*) viewport->pixel_buffer;
	u32 pitch =  viewport->width * viewport->bytes_per_pixel;

	for(i32 col =0; col < viewport->height; col++){
		u32* pixels = (u32*) buffer;
		for(i32 row = 0; row < viewport->width; row++){
			u32 red = (u32) row;
			u32 green = (u32) col;
			u32 blue  = (u32) 0;
			*pixels = (red << 16) | (green << 8) | blue; //0xAARRGGBB
			pixels++;
		}
		buffer+=pitch;
	}
}


