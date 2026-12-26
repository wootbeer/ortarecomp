/*
 * The text over the movies, kept in step when the game is held.
 *
 * Some movies have lines of text drawn over them, each with a start and an
 * end in seconds (tables at 0x003CDB88, by language and movie). The time
 * they are compared with is not the movie's: 0x001AF5F0 counts it from the
 * console's clock (rdtsc) since the movie began. While the options menu is
 * open, or the app is in the background (Android), the movie stands still
 * but that clock went on, and the text came too early by as long as that,
 * or not at all.
 */

#include "recomp_types.h"
#include "gfx/renderer.h"

#define TSC_HZ 733333333ull     /* the console's, as xbox_ReadTimeStampCounter gives it */

/* The game's own clock read (ecx: where the 64-bit count goes; ret): the
 * movie text's, and the 14 ms check at the end of a frame (0x0003E0F0).
 * The time the game was held is taken off, as from its vblank clock
 * (d3d_hle.c). */
void sub_00291930(void)
{
    uint64_t held = pdo_gfx_paused_ns();    /* only differences are used */
    uint64_t now = xbox_ReadTimeStampCounter();

    now -= held / 1000000000ull * TSC_HZ + held % 1000000000ull * TSC_HZ / 1000000000ull;
    g_eax = (uint32_t)now;
    g_edx = (uint32_t)(now >> 32);
    MEM32(g_ecx) = g_eax;
    MEM32(g_ecx + 4) = g_edx;
    g_esp += 4;
}
