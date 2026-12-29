#ifndef ANIMATION_H
#define ANIMATION_H

#include "cgltf.h"

typedef struct {
    float position[3];
    float normal[3];
    float texCoord[2];

    int joints[4];
    float weights[4];
} AnimationVertex;

typedef struct{
    cgltf_data *data;
    int animationCount;
    int joinCount;
    float currentTime;
} AnimationModel;


AnimationModel loadAnimateModel(const char *path);
// void updateAnimation(AnimationModel *model, int index, float deltaTime);
#endif

