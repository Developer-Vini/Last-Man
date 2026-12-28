#define CGLTF_IMPLEMENTATION
#include "cgltf.h"

#include "model.h"
#include "stb_image.h"
#include <glad/gl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


Model loadTree(const char *path, const char *name){
    Model model = {0};

    cgltf_options options = {0};
    cgltf_data *data = NULL;


    if(cgltf_parse_file(&options, path, &data) != cgltf_result_success){
        printf("error openinh model\n");
        return model;
    }
    if(cgltf_load_buffers(&options, path, &path) != cgltf_result_success){
        printf("error loading buffers\n");
        cgltf_free(data);
        return model;
    }


    for(size_t i = 0; i < data->nodes_count; i++){
        cgltf_node *node = &data->nodes[i];

        if(node->name && strcmp(node->name, name) == 0){
            printf("Tree found: %s\n", node->name);
            printf("Children: %zu\n", node->children_count);
            break;
        }
    }

    cgltf_free(data);

    return model;
}