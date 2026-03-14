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


typedef vec3 Point; // from sphere section
/* ============================= Light =============================== */

#define MAX_LIGHTS 10
typedef enum{
	LIGHT_TYPE_AMBIENT = 0,
	LIGHT_TYPE_POINT,
	LIGHT_TYPE_DIRECTIONAL,
}Light_Type;

typedef struct{
	Light_Type type;
	f32 intensity;
	Point position;
	vec3 direction;
}Light;

typedef struct{
	Light lights[MAX_LIGHTS];
	i32 count_light;
}Lights;

inline Light
create_light(Light_Type type, f32 intensity, Point position, vec3 direction){
	Light light;
	light.type = type;
	light.intensity = intensity;
	light.position = position;
	light.direction = direction ;
	return light;
}

#define create_light_ambient(intensity)\
	create_light(LIGHT_TYPE_AMBIENT,intensity,(Point){0,0,0},(vec3){0,0,0})

#define create_light_point(intensity,position)\
	create_light(LIGHT_TYPE_POINT,intensity,position,(vec3){0,0,0})

#define create_light_directional(intensity,direction)\
	create_light(LIGHT_TYPE_DIRECTIONAL,intensity,(Point){0,0,0},direction)

inline b32
add_light(Lights* world_light,Light light){
	b32 light_added = FALSE;
	if(world_light->count_light < MAX_LIGHTS){
		world_light->lights[world_light->count_light++] = light;
		light_added = TRUE;
	}
	return light_added;
}

internal f32
compute_lighting(Point p, vec3 normal,vec3 v, f32 specular,Lights* world_lights){
	f32 intensity = 0.0f;
	for(i32 light_index = 0; light_index < world_lights->count_light; light_index++){

		Light curr_light = world_lights->lights[light_index];
		vec3 light_dir = {0};

		if(curr_light.type == LIGHT_TYPE_AMBIENT){
			intensity += curr_light.intensity;
		}else{
			if(curr_light.type == LIGHT_TYPE_POINT) light_dir = sub_vec3(curr_light.position,p);
			else light_dir = curr_light.direction;
		}

		// Diffuse
		f32 dot_nl = dot_vec3(normal,light_dir);
		if(dot_nl > 0){
			intensity += curr_light.intensity * dot_nl/(length_vec3(normal) * length_vec3(light_dir));
		}
		// Specular
		if(specular != -1.0f){
			vec3 light_reflected = sub_vec3(
										scale_vec3(normal
												   ,2*dot_vec3(normal,light_dir))
										,light_dir);
			//working
			f32 dot_rv = dot_vec3(light_reflected,v);
			if(dot_rv > 0) 
				intensity += curr_light.intensity * 
							 (f32)pow(dot_rv/length_vec3(light_reflected)*length_vec3(v), specular);
		}
	}
	return intensity;
}

/* =============================== Sphere ============================ */
#define MAX_SPHERES 1024

typedef struct{
	Point center;
	f32 radius;
	Color color;
	f32 specular;
}Sphere;

typedef struct{
	Sphere spheres[MAX_SPHERES];
	i32 sphere_count;
}Spheres;


inline Sphere
create_sphere_reflactive(Point center,f32 radius,Color color,f32 specular){
	Sphere sphere;
	sphere.center = center;
	sphere.radius = radius;
	sphere.color = color;
	sphere.specular = specular;
	return sphere;
}

inline Sphere
create_sphere(Point center,f32 radius,Color color){
	Sphere sphere;
	sphere.center = center;
	sphere.radius = radius;
	sphere.color = color;
	sphere.specular = -1.0f;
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


internal Color
ray_tracer(Point origin,vec3 dir,Interval intvl,Spheres* world,Lights* world_lights){
	Color ray_color = {1.0f,1.0f,1.85f};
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
			f32 discriminant_sqrt = sqrt_f32(discriminant);			
			f32 tmp_t = (-b-discriminant_sqrt) / (2*a);
			if(!in_interval_range(intvl,tmp_t)) tmp_t = (-b+discriminant_sqrt) / (2*a);

			if(in_interval_range(intvl,tmp_t) && tmp_t < min_t){

				Point p = add_vec3(origin,scale_vec3(dir,tmp_t));
				vec3 normal = sub_vec3(p,center);
				normal = scale_vec3(normal,1/length_vec3(normal));

				f32 i = compute_lighting(p,normal,scale_vec3(dir,-1.0f)
									  ,world->spheres[sphere_index].specular,world_lights);
				assert(i > 0.0f);

				ray_color = scale_vec3(world->spheres[sphere_index].color,i);
				min_t = tmp_t;
			}
		}

	}
	return ray_color;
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


API void
update_and_render(Canvas* canvas){
	clear_canvas(canvas,0x00FFFFE0);

	Point camera = {0,0,0};
	//vec3 camera_orientation = {0,0,0};
	f32 viewport_height = 1.0f;
	f32 viewport_width = 1.0f;
	f32 viewport_distance = 1.0f;

	Lights world_lights = {0};

	Light backdrop_light = create_light_ambient(0.2f);
	add_light(&world_lights,backdrop_light);

	Point bulb_pos = {2.0f,1.0f,0.0f};
	Light bulb = create_light_point(0.6f,bulb_pos);
	add_light(&world_lights, bulb);
	vec3 natural_light_dir = {1.0f,4.0f,4.0f};
	Light natural_light = create_light_directional(0.2f,natural_light_dir);
	add_light(&world_lights, natural_light);




	Spheres world = {0};

	Sphere sphere_one = create_sphere_reflactive((Point){0,-1.0f,3.0f},1.0f
												,(Color){1.0f,0.0f,0.0f},500.0f);
	add_sphere(&world,sphere_one);
	Sphere sphere_two = create_sphere_reflactive((Point){2,0,4.0f},1.0f
												,(Color){0.0f,0.0f,1.0f},500.0f);
	add_sphere(&world,sphere_two);
	Sphere sphere_three = create_sphere((Point){-2.0f,0,4.0f},1.0f,(Color){0.0f,1.0f,0.0f});
	add_sphere(&world,sphere_three);
	Sphere sphere_four = create_sphere((Point){0,-5001.0f,0},5000.0f,(Color){1.0f,1.0f,0});
	add_sphere(&world,sphere_four);

	
	for(i32 canvas_y = -(canvas->height/2); canvas_y < (canvas->height/2); canvas_y++){
		for(i32 canvas_x = -(canvas->width/2); canvas_x < (canvas->width/2); canvas_x++){

			f32 viewport_y = -canvas_to_viewport(canvas->height,viewport_height,canvas_y);
			f32 viewport_x = canvas_to_viewport(canvas->width,viewport_width,canvas_x);
			vec3 dir = {viewport_x,viewport_y,viewport_distance};

			Interval intvl = create_interval(1,INFINITY);
			Color color = ray_tracer(camera,dir,intvl,&world,&world_lights);
			put_pixel(canvas,color,canvas_x,canvas_y);
		}
	}
}


