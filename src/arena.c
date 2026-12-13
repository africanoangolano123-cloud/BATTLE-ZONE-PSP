#include <math.h>
#include <pspkernel.h>
#include <pspgu.h>
#include <pspgum.h>

#include "arena.h"
#include "model.h"

#define GRID 28
#define STEP 1.8f
#define TERRAIN_VERTS (GRID * GRID * 6)
#define GROUND_TEX_SIZE 64

typedef struct {
    unsigned int color;
    float u, v;
    float x, y, z;
} GroundVertex;

typedef struct {
    unsigned int color;
    float x, y, z;
} Vertex;

static GroundVertex terrain[TERRAIN_VERTS] __attribute__((aligned(16)));
static unsigned int ground_texture[GROUND_TEX_SIZE * GROUND_TEX_SIZE] __attribute__((aligned(16)));
static int terrain_count = 0;
static BZModel palm_trunk_model;
static BZModel palm_crown_model;
static int palm_models_ready = 0;

static unsigned int noise_hash(int x, int y)
{
    unsigned int n = (unsigned int)(x * 374761393u + y * 668265263u);
    n = (n ^ (n >> 13)) * 1274126177u;
    return n ^ (n >> 16);
}

static void build_ground_texture(void)
{
    int x, y;
    for (y = 0; y < GROUND_TEX_SIZE; ++y) {
        for (x = 0; x < GROUND_TEX_SIZE; ++x) {
            unsigned int n = noise_hash(x, y);
            int grain = (int)(n & 31u) - 15;
            int broad = (int)((noise_hash(x / 8, y / 8) >> 4) & 15u) - 7;
            int r = 83 + grain + broad;
            int g = 91 + grain + broad;
            int b = 47 + grain / 2;
            if (((n >> 9) & 31u) == 0u) { r -= 22; g -= 18; b -= 10; }
            if (((n >> 15) & 63u) == 1u) { r += 24; g += 20; b += 12; }
            if (r < 0) r = 0; if (r > 255) r = 255;
            if (g < 0) g = 0; if (g > 255) g = 255;
            if (b < 0) b = 0; if (b > 255) b = 255;
            ground_texture[y * GROUND_TEX_SIZE + x] =
                0xFF000000u | ((unsigned int)r << 16) |
                ((unsigned int)g << 8) | (unsigned int)b;
        }
    }
}

static float terrain_height(float x, float z)
{
    float rolling = 0.48f * sinf(x * 0.19f) * cosf(z * 0.16f);
    float hill_a = 2.8f * expf(-((x + 10.0f) * (x + 10.0f) +
                                (z + 5.0f) * (z + 5.0f)) / 75.0f);
    float hill_b = 2.0f * expf(-((x - 9.0f) * (x - 9.0f) +
                                (z - 7.0f) * (z - 7.0f)) / 58.0f);
    float hill_c = 1.4f * expf(-((x + 2.0f) * (x + 2.0f) +
                                (z - 15.0f) * (z - 15.0f)) / 42.0f);
    float hills = rolling + hill_a + hill_b + hill_c;

    /* Flatten the far-right edge into a shallow tropical shoreline. */
    if (x > 20.0f) return -0.22f;
    if (x > 16.0f) return hills * (20.0f - x) / 4.0f;
    return hills;
}

static unsigned int terrain_color(float x, float z, float h)
{
    float road_center = 2.0f + 1.15f * sinf(z * 0.12f);
    if (x > 20.0f) return 0xFF3D9DBD;
    if (x > 17.0f) return 0xFFD5C18A;
    if (fabsf(x - road_center) < 1.75f && z > -23.0f && z < 23.0f)
        return 0xFF9B7548;
    if (h > 2.1f) return 0xFF347D32;
    if (h > 1.1f) return 0xFF398B35;
    if (z < -17.0f) return 0xFF3D8432;
    return 0xFF45943B;
}

static void put_vertex(float x, float z, float u, float vcoord)
{
    GroundVertex *v = &terrain[terrain_count++];
    v->x = x;
    v->y = terrain_height(x, z);
    v->z = z;
    v->u = u;
    v->v = vcoord;
    v->color = 0xFFFFFFFF;
}

static void put_triangle(float x1, float z1, float u1, float v1,
                         float x2, float z2, float u2, float v2,
                         float x3, float z3, float u3, float v3)
{
    put_vertex(x1, z1, u1, v1);
    put_vertex(x2, z2, u2, v2);
    put_vertex(x3, z3, u3, v3);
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

            float u0 = (float)x * 1.5f;
            float v0 = (float)z * 1.5f;
            float u1 = u0 + 1.5f;
            float v1 = v0 + 1.5f;
            put_triangle(x0,z0,u0,v0, x1,z0,u1,v0, x0,z1,u0,v1);
            put_triangle(x1,z0,u1,v0, x1,z1,u1,v1, x0,z1,u0,v1);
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
    Vertex crown[96] __attribute__((aligned(16)));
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

    /* Layered broadleaf crown: overlapping radial leaf planes create a fuller silhouette. */
    {
        int leaf;
        for (leaf = 0; leaf < 8; ++leaf) {
            float a = leaf * 0.78539816f;
            float dx = cosf(a), dz = sinf(a);
            float sx = -dz, sz = dx;
            float reach = (1.15f + 0.12f * (leaf & 1)) * scale;
            float base_y = y + h + 0.10f * scale;
            float tip_y = y + h + top * (0.68f + 0.05f * (leaf & 1));
            float width = 0.62f * scale;
            unsigned int shade = (leaf & 1) ? leaf_a : leaf_b;
            tree_triangle(crown,&cn,shade,
                x - sx*width,base_y,z - sz*width,
                x + sx*width,base_y,z + sz*width,
                x + dx*reach,tip_y,z + dz*reach);
            tree_triangle(crown,&cn,leaf_a,
                x + sx*width,base_y,z + sz*width,
                x - sx*width,base_y,z - sz*width,
                x - dx*reach*0.72f,tip_y-0.18f*scale,z - dz*reach*0.72f);
            tree_triangle(crown,&cn,leaf_b,
                x - dx*reach*0.72f,tip_y-0.18f*scale,z - dz*reach*0.72f,
                x + dx*reach,tip_y,z + dz*reach,
                x,tip_y+0.28f*scale,z);
        }
    }

    sceGumDrawArray(GU_TRIANGLES,
        GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D,
        tn, 0, trunk);
    sceGumDrawArray(GU_TRIANGLES,
        GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D,
        cn, 0, crown);
}



/* A PSP-friendly palm: segmented trunk and individually shaped fronds. */
static void draw_palm(float x, float z, float scale)
{
    Vertex trunk[120] __attribute__((aligned(16)));
    Vertex leaves[63] __attribute__((aligned(16)));
    int tn = 0, ln = 0;
    float base = terrain_height(x, z);
    float bend = 0.28f * scale;
    float height = 4.3f * scale;
    int seg, side, leaf;
    const unsigned int bark_a = 0xFF65472D;
    const unsigned int bark_b = 0xFF493522;
    const unsigned int green_a = 0xFF287A32;
    const unsigned int green_b = 0xFF4BA43D;

    for (seg = 0; seg < 5; ++seg) {
        float y0 = base + height * ((float)seg / 5.0f);
        float y1 = base + height * ((float)(seg + 1) / 5.0f);
        float cx0 = x + bend * ((float)seg / 5.0f);
        float cx1 = x + bend * ((float)(seg + 1) / 5.0f);
        float r0 = 0.20f * scale * (1.0f - 0.30f * seg / 5.0f);
        float r1 = 0.20f * scale * (1.0f - 0.30f * (seg + 1) / 5.0f);
        for (side = 0; side < 4; ++side) {
            float a0 = side * 1.5707963f;
            float a1 = (side + 1) * 1.5707963f;
            float x00 = cx0 + cosf(a0) * r0, z00 = z + sinf(a0) * r0;
            float x01 = cx0 + cosf(a1) * r0, z01 = z + sinf(a1) * r0;
            float x10 = cx1 + cosf(a0) * r1, z10 = z + sinf(a0) * r1;
            float x11 = cx1 + cosf(a1) * r1, z11 = z + sinf(a1) * r1;
            unsigned int bark = (side & 1) ? bark_a : bark_b;
            tree_triangle(trunk,&tn,bark,x00,y0,z00,x01,y0,z01,x11,y1,z11);
            tree_triangle(trunk,&tn,bark,x00,y0,z00,x11,y1,z11,x10,y1,z10);
        }
    }

    {
        float crown_x = x + bend;
        float crown_y = base + height;
        for (leaf = 0; leaf < 7; ++leaf) {
            float a = leaf * 0.8975979f;
            float dx = cosf(a), dz = sinf(a);
            float sx = -dz, sz = dx;
            float reach = 2.75f * scale;
            float mx = crown_x + dx * reach * 0.52f;
            float mz = z + dz * reach * 0.52f;
            float my = crown_y - 0.22f * scale;
            float tx = crown_x + dx * reach;
            float tz = z + dz * reach;
            float ty = crown_y - 0.82f * scale;
            float width = 0.38f * scale;
            unsigned int leaf_color = (leaf & 1) ? green_a : green_b;

            tree_triangle(leaves,&ln,leaf_color,
                crown_x,crown_y,z,
                mx + sx*width,my,mz + sz*width,
                tx,ty,tz);
            tree_triangle(leaves,&ln,green_a,
                crown_x,crown_y,z,
                tx,ty,tz,
                mx - sx*width,my,mz - sz*width);
            tree_triangle(leaves,&ln,green_b,
                mx + sx*width,my,mz + sz*width,
                mx - sx*width,my,mz - sz*width,
                tx,ty,tz);
        }
    }

    sceGumDrawArray(GU_TRIANGLES,
        GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D,
        tn, 0, trunk);
    sceGumDrawArray(GU_TRIANGLES,
        GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D,
        ln, 0, leaves);
}

/* Small timber-and-metal field shelter with a raised pitched roof. */
static void draw_field_hut(float x, float z, float scale)
{
    Vertex v[72] __attribute__((aligned(16)));
    int n = 0;
    float y = terrain_height(x, z);
    float w = 2.1f * scale, d = 1.8f * scale, h = 1.75f * scale;
    float roof_h = 0.85f * scale;
    unsigned int wall = 0xFF88734E;
    unsigned int dark = 0xFF51432F;
    unsigned int roof = 0xFF4C5550;
    unsigned int roof_light = 0xFF687269;

    /* Front and rear walls, plus side walls. */
    tree_triangle(v,&n,wall,x-w,y,z-d,x+w,y,z-d,x+w,y+h,z-d);
    tree_triangle(v,&n,wall,x-w,y,z-d,x+w,y+h,z-d,x-w,y+h,z-d);
    tree_triangle(v,&n,dark,x+w,y,z+d,x-w,y,z+d,x-w,y+h,z+d);
    tree_triangle(v,&n,dark,x+w,y,z+d,x-w,y+h,z+d,x+w,y+h,z+d);
    tree_triangle(v,&n,wall,x-w,y,z+d,x-w,y,z-d,x-w,y+h,z-d);
    tree_triangle(v,&n,wall,x-w,y,z+d,x-w,y+h,z-d,x-w,y+h,z+d);
    tree_triangle(v,&n,dark,x+w,y,z-d,x+w,y,z+d,x+w,y+h,z+d);
    tree_triangle(v,&n,dark,x+w,y,z-d,x+w,y+h,z+d,x+w,y+h,z-d);

    /* Two sloping roof planes and triangular gable ends. */
    tree_triangle(v,&n,roof,x-w-0.25f*scale,y+h,z-d-0.25f*scale,
        x+w+0.25f*scale,y+h,z-d-0.25f*scale,x,y+h+roof_h,z-d-0.25f*scale);
    tree_triangle(v,&n,roof_light,x-w-0.25f*scale,y+h,z+d+0.25f*scale,
        x,y+h+roof_h,z+d+0.25f*scale,x+w+0.25f*scale,y+h,z+d+0.25f*scale);
    tree_triangle(v,&n,roof,x-w-0.25f*scale,y+h,z-d-0.25f*scale,
        x,y+h+roof_h,z-d-0.25f*scale,x,y+h+roof_h,z+d+0.25f*scale);
    tree_triangle(v,&n,roof_light,x+w+0.25f*scale,y+h,z-d-0.25f*scale,
        x+w+0.25f*scale,y+h,z+d+0.25f*scale,x,y+h+roof_h,z+d+0.25f*scale);

    /* Dark doorway on the front wall. */
    tree_triangle(v,&n,dark,x-0.42f*scale,y,z-d-0.012f,
        x+0.42f*scale,y,z-d-0.012f,x+0.42f*scale,y+1.25f*scale,z-d-0.012f);
    tree_triangle(v,&n,dark,x-0.42f*scale,y,z-d-0.012f,
        x+0.42f*scale,y+1.25f*scale,z-d-0.012f,x-0.42f*scale,y+1.25f*scale,z-d-0.012f);

    sceGumDrawArray(GU_TRIANGLES,
        GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D,
        n, 0, v);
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

static void draw_palm_asset(float x, float z, float scale)
{
    ScePspFVector3 position;
    ScePspFVector3 size;

    if (!palm_models_ready) {
        draw_palm(x, z, scale);
        return;
    }

    position.x = x;
    position.y = terrain_height(x, z);
    position.z = z;
    size.x = scale;
    size.y = scale;
    size.z = scale;

    sceGumPushMatrix();
    sceGumTranslate(&position);
    sceGumScale(&size);
    bz_model_draw(&palm_trunk_model);
    bz_model_draw(&palm_crown_model);
    sceGumPopMatrix();
}

void arena_init(void)
{
    palm_models_ready =
        bz_model_load_obj(&palm_trunk_model,
            "ms0:/PSP/GAME/BATTLE-ZONE/assets/palm_trunk.obj",
            0xFF62452D) &&
        bz_model_load_obj(&palm_crown_model,
            "ms0:/PSP/GAME/BATTLE-ZONE/assets/palm_crown.obj",
            0xFF287A32);
    build_ground_texture();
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

    /* Depth uses the PSP's reversed depth range configured in main.c. */
    sceGuEnable(GU_DEPTH_TEST);
    sceGuDepthFunc(GU_GEQUAL);
    sceGuDisable(GU_CULL_FACE);
    sceGuFog(48.0f, 125.0f, 0xFF9CC9E8);
    sceGuEnable(GU_FOG);

    sceGumMatrixMode(GU_PROJECTION);
    sceGumLoadIdentity();
    sceGumPerspective(55.0f, 16.0f / 9.0f, 0.5f, 180.0f);

    sceGumMatrixMode(GU_VIEW);
    sceGumLoadIdentity();
    sceGumLookAt(&eye, &target, &up);

    sceGumMatrixMode(GU_MODEL);
    sceGumLoadIdentity();

    sceKernelDcacheWritebackInvalidateAll();
    sceGuEnable(GU_TEXTURE_2D);
    sceGuTexMode(GU_PSM_8888, 0, 0, GU_TRUE);
    sceGuTexImage(0, GROUND_TEX_SIZE, GROUND_TEX_SIZE,
                  GROUND_TEX_SIZE, ground_texture);
    sceGuTexFunc(GU_TFX_MODULATE, GU_TCC_RGB);
    sceGuTexFilter(GU_LINEAR, GU_LINEAR);
    sceGuTexWrap(GU_REPEAT, GU_REPEAT);
    sceGuTexScale(1.0f, 1.0f);
    sceGuTexOffset(0.0f, 0.0f);
    sceGumDrawArray(GU_TRIANGLES,
        GU_TEXTURE_32BITF | GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D,
        terrain_count, 0, terrain);
    sceGuDisable(GU_TEXTURE_2D);

    draw_tree(-12.0f, -5.0f, 1.4f);
    draw_tree(-8.0f, 3.0f, 1.0f);
    draw_tree(10.0f, -7.0f, 1.25f);
    draw_tree(14.0f, 5.0f, 1.1f);
    draw_tree(-2.0f, -13.0f, 0.9f);
    draw_tree(5.0f, 12.0f, 0.85f);

    /* Tall palms frame the clearing and shoreline. */
    draw_palm_asset(-18.0f, -8.0f, 1.05f);
    draw_palm_asset(-15.0f, 12.0f, 0.95f);
    draw_palm_asset(15.0f, -12.0f, 1.0f);
    draw_palm_asset(18.0f, 11.0f, 1.1f);
    draw_palm_asset(7.0f, 19.0f, 0.85f);

    /* A small military field shelter anchors the playable area. */
    draw_field_hut(-7.0f, -8.0f, 1.0f);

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

    sceGuDisable(GU_FOG);
}
