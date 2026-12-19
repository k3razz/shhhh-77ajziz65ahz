#include <GLFW/glfw3.h>
#include <algorithm>
#include <cmath>
#include <iostream>

namespace {
constexpr float kPi = 3.14159265358979323846f;
constexpr float kWalkSpeed = 5.0f;
constexpr float kSlowSpeed = 2.0f;
constexpr float kJumpSpeed = 6.0f;
constexpr float kGravity = 18.0f;
constexpr float kStandingHeight = 1.8f;
constexpr float kMouseSensitivity = 0.10f;

struct Player {
    float x = 0.0f, y = 0.0f, z = 4.0f;
    float verticalVelocity = 0.0f;
    float height = kStandingHeight;
    bool grounded = true;
};

float gYaw = 0.0f;
float gPitch = 0.0f;
bool gCaptured = true;
bool gFirstMouse = true;
double gLastMouseX = 0.0, gLastMouseY = 0.0;

void setMouseCapture(GLFWwindow* window, bool captured) {
    gCaptured = captured;
    gFirstMouse = true;
    glfwSetInputMode(window, GLFW_CURSOR,
                     captured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
}

void mouseCallback(GLFWwindow*, double x, double y) {
    if (!gCaptured) return;
    if (gFirstMouse) {
        gLastMouseX = x;
        gLastMouseY = y;
        gFirstMouse = false;
        return;
    }
    const double dx = x - gLastMouseX;
    const double dy = y - gLastMouseY;
    gLastMouseX = x;
    gLastMouseY = y;
    gYaw += static_cast<float>(dx) * kMouseSensitivity;
    gPitch -= static_cast<float>(dy) * kMouseSensitivity;
    gPitch = std::clamp(gPitch, -89.0f, 89.0f);
}

void keyCallback(GLFWwindow* window, int key, int, int action, int) {
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
        if (gCaptured) setMouseCapture(window, false);
        else glfwSetWindowShouldClose(window, GLFW_TRUE);
    }
    if (key == GLFW_KEY_ENTER && action == GLFW_PRESS && !gCaptured)
        setMouseCapture(window, true);
}

void setPerspective(float fov, float aspect, float nearPlane, float farPlane) {
    const float top = nearPlane * std::tan(fov * kPi / 360.0f);
    const float right = top * aspect;
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glFrustum(-right, right, -top, top, nearPlane, farPlane);
    glMatrixMode(GL_MODELVIEW);
}

void drawPlatform() {
    constexpr float extent = 100.0f;
    glColor3f(0.24f, 0.27f, 0.30f);
    glBegin(GL_QUADS);
    glVertex3f(-extent, 0.0f, -extent);
    glVertex3f(-extent, 0.0f, extent);
    glVertex3f(extent, 0.0f, extent);
    glVertex3f(extent, 0.0f, -extent);
    glEnd();

    glLineWidth(1.0f);
    glColor3f(0.34f, 0.37f, 0.40f);
    glBegin(GL_LINES);
    for (int i = -100; i <= 100; i += 2) {
        const float p = static_cast<float>(i);
        glVertex3f(p, 0.006f, -extent); glVertex3f(p, 0.006f, extent);
        glVertex3f(-extent, 0.006f, p); glVertex3f(extent, 0.006f, p);
    }
    glEnd();
}

void drawCrosshair(int width, int height) {
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0.0, static_cast<double>(width), static_cast<double>(height), 0.0, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);
    glColor3f(0.95f, 0.95f, 0.95f);
    glLineWidth(2.0f);
    const float cx = static_cast<float>(width) * 0.5f;
    const float cy = static_cast<float>(height) * 0.5f;
    glBegin(GL_LINES);
    glVertex2f(cx - 7.0f, cy); glVertex2f(cx + 7.0f, cy);
    glVertex2f(cx, cy - 7.0f); glVertex2f(cx, cy + 7.0f);
    glEnd();
    glEnable(GL_DEPTH_TEST);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

void updatePlayer(GLFWwindow* window, Player& player, float dt, bool& spaceWasDown) {
    const bool crouching = glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS ||
                           glfwGetKey(window, GLFW_KEY_RIGHT_CONTROL) == GLFW_PRESS;
    const float targetHeight = crouching ? kStandingHeight * 0.5f : kStandingHeight;
    player.height += (targetHeight - player.height) * std::min(1.0f, dt * 12.0f);

    const float yaw = gYaw * kPi / 180.0f;
    const float forwardX = std::sin(yaw), forwardZ = -std::cos(yaw);
    const float rightX = std::cos(yaw), rightZ = std::sin(yaw);
    float moveX = 0.0f, moveZ = 0.0f;
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) { moveX += forwardX; moveZ += forwardZ; }
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) { moveX -= forwardX; moveZ -= forwardZ; }
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) { moveX += rightX; moveZ += rightZ; }
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) { moveX -= rightX; moveZ -= rightZ; }

    const float length = std::sqrt(moveX * moveX + moveZ * moveZ);
    if (length > 0.0f) {
        moveX /= length; moveZ /= length;
        const bool slow = glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS ||
                          glfwGetKey(window, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS;
        const float speed = slow ? kSlowSpeed : kWalkSpeed;
        player.x += moveX * speed * dt;
        player.z += moveZ * speed * dt;
    }

    const bool spaceDown = glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;
    if (spaceDown && !spaceWasDown && player.grounded) {
        player.verticalVelocity = kJumpSpeed;
        player.grounded = false;
    }
    spaceWasDown = spaceDown;

    player.verticalVelocity -= kGravity * dt;
    player.y += player.verticalVelocity * dt;
    if (player.y <= 0.0f) {
        player.y = 0.0f;
        player.verticalVelocity = 0.0f;
        player.grounded = true;
    }
}
} // namespace

int main() {
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW.\n";
        return 1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    GLFWwindow* window = glfwCreateWindow(1280, 720, "FPS Engine - Movement Prototype", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create an OpenGL window.\n";
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    glfwSetCursorPosCallback(window, mouseCallback);
    glfwSetKeyCallback(window, keyCallback);
    setMouseCapture(window, true);
    glEnable(GL_DEPTH_TEST);
    glClearColor(0.48f, 0.67f, 0.82f, 1.0f);

    Player player;
    bool spaceWasDown = false;
    double previousTime = glfwGetTime();
    while (!glfwWindowShouldClose(window)) {
        const double now = glfwGetTime();
        const float dt = std::min(static_cast<float>(now - previousTime), 0.05f);
        previousTime = now;
        glfwPollEvents();
        if (gCaptured) updatePlayer(window, player, dt, spaceWasDown);

        int width = 0, height = 0;
        glfwGetFramebufferSize(window, &width, &height);
        if (height == 0) height = 1;
        glViewport(0, 0, width, height);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        setPerspective(75.0f, static_cast<float>(width) / static_cast<float>(height), 0.05f, 300.0f);
        glLoadIdentity();
        glRotatef(-gPitch, 1.0f, 0.0f, 0.0f);
        glRotatef(-gYaw, 0.0f, 1.0f, 0.0f);
        const float eyeHeight = player.y + player.height * 0.88f;
        glTranslatef(-player.x, -eyeHeight, -player.z);
        drawPlatform();
        drawCrosshair(width, height);
        glfwSwapBuffers(window);
    }

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
