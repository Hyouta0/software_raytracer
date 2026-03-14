#ifndef VEC3_H
#define VEC3_H

#include "defines.h"

typedef union vec3_u{
	f32 e[3];
	struct{
		union{
			f32 x,r,s,u;
		};
		union{
			f32 y,g,t,v;
		};
		union{
			f32 z,b,p,w;
		};
	};
}vec3;

typedef vec3 point3;

inline vec3
add_vec3(vec3 vector_0, vec3 vector_1){
	vec3 result = {0};
	result.x = vector_0.x + vector_1.x;
	result.y = vector_0.y + vector_1.y;
	result.z = vector_0.z + vector_1.z;
	return result;
}

inline vec3
sub_vec3(vec3 vector_0, vec3 vector_1){
	vec3 result = {0};
	result.x = vector_0.x - vector_1.x;
	result.y = vector_0.y - vector_1.y;
	result.z = vector_0.z - vector_1.z;
	return result;
}

inline vec3
scale_vec3(vec3 vector_0,f32 value){
	vec3 result = {0};
	result.x = vector_0.x * value;
	result.y = vector_0.y * value;
	result.z = vector_0.z * value;
	return result;
}

inline vec3
mul_vec3(vec3 vector_0, vec3 vector_1){
	vec3 result = {0};
	result.x = vector_0.x * vector_1.x;
	result.y = vector_0.y * vector_1.y;
	result.z = vector_0.z * vector_1.z;
	return result;
}

inline vec3
cross_vec3(vec3 vector_0, vec3 vector_1){
	vec3 result = {0};
	result.x = vector_0.e[1] * vector_1.e[2] - vector_0.e[2] * vector_1.e[1];
	result.y = vector_0.e[2] * vector_1.e[0] - vector_0.e[0] * vector_1.e[2];
	result.z = vector_0.e[0] * vector_1.e[1] - vector_0.e[1] * vector_1.e[0];
	return result;
}

inline f32
dot_vec3(vec3 vector_0, vec3 vector_1){
	f32 result = 0.0f;
	result = vector_0.x * vector_1.x +
			 vector_0.y * vector_1.y +
			 vector_0.z * vector_1.z;
	return result;
}

inline f32 
length_squared_vec3(vec3 vector_0){
	f32 result = 0.0f;
	result += vector_0.x * vector_0.x;
	result += vector_0.y * vector_0.y;
	result += vector_0.z * vector_0.z;
	return result;
}


#include <math.h>

// TODO: This should be in intrisic.h file
#define sqrt_f32 sqrtf

inline b32
near_zero(vec3 vector_0){
	f32 s = 1e-8f;
	return (fabs(vector_0.x) < s) 
			&& (fabs(vector_0.y) < s) 
			&& (fabs(vector_0.z) < s);
}

inline f32 
length_vec3(vec3 vector_0){
	f32 result = 0.0f;
	result = sqrt_f32(length_squared_vec3(vector_0));
	return result;
}

inline vec3
unit_vector_vec3(vec3 vector_0){
	vec3 result = {0};
	result = scale_vec3(vector_0,
						1.0f/length_vec3(vector_0));
	return result;
}

inline vec3 
normalize_vec3(vec3 vector_0){
	vec3 result = {0};
	result = scale_vec3(vector_0,1.0f/length_vec3(vector_0));
	return result;
}
#endif
