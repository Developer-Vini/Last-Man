#define CGLTF_IMPLEMENTATION
#include "cgltf.h"

#include "model.h"
#include "stb_image.h"
#include <glad/gl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


static unsigned int loadEmbeddedTexture(cgltf_image *image){
    if(!image || !image->buffer_view){
        return 0;
    }


    cgltf_buffer_view *view = image->buffer_view;

    int width, height, channels;

    unsigned char *pixels = stbi_load_from_memory(cgltf_buffer_view_data(view), (int)view->size, &width, &height, &channels, 4);

    if(!pixels){
        return 0;
    }

    unsigned int texture;
    
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, width, height, 0, GL_RGBA8, GL_UNSIGNED_BYTE, pixels);
    
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    glGenerateMipmap(GL_TEXTURE_2D);

    stbi_image_free(pixels);

    return texture;

}

Model loadTree(const char *path){
    Model model = {0};

    cgltf_options options = {0};
    cgltf_data *data = NULL;


    if(cgltf_parse_file(&options, path, &data) != cgltf_result_success){
        printf("error openinh model\n");
        return model;
    }
    if(cgltf_load_buffers(&options, data, path) != cgltf_result_success){
        printf("error loading buffers\n");
        cgltf_free(data);
        return model;
    }


    for(size_t i = 0; i < data->nodes_count; i++){
        cgltf_node *node = &data->nodes[i];

        if(!node->mesh || !node->mesh->primitives_count){
            continue;
        }

        if(model.meshCount >= 16) break;

        cgltf_primitive *p = &node->mesh->primitives[0];

        cgltf_accessor *pos = NULL;
        cgltf_accessor *uv = NULL;


        for(size_t j = 0; j < p->attributes_count; j++){
            if(p->attributes[j].type == cgltf_attribute_type_position){
                pos = p->attributes[j].data;
            }
            if(p->attributes[j].type == cgltf_attribute_type_texcoord && p->attributes[j].index == 0){
                uv = p->attributes[j].data;
            }
        }

        if(!pos || !p->indices) continue;

        float *vertices = malloc(pos->count * 5 * sizeof(float));
        unsigned int *indices = malloc( p->indices->count * sizeof(unsigned int));

        if (!vertices || !indices) {
            free(vertices);
            free(indices);
            continue;
        }

        float matrix[16];
        cgltf_node_transform_world(node, matrix);

        for (size_t j = 0; j < pos->count; j++) {
            float v[3] = {0};
            float t[2] = {0};

            cgltf_accessor_read_float(pos, j, v, 3);

            if (uv) {
                cgltf_accessor_read_float(uv, j, t, 2);
            }

            for (int k = 0; k < 3; k++) {
                vertices[j * 5 + k] = matrix[k] * v[0]
                    + matrix[k + 4] * v[1]
                    + matrix[k + 8] * v[2]
                    + matrix[k + 12];
            }

            vertices[j * 5 + 3] = t[0];
            vertices[j * 5 + 4] = t[1];
        }

        for (size_t j = 0; j < p->indices->count; j++){
            indices[j] = cgltf_accessor_read_index(p->indices, j);
        }
        ModelMesh *m = &model.meshes[model.meshCount++];

        glGenVertexArrays(1, &m->VAO);
        glBindVertexArray(m->VAO);

        glGenBuffers(1, &m->VBO);
        glBindBuffer(GL_ARRAY_BUFFER, m->VBO);
        glBufferData(GL_ARRAY_BUFFER, pos->count * 5 * sizeof(float), vertices, GL_STATIC_DRAW);

        glGenBuffers(1, &m->EBO);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m->EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, p->indices->count * sizeof(unsigned int), indices, GL_STATIC_DRAW);

        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);

        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);

        m->indexCount = p->indices->count;

        if (p->material) {
            cgltf_texture *tex = p->material->pbr_metallic_roughness.base_color_texture.texture;

            if (tex){ 
                m->texture = loadEmbeddedTexture(tex->image);
            }
        }

        free(vertices);
        free(indices);
    }

    cgltf_free(data);
    printf("%s: %d meshes loaded\n", path, model.meshCount);

    return model;
}