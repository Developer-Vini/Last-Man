#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <stdio.h>

int main(void){

    float vertices[] = {
        0.0f,  0.5f, 0.0f,
       -0.5f, -0.5f, 0.0f,
        0.5f, -0.5f, 0.0f
    };


    unsigned int VBO;

    if(!glfwInit()){
        printf("Error initializing GLFW");
        return 1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow *window = glfwCreateWindow(1280, 720, "Last Man", NULL, NULL);

    if(window == NULL){
        printf("Error creating window\n");
        glfwTerminate();
        return 0;
    }
    glfwMakeContextCurrent(window);

    if(!gladLoadGL(glfwGetProcAddress)){
        printf("Error loading OpenGL\n");
        glfwTerminate();
        return 1;
    }

    glGenBuffers(1, &VBO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    while (!glfwWindowShouldClose(window)){
        glClearColor(0.0f, 1.0f, 0.0f, 1.0f);
        glfwSwapBuffers(window);
        glfwPollEvents();
        glClear(GL_COLOR_BUFFER_BIT);
    }
    

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;

}
