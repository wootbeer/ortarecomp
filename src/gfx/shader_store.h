/* What each shader of our own was made from (gfx/vsh_spec.h), so that they
 * can be made before they are drawn with:
 *
 * - setups.bin in the data folder keeps the vertex programs and fragment
 *   setups this player's games have drawn with. Their keys (and the ones in
 *   pipelines.bin) contain the build's shader sources, so an update that
 *   changed those used to leave every shader to be made again in play;
 *   now the keys are worked out again at the start and the shaders made.
 * - gfx/shader_list.inc, in the program, lists the draw settings met by
 *   whoever recorded it (--shader-list NAME), for a first start. It has
 *   nothing of the game's: a vertex program or pixel shader is named by its
 *   place in the order the game creates them (the same each time, from one
 *   file at its start), and taken from the player's own game then. */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "gfx/renderer.h"
#include "gfx/vsh_spec.h"

/* The game created one (game thread). code: pdo_vsh_gpu_code's words;
 * def: a D3DPIXELSHADERDEF's 60 words. */
void pdo_shaders_program(const uint32_t *code, uint32_t count);
void pdo_shaders_pixel(const uint32_t *def);

/* The rest: render thread. */

/* Reads setups.bin; keys changed by an update are changed there and in the
 * file of pipelines (head: its first two words). */
void pdo_shaders_load(const char *pipelines, const uint32_t head[2]);

/* A draw used it: kept in setups.bin. kind 0 a vertex program (n words, 8 an
 * instruction), 1 a fragment setup. */
void pdo_shaders_note(int kind, uint64_t key, const void *words, uint32_t n);

/* The words of a key, or NULL. Valid until the next call here. */
const uint32_t *pdo_shaders_words(uint64_t key, uint32_t *n);

/* The i-th vertex program known from setups.bin, or 0. */
uint64_t pdo_shaders_saved_program(uint32_t i);

/* The shipped list: calls back for each vertex program (ps NULL) and
 * pipeline whose parts the game has created by now, each once; from the
 * start again after pdo_shaders_list_restart (pipelines only). */
void pdo_shaders_list_poll(void (*got)(const pdo_pipeline_state *ps, uint64_t program));
void pdo_shaders_list_restart(void);

/* --shader-list NAME: writes the list of what has been used into
 * NAME-orta.txt or NAME-pd1.txt (Orta can start pd1), when changed. */
void pdo_shaders_record_to(const char *name);
bool pdo_shaders_recording(void);
void pdo_shaders_record(const pdo_pipeline_state *(*pipeline)(int i));
