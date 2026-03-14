#ifndef INTERVAL_H
#define INTERVAL_H
typedef struct{
	f32 min_value;
	f32 max_value;
}Interval;

inline Interval
create_interval(f32 min, f32 max){
	return (Interval) { min, max};
}

inline b32
in_interval_range(Interval intvl,f32 value){
	b32 result = FALSE;
	if(value >= intvl.min_value && value <= intvl.max_value) result = TRUE;
	return result;
}

inline f32
clamp_interval(Interval intvl,f32 value){
	f32 result = value;
	if(value < intvl.min_value) result = intvl.min_value;
	if(value > intvl.max_value) result = intvl.max_value;
	return result;
}
#endif

