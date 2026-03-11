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

/* =============================== Sphere ============================ */
typedef vec3 Point;
#define MAX_SPHERES 1024

typedef struct{
	Point center;
	Color color;
	f32 radius;
}Sphere;

typedef struct{
	Sphere spheres[MAX_SPHERES];
	i32 sphere_count;
}Spheres;


inline Sphere
create_sphere(Point center,f32 radius,Color color){
	Sphere sphere;
	sphere.center = center;
	sphere.radius = radius;
	sphere.color = color;
	return sphere;
}

internal b32
add_sphere(Spheres* world,Sphere sphere){
	b32 added_sphere = FALSE;
	if(world->sphere_count < MAX_SPHERES){
		world->spheres[world->sphere_count++] = sphere;
		added_sphere = TRUE;
	}
	return added_sphere;
}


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



inline f32
canvas_to_viewport(i32 canvas_len,f32 viewport_len,i32 canvas_pos){
	f32 viewport_pos;
	viewport_pos = (viewport_len/canvas_len) * canvas_pos;
	return viewport_pos;
}



internal Color
ray_tracer(Point origin,vec3 dir,Interval intvl,Spheres* world){
	Color ray_color = {1.0f,1.0f,0.85f};
	f32 min_t = INFINITY;
	f32 a = dot_vec3(dir,dir);

	for(i32 sphere_index = 0; sphere_index < world->sphere_count; sphere_index++){
		Point center = world->spheres[sphere_index].center;
		f32 radius   = world->spheres[sphere_index].radius;

		vec3 oc = sub_vec3(origin,center);
		f32 b = 2 * dot_vec3(oc,dir);
		f32 c = dot_vec3(oc,oc) - radius*radius;
		f32 discriminant = b*b - 4*a*c;

		if(discriminant >= 0 ){
			f32 tmp_t = (-b-sqrt_f32(discriminant)) / (2*a);
			if(!in_interval_range(intvl,tmp_t)) tmp_t = (-b+sqrt_f32(discriminant)) / (2*a);

			if(in_interval_range(intvl,tmp_t) && tmp_t < min_t){
				ray_color = world->spheres[sphere_index].color;
				min_t = tmp_t;
			}
		}

	}
	return ray_color;
}

API void
update_and_render(Canvas* canvas){
	clear_canvas(canvas,0x00FFFFE0);

	Point camera = {0,0,0};
	//vec3 camera_orientation = {0,0,0};
	f32 viewport_height = 1.0f;
	f32 viewport_width = 1.0f;
	f32 viewport_distance = 1.0f;

	Spheres world = {0};

	Sphere sphere_one = create_sphere((Point){0,-1.0f,3.0f},1.0f,(Color){1.0f,0.0f,0.0f});
	add_sphere(&world,sphere_one);
	Sphere sphere_two = create_sphere((Point){2,0,4.0f},1.0f,(Color){0.0f,1.0f,0.0f});
	add_sphere(&world,sphere_two);
	Sphere sphere_three = create_sphere((Point){-2.0f,0,4.0f},1.0f,(Color){0.0f,0.0f,1.0f});
	add_sphere(&world,sphere_three);

	
	for(i32 canvas_y = -(canvas->height/2); canvas_y < (canvas->height/2); canvas_y++){
		for(i32 canvas_x = -(canvas->width/2); canvas_x < (canvas->width/2); canvas_x++){

			f32 viewport_y = -canvas_to_viewport(canvas->height,viewport_height,canvas_y);
			f32 viewport_x = canvas_to_viewport(canvas->width,viewport_width,canvas_x);
			vec3 dir = {viewport_x,viewport_y,viewport_distance};

			Interval intvl = create_interval(1,INFINITY);
			Color color = ray_tracer(camera,dir,intvl,&world);
			put_pixel(canvas,color,canvas_x,canvas_y);
		}
	}
}


