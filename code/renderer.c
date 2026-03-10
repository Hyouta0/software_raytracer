#include "defines.h"
#include "renderer.h"
#include "vec3.h"
#include "color.h"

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

/* ==================================== Renderer ===================== */



internal b32
put_pixel(Canvas* canvas,Color color, i32 x, i32 y){
	b32 pixel_written = FALSE;
	i32 screen_x = (i32)(canvas->width/2.0f + x);
	i32 screen_y = (i32)(canvas->height/2.0f + y);

	if(0 <= screen_x && screen_x < canvas->width){
		if(0 <= screen_y && screen_y < canvas->height){
			u32* pixels = (u32*)canvas->pixel_buffer;
			i32 pixel_index = screen_y*canvas->width + screen_x;
			pixels[pixel_index] = get_color_value(color);
			pixel_written = TRUE; 
		}
	}
	return pixel_written;
	
}

API void
update_and_render(Canvas* canvas){
	clear_canvas(canvas,0x00FFFFE0);
	Color line_color = {0.0f,1.0f,1.0f};
	for(i32 cw = -30; cw < 30; cw++)
	put_pixel(canvas,line_color,cw,17);
}


