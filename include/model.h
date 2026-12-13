#ifndef BATTLE_ZONE_MODEL_H
#define BATTLE_ZONE_MODEL_H

#include <psptypes.h>

#define BZ_MODEL_MAX_VERTICES 4096
#define BZ_MODEL_MAX_FACES 4096

typedef struct {
    float x, y, z;
} BZModelPosition;

typedef struct {
    unsigned int color;
    float x, y, z;
} BZModelVertex;

typedef struct {
    BZModelVertex vertices[BZ_MODEL_MAX_FACES * 3];
    int vertex_count;
    int loaded;
} BZModel;

/*
 * Loads a triangular Wavefront OBJ from the PSP memory stick.
 * OBJ format supported: "v x y z" and "f a b c" (positive 1-based indices).
 * Faces with more than three points are triangulated as a fan.
 */
int bz_model_load_obj(BZModel *model, const char *path,
                      unsigned int color);
void bz_model_draw(const BZModel *model);

#endif
