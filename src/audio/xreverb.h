#ifndef PDO_XREVERB_H
#define PDO_XREVERB_H

#include "audio/reverb.h"

#include <stdbool.h>
#include <stdint.h>

/*
 * The Xbox's I3DL2 reverb: effect 0 of the DSP effects image the game
 * downloads (dsstdfx.bin), on the I3DL2 send (mixbin 10), into the
 * four corner channels (mixbins 6-9).
 *
 * Its structure is written here from the effect's DSP code; every number it
 * runs on comes from the player's own files at run time: the effect's state
 * words from the image (pdo_xreverb_image), and the words DirectSound writes
 * into that state when the game sets a listener, computed by the game's own
 * recompiled conversion (src/hle/dsound_hle.c). From GunValkyrie Recomp;
 * see docs/orta-facts.md. Until a game loads the image (pd1 never does),
 * the mixer runs our own reverb (reverb.h) instead.
 */

/* The effect's state words, as long as the image says (PDO_XREVERB_STATE_WORDS),
 * and the part DirectSound rewrites for a listener. */
#define PDO_XREVERB_STATE_WORDS 554
#define PDO_XREVERB_CONV_FIRST  0x46
#define PDO_XREVERB_CONV_WORDS  66

/* Whether `state` (words of the image's effect 0) is the reverb this code
 * was written from. */
bool pdo_xreverb_image_ok(const uint32_t *state, int words);

/* Load the effect, as the DSP's first frame does. Until then the reverb is
 * silent. Not thread-safe on its own: the mixer calls these under its lock. */
void pdo_xreverb_image(const uint32_t *state);

/* A new listener: `conv` holds state words PDO_XREVERB_CONV_FIRST on, as
 * DirectSound's conversion left them (24 bits used; NULL: no change). The
 * conversion has already added the room level to the reflections' and the
 * reverb's levels. */
void pdo_xreverb_set(const pdo_i3dl2 *p, const uint32_t *conv);

/* Run `frames` frames (48 kHz) of the send through the reverb and add the
 * four channels (front left, front right, back left, back right) to out4. */
void pdo_xreverb_process(const float *send, float *out4, int frames);

#endif
