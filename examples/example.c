#include "base_string.h"

#include <stdio.h>

int main(void)
{
	String example = string_create("Hello, World\n");
	printf("Created string of size %I64d - Contents = %s", example.length, example.data);
}
