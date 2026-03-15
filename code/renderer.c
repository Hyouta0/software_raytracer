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



/* =============================== Sphere ============================ */
#define MAX_SPHERES 1024

typedef struct{
	Point center;
	f32 radius;
	Color color;
	f32 specular;
	f32 reflective;
}Sphere;

typedef struct{
	Sphere spheres[MAX_SPHERES];
	i32 sphere_count;
}Spheres;


inline Sphere
create_sphere_reflactive(Point center,f32 radius,Color color,f32 specular,f32 reflective){
	Sphere sphere;
	sphere.center = center;
	sphere.radius = radius;
	sphere.color = color;
	sphere.specular = specular;
	sphere.reflective = reflective;
	return sphere;
}

inline Sphere
create_sphere(Point center,f32 radius,Color color){
	Sphere sphere;
	sphere.center = center;
	sphere.radius = radius;
	sphere.color = color;
	sphere.specular = -1.0f;
	sphere.reflective = 0.0f;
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


inline b32
calculate_discriminant(Point origin,vec3 normal_ray_dir,Sphere sphere,f32* t1,f32* t2){
	b32 is_point_on_sphere = FALSE;
	vec3 oc = sub_vec3(origin,sphere.center);

	f32 a = dot_vec3(normal_ray_dir,normal_ray_dir);
	f32 b = 2*dot_vec3(oc,normal_ray_dir);
	f32 c = dot_vec3(oc,oc) - sphere.radius*sphere.radius;

	f32 discriminant = b*b - 4*a*c;
	if(discriminant >= 0){
		is_point_on_sphere = TRUE;
		discriminant = sqrt_f32(discriminant);
		*t1 = (-b-discriminant) / (2*a);
		*t2 = (-b+discriminant) / (2*a);
	}
	return is_point_on_sphere;
}

inline b32
closest_intersection(Point origin,vec3 normal_ray_dir,Interval rendering_distance,
		Spheres* world,f32* closest_t,Sphere* closest_sphere){
	b32 found_intersection = FALSE;

	for(i32 sphere_idx = 0; sphere_idx < world->sphere_count; sphere_idx++){
		f32 t1,t2;
		if(calculate_discriminant(origin,normal_ray_dir,
								  world->spheres[sphere_idx],&t1,&t2)){
			if(*closest_t > t1 && in_interval_range(rendering_distance,t1)){
				*closest_t = t1;
				*closest_sphere = world->spheres[sphere_idx];
				found_intersection = TRUE;
			}else if(*closest_t > t2 && in_interval_range(rendering_distance,t2)){
				*closest_t = t2;
				*closest_sphere = world->spheres[sphere_idx];
				found_intersection = TRUE;
			}
		}

	}
	return found_intersection;
}

internal f32
compute_lighting(Point p, vec3 normal,vec3 v, f32 specular,Spheres* world,Lights* world_lights){
	f32 intensity = 0.0f;
	for(i32 light_index = 0; light_index < world_lights->count_light; light_index++){

		Light curr_light = world_lights->lights[light_index];
		vec3 light_dir = {0};
		f32 t_max = 0.0f;

		if(curr_light.type == LIGHT_TYPE_AMBIENT){
			intensity += curr_light.intensity;
		}else{
			if(curr_light.type == LIGHT_TYPE_POINT){
				light_dir = sub_vec3(curr_light.position,p);
				t_max = 1.0f;
			}else{
				light_dir = curr_light.direction;
				t_max = INFINITY;
			}
		}
#if 1
		// Shadow check
		Interval shadow_dist = create_interval(0.001f,t_max);
		Sphere shadow_sphere = {0};
		f32 shadow_t = INFINITY;
		if(closest_intersection(p,light_dir,shadow_dist
					,world,&shadow_t,&shadow_sphere)) continue;
#else 
		world;
#endif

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

inline vec3
reflect_ray(vec3 r, vec3 n){
	return sub_vec3(scale_vec3(n,2*dot_vec3(n,r)) ,r);
}


internal Color
trace_ray(Point origin,vec3 dir,Interval intvl,Spheres* world,Lights* world_lights,i32 recursion_depth){
	f32 min_t = INFINITY;
	Sphere closest_sphere = {0};
	vec3 normal_ray_dir = normalize_vec3(dir);

	if(!closest_intersection(origin,normal_ray_dir,intvl
							,world,&min_t,&closest_sphere)){
		return (Color){0,0,0};//{1.0f,1.0f,0.85f};
	}


	Point p = add_vec3(origin,scale_vec3(normal_ray_dir,min_t));
	vec3 n  = sub_vec3(p,closest_sphere.center);
	n = normalize_vec3(n);

	f32 intensity = compute_lighting(p,n,scale_vec3(normal_ray_dir,-1.0f)
						  ,closest_sphere.specular,world,world_lights);

	Color local_color = scale_vec3(closest_sphere.color,intensity);

	// If we hit the recursion limit or the object is not reflective, we're done
	f32 r = closest_sphere.reflective;
	if(recursion_depth <= 0 || r <= 0.0f){
		return local_color;
	}
	// Compute the reflected color
	vec3 reflected_ray = reflect_ray(scale_vec3(normal_ray_dir,-1.0f),n);
	Interval rendring_dist_of_reflection = create_interval(0.001f,INFINITY);
	Point reflection_origin = add_vec3(p,scale_vec3(n,0.001f));

	Color reflected_color = trace_ray(reflection_origin,reflected_ray,rendring_dist_of_reflection
									  ,world,world_lights,recursion_depth-1);

	return add_vec3(scale_vec3(local_color,(1.0f - r)),scale_vec3(reflected_color,r));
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
												,(Color){1.0f,0.0f,0.0f},500.0f,0.2f);
	add_sphere(&world,sphere_one);
	Sphere sphere_two = create_sphere_reflactive((Point){2,0,4.0f},1.0f
												,(Color){0.0f,0.0f,1.0f},500.0f,0.3f);
	add_sphere(&world,sphere_two);
	Sphere sphere_three = create_sphere_reflactive((Point){-2.0f,0,4.0f},1.0f
												 ,(Color){0.0f,1.0f,0.0f},10.0f,0.4f);
	add_sphere(&world,sphere_three);
	Sphere sphere_four = create_sphere_reflactive((Point){0,-5001.0f,0},5000.0f
												,(Color){1.0f,1.0f,0},1000.0f,0.5f);
	add_sphere(&world,sphere_four);

	
	for(i32 canvas_y = -(canvas->height/2); canvas_y < (canvas->height/2); canvas_y++){
		for(i32 canvas_x = -(canvas->width/2); canvas_x < (canvas->width/2); canvas_x++){

			f32 viewport_y = -canvas_to_viewport(canvas->height,viewport_height,canvas_y);
			f32 viewport_x = canvas_to_viewport(canvas->width,viewport_width,canvas_x);
			vec3 dir = {viewport_x,viewport_y,viewport_distance};

			Interval intvl = create_interval(1,INFINITY);
			Color color = trace_ray(camera,dir,intvl,&world,&world_lights,3);
			put_pixel(canvas,color,canvas_x,canvas_y);
		}
	}
}


