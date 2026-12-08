#include "arena.h"
#include "string8.h"

int main(void)
{
    Window window = platform_window_create("Hellope!", 500, 500);
        
    while(!platform_window_should_quit(&window))
    {
        platform_window_poll_events(&window);
    }

}