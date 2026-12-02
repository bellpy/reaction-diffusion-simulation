#include "Simulation.hpp"

#include <cstdio>
#include <cstdlib>
#include <random>
#include <vector>

#include "shaders.hpp"

namespace {
[[noreturn]] void fail(const char* msg) {
    std::fprintf(stderr, "%s\n", msg);
    std::exit(EXIT_FAILURE);
}
}  // namespace

GLuint Simulation::compile(GLenum type, const char* src) const {
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    GLint ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[2048];
        glGetShaderInfoLog(s, sizeof log, nullptr, log);
        std::fprintf(stderr, "Shader compile error:\n%s\n", log);
        std::exit(EXIT_FAILURE);
    }
    return s;
}

GLuint Simulation::link(const char* fragSrc) const {
    GLuint vs = compile(GL_VERTEX_SHADER, shaders::vertex);
    GLuint fs = compile(GL_FRAGMENT_SHADER, fragSrc);
    GLuint p = glCreateProgram();
    glAttachShader(p, vs);
    glAttachShader(p, fs);
    glLinkProgram(p);
    GLint ok = 0;
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[2048];
        glGetProgramInfoLog(p, sizeof log, nullptr, log);
        std::fprintf(stderr, "Program link error:\n%s\n", log);
        std::exit(EXIT_FAILURE);
    }
    glDeleteShader(vs);
    glDeleteShader(fs);
    return p;
}

Simulation::Simulation(int size) : size_(size) {
    stepProg_ = link(shaders::step);
    drawProg_ = link(shaders::display);
    uTexel_ = glGetUniformLocation(stepProg_, "uTexel");
    uF_ = glGetUniformLocation(stepProg_, "uF");
    uK_ = glGetUniformLocation(stepProg_, "uK");
    uDu_ = glGetUniformLocation(stepProg_, "uDu");
    uDv_ = glGetUniformLocation(stepProg_, "uDv");
    uDt_ = glGetUniformLocation(stepProg_, "uDt");
    uBrush_ = glGetUniformLocation(stepProg_, "uBrush");

    glGenVertexArrays(1, &vao_);  // core profile needs a VAO
    glGenTextures(2, tex_);
    glGenFramebuffers(2, fbo_);
    for (int i = 0; i < 2; ++i) {
        glBindTexture(GL_TEXTURE_2D, tex_[i]);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, size_, size_, 0, GL_RGBA, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glBindFramebuffer(GL_FRAMEBUFFER, fbo_[i]);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex_[i], 0);
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
            fail("Framebuffer is incomplete (float render targets unsupported?)");
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    reset();
}

Simulation::~Simulation() {
    glDeleteTextures(2, tex_);
    glDeleteFramebuffers(2, fbo_);
    glDeleteVertexArrays(1, &vao_);
    glDeleteProgram(stepProg_);
    glDeleteProgram(drawProg_);
}

void Simulation::reset() {
    // Builds the initial state on the CPU (U = 1, V = 0 plus a few seeded discs).
    std::vector<float> data(static_cast<size_t>(size_) * size_ * 4);
    for (size_t i = 0; i < data.size(); i += 4) {
        data[i] = 1.0f; data[i + 1] = 0.0f; data[i + 2] = 0.0f; data[i + 3] = 1.0f;
    }
    std::mt19937 rng{std::random_device{}()};
    std::uniform_int_distribution<int> pos(0, size_ - 1);
    std::uniform_real_distribution<float> jitter(0.0f, 0.05f);

    auto seed = [&](int cx, int cy, int r) {
        for (int dy = -r; dy <= r; ++dy)
            for (int dx = -r; dx <= r; ++dx) {
                if (dx * dx + dy * dy > r * r) continue;
                int x = (cx + dx + size_) % size_, y = (cy + dy + size_) % size_;
                float* px = &data[(static_cast<size_t>(y) * size_ + x) * 4];
                px[0] = 0.5f;
                px[1] = 0.25f + jitter(rng);
            }
    };
    for (int n = 0; n < 6; ++n) seed(pos(rng), pos(rng), size_ / 32);
    seed(size_ / 2, size_ / 2, size_ / 24);

    for (int i = 0; i < 2; ++i) {
        glBindTexture(GL_TEXTURE_2D, tex_[i]);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, size_, size_, GL_RGBA, GL_FLOAT, data.data());
    }
    src_ = 0;
}

void Simulation::pass(const Brush& brush, float dt) {
    int dst = 1 - src_;
    glBindFramebuffer(GL_FRAMEBUFFER, fbo_[dst]);
    glViewport(0, 0, size_, size_);
    glUseProgram(stepProg_);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, tex_[src_]);
    glUniform2f(uTexel_, 1.0f / size_, 1.0f / size_);
    glUniform1f(uF_, params.F);
    glUniform1f(uK_, params.k);
    glUniform1f(uDu_, params.Du);
    glUniform1f(uDv_, params.Dv);
    glUniform1f(uDt_, dt);
    glUniform3f(uBrush_, brush.x, brush.y, brush.radius);
    glBindVertexArray(vao_);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    src_ = dst;
}

void Simulation::step(int count, const Brush& brush) {
    for (int i = 0; i < count; ++i) pass(brush, params.dt);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Simulation::paint(const Brush& brush) {
    pass(brush, 0.0f);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Simulation::draw(int x, int y, int side) const {
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(x, y, side, side);
    glUseProgram(drawProg_);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, tex_[src_]);
    glBindVertexArray(vao_);
    glDrawArrays(GL_TRIANGLES, 0, 3);
}
