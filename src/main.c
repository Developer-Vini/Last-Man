#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <stdio.h>

int main(void){


    if(!glfwInit()){
        printf("Error initializing GLFW");
        return 1;
    }

    return 0;

}