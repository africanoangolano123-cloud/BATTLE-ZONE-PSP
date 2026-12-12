#include <pspkernel.h>
#include <pspgu.h>
#include "arena.h"

typedef struct {
    unsigned int color;
    float x, y, z;
} TestVertex;

static TestVertex ground[] __attribute__((aligned(16))) = {
    {0xFF238A32, 0.0f, 272.0f, 0.5f},
    {0xFF238A32, 480.0f, 272.0f, 0.5f},
    {0xFF38A844, 0.0f, 125.0f, 0.5f},
    {0xFF238A32, 480.0f, 272.0f, 0.5f},
    {0xFF38A844, 480.0f, 125.0f, 0.5f},
    {0xFF38A844, 0.0f, 125.0f, 0.5f}
};

static TestVertex trunk[] __attribute__((aligned(16))) = {
    {0xFF493522, 220.0f, 170.0f, 0.2f},
    {0xFF493522, 250.0f, 170.0f, 0.2f},
    {0xFF66452B, 235.0f, 75.0f, 0.2f}
};

static TestVertex leaves[] __attribute__((aligned(16))) = {
    {0xFF236B2B, 180.0f, 105.0f, 0.1f},
    {0xFF398F36, 290.0f, 105.0f, 0.1f},
    {0xFF2E7D32, 235.0f, 20.0f, 0.1f},
    {0xFF236B2B, 195.0f, 65.0f, 0.1f},
    {0xFF398F36, 275.0f, 65.0f, 0.1f},
    {0xFF2E7D32, 235.0f, 5.0f, 0.1f}
};

void arena_init(void)
{
}

void arena_update(void)
{
}

void arena_draw(void)
{
    sceGuClearColor(0xFFE8C99B);
    sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);

    sceGuDisable(GU_DEPTH_TEST);
    sceGuDisable(GU_CULL_FACE);

    sceKernelDcacheWritebackInvalidateAll();

    sceGuDrawArray(GU_TRIANGLES,
        GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D,
        6, 0, ground);

    sceGuDrawArray(GU_TRIANGLES,
        GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D,
        3, 0, trunk);

    sceGuDrawArray(GU_TRIANGLES,
        GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D,
        6, 0, leaves);
}
