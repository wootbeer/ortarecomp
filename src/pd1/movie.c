/*
 * pd1's screen quads and its movies.
 *
 * pd1 composes its frame from full-screen layers through a sprite batch
 * that writes pretransformed quads: pixels 0..640 with texels 0.5..640.5,
 * bilinear (the tables at 0x007C5A40 on). That is exact where the centre
 * of pixel n is at n, as on the console: pixel n shows texel n alone. Our
 * pixel centres are at n + 0.5, so every pixel fell between two texels,
 * both ways: at 1x the whole picture was four texels averaged, blurred.
 * The batch's two writers of upright quads end here with the texture
 * coordinates half a pixel back. The corners stay, so the quad still
 * covers the pixels it did.
 *
 * Its movies are the layer with texture 2, drawn bilinear over the
 * software frame (docs/orta-facts.md); pdo_pd1_movie_texture tells it to
 * src/hle/d3d_hle.c for Display > Movies.
 */

#include "recomp_types.h"

#include <stdbool.h>

#define TEXTURES        0x0098DD88u     /* -> the textures by number */
#define MOVIE_OPEN      0x0096D4C8u     /* 1 while a movie is open */
#define MOVIE_TEXTURE   2u

/* Four vertices of 0x20 bytes from top left, clockwise: x, y, z, 1/w,
 * diffuse, specular, u, v. */
static void half_pixel_back(uint32_t q)
{
    float x0 = MEMF(q), y0 = MEMF(q + 4), x1 = MEMF(q + 0x40), y1 = MEMF(q + 0x44);
    float u0 = MEMF(q + 0x18), v0 = MEMF(q + 0x1C), u1 = MEMF(q + 0x58), v1 = MEMF(q + 0x5C);
    float du, dv;

    if (!(x1 > x0) || !(y1 > y0))
        return;
    /* upright only, the texture too. The top right v isn't asked: pd1's
     * two-corner writer takes it from the wrong field, the second corner's
     * specular colour, 0 in all it draws, for a v of 0.5. The console's
     * picture has that half texel of slant as well, so it stays. */
    if (MEMF(q + 0x20) != x1 || MEMF(q + 0x24) != y0 || MEMF(q + 0x60) != x0 || MEMF(q + 0x64) != y1 ||
        MEMF(q + 0x38) != u1 || MEMF(q + 0x78) != u0 || MEMF(q + 0x7C) != v1)
        return;
    du = 0.5f * (u1 - u0) / (x1 - x0);
    dv = 0.5f * (v1 - v0) / (y1 - y0);
    for (uint32_t i = 0; i < 4; i++) {
        MEMF(q + 0x20 * i + 0x18) -= du;
        MEMF(q + 0x20 * i + 0x1C) -= dv;
    }
}

/* A quad from its four corners (ecx the vertices, edx the corners; z and
 * 1/w on the stack) */
extern void sub_001B66E0_gen(void);
void sub_001B66E0(void)
{
    uint32_t q = g_ecx;
    sub_001B66E0_gen();
    half_pixel_back(q);
}

/* A quad from two opposite corners (the same arguments) */
extern void sub_001B6760_gen(void);
void sub_001B6760(void)
{
    uint32_t q = g_ecx;
    sub_001B6760_gen();
    half_pixel_back(q);
}

bool pdo_pd1_movie_texture(uint32_t texture)
{
    uint32_t list = MEM32(TEXTURES);
    return texture && list && MEM32(MOVIE_OPEN) && texture == MEM32(list + 4 * MOVIE_TEXTURE);
}
