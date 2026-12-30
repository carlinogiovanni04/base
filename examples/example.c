#include "arena.h"
#include "renderer.h"
#include "input.h"

int main(void)
{
    Arena *arena = arena_create(GB(1));
    Window *window = renderer_window_create(arena, "Hellope!", 3440, 1440);

    f32 font_size = 16.0f;
    
    renderer_init(window); 
        
    const wchar_t *current_font = L"Arial";
    f32 applied_font_size = font_size;
    renderer_font_switch(window, current_font, font_size);

    
    
    while (!renderer_window_should_quit(window)) {
        renderer_window_poll_events(window);

        if (input_key_down(window->input->keyboard, SCANCODE_ESCAPE)) {
            break;
        }

        b32 ctrl_held =
            input_key_down(window->input->keyboard, SCANCODE_LCTRL) ||
            input_key_down(window->input->keyboard, SCANCODE_RCTRL);

        b32 zoom_in =
            (ctrl_held && input_key_down(window->input->keyboard, SCANCODE_EQUALS)) ||
            input_key_down(window->input->keyboard, SCANCODE_KP_PLUS);

        b32 zoom_out =
            (ctrl_held && input_key_down(window->input->keyboard, SCANCODE_MINUS)) ||
            input_key_down(window->input->keyboard, SCANCODE_KP_MINUS);

        if (zoom_in)  font_size += 0.1f;
        if (zoom_out) font_size -= 0.1f;

        if (font_size < 6.0f)   font_size = 6.0f;
        if (font_size > 128.0f) font_size = 128.0f;

        const wchar_t *next_font = current_font;
        if (input_key_down(window->input->keyboard, SCANCODE_F1))      next_font = L"Arial";
        else if (input_key_down(window->input->keyboard, SCANCODE_F2)) next_font = L"Calibri";
        else if (input_key_down(window->input->keyboard, SCANCODE_F3)) next_font = L"Candara";

        if(input_key_down(window->input->keyboard, SCANCODE_F11))       renderer_window_set_visibility(window, WINDOW_VISIBILITY_FULLSCREEN);
        else if (input_key_down(window->input->keyboard, SCANCODE_F10)) renderer_window_set_visibility(window, WINDOW_VISIBILITY_MAXIMIZED);
        else if (input_key_down(window->input->keyboard, SCANCODE_F9)) renderer_window_set_visibility(window, WINDOW_VISIBILITY_MINIMIZED);
        else if (input_key_down(window->input->keyboard, SCANCODE_F8)) renderer_window_set_visibility(window, WINDOW_VISIBILITY_HIDDEN);
        else if (input_key_down(window->input->keyboard, SCANCODE_F7)) renderer_window_set_visibility(window, WINDOW_VISIBILITY_SHOWN);
        
        if (next_font != current_font || font_size != applied_font_size) {
            current_font = next_font;
            applied_font_size = font_size;
            renderer_font_switch(window, current_font, font_size);
        }

        renderer_draw_begin(window, (Color){ 0.10f, 0.11f, 0.14f, 1.0f });
        renderer_draw_rectangle(window, 40.0f, 40.0f, 280.0f, 64.0f, 8.0f, (Color){ 0.20f, 0.45f, 0.85f, 1.0f }, true);
        renderer_draw_text_aligned(window, "Click Me", 40.0f, 40.0f, 280.0f, 64.0f, (Color){ 1.0f, 1.0f, 1.0f, 1.0f }, TEXT_ALIGN_CENTER);
        renderer_draw_text(window, "Press ESC to quit", 40.0f, 124.0f, 300.0f, 32.0f, (Color){ 0.70f, 0.72f, 0.78f, 1.0f });

        // renderer_draw_circle(window, 100, 100, 100.0f, (Color){ 0.20f, 0.45f, 0.85f, 1.0f }, true);

        renderer_draw_end(window);
    }

    
    memory_dump();
    
    arena_destroy(arena);
    

    return 0;    

}
