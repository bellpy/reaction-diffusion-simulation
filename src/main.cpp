#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>

#include "Simulation.hpp"

namespace {

struct Preset { const char* name; float F, k; };
constexpr Preset kPresets[] = {
    {"mitosis", 0.0367f, 0.0649f}, {"coral", 0.0545f, 0.062f}, {"worms", 0.029f, 0.057f},
    {"maze", 0.078f, 0.061f},      {"waves", 0.026f, 0.051f},
};

struct App {
    Simulation* sim = nullptr;
    bool paused = false;
    int stepsPerFrame = 10;
    float brushRadius = 0.012f;
    int preset = 0;
};

void selectPreset(App& a, int i) {
    a.preset = i;
    a.sim->params.F = kPresets[i].F;
    a.sim->params.k = kPresets[i].k;
    a.sim->reset();
}

void onKey(GLFWwindow* w, int key, int, int action, int) {
    auto& a = *static_cast<App*>(glfwGetWindowUserPointer(w));
    if (action == GLFW_RELEASE) return;
    if (key == GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(w, GLFW_TRUE);
    else if (key == GLFW_KEY_SPACE && action == GLFW_PRESS) a.paused = !a.paused;
    else if (key == GLFW_KEY_R && action == GLFW_PRESS) a.sim->reset();
    else if (key >= GLFW_KEY_1 && key <= GLFW_KEY_5 && action == GLFW_PRESS) selectPreset(a, key - GLFW_KEY_1);
    else if (key == GLFW_KEY_UP) a.stepsPerFrame = std::min(a.stepsPerFrame + 1, 100);
    else if (key == GLFW_KEY_DOWN) a.stepsPerFrame = std::max(a.stepsPerFrame - 1, 1);
}

void onScroll(GLFWwindow* w, double, double dy) {
    auto& a = *static_cast<App*>(glfwGetWindowUserPointer(w));
    a.brushRadius = std::clamp(a.brushRadius * (dy > 0 ? 1.15f : 1.0f / 1.15f), 0.003f, 0.15f);
}

bool cursorToBrush(GLFWwindow* w, float radius, Brush& out) {
    double cx, cy;
    int ww, wh;
    glfwGetCursorPos(w, &cx, &cy);
    glfwGetWindowSize(w, &ww, &wh);
    double side = std::min(ww, wh);
    double u = (cx - (ww - side) / 2.0) / side;
    double v = 1.0 - (cy - (wh - side) / 2.0) / side;
    if (u < 0 || u > 1 || v < 0 || v > 1) return false;
    out = {static_cast<float>(u), static_cast<float>(v), radius};
    return true;
}

}

int main(int argc, char** argv) {
    int gridSize = argc > 1 ? std::atoi(argv[1]) : 512;
    if (gridSize < 64 || gridSize > 4096) gridSize = 512;

    if (!glfwInit()) { std::fprintf(stderr, "Failed to initialise GLFW\n"); return EXIT_FAILURE; }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* win = glfwCreateWindow(800, 800, "Reaction-diffusion", nullptr, nullptr);
    if (!win) { std::fprintf(stderr, "Failed to create window (OpenGL 3.3 needed)\n"); glfwTerminate(); return EXIT_FAILURE; }
    glfwMakeContextCurrent(win);
    glfwSwapInterval(1);

    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) { std::fprintf(stderr, "Failed to initialise GLEW\n"); return EXIT_FAILURE; }

    {
        Simulation sim(gridSize);
        App app;
        app.sim = &sim;
        selectPreset(app, 0);
        glfwSetWindowUserPointer(win, &app);
        glfwSetKeyCallback(win, onKey);
        glfwSetScrollCallback(win, onScroll);

        double lastTitle = glfwGetTime();
        int frames = 0;

        while (!glfwWindowShouldClose(win)) {
            glfwPollEvents();

            Brush brush;
            bool painting = glfwGetMouseButton(win, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS &&
                            cursorToBrush(win, app.brushRadius, brush);

            if (!app.paused) sim.step(app.stepsPerFrame, painting ? brush : Brush{});
            else if (painting) sim.paint(brush);

            int fbw, fbh;
            glfwGetFramebufferSize(win, &fbw, &fbh);
            int side = std::min(fbw, fbh);
            glViewport(0, 0, fbw, fbh);
            glClearColor(0.07f, 0.09f, 0.12f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);
            sim.draw((fbw - side) / 2, (fbh - side) / 2, side);
            glfwSwapBuffers(win);

            ++frames;
            double now = glfwGetTime();
            if (now - lastTitle >= 0.5) {
                char title[160];
                std::snprintf(title, sizeof title,
                              "Reaction-diffusion | %s F=%.4f k=%.4f | %d steps/frame | %dx%d | %.0f fps%s",
                              kPresets[app.preset].name, sim.params.F, sim.params.k, app.stepsPerFrame,
                              sim.size(), sim.size(), frames / (now - lastTitle), app.paused ? " | paused" : "");
                glfwSetWindowTitle(win, title);
                lastTitle = now;
                frames = 0;
            }
        }
    }  
    
    // we destroy simulation here, while the GL context is still alive
    glfwDestroyWindow(win);
    glfwTerminate();
    return EXIT_SUCCESS;
}
