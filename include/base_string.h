#ifndef BASE_STRING_H
#define BASE_STRING_H

#include "base_types.h"

typedef struct{
	u8  *data;
	u64 length;
} String;

HEADER_IMPLEMENTATION u64 c_string_length(const char* c_string)
{
	u64 i = 0;
	while(c_string[i] != '\0') ++i;
	return i;
}

HEADER_IMPLEMENTATION String string_create(char* c_string){
	return (String){
		.data   = (u8 *)c_string,
		.length = c_string_length(c_string)
	};
}


#endif 
