#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pspgu.h>
#include <pspgum.h>

#include "model.h"

#define BZ_OBJ_MAX_POSITIONS 4096
#define BZ_OBJ_LINE_SIZE 512

static BZModelPosition positions[BZ_OBJ_MAX_POSITIONS];

static int parse_face_index(char *token)
{
    char *slash = strchr(token, '/');
    if (slash) *slash = '\0';
    return atoi(token);
}

int bz_model_load_obj(BZModel *model, const char *path,
                      unsigned int color)
{
    FILE *file;
    char line[BZ_OBJ_LINE_SIZE];
    int position_count = 0;

    if (!model || !path) return 0;

    model->vertex_count = 0;
    model->loaded = 0;

    file = fopen(path, "r");
    if (!file) return 0;

    while (fgets(line, sizeof(line), file)) {
        char *cursor = line;

        while (*cursor == ' ' || *cursor == '\t') ++cursor;

        if (cursor[0] == 'v' && (cursor[1] == ' ' || cursor[1] == '\t')) {
            float x, y, z;
            if (position_count >= BZ_OBJ_MAX_POSITIONS) break;
            if (sscanf(cursor + 1, "%f %f %f", &x, &y, &z) == 3) {
                positions[position_count].x = x;
                positions[position_count].y = y;
                positions[position_count].z = z;
                ++position_count;
            }
        } else if (cursor[0] == 'f' &&
                   (cursor[1] == ' ' || cursor[1] == '\t')) {
            int indices[32];
            int count = 0;
            char *token = strtok(cursor + 1, " \t\r\n");

            while (token && count < 32) {
                int index = parse_face_index(token);
                if (index <= 0 || index > position_count) {
                    count = 0;
                    break;
                }
                indices[count++] = index - 1;
                token = strtok(NULL, " \t\r\n");
            }

            if (count >= 3) {
                int i;
                for (i = 1; i < count - 1; ++i) {
                    int tri[3];
                    int k;
                    tri[0] = indices[0];
                    tri[1] = indices[i];
                    tri[2] = indices[i + 1];

                    if (model->vertex_count + 3 >
                        BZ_MODEL_MAX_FACES * 3) {
                        fclose(file);
                        return 0;
                    }

                    for (k = 0; k < 3; ++k) {
                        BZModelVertex *out =
                            &model->vertices[model->vertex_count++];
                        BZModelPosition *in = &positions[tri[k]];
                        out->color = color;
                        out->x = in->x;
                        out->y = in->y;
                        out->z = in->z;
                    }
                }
            }
        }
    }

    fclose(file);
    model->loaded = (model->vertex_count >= 3);
    return model->loaded;
}

void bz_model_draw(const BZModel *model)
{
    if (!model || !model->loaded || model->vertex_count < 3) return;

    sceGumDrawArray(GU_TRIANGLES,
        GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D,
        model->vertex_count, 0, model->vertices);
}
