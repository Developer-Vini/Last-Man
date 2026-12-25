#include "shader.h"
#include <glad/gl.h>
#include <stdio.h>

unsigned int createShaderProgram(
    const char *vertexSource,
    const char *fragmentSource
){
    unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);


    glShaderSource(vertexShader, 1, &vertexSource, NULL);
    glCompileShader(vertexShader);

    glShaderSource(fragmentShader, 1, &fragmentSource, NULL);
    glCompileShader(fragmentShader);
    
    int vertexSuccess;
    int fragmentSuccess;
    int linkSuccess;

    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &vertexSuccess);
    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &fragmentSuccess);

    if(!vertexSuccess){
        char infoLog[512];
        glGetShaderInfoLog(vertexShader, 512, NULL, infoLog);
        printf("shader error: %s\n", infoLog);
        glDeleteShader(vertexShader);
        return 0;
    }
    if(!fragmentSuccess){
        char infoLog[512];
        glGetShaderInfoLog(fragmentShader, 512, NULL, infoLog);
        printf("fragment error: %s\n", infoLog);
        glDeleteShader(fragmentShader);
        return 0;
    }
        
    GLuint program = glCreateProgram();

    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);

    glLinkProgram(program);

    glGetProgramiv(program, GL_LINK_STATUS, &linkSuccess);
    if(!linkSuccess){
        char infoLog[512];
        glGetProgramInfoLog(program, 512, NULL, infoLog);
        printf("error ao vincular: %s\n", infoLog);
        glDeleteProgram(program);
        return 0;
    }


    return program;
}
