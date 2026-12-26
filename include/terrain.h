#ifndef TERRAIN_H
#define TERRAIN_H

typedef struct {
    unsigned int VAO;
    unsigned int VBO;
    unsigned int EBO;

    int indexCount;
} Terrain;

float getTerrainHeight(float x, float z);
Terrain createTerrain(void);

#endif