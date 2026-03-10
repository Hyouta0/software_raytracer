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

typedef vec3 Point;

inline f32
canvas_to_viewport(i32 canvas_len,f32 viewport_len,i32 canvas_pos){
	f32 viewport_pos;
	viewport_pos = (viewport_len/canvas_len) * canvas_pos;
	return viewport_pos;
}

typedef struct{
	Point center;
	Color color;
	f32 r;
}Sphere;

internal Color
ray_tracer(Point origin,vec3 dir,Interval intvl,Sphere* sphere){
	vec3 oc = sub_vec3(origin,sphere->center);
	f32 a = dot_vec3(dir,dir);
	f32 b = 2 * dot_vec3(oc,dir);
	f32 c = dot_vec3(oc,oc) - sphere->r * sphere->r;
	f32 discriminant = b*b - 4*a*c;
	intvl;
	if(discriminant >= 0){
		return sphere->color;
	}
	return (Color){1.0f,1.0f,0.85f};
}

API void
update_and_render(Canvas* canvas){
	clear_canvas(canvas,0x00FFFFE0);

	Point camera = {0,0,0};
	//vec3 camera_orientation = {0,0,0};
	f32 viewport_height = 1.0f;
	f32 viewport_width = 1.0f;
	f32 viewport_distance = 1.0f;

	Point center = {0.5f,0,3.0f};
	Color sphere_color = {0.5f,0,0};
	Sphere sphere = {center,sphere_color,0.9f};
	
	for(i32 canvas_y = -(canvas->height/2); canvas_y < (canvas->height/2); canvas_y++){
		for(i32 canvas_x = -(canvas->width/2); canvas_x < (canvas->width/2); canvas_x++){
			f32 viewport_y = canvas_to_viewport(canvas->height,viewport_height,canvas_y);
			f32 viewport_x = canvas_to_viewport(canvas->width,viewport_width,canvas_x);
			vec3 dir = {viewport_x,viewport_y,viewport_distance};
			Interval intvl = create_interval(1,INFINITY);
			Color color = ray_tracer(camera,dir,intvl,&sphere);
			put_pixel(canvas,color,canvas_x,canvas_y);
		}
	}
}


