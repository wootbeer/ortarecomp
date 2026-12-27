/* The setups our own shaders are made from: see shader_store.h. */
#include "gfx/shader_store.h"
#include "config.h"
#include "guest/program.h"

#include <SDL3/SDL.h>
#include <stdio.h>
#include <string.h>

/* A change to what the words mean (pdo_vsh_gpu_code, pdo_fs_spec_blob)
 * needs another number, here and a new recording of shader_list.inc. */
#define STORE_MAGIC 0x31534450u         /* "PDS1" */

#define PS_AT    54                     /* a fragment setup's words from here: the pixel shader's own */
#define PS_WORDS (PDO_FS_SPEC_WORDS - PS_AT)

/* ── What the game created ────────────────────────────────────────────── */

typedef struct { uint32_t *w, n; } blob;
static SDL_SpinLock made_lock;
static blob *made_vs, *made_ps;         /* each different one once, in order; w never freed */
static uint32_t nmade_vs, nmade_ps;
static SDL_AtomicInt made_count;        /* both together: changed when there are more */

static void made_add(blob **list, uint32_t *count, const uint32_t *w, uint32_t n)
{
    blob b = { NULL, n }, *more;

    SDL_LockSpinlock(&made_lock);
    for (uint32_t i = 0; i < *count; i++)
        if ((*list)[i].n == n && !memcmp((*list)[i].w, w, n * 4)) {
            SDL_UnlockSpinlock(&made_lock);
            return;
        }
    more = SDL_realloc(*list, (*count + 1) * sizeof *more);
    if (more) {
        *list = more;
        b.w = SDL_malloc(n * 4);
        if (b.w) {
            memcpy(b.w, w, n * 4);
            more[(*count)++] = b;
            SDL_AddAtomicInt(&made_count, 1);
        }
    }
    SDL_UnlockSpinlock(&made_lock);
}

static bool made_get(blob *const *list, const uint32_t *count, uint32_t i, blob *out)
{
    bool ok;
    SDL_LockSpinlock(&made_lock);
    ok = i < *count;
    if (ok)
        *out = (*list)[i];
    SDL_UnlockSpinlock(&made_lock);
    return ok;
}

void pdo_shaders_program(const uint32_t *code, uint32_t count)
{
    if (count)
        made_add(&made_vs, &nmade_vs, code, count * 8);
}

void pdo_shaders_pixel(const uint32_t *def)
{
    uint32_t w[PS_WORDS];
    pdo_fs_spec_pixel(def, (int32_t *)w);
    made_add(&made_ps, &nmade_ps, w, PS_WORDS);
}

/* ── setups.bin ───────────────────────────────────────────────────────── */

typedef struct { uint64_t key; uint32_t kind, n; uint32_t *w; bool used; } setup;
static setup *setups;
static uint32_t nsetups, cap_setups;
static bool changed;                    /* since the last recording */

static setup *setup_find(uint64_t key)
{
    for (uint32_t i = 0; i < nsetups; i++)
        if (setups[i].key == key)
            return &setups[i];
    return NULL;
}

static setup *setup_add(uint32_t kind, uint64_t key, const void *words, uint32_t n, bool used)
{
    setup *s;

    if (nsetups == cap_setups) {
        uint32_t cap = cap_setups ? cap_setups * 2 : 256;
        s = SDL_realloc(setups, cap * sizeof *s);
        if (!s)
            return NULL;
        setups = s;
        cap_setups = cap;
    }
    s = &setups[nsetups];
    s->w = SDL_malloc(n * 4);
    if (!s->w)
        return NULL;
    memcpy(s->w, words, n * 4);
    s->key = key;
    s->kind = kind;
    s->n = n;
    s->used = used;
    nsetups++;
    return s;
}

static uint64_t key_of(uint32_t kind, const uint32_t *w, uint32_t n)
{
    return kind ? pdo_fs_spec_key((const int32_t *)w) : pdo_vsh_spec_key(w, n / 8);
}

static bool good(uint32_t kind, uint32_t n)
{
    return kind == 1 ? n == PDO_FS_SPEC_WORDS : kind == 0 && n && n % 8 == 0 && n <= 8 * 136;
}

static void store_path(char *path, size_t n)
{
    snprintf(path, n, "%ssetups.bin", pdo_data_dir());
}

static bool write_setup(SDL_IOStream *io, const setup *s)
{
    uint32_t h[4] = { s->kind, s->n, (uint32_t)s->key, (uint32_t)(s->key >> 32) };
    return SDL_WriteIO(io, h, sizeof h) == sizeof h && SDL_WriteIO(io, s->w, s->n * 4) == s->n * 4;
}

/* The whole file again (the first time, or after an update). */
static void store_write(void)
{
    char path[PDO_PATH_MAX], tmp[PDO_PATH_MAX + 8];
    uint32_t magic = STORE_MAGIC;
    SDL_IOStream *io;
    bool ok;

    store_path(path, sizeof path);
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    io = SDL_IOFromFile(tmp, "wb");
    if (!io)
        return;
    ok = SDL_WriteIO(io, &magic, 4) == 4;
    for (uint32_t i = 0; ok && i < nsetups; i++)
        if (setups[i].used)
            ok = write_setup(io, &setups[i]);
    ok = SDL_CloseIO(io) && ok;
    if (!ok || !SDL_RenamePath(tmp, path))
        SDL_RemovePath(tmp);
}

/* The new key of an old one; 0 when it is not known. */
static uint64_t renamed(const uint64_t *old, uint64_t key)
{
    for (uint32_t i = 0; i < nsetups; i++)
        if (old[i] == key)
            return setups[i].key;
    return 0;
}

static void rename_pipelines(const char *path, const uint32_t head[2], const uint64_t *old)
{
    size_t size = 0;
    uint8_t *d = SDL_LoadFile(path, &size), *to;
    char tmp[PDO_PATH_MAX + 8];
    uint32_t kept = 0, lost = 0;

    if (!d)
        return;
    if (size >= 8 && !memcmp(d, head, 8)) {
        to = d + 8;
        for (size_t o = 8; o + sizeof(pdo_pipeline_state) <= size; o += sizeof(pdo_pipeline_state)) {
            pdo_pipeline_state ps;
            bool ok = true;
            memcpy(&ps, d + o, sizeof ps);
            for (int k = 0; k < 2; k++) {
                uint32_t *half = k ? ps.fs_spec : ps.vsh_spec;
                uint64_t key = (uint64_t)half[1] << 32 | half[0];
                if (!key)
                    continue;
                key = renamed(old, key);
                ok = ok && key;
                half[0] = (uint32_t)key;
                half[1] = (uint32_t)(key >> 32);
            }
            if (!ok) {
                lost++;
                continue;
            }
            memcpy(to, &ps, sizeof ps);
            to += sizeof ps;
            kept++;
        }
        snprintf(tmp, sizeof tmp, "%s.tmp", path);
        if (!SDL_SaveFile(tmp, d, (size_t)(to - d)) || !SDL_RenamePath(tmp, path))
            SDL_RemovePath(tmp);
        SDL_Log("gfx: this build's shaders differ: %u saved pipelines kept for them, %u unknown left out", kept, lost);
    }
    SDL_free(d);
}

void pdo_shaders_load(const char *pipelines, const uint32_t head[2])
{
    char path[PDO_PATH_MAX];
    size_t size = 0, words, o = 1;
    uint32_t *d;
    uint64_t *old;
    bool differ = false;

    if (!pdo_vsh_spec_enabled())
        return;
    store_path(path, sizeof path);
    d = SDL_LoadFile(path, &size);
    words = size / 4;
    if (!d || !words || d[0] != STORE_MAGIC) {
        SDL_free(d);
        store_write();                  /* a new one, for pdo_shaders_note to add to */
        return;
    }
    old = SDL_malloc((words / 5 + 1) * sizeof *old);
    while (old && o + 4 <= words) {
        uint32_t kind = d[o], n = d[o + 1];
        uint64_t key = (uint64_t)d[o + 3] << 32 | d[o + 2], now;
        if (!good(kind, n) || o + 4 + n > words)
            break;
        now = key_of(kind, d + o + 4, n);
        if (!setup_find(now) && setup_add(kind, now, d + o + 4, n, true)) {
            old[nsetups - 1] = key;
            differ |= now != key;
        }
        o += 4 + n;
    }
    if (old && differ)
        rename_pipelines(pipelines, head, old);
    if (differ || o * 4 != size)        /* or the end of the file is broken */
        store_write();
    SDL_free(old);
    SDL_free(d);
    SDL_Log("gfx: %u shader setups from earlier play%s", nsetups, differ ? ", made again for this build" : "");
}

void pdo_shaders_note(int kind, uint64_t key, const void *words, uint32_t n)
{
    char path[PDO_PATH_MAX];
    SDL_IOStream *io;
    setup *s = setup_find(key);

    if (s && s->used)
        return;
    if (!s)
        s = setup_add((uint32_t)kind, key, words, n, true);
    if (!s)
        return;
    s->used = true;
    changed = true;
    store_path(path, sizeof path);
    io = SDL_IOFromFile(path, "ab");
    if (io) {
        write_setup(io, s);
        SDL_CloseIO(io);
    }
}

const uint32_t *pdo_shaders_words(uint64_t key, uint32_t *n)
{
    setup *s = setup_find(key);
    if (s)
        *n = s->n;
    return s ? s->w : NULL;
}

uint64_t pdo_shaders_saved_program(uint32_t i)
{
    for (uint32_t k = 0; k < nsetups; k++)
        if (setups[k].kind == 0 && setups[k].used && !i--)
            return setups[k].key;
    return 0;
}

/* ── The shipped list ─────────────────────────────────────────────────── */

/* shader_list.inc's lines:
 * V(program, place, instructions): a vertex program drawn with
 * F(id, program, place, stages, words...): a fragment setup's words before
 *   the pixel shader's own; place -1: no pixel shader (either program's)
 * P(id, fields...): a pipeline with setup id: pdo_pipeline_state's, in order,
 *   up to stencil_pass
 * instructions and stages only tell a game whose order differs. */
typedef struct { int program, place, count; } list_v;
typedef struct { int id, program, place, stages; int32_t w[PS_AT]; } list_f;
typedef struct { int id; pdo_pipeline_state ps; } list_p;

#define V(...) { __VA_ARGS__ },
#define F(...)
#define P(...)
static const list_v vs_list[] = {
#include "gfx/shader_list.inc"
    { -1, -1, 0 }
};
#undef V
#undef F
#define V(...)
#define F(id, program, place, stages, ...) { id, program, place, stages, { __VA_ARGS__ } },
static const list_f fs_list[] = {
#include "gfx/shader_list.inc"
    { -1, -1, -1, 0, { 0 } }
};
#undef F
#undef P
#define F(...)
#define P(id, ...) { id, { __VA_ARGS__, { 0, 0 }, { 0, 0 } } },
static const list_p ps_list[] = {
#include "gfx/shader_list.inc"
    { -1, { 0 } }
};
#undef V
#undef F
#undef P
#define N_VS (SDL_arraysize(vs_list) - 1)
#define N_FS (SDL_arraysize(fs_list) - 1)
#define N_PS (SDL_arraysize(ps_list) - 1)

static uint64_t fs_keys[N_FS + 1];      /* by id (its place in fs_list); 0 not known yet */
static bool vs_done[N_VS + 1], ps_done[N_PS + 1];
static int list_seen = -1;

void pdo_shaders_list_restart(void)
{
    memset(ps_done, 0, sizeof ps_done);
    list_seen = -1;
}

void pdo_shaders_list_poll(void (*got)(const pdo_pipeline_state *ps, uint64_t program))
{
    int made = SDL_GetAtomicInt(&made_count), running = (int)pdo_program_active();
    blob b;

    if (made == list_seen || !pdo_vsh_spec_enabled())
        return;
    list_seen = made;
    for (uint32_t i = 0; i < N_VS; i++) {
        const list_v *v = &vs_list[i];
        uint64_t key;
        if (vs_done[i] || v->program != running || !made_get(&made_vs, &nmade_vs, (uint32_t)v->place, &b))
            continue;
        vs_done[i] = true;
        if (b.n != (uint32_t)v->count * 8)
            continue;
        key = key_of(0, b.w, b.n);
        if (setup_find(key) || setup_add(0, key, b.w, b.n, false))
            got(NULL, key);
    }
    for (uint32_t i = 0; i < N_FS; i++) {
        const list_f *f = &fs_list[i];
        uint32_t w[PDO_FS_SPEC_WORDS] = { 0 };
        uint64_t key;
        if (fs_keys[i])
            continue;
        memcpy(w, f->w, sizeof f->w);
        if (f->place >= 0) {
            if (f->program != running || !made_get(&made_ps, &nmade_ps, (uint32_t)f->place, &b)
                    || (b.w[PS_WORDS - 2] & 0xFF) != (uint32_t)f->stages)
                continue;
            memcpy(w + PS_AT, b.w, sizeof w - sizeof f->w);
        }
        key = key_of(1, w, PDO_FS_SPEC_WORDS);
        if (setup_find(key) || setup_add(1, key, w, PDO_FS_SPEC_WORDS, false))
            fs_keys[i] = key;
    }
    for (uint32_t i = 0; i < N_PS; i++) {
        const list_p *p = &ps_list[i];
        pdo_pipeline_state ps;
        if (ps_done[i] || p->id < 0 || p->id >= (int)N_FS || !fs_keys[p->id])
            continue;
        ps_done[i] = true;
        memcpy(&ps, &p->ps, sizeof ps);
        ps.fs_spec[0] = (uint32_t)fs_keys[p->id];
        ps.fs_spec[1] = (uint32_t)(fs_keys[p->id] >> 32);
        got(&ps, 0);
    }
}

/* ── Recording it ─────────────────────────────────────────────────────── */

static char record_path[PDO_PATH_MAX];

void pdo_shaders_record_to(const char *name)
{
    SDL_strlcpy(record_path, name, sizeof record_path);
    changed = true;
}

bool pdo_shaders_recording(void)
{
    return record_path[0] != 0;
}

static int place_of(const blob *list, uint32_t count, const uint32_t *w, uint32_t n)
{
    int at = -1;
    SDL_LockSpinlock(&made_lock);
    for (uint32_t i = 0; i < count && at < 0; i++)
        if (list[i].n == n && !memcmp(list[i].w, w, n * 4))
            at = (int)i;
    SDL_UnlockSpinlock(&made_lock);
    return at;
}

void pdo_shaders_record(const pdo_pipeline_state *(*pipeline)(int i))
{
    static Uint64 next;
    static int had, had_made;
    Uint64 now = SDL_GetTicks();
    int program = (int)pdo_program_active(), made, *ids, id = 0, nv = 0, np = 0, n = 0, other = 0;
    const pdo_pipeline_state *ps;
    SDL_IOStream *io;
    char path[PDO_PATH_MAX + 16];

    if (now < next)
        return;
    next = now + 5000;
    made = SDL_GetAtomicInt(&made_count);
    while (pipeline(n))
        n++;
    if (!changed && n == had && made == had_made)
        return;
    changed = false;
    had = n;
    had_made = made;
    ids = SDL_malloc((nsetups + 1) * sizeof *ids);
    snprintf(path, sizeof path, "%s-%s.txt", record_path, pdo_program_name(pdo_program_active()));
    io = ids ? SDL_IOFromFile(path, "wb") : NULL;
    if (!io) {
        SDL_Log("gfx: shader list: %s: %s", path, SDL_GetError());
        record_path[0] = 0;
        SDL_free(ids);
        return;
    }
    for (uint32_t i = 0; i < nsetups; i++) {
        const setup *s = &setups[i];
        int at;
        ids[i] = -1;
        if (s->kind == 0) {
            at = s->used ? place_of(made_vs, nmade_vs, s->w, s->n) : -1;
            if (at >= 0) {
                SDL_IOprintf(io, "V(%d, %d, %u)\n", program, at, s->n / 8);
                nv++;
            }
            continue;
        }
        at = s->w[0] ? place_of(made_ps, nmade_ps, s->w + PS_AT, PS_WORDS) : -1;
        if (s->w[0] && at < 0) {
            other++;                    /* the other program's, or not created yet */
            continue;
        }
        ids[i] = id++;
        SDL_IOprintf(io, "F(%d, %d, %d, %u", ids[i], s->w[0] ? program : 0, at,
                     s->w[0] ? s->w[PDO_FS_SPEC_WORDS - 2] & 0xFF : 0);
        for (int k = 0; k < PS_AT; k++)
            SDL_IOprintf(io, ", %d", (int)s->w[k]);
        SDL_IOprintf(io, ")\n");
    }
    for (int i = 0; (ps = pipeline(i)) != NULL; i++) {
        uint64_t key = (uint64_t)ps->fs_spec[1] << 32 | ps->fs_spec[0];
        setup *s = key && ps->gpu_vsh != 1 ? setup_find(key) : NULL;
        if (!s || ids[s - setups] < 0)
            continue;                   /* an interpreter's, or a program's own graphics pipeline */
        SDL_IOprintf(io, "P(%d, %u, %u, %u, %u, %u, %u, %u, %u, %u, %u, %u, %u, %uu, %.9gf, %.9gf, "
                     "%u, %u, %u, %u, %u, %u, %u)\n", ids[s - setups], ps->topology, ps->blend_enable,
                     ps->src_blend, ps->dst_blend, ps->blend_op, ps->z_enable, ps->z_write, ps->cull,
                     ps->single_sample, ps->z_func, ps->gpu_vsh, ps->combiners, ps->color_write,
                     (double)ps->depth_bias, (double)ps->depth_slope, ps->stencil_enable, ps->stencil_mask,
                     ps->stencil_write_mask, ps->stencil_func, ps->stencil_fail, ps->stencil_zfail,
                     ps->stencil_pass);
        np++;
    }
    SDL_CloseIO(io);
    SDL_free(ids);
    SDL_Log("gfx: shader list: %d vertex programs, %d setups, %d pipelines written to %s (%d setups not this "
            "program's)", nv, id, np, path, other);
}
