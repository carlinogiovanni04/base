#include "arena.h"
#include "string8.h"

int main(void)
{
    platform_window_create("Hellope!", 500, 500);
        
    b32 running = true;
    while(running)
    {
        platform_poll_events();
    }

}