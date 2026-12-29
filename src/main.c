#include  <glad/gl.h>
#include <GLFW/glfw3.h>
#include <stdio.h>
#include <shader.h>
#include <cglm/cglm.h>
#include "terrain.h"
#include <math.h>
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include "model.h"
#include <stdlib.h>

#include "animation.h"

#define GRASS_SIDE 600
#define GRASS_AMOUNT (GRASS_SIDE * GRASS_SIDE)

static void drawModel(Model *object, unsigned int program, float x, float z, float scale, float rotation){

    mat4 transform;
    glm_mat4_identity(transform);

    glm_translate(transform, (vec3){x, getTerrainHeight(x, z), z});

    glm_rotate(transform, rotation, (vec3){0, 1, 0});
    glm_scale(transform, (vec3){scale, scale, scale});

    glUniformMatrix4fv(glGetUniformLocation(program, "model"), 1, GL_FALSE, transform[0]);

    for (int i = 0; i < object->meshCount; i++){
        ModelMesh *mesh = &object->meshes[i];

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, mesh->texture);

        glUniform1i(glGetUniformLocation(program, "hasTexture"), mesh->texture != 0);

        glBindVertexArray(mesh->VAO);

        glDrawElements(GL_TRIANGLES, mesh->indexCount, GL_UNSIGNED_INT, 0);

    }

}



unsigned int loadTexture(const char *path){
    int width, height, channels;
    unsigned char *data = stbi_load(
        path, &width, &height, &channels, 3
    );

    if(!data){
        printf("error l tex: %s\n", path);
        return 0;
    }

    unsigned int texture;

    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
    
    glGenerateMipmap(GL_TEXTURE_2D);

    stbi_image_free(data);

    return texture;
}


typedef struct{
    Model *model;
    float x, z;
    float scale;
    float rotation;
} ForestObject;


unsigned int createShadowMap(Terrain terrain, ForestObject *forest, int forestCount, mat4 lightSpace){
    const char *depthVS = 
        "#version 330 core\n"
        "layout (location = 0) in vec3 position;\n"
        "layout (location = 1) in vec2 uv;\n"
        "uniform mat4 model;\n"
        "uniform mat4 lightSpace;\n"
        "out vec2 texCoord;\n"
        "void main(){\n"
        "   texCoord = uv;\n"
        "   gl_Position = lightSpace * model * vec4(position, 1.0);\n"
        "}\n";

    const char *depthFS = 
        "#version 330 core\n"
        "in vec2 texCoord;\n"
        "uniform sampler2D tex;\n"
        "uniform bool hasTexture;\n"
        "void main(){\n"
        "   if(hasTexture && texture(tex, texCoord).a < 0.45)\n"
        "       discard;\n"
        "}\n";



    unsigned int shader = createShaderProgram(depthVS, depthFS);

    if(!shader){
        return 0;
    }

    unsigned int FBO, depthMap;

    glGenFramebuffers(1, &FBO);
    glGenTextures(1, &depthMap);

    glBindTexture(GL_TEXTURE_2D, depthMap);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, 2048, 2048, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
    
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);


    float border[] = {1,1,1,1};
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border);

    glBindFramebuffer(GL_FRAMEBUFFER, FBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthMap, 0);

    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);

    if(glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE){
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glDeleteFramebuffers(1, &FBO);
        glDeleteTextures(1, &depthMap);
        glDeleteProgram(shader);
        return 0;
    }

    glBindTexture(GL_TEXTURE_2D, 0);
    glViewport(0, 0, 2048, 2048);
    glClear(GL_DEPTH_BUFFER_BIT);


    glUseProgram(shader);

    glUniformMatrix4fv(glGetUniformLocation(shader, "lightSpace"), 1, GL_FALSE, lightSpace[0]);

    glUniform1i(glGetUniformLocation(shader, "tex"), 0);
    glUniform1i(glGetUniformLocation(shader, "hasTexture"), 0);

    mat4 identy;
    glm_mat4_identity(identy);

    glUniformMatrix4fv(glGetUniformLocation(shader, "model"), 1, GL_FALSE, identy[0]);
    glBindVertexArray(terrain.VAO);
    glDrawElements(GL_TRIANGLES, terrain.indexCount, GL_UNSIGNED_INT, 0);

    for(int i = 0; i < forestCount; i++){
        ForestObject *obj = &forest[i];

        drawModel(obj->model, shader, obj->x, obj->z, obj->scale, obj->rotation);
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glUseProgram(0);

    glDeleteFramebuffers(1, &FBO);
    glDeleteProgram(shader);

    return depthMap;

}

int main(void){

    float vertices[] = {
        -10.0f,  0.0f, 10.0f,  0.3f, 0.3f, 0.3f,
        -10.0f,  0.0f, -10.0f,  0.3f, 0.3f, 0.3f,
         10.0f,  0.0f, -10.0f,  0.3f, 0.3f, 0.3f,
         10.0f,  0.0f, 10.0f,  0.3f, 0.3f, 0.3f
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
        "uniform mat4 view;\n"
        "uniform mat4 projection;\n"
        "out vec3 vertexColor;\n"
        "out vec3 viewPosition;\n"
        "out vec3 worldPosition;\n"    
        "void main(){\n"
        "   vec4 pos = view * vec4(position, 1.0);\n"
        "   viewPosition = pos.xyz;\n"
        "   worldPosition = position;\n"
        "   gl_Position = projection * pos;\n"
        "   vertexColor = color;\n"
        "}\n";

    const char *fragmentShaderSource = 
        "#version 330 core\n"
        "in vec3 viewPosition;\n"
        "out vec4 FragColor;\n"
        "in vec3 vertexColor;\n"
        "in vec3 worldPosition;\n"
        "uniform sampler2D shadowMap;\n"
        "uniform mat4 lightSpace;\n"
        "uniform sampler2D groundTex;\n"
        "uniform sampler2D leavesTex;\n"
        
        "float hash(vec2 p){\n"
        "   return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);\n"
        "}\n"
        
        "float noise(vec2 p){\n"
        "   vec2 i = floor(p);\n"
        "   vec2 f = fract(p);\n"
        "   f = f * f * (3.0 - 2.0 * f);\n"
        "   return mix(\n"
                "mix(hash(i), hash(i + vec2(1, 0)), f.x), \n"
                "mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y);\n"
        "}\n"
        "float calculateShadow(vec3 position){\n"
        "   vec4 pos = lightSpace * vec4(position, 1.0);\n"
        "   vec3 p = pos.xyz / pos.w;\n"
        "   p = p * 0.5 + 0.5;\n"
        "   if(p.z > 1.0 || p.z < 0.0) return 0.0;\n"
        "   float depth = texture(shadowMap, p.xy).r;\n"
        "   return p.z - 0.0006 > depth ? 1.0 : 0.0;\n"
        "}\n"
        "void main(){\n"
        "   vec3 fogColor = vec3(0.08, 0.11, 0.13);\n"
        "   float distance = length(viewPosition);\n"
        "   float density = 0.06;\n"
        // "   worldPosition = position;\n"
        "   float fog = exp(-0.0012 * dot(viewPosition, viewPosition));\n"
        "   vec2 uv = worldPosition.xz * 0.5;\n"
        "   vec3 dirt = texture(groundTex, uv).rgb;\n"
        "   vec3 leaves = texture(leavesTex, uv).rgb;\n"
        // "   vec3 moss = vec3(0.18, 0.25, 0.10);\n"
        
        "   float nois = noise(worldPosition.xz * 0.2);\n"
        // "   float detail = noise(worldPosition.xz * 25.0);\n"
        
        "   vec3 ground = mix(dirt, leaves, smoothstep(0.3, 0.7, nois));\n"
        // "   ground *= 0.7 + detail * 0.6;\n"
        "   vec3 normal = normalize(cross(dFdx(worldPosition), dFdy(worldPosition)));\n"
        "   if(normal.y < 0.0) normal = -normal;\n"
        "   vec3 lightDir = normalize(vec3(-0.7, 0.38, -0.4));\n"
        "   float diffuse = max(dot(normal, lightDir), 0.0);\n"

        // "   float light = 0.14 + diffuse * 0.38;\n"
        "float shadow = calculateShadow(worldPosition);\n"
        "float light = 0.14 + diffuse * 0.38 * (1.0 - shadow);\n"
        "   ground *= light * vec3(0.78, 0.88, 1.0);\n"
        "   vec3 finalColor = mix(fogColor, ground, fog);\n"
        "   FragColor = vec4(finalColor, 1.0);\n"
        "}\n";
        
    const char *modelVs = 
        "#version 330 core\n"
        "layout(location = 0) in vec3 position;\n"
        "layout(location = 1) in vec2 uv;\n"
        "layout(location = 2) in vec3 instancePos;\n"
        "uniform bool grassMode;\n"
        "uniform float time;\n"
        "uniform mat4 view;\n"
        "uniform mat4 model;\n"
        "uniform mat4 projection;\n"
   
        "out vec2 texCoord;\n"
        "out vec3 viewPosition;\n"
        "out vec3 worldPosition;\n"

        "void main(){\n"
        // "   vec4 pos = view * model * vec4(position, 1.0);\n"
        "vec3 local = position;\n"

        "if(grassMode){\n"
        "   float a = fract(sin(dot(instancePos.xz, vec2(12.9898, 78.233))) * 43758.5453);\n"
        "   float angle = a * 6.28318;\n"
        "   local.xz = mat2(cos(angle), sin(angle), -sin(angle), cos(angle)) * local.xz;\n"
        "   local *= 0.85 + a * 0.3;\n"
        "   float h = clamp(local.y / 0.412, 0.0, 1.0);\n"
        "   float wind = sin(time * 2.0 + instancePos.x + instancePos.z);\n"
        "   local.x += wind * h * h * 0.06;\n"
        "   local += instancePos;\n"
        "}\n"
        "vec4 world = model * vec4(local, 1.0);\n"
        " worldPosition = world.xyz;\n"
        "   vec4 pos = view * world;\n"
        "   viewPosition = pos.xyz;\n"
        "   texCoord = uv;\n"
        "   gl_Position = projection * pos;\n"
        "}\n";

    const char *modelFs = 
        "#version 330 core\n"
        "in vec2 texCoord;\n"
        "in vec3 viewPosition;\n"
        "in vec3 worldPosition;\n"
        "uniform sampler2D tex;\n"
        "uniform vec3 fallbackColor;\n"
        "uniform bool hasTexture;\n"
        "uniform sampler2D shadowMap;\n"
        "uniform mat4 lightSpace;\n"
        "out vec4 FragColor;\n"
        
        "float calculateShadow(vec3 position){\n"
        "   vec4 pos = lightSpace * vec4(position, 1.0);\n"
        "   vec3 p = pos.xyz / pos.w;\n"
        "   p = p * 0.5 + 0.5;\n"
        "   if(p.z > 1.0 || p.z < 0.0) return 0.0;\n"
        "   float depth = texture(shadowMap, p.xy).r;\n"
        "   return p.z - 0.0006 > depth ? 1.0 : 0.0;\n"
        "}\n"
        
        "void main(){\n"
        "   vec3 normal = normalize(cross(dFdx(worldPosition), dFdy(worldPosition)));\n"
        "   vec3 lightDir = normalize(vec3(-0.7, 0.38, -0.4));\n"
        // "   float light = 0.14 + abs(dot(normal, lightDir)) * 0.38;\n"
        
        "   vec4 color = hasTexture ? texture(tex, texCoord) : vec4(fallbackColor, 1.0);\n"
        "   if(color.a < 0.45) discard;\n"
        "   float shadow = calculateShadow(worldPosition);\n"
        "   float light = 0.14 + abs(dot(normal, lightDir)) * 0.38 * (1.0 - shadow);\n"
        "   color.rgb *= light * vec3(0.78, 0.88, 1.0);\n"
        "   float fog = exp(-0.0012 * dot(viewPosition, viewPosition));\n"
        "   vec3 result = mix(vec3(0.08, 0.11, 0.13), color.rgb, fog);\n"
        "   FragColor = vec4(result, 1.0);\n"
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


    
    unsigned int modelProgram = createShaderProgram(modelVs, modelFs);


    Terrain terrain = createTerrain();
    
    unsigned int groundTexture = loadTexture("assets/textures/forrest_ground_01_diff_4k.jpg");
    unsigned int leavesTexture = loadTexture("assets/textures/forest_leaves_02_diffuse_4k.jpg");

    if(!groundTexture || !leavesTexture){
        glfwTerminate();
        return 1;
    }

    unsigned int program = createShaderProgram(vertexShaderSource, fragmentShaderSource);
    
    glGenVertexArrays(1, &VAO);
    glBindVertexArray(VAO);
    
    glGenBuffers(1, &VBO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glGenBuffers(1, &EBO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);
    
    if(!program){
        printf("error t init program: %u\n", program);
        return 0;
    }

    Model pine = loadTree("assets/models/pine_tree_game-ready.glb");
    Model maple = loadTree("assets/models/maple_tree.glb");
    Model bush = loadTree("assets/models/laurel_bush.glb");
    Model grass = loadTree("assets/models/gameready_grass.glb");


    AnimationModel animated = loadAnimateModel("assets/models/pistol_43_tactical__fps_animations.glb");

    vec3 cameraPosition = { 0.0f, 1.0f, 5.0f };
    vec3 cameraTarget;

    vec3 cameraFront = { 0.0f, 0.0f, -1.0f };
    vec3 cameraUp = { 0.0f, 1.0f, 0.0f };

    float speed = 4.0f;
    float sensitivity = 0.1f;

    float yaw = -90.0f;
    float pitch = 0.0f;

    double lastFrame = glfwGetTime();

    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    double lastX;
    double lastY;

    glfwGetCursorPos(window, &lastX, &lastY);

    mat4 view;
    mat4 projection;

    glm_perspective(glm_rad(45.0f), 1280.0f / 720.0f, 0.1f, 100.0f, projection);
    

    int viewLoc = glGetUniformLocation(program, "view");
    int projectionLoc = glGetUniformLocation(program, "projection");
    
    glUseProgram(program);

    glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, projection[0]);
    
    glEnable(GL_DEPTH_TEST);
    
    ForestObject forest[400];
    int forestCount = 0;

    srand(42);

    // for(int x = 0; x < 15; x++){
        for(int attempt = 0; attempt < 8000 && forestCount < 400; attempt++){
            
            float x = -75.0f + (rand() / (float)RAND_MAX) * 150.0f;
            float z = -75.0f + (rand() / (float)RAND_MAX) * 150.0f;
            // obj->rotation = glm_rad(rand() % 360);
        
            int type = rand() % 5;
            int valid = 1;

            for(int i = 0; i < forestCount; i++){
                float dx = x - forest[i].x;
                float dz = z - forest[i].z;

                float spacing = 7.5f;

                if(type == 1 || forest[i].model == &bush){
                    spacing = 2.0f;
                }
                if(dx * dx + dz * dz < spacing * spacing){
                    valid = 0;
                    break;
                }
            }

            if(!valid){
                continue;
            }
            ForestObject *obj = &forest[forestCount++];


            obj->x = x;
            obj->z = z;
            obj->rotation = glm_rad(rand() % 360);

            if(type == 0){
                obj->model = &maple;
                obj->scale = 0.30f;
            }else if(type == 1){
                obj->model = &bush;
                obj->scale = 0.15;
            }else{
                obj->model = &pine;
                obj->scale = 0.12f;
            }

            obj->scale *= 0.8f + (rand() % 45) / 100.0f;        
        }
    // }
    
    
    static vec3 grassPositions[GRASS_AMOUNT];
    static vec3 visibleGrass[GRASS_AMOUNT];

    float spacing = 158.0f / GRASS_SIDE;

    int visibleCount = 0;

    for(int i = 0; i < GRASS_AMOUNT; i++){
        float x = -79.0f + (i % GRASS_SIDE) * spacing;
        float z = -79.0f + (i / GRASS_SIDE) * spacing;
        
        x += (rand() % 100) / 100.0f * spacing;
        z += (rand() % 100) / 100.0f * spacing;

        grassPositions[i][0] = x;
        grassPositions[i][1] = getTerrainHeight(x, z) - 0.02f;
        grassPositions[i][2] = z;

        // glm_vec3_copy(grassPositions[i], visibleGrass[visibleCount++]);
    }

    // int grassCount = 0;
    unsigned int grassVBO;
    glGenBuffers(1, &grassVBO);
    glBindBuffer(GL_ARRAY_BUFFER, grassVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(visibleGrass), NULL, GL_DYNAMIC_DRAW);

    for(int i = 0; i < grass.meshCount; i++){
        glBindVertexArray(grass.meshes[i].VAO);  
        glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(vec3), (void*)0);
        glEnableVertexAttribArray(2);
        glVertexAttribDivisor(2, 1);
    }

    mat4 lightView, lighProjection, lightSpace;

    glm_lookat((vec3){-140, 76, -80}, (vec3){0, 0, 0}, (vec3){0, 1, 0}, lightView);
    glm_ortho(-120, 120, -120, 120, 1, 350, lighProjection);
    glm_mat4_mul(lighProjection, lightView, lightSpace);

    unsigned int shadowMap = createShadowMap(terrain, forest, forestCount, lightSpace);

    int width, heigth;
    glfwGetFramebufferSize(window, &width, &heigth);
    glViewport(0, 0, width, heigth);

    // printf("shadow map: %u\n", shadowMap);

    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, shadowMap);

    glUseProgram(program);

    glUniform1i(glGetUniformLocation(program, "shadowMap"), 2);
    glUniformMatrix4fv(glGetUniformLocation(program, "lightSpace"), 1, GL_FALSE, lightSpace[0]);
    
    glUseProgram(modelProgram);

    glUniform1i(glGetUniformLocation(modelProgram, "shadowMap"), 2);
    glUniformMatrix4fv(glGetUniformLocation(modelProgram, "lightSpace"), 1, GL_FALSE, lightSpace[0]);

    glActiveTexture(GL_TEXTURE0);


    while (!glfwWindowShouldClose(window)){
        glClearColor(0.08f, 0.11f, 0.13f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        double currentFrame = glfwGetTime();
        float deltaTime = (float)(currentFrame - lastFrame);
        lastFrame = currentFrame;
        double mouseX;
        double mouseY;
        float velocity = speed * deltaTime;
        
        glfwGetCursorPos(window, &mouseX, &mouseY);


        yaw += (float)(mouseX - lastX) * sensitivity;
        pitch += (float)(lastY - mouseY) * sensitivity;

        lastX = mouseX;
        lastY = mouseY;

        if(pitch > 89.0f){
            pitch = 89.0f;
        }
        if(pitch < -89.0f){
            pitch = -89.0f;
        }

        cameraFront[0] = cosf(glm_rad(yaw)) * cosf(glm_rad(pitch));
        cameraFront[1] = sinf(glm_rad(pitch));
        cameraFront[2] = sinf(glm_rad(yaw)) * cosf(glm_rad(pitch));

        glm_vec3_normalize(cameraFront);

        vec3 right;
        vec3 foward = { cosf(glm_rad(yaw)), 0.0f, sinf(glm_rad(yaw))};

        glm_vec3_cross(foward, cameraUp, right);
        glm_vec3_normalize(right);

        for(int i = 0; i < 3; i++){
            if(glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS){
                cameraPosition[i] += foward[i] * velocity;
            }
            if(glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS){
                cameraPosition[i] -= foward[i] * velocity;
            }
            if(glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS){
                cameraPosition[i] -= right[i] * velocity;
            }
            if(glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS){
                cameraPosition[i] += right[i] * velocity;
            }
        }

        cameraPosition[1] = getTerrainHeight(cameraPosition[0], cameraPosition[2]) + 1.7f;
        glm_vec3_add(cameraPosition, cameraFront, cameraTarget);

        glUseProgram(program);
        
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, groundTexture);
        glUniform1i(glGetUniformLocation(program, "groundTex"), 0);

        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, leavesTexture);
        glUniform1i(glGetUniformLocation(program, "leavesTex"), 1);


        glm_lookat(cameraPosition, cameraTarget, cameraUp, view);
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, view[0]);
        glBindVertexArray(terrain.VAO);
        // glDrawArrays(GL_TRIANGLES, 0, 6);
        glDrawElements(GL_TRIANGLES, terrain.indexCount, GL_UNSIGNED_INT, (void*)0);


        glUseProgram(modelProgram);

        glUniform1i(glGetUniformLocation(modelProgram, "grassMode"), 0);

        glUniformMatrix4fv(glGetUniformLocation(modelProgram, "view"), 1, GL_FALSE, view[0]);
        glUniformMatrix4fv(glGetUniformLocation(modelProgram, "projection"), 1, GL_FALSE, projection[0]);

        glUniform1i(glGetUniformLocation(modelProgram, "tex"), 0);

        // drawModel(&pine, modelProgram, 0, -5, 0.12f, 0);
        // drawModel(&maple, modelProgram, 5, -8, 0.30f, 0);
        // drawModel(&bush, modelProgram, -2, -1, 0.15f, 0);

        glUniform3f(glGetUniformLocation(modelProgram, "fallbackColor"), 0.25, 0.18f, 0.10f);

        int visibleCount = 0;

        for(int i = 0; i < forestCount; i++){
            ForestObject *obj = &forest[i];


            float dx = obj->x - cameraPosition[0];
            float dz = obj->z - cameraPosition[2];

            if(dx * dx + dz * dz > 60.0f * 60.0f){
                continue;
            }

            drawModel(obj->model, modelProgram, obj->x, obj->z, obj->scale, obj->rotation);
        }

        for(int i = 0; i < GRASS_AMOUNT; i++){
            float dx = grassPositions[i][0] - cameraPosition[0];
            float dz = grassPositions[i][2] - cameraPosition[2];

            if(dx * dx + dz * dz > 900.0f){
                continue;
            }

            glm_vec3_copy(grassPositions[i], visibleGrass[visibleCount++]);
        }

        glBindBuffer(GL_ARRAY_BUFFER, grassVBO);
        glBufferSubData(GL_ARRAY_BUFFER, 0, visibleCount * sizeof(vec3), visibleGrass);

        mat4 identy;
        glm_mat4_identity(identy);

        glUniformMatrix4fv(glGetUniformLocation(modelProgram, "model"), 1, GL_FALSE, identy[0]);

        glUniform1i(glGetUniformLocation(modelProgram, "grassMode"), 1);
        glUniform1i(glGetUniformLocation(modelProgram, "hasTexture"), 1);
        glUniform1i(glGetUniformLocation(modelProgram, "time"), (float)currentFrame);

        glActiveTexture(GL_TEXTURE0);


        for(int i = 0; i < grass.meshCount; i++){
            ModelMesh *mesh = &grass.meshes[i];

            glBindTexture(GL_TEXTURE_2D, mesh->texture);
            glBindVertexArray(mesh->VAO);

            glDrawElementsInstanced(GL_TRIANGLES, mesh->indexCount, GL_UNSIGNED_INT, 0, visibleCount);
        }

        glfwPollEvents();
        glfwSwapBuffers(window);
    }
    

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;

}
