#include "arena.h"
#include "string8.h"
#include "renderer.h"
#include "input.h"

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    Arena *arena = arena_create(GB(1));
    Window *window = renderer_window_create(arena, "Hellope!", 3440, 1440);

    b32 resized = false;
    
    renderer_init(window); 
    while (!renderer_window_should_quit(window)) {
        
        renderer_window_poll_events(window);
        
        if(input_key_down(window->input->keyboard, VK_ESCAPE))  { PostQuitMessage(0); }
        
        renderer_draw_begin(window, (Color){ 0.10f, 0.11f, 0.14f, 1.0f });
    
        //renderer_draw_rectangle(window, 40.0f, 40.0f, 280.0f, 64.0f, 8.0f, (Color){ 0.20f, 0.45f, 0.85f, 1.0f });
        //renderer_draw_text(window, "Click Me", 56.0f, 58.0f, 248.0f, 32.0f, (Color){ 1.0f, 1.0f, 1.0f, 1.0f });
    
        renderer_draw_end(window);
    }
    

}