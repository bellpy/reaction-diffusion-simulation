#pragma once
#include <GL/glew.h>

struct Params {
    float F = 0.0367f; // feed rate
    float k = 0.0649f; // kill rate
    float Du = 1.0f;
    float Dv = 0.5f;
    float dt = 1.0f;
};

// Brush position in [0,1]^2 (origin bottom-left)
struct Brush {
    float x = 0.0f, y = 0.0f, radius = 0.0f;
};

// Gray-Scott reaction-diffusion running entirely on the GPU. Two float
// textures are ping-ponged: each step reads one and renders into the other.
class Simulation {
public:
    explicit Simulation(int size);
    ~Simulation();
    Simulation(const Simulation&) = delete;
    Simulation& operator=(const Simulation&) = delete;

    void reset();                                // fresh random seeds
    void step(int count, const Brush& brush);    // advance the simulation
    void paint(const Brush& brush);              // brush only, time frozen
    void draw(int x, int y, int side) const;     // render to a square viewport

    Params params;
    int size() const { return size_; }

private:
    void pass(const Brush& brush, float dt);
    GLuint compile(GLenum type, const char* src) const;
    GLuint link(const char* fragSrc) const;

    int size_;
    GLuint tex_[2]{}, fbo_[2]{};
    int src_ = 0;                                // texture currently holding state
    GLuint vao_ = 0, stepProg_ = 0, drawProg_ = 0;
    GLint uTexel_, uF_, uK_, uDu_, uDv_, uDt_, uBrush_;
};
