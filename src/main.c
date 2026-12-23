#include  <glad/gl.h>
#include <GLFW/glfw3.h>
#include <stdio.h>

int main(void){

    float vertices[] = {
        -0.5f,  0.5f, 0.0f, 1.0f, 0.0f, 0.0f,
       -0.5f, -0.5f, 0.0f,  0.0f, 1.0f, 0.0f,
        0.5f, -0.5f, 0.0f,  0.0f, 0.0f, 1.0f,
        0.5f, 0.5f, 0.0f,   1.0f, 1.0f, 0.0f
    };

    unsigned int indices[] = {
        0, 1, 2,
        0, 2, 3
    };


    unsigned int VBO;
    unsigned int VAO;
    unsigned int EBO;

    const char *vertexShaderSource =
        "#version 330 core\n"
        "layout (location = 0) in vec3 position;\n"
        "layout (location = 1) in vec3 color;\n"
        "out vec3 vertexColor;\n"
        
        "void main(){\n"
        "gl_Position = vec4(position, 1.0);\n"
        "vertexColor = color;\n"
        "}\n";

    const char *fragmentShaderSource = 
        "#version 330 core\n"
        "out vec4 FragColor;\n"
        "in vec3 vertexColor;\n"
        "void main(){\n"
        "   FragColor = vec4(vertexColor, 1.0);\n"
        "}\n";

        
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

    GLuint program = glCreateProgram();

    unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER); 
    unsigned int fragmetShader = glCreateShader(GL_FRAGMENT_SHADER);

    glGenBuffers(1, &VBO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glGenVertexArrays(1, &VAO);
    glBindVertexArray(VAO);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glGenBuffers(1, &EBO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);
    
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);
    
    glShaderSource(fragmetShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmetShader);
    
    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmetShader);

    glLinkProgram(program);
    glUseProgram(program);

    int success;

    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);

    if(!success){
        char infoLog[512];
        glGetShaderInfoLog(vertexShader, 512, NULL, infoLog);
        printf("shader error: %s\n", infoLog);
    }

    
    while (!glfwWindowShouldClose(window)){
        glClearColor(0.0f, 1.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        
        glUseProgram(program);
        glBindVertexArray(VAO);
        // glDrawArrays(GL_TRIANGLES, 0, 6);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, (void*)0);
        glfwPollEvents();
        glfwSwapBuffers(window);
    }
    

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;

}

