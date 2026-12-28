#include <math.h>
#include "terrain.h"
#include <glad/gl.h>


#define TERRAIN_SIZE 160
#define TERRAIN_RESOLUTION 161

float getTerrainHeight(float x, float z){
    float hills = 3.5f * sinf(x * 0.045f + sinf(z * 0.06f)) * cosf(z * 0.035f);
    float medium = 0.8f * sinf(x * 0.17f + z * 0.13);
    float detail = 0.15f * sinf(x * 0.65f) * cosf(z * 0.55f);
    return hills + medium + detail;
}

Terrain createTerrain(void){
    Terrain terrain = {0};

    static float vertices[TERRAIN_RESOLUTION * TERRAIN_RESOLUTION * 6];
    static unsigned int indices[TERRAIN_SIZE * TERRAIN_SIZE * 6];

    int i = 0;
    int k = 0;

    for(int z = 0; z < TERRAIN_RESOLUTION; z++){
        for(int x = 0; x < TERRAIN_RESOLUTION; x++){
            float posX = x - TERRAIN_SIZE * 0.5f;
            float posZ = z - TERRAIN_SIZE * 0.5f;
            float posY = getTerrainHeight(posX, posZ);
        
            vertices[i++] = posX;
            vertices[i++] = posY;
            vertices[i++] = posZ;

            vertices[i++] = 0.1f;
            vertices[i++] = 0.3f;
            vertices[i++] = 0.1f;
        
        }
    }

    for(int z = 0; z < TERRAIN_SIZE; z++){
        for (int x = 0; x < TERRAIN_SIZE; x++){

            unsigned int a = z * TERRAIN_RESOLUTION + x;
            unsigned int b = a + 1;
            unsigned int c = a + TERRAIN_RESOLUTION;
            unsigned int d = c + 1;

            indices[k++] = a;
            indices[k++] = c;
            indices[k++] = b;

            indices[k++] = b;
            indices[k++] = c;
            indices[k++] = d;
        }
    }

    glGenVertexArrays(1, &terrain.VAO);
    glBindVertexArray(terrain.VAO);

    glGenBuffers(1, &terrain.VBO);
    glBindBuffer(GL_ARRAY_BUFFER, terrain.VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);


    
    glGenBuffers(1, &terrain.EBO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, terrain.EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);
    

    terrain.indexCount = k;

    return terrain;
}