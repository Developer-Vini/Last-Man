#ifndef ANIMATION_H
#define ANIMATION_H

#include "cgltf.h"

typedef struct{
    cgltf_data *data;
    int animationCount;
    int joinCount;
    float currentTime;
} AnimationModel;


AnimationModel loadAnimateModel(const char *path);

#endif