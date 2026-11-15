#include "window.h"

#include <iostream>

bool window::initialize(const char* name, int width, int height) {
    win_width = width;
    win_height = height;

    // Init SDL window
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::cerr << "SDL init failed: " << SDL_GetError() << std::endl;
        return false;
    }

    // Set SDL GL attributes
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);

    // Create SDL window
    sdl_window = SDL_CreateWindow(
        name,
        width,
        height,
        SDL_WINDOW_OPENGL
    );

    gl_context = SDL_GL_CreateContext(sdl_window);

    // Disable VSYNC
    SDL_GL_SetSwapInterval(0);

    // Set GLAD
    if (!gladLoadGLLoader((GLADloadproc)SDL_GL_GetProcAddress)) {
        std::cerr << "Failed to initialize GLAD" << std::endl;
        return false;
    }

    GLenum err = gl_initialize();

    if (err != GL_NO_ERROR) {
        printf("Error occured during OpenGL initialization: 0x%x\n", err);
        return false;
    }

    return true;
}

static const char* vertexShaderSource = R"(
#version 410 core
layout (location = 0) in vec2 aPos;
layout (location = 1) in vec2 aTexCoord;

out vec2 TexCoord;

void main() {
    gl_Position = vec4(aPos, 0.0, 1.0);
    TexCoord = aTexCoord;
}
)";


static const char* fragmentShaderSource = R"(
#version 410 core
in vec2 TexCoord;
out vec4 FragColor;

uniform sampler2D screenTexture;

void main() {
    FragColor = texture(screenTexture, TexCoord);
}
)";

static float quad_vertices[] = {
    // Positions (x, y)   // Texture Coords (u, v)
    // First triangle (Top-Left, Bottom-Left, Bottom-Right)
    -1.0f,  1.0f,         0.0f, 0.0f,   // Top-Left
    -1.0f, -1.0f,         0.0f, 1.0f,   // Bottom-Left
     1.0f, -1.0f,         1.0f, 1.0f,   // Bottom-Right

    // Second triangle (Top-Left, Bottom-Right, Top-Right)
    -1.0f,  1.0f,         0.0f, 0.0f,   // Top-Left
     1.0f, -1.0f,         1.0f, 1.0f,   // Bottom-Right
     1.0f,  1.0f,         1.0f, 0.0f    // Top-Right
};

GLenum window::gl_initialize() {
    // Setting up vao/vbo
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);

    glBindVertexArray(vao);

    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quad_vertices), quad_vertices, GL_STATIC_DRAW);

    // Setting up attributes
    
    // aPos
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(GLfloat), (void*) 0);
    glEnableVertexAttribArray(0);

    // aTexCoord
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(GLfloat), (void *) (2 * sizeof(GLfloat)));
    glEnableVertexAttribArray(1);

    // Shader compilation / program creation
    GLuint vShader = compile_shader(GL_VERTEX_SHADER, vertexShaderSource);
    GLuint fShader = compile_shader(GL_FRAGMENT_SHADER, fragmentShaderSource);

    prog = link_program(vShader, fShader);

    glDeleteShader(vShader);
    glDeleteShader(fShader);

    // Texture setup
    glGenTextures(1, &texture_id);
    glBindTexture(GL_TEXTURE_2D, texture_id);

    // What exactly does this part does?
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    // By default, uniform sampler2D reads from texture unit 1
    // if there is only one texture no need to set the uniform up.

    // Allocate texture, all zeros
    std::vector<uint8_t> buf(win_width * win_height * 4, 0);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, win_width, win_height, 0, 
            GL_RGBA, GL_UNSIGNED_BYTE, buf.data());

    return glGetError();
}

GLuint window::compile_shader(GLenum shader_type, const char *source) {
    GLuint shader = glCreateShader(shader_type);

    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char log[512];
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        std::cerr << "Vertex Shader compilation failed: " << log << std::endl;

        glDeleteShader(shader);
        return 0;
    }

    return shader;
}

GLuint window::link_program(GLuint vShader, GLuint fShader) {
    GLuint prog = glCreateProgram();
    glAttachShader(prog, vShader);
    glAttachShader(prog, fShader);
    glLinkProgram(prog);

    GLint success;
    glGetProgramiv(prog, GL_LINK_STATUS, &success);
    if (!success) {
        char log[512];
        glGetProgramInfoLog(prog, sizeof(log), nullptr, log);
        std::cerr << "Link failed: " << log << std::endl;

        glDeleteProgram(prog);
        return 0;
    }

    return prog;
}

void window::poll_events() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_QUIT)
            should_close = true;
        if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE)
            should_close = true;
    }
}

void window::swap_buffers() {
    SDL_GL_SwapWindow(sdl_window);
}

void window::draw_buffer(std::vector<uint8_t> &buf) {
    glClear(GL_COLOR_BUFFER_BIT);

    // Send updated buffer
    glBindTexture(GL_TEXTURE_2D, texture_id);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, win_width, win_height, 
            GL_RGBA, GL_UNSIGNED_BYTE, buf.data());

    glUseProgram(prog);
    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
}

void window::draw_row(int row, std::vector<uint8_t> &buf) {
    glClear(GL_COLOR_BUFFER_BIT);

    // Send updated row
    glBindTexture(GL_TEXTURE_2D, texture_id);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, row, win_width, 1, GL_RGBA, 
            GL_UNSIGNED_BYTE, buf.data() + (row * win_width * 4));

    glUseProgram(prog);
    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
}

window::~window() {
    if (prog != 0)
        glDeleteProgram(prog);

    glDeleteTextures(1, &texture_id);

    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);

    SDL_GL_DestroyContext(gl_context);
    SDL_DestroyWindow(sdl_window);
    SDL_Quit();
}
