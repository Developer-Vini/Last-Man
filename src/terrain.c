#include <math.h>

#define TERRAIN_SIZE 100
#define TERRAIN_RESOLUTION 101

float getTerrainHeight(float x, float z){
    return 1.2f * sinf(x * 0.08f) * cosf(z * 0.07f) + 0.35 * sinf(x * 0.4f + z * 0.3f);
}
