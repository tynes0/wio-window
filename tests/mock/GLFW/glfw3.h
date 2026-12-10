#pragma once
struct GLFWwindow;
#define GLFW_TRUE 1
#define GLFW_FALSE 0
#define GLFW_RESIZABLE 1
#define GLFW_VISIBLE 2
#define GLFW_CLIENT_API 3
#define GLFW_OPENGL_API 4
#define GLFW_NO_API 5
#define GLFW_CONTEXT_VERSION_MAJOR 6
#define GLFW_CONTEXT_VERSION_MINOR 7
#define GLFW_OPENGL_PROFILE 8
#define GLFW_OPENGL_CORE_PROFILE 9
#define GLFW_OPENGL_FORWARD_COMPAT 10
#define GLFW_OPENGL_DEBUG_CONTEXT 11
int glfwGetError(const char**);
GLFWwindow* glfwGetCurrentContext();
void glfwMakeContextCurrent(GLFWwindow*);
void glfwDestroyWindow(GLFWwindow*);
int glfwInit();
void glfwTerminate();
void glfwDefaultWindowHints();
void glfwWindowHint(int,int);
GLFWwindow* glfwCreateWindow(int,int,const char*,void*,GLFWwindow*);
void glfwPollEvents();
void glfwWaitEventsTimeout(double);
int glfwWindowShouldClose(GLFWwindow*);
void glfwSetWindowShouldClose(GLFWwindow*,int);
void glfwSetWindowTitle(GLFWwindow*,const char*);
void glfwGetWindowSize(GLFWwindow*,int*,int*);
void glfwGetFramebufferSize(GLFWwindow*,int*,int*);
void glfwSetWindowSize(GLFWwindow*,int,int);
void glfwGetWindowPos(GLFWwindow*,int*,int*);
void glfwSetWindowPos(GLFWwindow*,int,int);
void glfwGetWindowContentScale(GLFWwindow*,float*,float*);
void glfwSwapBuffers(GLFWwindow*);
void glfwSwapInterval(int);
#define GLFW_KEY_LAST 348
#define GLFW_MOUSE_BUTTON_LAST 7
#define GLFW_PRESS 1
#define GLFW_RELEASE 0
#define GLFW_REPEAT 2
void* glfwGetWindowUserPointer(GLFWwindow*);
void glfwSetWindowUserPointer(GLFWwindow*,void*);
void glfwGetCursorPos(GLFWwindow*,double*,double*);
using GLFWkeyfun=void(*)(GLFWwindow*,int,int,int,int);
using GLFWmousebuttonfun=void(*)(GLFWwindow*,int,int,int);
using GLFWcursorposfun=void(*)(GLFWwindow*,double,double);
using GLFWscrollfun=void(*)(GLFWwindow*,double,double);
using GLFWcharfun=void(*)(GLFWwindow*,unsigned int);
GLFWkeyfun glfwSetKeyCallback(GLFWwindow*,GLFWkeyfun);
GLFWmousebuttonfun glfwSetMouseButtonCallback(GLFWwindow*,GLFWmousebuttonfun);
GLFWcursorposfun glfwSetCursorPosCallback(GLFWwindow*,GLFWcursorposfun);
GLFWscrollfun glfwSetScrollCallback(GLFWwindow*,GLFWscrollfun);
GLFWcharfun glfwSetCharCallback(GLFWwindow*,GLFWcharfun);
#define GLFW_LOCK_KEY_MODS 0x00033004
void glfwSetInputMode(GLFWwindow*,int,int);
