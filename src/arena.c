#include <math.h>
#include <pspgu.h>
#include <pspgum.h>

#include "arena.h"

#define GRID 18
#define STEP 2.0f
#define MAX_TERRAIN_VERTS (GRID * GRID * 6)

typedef struct {
    unsigned int color;
    float x, y, z;
} Vertex;

static Vertex terrain[MAX_TERRAIN_VERTS];
static int terrain_count = 0;

static Vertex sea[] = {
    {0xFFB86A24, -45.0f, -0.45f, -45.0f},
    {0xFFB86A24,  45.0f, -0.45f, -45.0f},
    {0xFFB86A24, -45.0f, -0.45f,  45.0f},
    {0xFFB86A24,  45.0f, -0.45f,  45.0f}
};

static float ground_height(float x, float z)
{
    float hills = 0.65f * sinf(x * 0.22f) * cosf(z * 0.18f);
    float ridge = 1.7f * expf(-((x + 7.0f) * (x + 7.0f) +
                               (z + 5.0f) * (z + 5.0f)) / 42.0f);
    float mound = 1.1f * expf(-((x - 8.0f) * (x - 8.0f) +
                               (z - 4.0f) * (z - 4.0f)) / 30.0f);
    return hills + ridge + mound;
}

static unsigned int ground_color(float x, float z, float h)
{
    if (h > 1.35f) return 0xFF347A35;
    if (h > 0.65f) return 0xFF398B3D;
    if (z < -12.0f) return 0xFF4C9A45;
    if (x > 9.0f && z > 4.0f) return 0xFFB6A16B;
    return 0xFF3C9145;
}

static void add_vertex(float x, float z)
{
    Vertex *v = &terrain[terrain_count++];
    float h = ground_height(x, z);
    v->x = x;
    v->y = h;
    v->z = z;
    v->color = ground_color(x, z, h);
}

static void add_triangle(float x1, float z1, float x2, float z2,
                         float x3, float z3)
{
    add_vertex(x1, z1);
    add_vertex(x2, z2);
    add_vertex(x3, z3);
}

static void build_terrain(void)
{
    int x, z;
    terrain_count = 0;

    for (z = 0; z < GRID; z++) {
        for (x = 0; x < GRID; x++) {
            float x0 = (x - GRID / 2) * STEP;
            float z0 = (z - GRID / 2) * STEP;
            float x1 = x0 + STEP;
            float z1 = z0 + STEP;

            add_triangle(x0, z0, x1, z0, x0, z1);
            add_triangle(x1, z0, x1, z1, x0, z1);
        }
    }
}

static void draw_tree(float x, float z, float scale)
{
    Vertex trunk[] = {
        {0xFF493522, x - 0.16f*scale, 0.0f, z},
        {0xFF493522, x + 0.16f*scale, 0.0f, z},
        {0xFF66452B, x, 2.2f*scale, z},
        {0xFF493522, x - 0.16f*scale, 0.0f, z},
        {0xFF66452B, x, 2.2f*scale, z},
        {0xFF493522, x, 0.0f, z + 0.22f*scale}
    };
    Vertex leaves[] = {
        {0xFF236B2B, x - 1.0f*scale, 1.7f*scale, z},
        {0xFF398F36, x + 1.0f*scale, 1.7f*scale, z},
        {0xFF2E7D32, x, 3.5f*scale, z},
        {0xFF236B2B, x, 1.7f*scale, z - 1.0f*scale},
        {0xFF398F36, x, 1.7f*scale, z + 1.0f*scale},
        {0xFF2E7D32, x, 3.5f*scale, z}
    };

    sceGuDisable(GU_CULL_FACE);
    sceGumDrawArray(GU_TRIANGLES,
        GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D,
        6, 0, trunk);
    sceGumDrawArray(GU_TRIANGLES,
        GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D,
        6, 0, leaves);
    sceGuEnable(GU_CULL_FACE);
}

void arena_init(void)
{
    build_terrain();
}

void arena_update(void)
{
}

void arena_draw(void)
{
    ScePspFVector3 eye = {0.0f, 10.0f, 24.0f};
    ScePspFVector3 center = {0.0f, 0.0f, 0.0f};
    ScePspFVector3 up = {0.0f, 1.0f, 0.0f};

    sceGuClearColor(0xFF9BC9E8);
    sceGuClearDepth(0);
    sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);

    sceGumMatrixMode(GU_PROJECTION);
    sceGumLoadIdentity();
    sceGumPerspective(55.0f, 16.0f / 9.0f, 0.5f, 150.0f);

    sceGumMatrixMode(GU_VIEW);
    sceGumLoadIdentity();
    sceGumLookAt(&eye, &center, &up);

    sceGumMatrixMode(GU_MODEL);
    sceGumLoadIdentity();

    sceGuDisable(GU_CULL_FACE);
    sceGumDrawArray(GU_TRIANGLE_STRIP,
        GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D,
        4, 0, sea);
    sceGuEnable(GU_CULL_FACE);

    sceGumDrawArray(GU_TRIANGLES,
        GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D,
        terrain_count, 0, terrain);

    draw_tree(-12.0f, -5.0f, 1.2f);
    draw_tree(-9.0f, 2.0f, 0.9f);
    draw_tree(11.0f, -7.0f, 1.1f);
    draw_tree(14.0f, 5.0f, 1.0f);
    draw_tree(-2.0f, -13.0f, 0.8f);
}
