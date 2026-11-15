#pragma once

#include "glad/glad.h"
#include <SDL3/SDL.h>
#include <vector>

class window {
public:
    bool initialize(const char* name, int width, int height);

    // Sets should_close = true if window is closed or esc key is pressed
    void poll_events();

    void swap_buffers();

    void draw();

    void update_buffer(std::vector<uint8_t>& buf);
    void update_row(int row, std::vector<uint8_t>& buf);
    
    ~window();

    SDL_Window* sdl_window;
    SDL_GLContext gl_context;
    bool should_close = false;
private:
    GLuint texture_id;
    GLuint prog;
    GLuint vao, vbo;

    int win_width, win_height;

    GLenum gl_initialize();

    GLuint compile_shader(GLenum shader_type, const char* source);
    GLuint link_program(GLuint vShader, GLuint fShader);
};
