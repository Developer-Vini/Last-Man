#ifndef MODEL_H
#define MODEL_H

typedef struct{
    unsigned int VAO;
    unsigned int VBO;
    unsigned int EBO;

    unsigned int texture;
    int indexCount;
} ModelMesh;

typedef struct{
    ModelMesh meshes[16];
    int meshCount;
} Model;


Model loadTree(const char *path);

#endif