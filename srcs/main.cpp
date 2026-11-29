// Copyright [2026] yyamasak
// clang-format off
#include <glad/glad.h>
#include <GLFW/glfw3.h>
// clang-format on

#include <iostream>
#include <stdexcept>
#include <string>

#include "custom/Camera.hpp"
#include "custom/Logger.hpp"
#include "custom/Matrix.hpp"
#include "custom/Mesh.hpp"
#include "custom/MotionMode.hpp"
#include "custom/Shader.hpp"
#include "custom/Texture.hpp"
#include "custom/Transform.hpp"
#include "custom/Vec.hpp"
#include "custom/WaveFrontObjectLoader.hpp"

void framebufferSizeCallback(GLFWwindow* window, int width, int height);
void mouseCallback(GLFWwindow* window, double xpos, double ypos);
void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
void scrollCallback(GLFWwindow* window, double xoffset, double yoffset);
void keyCallback(GLFWwindow* window, int key, int scancode, int action,
                 int mods);
void processInput(GLFWwindow* window, float deltaTime);
void processCameraInput(GLFWwindow* window, float deltaTime);
void printHelp();
void processObjectInput(GLFWwindow* window, float deltaTime);

const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;
const int MODEL_TEXTURE_UNIT = 0;

void initialize() {
#ifdef __APPLE__
  glfwInitHint(GLFW_COCOA_CHDIR_RESOURCES, GLFW_FALSE);
#endif
  if (!glfwInit()) throw std::runtime_error("Failed to initialize GLFW");
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
  glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif
}

struct AppContext {
  Camera* camera;
  Transform* transform;
  bool isCameraLocked = false;
  bool firstMouse = true;
  bool textureMode = false;
  bool autoRotate = true;
  float aspect = static_cast<float>(SCR_WIDTH) / static_cast<float>(SCR_HEIGHT);
  MotionMode::MotionModeValue motionMode = MotionMode::Camera;
};

void resetMouseTracking(AppContext* ctx) { ctx->firstMouse = true; }

int main(int ac, char** av) {
  GLFWwindow* window = nullptr;

  try {
    if (ac > 2) throw std::runtime_error("usage: ./scop [path/to/model.obj]");
    std::string objPath = "resources/42.obj";
    if (ac > 1) objPath = av[1];
    ObjData obj = WaveFrontObjectLoader::load(objPath);

    initialize();
    window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "scop", NULL, NULL);
    if (window == NULL) {
      throw std::runtime_error("Failed to create GLFW window");
    }

    glfwMakeContextCurrent(window);
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
      throw std::runtime_error("Failed to initialize GLAD");
    }
    glEnable(GL_DEPTH_TEST);

    {
      Camera camera(ft_math::Vec3(5.0f, 0.0f, 0.0f),
                    ft_math::Vec3(0.0f, 1.0f, 0.0f), 180.0f, 0.0f);
      const ft_math::Vec3 origin(0.0f);
      Transform transform(origin, 0.0f, 2.5f);
      AppContext ctx{&camera, &transform};
      glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
      glfwSetWindowUserPointer(window, &ctx);
      glfwSetMouseButtonCallback(window, mouseButtonCallback);
      glfwSetCursorPosCallback(window, mouseCallback);
      glfwSetScrollCallback(window, scrollCallback);
      glfwSetKeyCallback(window, keyCallback);
      printHelp();
      Shader shader("resources/glsl/model.vs", "resources/glsl/model.fs");
      shader.use();
      Mesh mesh;
      mesh.upload(obj);

      Texture tex("resources/awesomeface.bmp");
      float blendFactor = 0.0f;
      ft_math::Mat4 model = transform.getModelMatrix();
      ft_math::Mat4 view = camera.getViewMatrix();
      ft_math::Mat4 projection = ft_math::perspective(
          ft_math::radians(camera.zoom), ctx.aspect, 0.1f, 100.0f);

      float preTime = glfwGetTime();
      while (!glfwWindowShouldClose(window)) {
        float currentTime = glfwGetTime();
        float deltaTime = currentTime - preTime;
        processInput(window, deltaTime);
        preTime = currentTime;

        float target = ctx.textureMode ? 1.0f : 0.0f;
        blendFactor += (target - blendFactor) * deltaTime * 2.0f;
        glClearColor(0.15f, 0.15f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        if (ctx.autoRotate) transform.rotation += deltaTime * 1.0f;
        model = transform.getModelMatrix();
        view = camera.getViewMatrix();
        projection = ft_math::perspective(ft_math::radians(camera.zoom),
                                          ctx.aspect, 0.1f, 100.0f);

        tex.bind(MODEL_TEXTURE_UNIT);

        shader.use();
        shader.setMat4("model", model);
        shader.setMat4("view", view);
        shader.setMat4("projection", projection);
        shader.setFloat("blendFactor", blendFactor);
        shader.setInt("tex", MODEL_TEXTURE_UNIT);

        mesh.draw();

        glfwSwapBuffers(window);
        glfwPollEvents();
      }
    }

    glfwTerminate();
    return 0;
  } catch (const std::exception& e) {
    Logger::error(e.what());
    if (window != nullptr) {
      glfwDestroyWindow(window);
    }
    glfwTerminate();
    return 1;
  }
}

void printHelp() {
  Logger::info(
      "=== scop controls ===\n"
      "  Tab            : switch target (Camera / Object)\n"
      "  W / S          : move forward / backward\n"
      "  A / D          : move left / right\n"
      "  Space / Shift  : move up / down\n"
      "  Arrow Up/Down  : rotate around X axis (Object mode)\n"
      "  Arrow Left/Right: rotate around Y axis (Object mode)\n"
      "  Q / E          : rotate around Z axis (Object mode)\n"
      "  R              : pause / resume auto rotation\n"
      "  T              : toggle color / texture (fade)\n"
      "  Mouse          : look around (left click: lock / unlock)\n"
      "  Scroll         : zoom\n"
      "  H              : show this help\n"
      "  Esc            : quit");
}

void framebufferSizeCallback(GLFWwindow* window, int width, int height) {
  glViewport(0, 0, width, height);
  AppContext* ctx = static_cast<AppContext*>(glfwGetWindowUserPointer(window));
  const bool hasArea = width > 0 && height > 0;
  if (ctx != nullptr && hasArea)
    ctx->aspect = static_cast<float>(width) / static_cast<float>(height);
}

void mouseCallback(GLFWwindow* window, double xpos, double ypos) {
  static double lastX = SCR_WIDTH / 2.0;
  static double lastY = SCR_HEIGHT / 2.0;

  AppContext* ctx = static_cast<AppContext*>(glfwGetWindowUserPointer(window));
  if (ctx->isCameraLocked) {
    resetMouseTracking(ctx);
    return;
  }
  if (ctx->firstMouse) {
    lastX = xpos;
    lastY = ypos;
    ctx->firstMouse = false;
  }

  double xoffset = xpos - lastX;
  double upwardOffset = lastY - ypos;
  lastX = xpos;
  lastY = ypos;

  ctx->camera->processMouseMovement(xoffset, upwardOffset);
}

void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
  (void)mods;
  AppContext* ctx = static_cast<AppContext*>(glfwGetWindowUserPointer(window));
  if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
    ctx->isCameraLocked = !ctx->isCameraLocked;
    resetMouseTracking(ctx);
  }
}

void scrollCallback(GLFWwindow* window, double xoffset, double yoffset) {
  (void)xoffset;
  AppContext* ctx = static_cast<AppContext*>(glfwGetWindowUserPointer(window));
  ctx->camera->processMouseScroll(yoffset);
}

void keyCallback(GLFWwindow* window, int key, int scancode, int action,
                 int mods) {
  (void)scancode;
  (void)mods;

  AppContext* ctx = static_cast<AppContext*>(glfwGetWindowUserPointer(window));

  if (key == GLFW_KEY_TAB && action == GLFW_RELEASE) {
    if (ctx->motionMode == MotionMode::Camera) {
      ctx->motionMode = MotionMode::Object;
    } else if (ctx->motionMode == MotionMode::Object) {
      ctx->motionMode = MotionMode::Camera;
    }
    const std::string title =
        "scop - Mode: " + std::string(MotionMode::toName(ctx->motionMode));
    glfwSetWindowTitle(window, title.c_str());
  }

  if (key == GLFW_KEY_T && action == GLFW_PRESS)
    ctx->textureMode = !(ctx->textureMode);
  if (key == GLFW_KEY_R && action == GLFW_PRESS)
    ctx->autoRotate = !(ctx->autoRotate);
  if (key == GLFW_KEY_H && action == GLFW_PRESS) printHelp();
}

void processInput(GLFWwindow* window, float deltaTime) {
  AppContext* ctx = static_cast<AppContext*>(glfwGetWindowUserPointer(window));
  if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
    glfwSetWindowShouldClose(window, true);
  if (ctx->motionMode == MotionMode::Camera)
    processCameraInput(window, deltaTime);
  else if (ctx->motionMode == MotionMode::Object)
    processObjectInput(window, deltaTime);
}

void processCameraInput(GLFWwindow* window, float deltaTime) {
  AppContext* ctx = static_cast<AppContext*>(glfwGetWindowUserPointer(window));
  if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
    ctx->camera->processKeyboard(Movement::FORWARD, deltaTime);
  else if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
    ctx->camera->processKeyboard(Movement::BACKWARD, deltaTime);
  if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
    ctx->camera->processKeyboard(Movement::LEFT, deltaTime);
  else if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
    ctx->camera->processKeyboard(Movement::RIGHT, deltaTime);
  if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)
    ctx->camera->processKeyboard(Movement::DOWN, deltaTime);
  else if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
    ctx->camera->processKeyboard(Movement::UP, deltaTime);
}

void processObjectInput(GLFWwindow* window, float deltaTime) {
  AppContext* ctx = static_cast<AppContext*>(glfwGetWindowUserPointer(window));
  if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
    ctx->transform->move(ctx->camera->front, deltaTime);
  else if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
    ctx->transform->move(-ctx->camera->front, deltaTime);
  if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
    ctx->transform->move(-ctx->camera->right, deltaTime);
  else if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
    ctx->transform->move(ctx->camera->right, deltaTime);
  if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)
    ctx->transform->move(-ctx->camera->up, deltaTime);
  else if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
    ctx->transform->move(ctx->camera->up, deltaTime);

  const float rotationStep = 1.5f * deltaTime;
  if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
    ctx->transform->rotationX += rotationStep;
  else if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
    ctx->transform->rotationX -= rotationStep;
  if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
    ctx->transform->rotation += rotationStep;
  else if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
    ctx->transform->rotation -= rotationStep;
  if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS)
    ctx->transform->rotationZ += rotationStep;
  else if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS)
    ctx->transform->rotationZ -= rotationStep;
}
