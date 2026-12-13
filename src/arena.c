#include <math.h>
#include <pspkernel.h>
#include <pspgu.h>
#include <pspgum.h>

#include "arena.h"

#define GRID 28
#define STEP 1.8f
#define TERRAIN_VERTS (GRID * GRID * 6)

typedef struct {
    unsigned int color;
    float x, y, z;
} Vertex;

static Vertex terrain[TERRAIN_VERTS] __attribute__((aligned(16)));
static int terrain_count = 0;

static float terrain_height(float x, float z)
{
    float rolling = 0.48f * sinf(x * 0.19f) * cosf(z * 0.16f);
    float hill_a = 2.8f * expf(-((x + 10.0f) * (x + 10.0f) +
                                (z + 5.0f) * (z + 5.0f)) / 75.0f);
    float hill_b = 2.0f * expf(-((x - 9.0f) * (x - 9.0f) +
                                (z - 7.0f) * (z - 7.0f)) / 58.0f);
    float hill_c = 1.4f * expf(-((x + 2.0f) * (x + 2.0f) +
                                (z - 15.0f) * (z - 15.0f)) / 42.0f);
    return rolling + hill_a + hill_b + hill_c;
}

static unsigned int terrain_color(float x, float z, float h)
{
    if (h > 2.1f) return 0xFF347D32;
    if (h > 1.1f) return 0xFF398B35;
    if (z < -17.0f) return 0xFF3D8432;
    if (x > 17.0f && z > 7.0f) return 0xFF4C9DBB;
    if (fabsf(x - 3.0f) < 1.45f && z > -16.0f && z < 16.0f)
        return 0xFF9A7547;
    if (fabsf(x + 3.2f) < 0.75f && z > -12.0f && z < 13.0f)
        return 0xFF8C6A43;
    return 0xFF45943B;
}

static void put_vertex(float x, float z)
{
    Vertex *v = &terrain[terrain_count++];
    float h = terrain_height(x, z);
    v->x = x;
    v->y = h;
    v->z = z;
    v->color = terrain_color(x, z, h);
}

static void put_triangle(float x1, float z1, float x2, float z2,
                         float x3, float z3)
{
    put_vertex(x1, z1);
    put_vertex(x2, z2);
    put_vertex(x3, z3);
}

static void build_terrain(void)
{
    int x, z;
    terrain_count = 0;

    for (z = 0; z < GRID; ++z) {
        for (x = 0; x < GRID; ++x) {
            float x0 = (x - GRID / 2) * STEP;
            float z0 = (z - GRID / 2) * STEP;
            float x1 = x0 + STEP;
            float z1 = z0 + STEP;

            put_triangle(x0, z0, x1, z0, x0, z1);
            put_triangle(x1, z0, x1, z1, x0, z1);
        }
    }
}

static void add_tree_vertex(Vertex *v, int *count,
                            unsigned int color, float x, float y, float z)
{
    v[*count].color = color;
    v[*count].x = x;
    v[*count].y = y;
    v[*count].z = z;
    ++(*count);
}

static void tree_triangle(Vertex *v, int *n, unsigned int color,
                          float ax, float ay, float az,
                          float bx, float by, float bz,
                          float cx, float cy, float cz)
{
    add_tree_vertex(v, n, color, ax, ay, az);
    add_tree_vertex(v, n, color, bx, by, bz);
    add_tree_vertex(v, n, color, cx, cy, cz);
}

static void draw_tree(float x, float z, float scale)
{
    Vertex trunk[36] __attribute__((aligned(16)));
    Vertex crown[24] __attribute__((aligned(16)));
    int tn = 0, cn = 0;
    float y = terrain_height(x, z);
    float w = 0.22f * scale;
    float h = 2.0f * scale;
    float top = 2.4f * scale;
    float cx = x, cz = z;
    unsigned int bark = 0xFF493522;
    unsigned int leaf_a = 0xFF236B2B;
    unsigned int leaf_b = 0xFF398F36;

    /* Four sides of a low-poly square trunk. */
    tree_triangle(trunk,&tn,bark,cx-w,y,cz-w,cx+w,y,cz-w,cx+w,y+h,cz-w);
    tree_triangle(trunk,&tn,bark,cx-w,y,cz-w,cx+w,y+h,cz-w,cx-w,y+h,cz-w);
    tree_triangle(trunk,&tn,bark,cx+w,y,cz+w,cx-w,y,cz+w,cx-w,y+h,cz+w);
    tree_triangle(trunk,&tn,bark,cx+w,y,cz+w,cx-w,y+h,cz+w,cx+w,y+h,cz+w);
    tree_triangle(trunk,&tn,bark,cx-w,y,cz+w,cx-w,y,cz-w,cx-w,y+h,cz-w);
    tree_triangle(trunk,&tn,bark,cx-w,y,cz+w,cx-w,y+h,cz-w,cx-w,y+h,cz+w);
    tree_triangle(trunk,&tn,bark,cx+w,y,cz-w,cx+w,y,cz+w,cx+w,y+h,cz+w);
    tree_triangle(trunk,&tn,bark,cx+w,y,cz-w,cx+w,y+h,cz+w,cx+w,y+h,cz-w);
    tree_triangle(trunk,&tn,bark,cx-w,y+h,cz-w,cx+w,y+h,cz-w,cx+w,y+h,cz+w);
    tree_triangle(trunk,&tn,bark,cx-w,y+h,cz-w,cx+w,y+h,cz+w,cx-w,y+h,cz+w);
    tree_triangle(trunk,&tn,bark,cx-w,y,cz+w,cx+w,y,cz+w,cx+w,y,cz-w);
    tree_triangle(trunk,&tn,bark,cx-w,y,cz+w,cx+w,y,cz-w,cx-w,y,cz-w);

    /* Four triangular faces form a simple tropical canopy. */
    tree_triangle(crown,&cn,leaf_a,x-1.35f*scale,y+h-0.1f*scale,z,
                  x+1.35f*scale,y+h-0.1f*scale,z,
                  x,y+h+top,z);
    tree_triangle(crown,&cn,leaf_b,x,y+h-0.1f*scale,z-1.25f*scale,
                  x,y+h-0.1f*scale,z+1.25f*scale,
                  x,y+h+top,z);
    tree_triangle(crown,&cn,leaf_a,x-1.35f*scale,y+h-0.1f*scale,z,
                  x,y+h-0.1f*scale,z-1.25f*scale,
                  x,y+h+top,z);
    tree_triangle(crown,&cn,leaf_b,x,y+h-0.1f*scale,z+1.25f*scale,
                  x+1.35f*scale,y+h-0.1f*scale,z,
                  x,y+h+top,z);

    sceGumDrawArray(GU_TRIANGLES,
        GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D,
        tn, 0, trunk);
    sceGumDrawArray(GU_TRIANGLES,
        GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D,
        cn, 0, crown);
}


static void draw_rock(float x, float z, float scale)
{
    Vertex v[24] __attribute__((aligned(16)));
    int n = 0;
    float y = terrain_height(x, z) + 0.12f * scale;
    float w = 0.72f * scale;
    float h = 0.82f * scale;
    unsigned int stone = 0xFF77766B;
    unsigned int shade = 0xFF55594F;

    tree_triangle(v,&n,stone,x-w,y,z-w,x+w,y,z-w,x,y+h,z);
    tree_triangle(v,&n,shade,x+w,y,z-w,x+w,y,z+w,x,y+h,z);
    tree_triangle(v,&n,stone,x+w,y,z+w,x-w,y,z+w,x,y+h,z);
    tree_triangle(v,&n,shade,x-w,y,z+w,x-w,y,z-w,x,y+h,z);
    tree_triangle(v,&n,shade,x-w,y,z-w,x,y,z,x+w,y,z-w);
    tree_triangle(v,&n,stone,x+w,y,z-w,x,y,z,x+w,y,z+w);
    tree_triangle(v,&n,shade,x+w,y,z+w,x,y,z,x-w,y,z+w);
    tree_triangle(v,&n,stone,x-w,y,z+w,x,y,z,x-w,y,z-w);

    sceGumDrawArray(GU_TRIANGLES,
        GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D,
        n, 0, v);
}

static void draw_bush(float x, float z, float scale)
{
    Vertex v[12] __attribute__((aligned(16)));
    int n = 0;
    float y = terrain_height(x, z);
    unsigned int dark = 0xFF1F682C;
    unsigned int light = 0xFF3C963C;

    tree_triangle(v,&n,dark,x-scale,y,z,x+scale,y,z,x,y+1.0f*scale,z);
    tree_triangle(v,&n,light,x,y,z-scale,x,y,z+scale,x,y+0.9f*scale,z);
    tree_triangle(v,&n,dark,x-scale*0.7f,y,z,x,y,z-scale,x,y+0.75f*scale,z);
    tree_triangle(v,&n,light,x,y,z+scale,x+scale*0.7f,y,z,x,y+0.75f*scale,z);

    sceGumDrawArray(GU_TRIANGLES,
        GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D,
        n, 0, v);
}

void arena_init(void)
{
    build_terrain();
    sceKernelDcacheWritebackInvalidateAll();
}

void arena_update(void)
{
}

void arena_draw(void)
{
    ScePspFVector3 eye = {0.0f, 11.0f, 29.0f};
    ScePspFVector3 target = {0.0f, 0.5f, -1.5f};
    ScePspFVector3 up = {0.0f, 1.0f, 0.0f};

    sceGuClearColor(0xFF9CC9E8);
    sceGuClearDepth(0);
    sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);

    sceGuEnable(GU_DEPTH_TEST);
    sceGuDepthFunc(GU_GEQUAL);
    sceGuDisable(GU_CULL_FACE);

    sceGumMatrixMode(GU_PROJECTION);
    sceGumLoadIdentity();
    sceGumPerspective(55.0f, 16.0f / 9.0f, 0.5f, 180.0f);

    sceGumMatrixMode(GU_VIEW);
    sceGumLoadIdentity();
    sceGumLookAt(&eye, &target, &up);

    sceGumMatrixMode(GU_MODEL);
    sceGumLoadIdentity();

    sceKernelDcacheWritebackInvalidateAll();
    sceGumDrawArray(GU_TRIANGLES,
        GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D,
        terrain_count, 0, terrain);

    draw_tree(-12.0f, -5.0f, 1.4f);
    draw_tree(-8.0f, 3.0f, 1.0f);
    draw_tree(10.0f, -7.0f, 1.25f);
    draw_tree(14.0f, 5.0f, 1.1f);
    draw_tree(-2.0f, -13.0f, 0.9f);
    draw_tree(5.0f, 12.0f, 0.85f);

    /* Rocky edges and tropical undergrowth. */
    draw_rock(-15.0f, 2.0f, 1.15f);
    draw_rock(-10.0f, 11.0f, 0.85f);
    draw_rock(7.0f, 16.0f, 1.0f);
    draw_rock(16.0f, -2.0f, 1.25f);
    draw_rock(-4.0f, -16.0f, 0.8f);

    draw_bush(-14.0f, -8.0f, 1.2f);
    draw_bush(-6.0f, 8.0f, 0.9f);
    draw_bush(8.0f, -13.0f, 1.1f);
    draw_bush(13.0f, 10.0f, 1.0f);
    draw_bush(-1.0f, 16.0f, 0.8f);
    draw_bush(17.0f, 8.0f, 1.1f);
}
