#include "animation.h"
#include <stdio.h>
AnimationModel loadAnimateModel(const char *path){

    AnimationModel model = {0};

    cgltf_options options = {0};

    if(cgltf_parse_file(&options, path, &model.data) != cgltf_result_success){
        printf("error openinh model\n");
        return model;
    }
    if(cgltf_load_buffers(&options, model.data, path) != cgltf_result_success){
        printf("error loading buffers\n");
        cgltf_free(model.data);
        model.data = NULL;
        return model;
    }

    model.animationCount = (int)model.data->animations_count;

    if(model.data->skins_count > 0){
        model.joinCount = (int)model.data->skins[0].joints_count;
    }

    printf("animation: %d\n", model.animationCount);
    printf("joins %d\n", model.joinCount);

    return model;

}

