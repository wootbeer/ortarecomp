#ifndef PDO_CONFIG_H
#define PDO_CONFIG_H

#include <stdbool.h>
#include <stddef.h>

#define PDO_PATH_MAX 1024

/* VSync: On waits for the display (FIFO); Fast shows the newest frame at
 * each refresh without tearing (mailbox); Off shows frames at once (may
 * tear). */
enum { PDO_VSYNC_ON, PDO_VSYNC_FAST, PDO_VSYNC_OFF };

/* Mouse aim: off, relative (the mouse turns the aim, as mouse-look), or a
 * lightgun (the reticle goes to where the pointer is on the picture). */
enum { PDO_MOUSE_OFF, PDO_MOUSE_RELATIVE, PDO_MOUSE_LIGHTGUN };

typedef struct pdo_config {
    char game_dir[PDO_PATH_MAX];    /* folder holding default.xbe and media/ */
} pdo_config;

/* Options the overlay menu (F1) changes; saved with the rest. */
typedef struct pdo_settings {
    int  render_scale2;     /* 2-16: render targets at half this multiple of the game's size (3: 1.5x) */
    int  msaa;              /* 1, 2, 4 or 8 samples */
    int  aspect;            /* PDO_ASPECT_*; 16:9 is the game's own widescreen mode */
    bool hud_edges;         /* 21:9: the HUD out to the screen's sides, not its 16:9 layout (d3d_hle.c) */
    bool zoom_bars;         /* Black bars Removed: the console's, at the sides and round the view (renderer.c) */
    int  fit;               /* PDO_FIT_*: how the picture fills the window */
    int  movie_fit;         /* PDO_MOVIE_*: how a movie's picture fills it (renderer.c) */
    bool soft_filter;       /* TV-like vertical softening at presentation */
    int  master_volume;     /* 0-100 % */
    bool show_fps;
    bool show_building;     /* "Building shaders" in the corner while they are made */
    bool gpu_vertex;        /* vertex programs on the GPU (shaders/vsh.vert), not the CPU */
    bool gpu_fixed;         /* fixed-function vertices on the GPU (shaders/fvf.vert) */
    bool frame_interp;      /* frames between the game's 60, blended (renderer.c) */
    int  lsfg_multiplier;   /* Lossless Scaling frame generation: pictures per game
                               frame, 2-4; 1 off (lsfg_present.cpp, from the next start) */
    bool lsfg_performance;  /* its performance mode, lighter and less exact */
    char lsfg_dll[PDO_PATH_MAX];    /* the player's Lossless.dll; "" looks in the usual places */
    bool fullscreen;        /* borderless, the whole monitor (Alt+Enter) */
    bool fxaa;              /* edge smoothing on the finished frame (shaders/screen.frag) */
    int  vsync;             /* PDO_VSYNC_*: how frames reach the screen (renderer.c) */
    bool fps30;             /* Orta's frames shown every other one, a steady 30 fps (renderer.c) */
    bool shadow_original;   /* Shadows: Low, shadow maps at the game's size, not scaled (renderer.c) */
    int  anisotropy;        /* 1 off, 2, 4, 8, 16: anisotropic filtering of smooth-filtered textures */
    int  bloom;             /* 0 off, 1 low, 2 high: on the scene, before the HUD (renderer.c) */
    int  win_x, win_y, win_w, win_h;    /* the window when not fullscreen (w 0: not set yet) */
    bool win_maximized;
    int  mouse_aim;         /* PDO_MOUSE_*: how the mouse aims (input_hle.c) */
    int  mouse_speed;       /* 10-400 % */
    bool dual_stick;        /* the right stick turns the aim and the view all the way round (input_hle.c) */
    bool unlock_box;        /* every Pandora's Box item open, the save untouched (src/guest/unlocks.c) */
    bool skip_logos;        /* a press during the boot logos goes to the title (src/guest/intro_skip.c) */
    bool skip_launcher;     /* start the game without the launcher (src/main.c; Shift held shows it) */
    int  rumble;            /* controller vibration strength, 0-100 % (src/hle/input_hle.c) */
    int  touch_buttons;     /* Android: PDO_TOUCH_*, when the on-screen controls show (src/android/) */
    int  touch_size;        /* Android: their size, 90-130 % (touch_controls.c) */
    int  touch_opacity;     /* Android: their opacity, 10-100 % */
    char gpu_driver[64];    /* Android: a custom Vulkan driver's folder in gpu_drivers/, "" the
                               system's (src/android/android_gpu.c, from the next start) */
    bool depth_reversed;    /* depth stored as 1 - z (renderer.c, read at start) */
    /* Picture (present.frag), on the finished frame: */
    bool picture_crt;       /* a CRT's darker midtones: x^(2.5/2.2) */
    int  pic_brightness;    /* -50..50, % added */
    int  pic_contrast;      /* 50..150 % */
    int  pic_gamma;         /* 50..200: 100 as is, more brightens the midtones */
    int  pic_saturation;    /* 0..200 % */
    int  audio_out;         /* PDO_AUDIO_*: stereo; mono; headphones (with hrtf off, a model head);
                               or 5.1, 3D sounds around four speakers (mixer.c) */
    bool hrtf;              /* 3D sounds through the Xbox's HRTF filters (on 5.1 shared front and
                               back), else a pan, the model head or the corners (dsound_hle.c) */
    int  save_slot;         /* 1-3: which save file the game sees (pdo_save_dir), chosen before it starts */
    /* Stereoscopic 3D (shaders/stereo.frag): each eye's picture made from
     * the finished frame and its depth (renderer.c, stereo_pass). */
    int  stereo;            /* PDO_STEREO_*: off, side by side, side by side for VR, red/cyan */
    int  stereo_depth;      /* 0-4: how far apart the eyes are (2 the default) */
    int  stereo_pop;        /* 0-2: how near the screen's plane sits (what comes out of it) */
} pdo_settings;

/* 21:9 is the game's widescreen mode made wider (2.37:1, 64:27), 16:10
 * (the Steam Deck's screen) narrower. Numbered as they came; the menu
 * shows them from the narrowest. */
enum { PDO_ASPECT_4_3, PDO_ASPECT_16_9, PDO_ASPECT_21_9, PDO_ASPECT_16_10, PDO_ASPECT_COUNT };
static inline const char *pdo_aspect_name(int a)
{
    return a == PDO_ASPECT_16_9 ? "16:9" : a == PDO_ASPECT_21_9 ? "21:9" : a == PDO_ASPECT_16_10 ? "16:10" : "4:3";
}
enum { PDO_STEREO_OFF, PDO_STEREO_SBS, PDO_STEREO_VR, PDO_STEREO_ANAGLYPH, PDO_STEREO_COUNT };
enum { PDO_AUDIO_STEREO, PDO_AUDIO_MONO, PDO_AUDIO_HEADPHONES, PDO_AUDIO_SURROUND, PDO_AUDIO_COUNT };
/* Android's on-screen controls: hidden while a gamepad is connected, always shown, or never. */
enum { PDO_TOUCH_AUTO, PDO_TOUCH_ALWAYS, PDO_TOUCH_OFF, PDO_TOUCH_COUNT };
/* The whole picture with bars; stretched to the window; zoomed to fill it,
 * the overflow cut off. */
enum { PDO_FIT_BARS, PDO_FIT_STRETCH, PDO_FIT_ZOOM, PDO_FIT_COUNT };
/* Movies: as the game frames them (Fit to window, the default); or the
 * picture alone, whole (bars where the window's shape differs), stretched
 * or zoomed. */
enum { PDO_MOVIE_ORIGINAL, PDO_MOVIE_BARS, PDO_MOVIE_STRETCH, PDO_MOVIE_ZOOM, PDO_MOVIE_COUNT };

/* Whether the game set itself up in its widescreen mode (anamorphic 16:9,
 * or wider: a wider view squeezed into 640x480), which it reads once at
 * start, and the shape its picture is meant to be shown at (4/3 when not
 * widescreen): src/guest/widescreen.c. */
bool pdo_widescreen_active(void);
float pdo_widescreen_ratio(void);
/* The aspect setting asks for 4:3 in a widescreen game or the other way:
 * that takes a restart (16:9 and 21:9 switch at the next frame). */
bool pdo_widescreen_needs_restart(void);
/* Starts the running program again from its start, settings saved (the
 * options menu's Restart now): src/guest/relaunch.c. Returns only if it
 * could not. */
void pdo_relaunch_restart(void);
/* Game thread, once a frame: applies a change between 16:9 and 21:9. */
void pdo_widescreen_frame(void);
/* d3d_hle.c: screen-space draws to the back buffer, larger about the middle (1, 1: as they are) */
void pdo_d3d_screen_zoom(float x, float y);
/* Logs Orta's difficulty when it changes (src/guest/difficulty.c). */
void pdo_difficulty_frame(void);

/* The current settings: defaults until pdo_config_load reads the file. */
pdo_settings *pdo_settings_get(void);
/* Write the settings, keeping the game folder the file already holds. */
bool pdo_settings_save(void);
/* A setting from the command line (--name value): name as in the settings
 * file (dashes for underscores; a few aliases: scale, output, volume...),
 * value as there. For this run only: a save keeps the file's value unless
 * the setting was changed since. False: no such setting. */
bool pdo_settings_set(const pdo_config *cfg, const char *name, const char *value);
/* Whether pdo_settings_set takes name (before the settings are loaded). */
bool pdo_settings_known(const char *name);
/* A setting the command line gave has been changed since (in the menu): a
 * restart must not pass that argument on, it would undo the change. */
bool pdo_settings_arg_changed(const char *name);
/* The settings into the log, when they differ from the last time. */
void pdo_settings_log(void);

/* Where settings, saves and imported game files live. With a portable.txt
 * next to the executable this is the executable's folder; a new player
 * gets one made there (portable by default); a player with data in the
 * per-user folder keeps it. Always ends in a path separator. */
const char *pdo_data_dir(void);
/* Which of those pdo_data_dir chose and why, for the log. */
extern const char *pdo_data_dir_note;
/* --data-dir DIR (or --save-dir) and --log-dir DIR, for this run, before
 * anything asks for the folders: DIR is made if missing. False if it
 * cannot be. */
bool pdo_data_dir_set(const char *dir);
bool pdo_log_dir_set(const char *dir);
/* Where the logs go (ortarecomp.log, xbox_kernel.log): --log-dir, or the
 * data folder. Ends in a path separator. */
const char *pdo_log_dir(void);

/* The log file this run writes, empty without one (main.c); a crash report
 * names it. */
extern char pdo_log_file[PDO_PATH_MAX];

/* The game keeps one save. The console's E: (TDATA, UDATA), where it
 * lives, is a folder under saves/ per save file: E for file 1 (where saves
 * always were), E2 and E3. Written without a trailing separator. */
void pdo_save_dir(int slot, char *out, size_t len);
/* Whether that save file holds a save. */
bool pdo_save_slot_used(int slot);

bool pdo_config_load(pdo_config *cfg);
bool pdo_config_save(const pdo_config *cfg);

#endif
