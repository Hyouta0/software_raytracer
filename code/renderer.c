#include "defines.h"
#include "renderer.h"




internal void
clear_canvas(Canvas* canvas,u32 color){
u8* buffer = (u8*) canvas->pixel_buffer;
	u32 pitch =  canvas->width * canvas->bytes_per_pixel;

	for(i32 col =0; col < canvas->height; col++){
		u32* pixels = (u32*) buffer;
		for(i32 row = 0; row < canvas->width; row++){
			*pixels = color; //0xAARRGGBB
			pixels++;
		}
		buffer+=pitch;
	}

}
#define canvas_white(canvas) clear_canvas(canvas,0xFFDDDDDD) // greaish white

typedef struct{ f32 x , y ,z;}Vec3;
inline Vec3
canvas_to_viewport(f32 canvas_width,f32 canvas_height, 
				   f32 viewport_width, f32 viewport_height,
				   f32 canvas_x, f32 canvas_y){
	f32 viewport_x,viewport_y;
	viewport_x = canvas_x*viewport_width / canvas_width;
	viewport_y = canvas_y*viewport_height / canvas_height;

	return (Vec3){viewport_x, viewport_y,1.0f};
}

API void
update_and_render(Canvas* canvas){
	canvas_white(canvas);
}


