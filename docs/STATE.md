# Current state

v0.1.26 (beta, Windows and Linux/Steam Deck; Android a preview, `android/`): Panzer Dragoon Orta plays
through all ten episodes and the ending, with music, movies, saves, bosses
and Pandora's Box, the original Panzer Dragoon included. Changes are
listed in `CHANGELOG.md`.
History and detail: `docs/archive/state-to-v0.1.md` (to the release) and
`docs/archive/state-bring-up.md`; facts about the game: `docs/orta-facts.md`.

## How it fits together

- `tools/recomp.py`: the USA `default.xbe` -> `gen/` through xboxrecomp
  v0.13.1 and patches 0001-0054 (`patches/xboxrecomp/`), with seeds for
  functions the sweep misses (`tools/pdo_seeds.json`; every failed indirect
  call seen in play is seeded). 39 lifter jumps still go to stubs, all from
  data decoded as code.
- Two programs in one executable: Orta and pd1 (Open 7), each with its own
  generated folder, sources and CMake target (`docs/two-programs.md`).
- `src/hle/` (shared with pd1) and `src/guest/`: Direct3D, DirectSound, CRI (movies) and input in place of
  the Xbox's (`d3d_hle.c`, `dsound_hle.c`, `cri_hle.c`, `input_hle.c`),
  vertex programs compiled for the CPU (`vsh.c`), option hooks
  (`widescreen.c`, `unlocks.c`, `intro_skip.c`), crash and hang reports
  (`crash_report.c`, `wait_trace.c`).
- `src/gfx/renderer.c`: the game records frames on its thread; the main
  thread owns the window and draws them on the SDL GPU API (Vulkan), with
  vertex programs and fixed-function vertices on the GPU. Each vertex
  program and each fragment setup becomes its own shader (`vsh_spec.c`,
  glslang at run time, cached in `shaders/`), their pipelines made in the
  background by three threads; the driver's compiled pipelines are kept
  in `pipelines.vkcache`. Until a program's is made it is drawn from the
  CPU's vertices. On a slow driver (Turnip, or any whose first pipeline
  takes over 50 ms) draws wait for their own pipelines (`fs_wait`) instead
  of the interpreters' (seconds each there). Frame interpolation pairs the
  draws of the last two frames (`match_frames`, on a thread of its own)
  and blends them; vertex programs run once a game frame on compute (the
  vertex pre-pass, `vout_prepass`; `PDO_VOUT=0` turns it off), the draws
  blending their outputs. See the archive for what is and is not blended.
  Movies (Display > Movies, Original by default): `d3d_hle.c` marks a
  movie's picture (its size from the .sfd), the window pass shows it alone
  with subtitles laid over its bottom (`movie_only`).
- Widescreen (`widescreen.c`): 16:9 is the game's own mode; 21:9 widens
  its view after the display setup and the camera's angle each frame, 16:9 <-> 21:9 mid-game from Swap, 4:3
  <-> wide at the next start. In `d3d_hle.c` the HUD routine's sprites are
  squeezed back (`hud_squeeze`, by groups of touching sprites; HUD Edges sends corner pieces to the
  sides, but not with the cutscene bars or 20 frames of a full-screen
  backdrop, `hud_menu`: lightning flashes last 11-14) and at 21:9 the
  cutscene bars are dropped (`cutscene_bars`). The log says when Edges stops and
  why, and what became of the bars. Fit Zoom crops the HUD with the rest.
  Rumble is passed through (XInputSetState).
- Lossless Scaling frame generation (experimental): `lib/lsfg` (lsfg-vk and
  DXVK's DXBC compiler, from the BattleTanx port), run on SDL's own device
  through `patches/SDL/0001` (local, applied by CMake), host side in
  `src/gfx/lsfg_present.cpp`; needs SPIR-V headers to build and the
  player's Lossless.dll to run. F1 > Advanced > Frame gen.
- `src/audio/`: mixer, I3DL2 reverb, output Stereo / Headphones / 5.1 (the
  six speaker bins out as they are, 3D voices panned around the corners).
  3D voices go through the game's own HRTF tables, on 5.1 shared between
  the front and back pairs as DirectSound does (Sound > 3D sound; Off: a
  pan, the model head on Headphones, the corners on 5.1). With 5.1, GetSpeakerConfig reports a Dolby Digital console
  and movies with an .aix (opening_bs, ins1_bs, ins2_bs: three stereo ADX
  streams) play it: CRI routes a buffer per speaker pair, and we write our
  own decoding (`src/audio/aix.c`) over its chunks, since CRI's fills only
  some channels under us (`dsound_hle.c`, "5.1 movie soundtracks").
- `src/gfx/overlay.c`: the launcher and the F1 menu; settings in
  `ortarecomp.ini` (`src/config.c`); save files 1-3 are `saves/E`, `E2`,
  `E3`.

## Release

`tools/package.py` builds `build-release/` (no console, static C runtime,
icon from `tools/make_icon.py`) into `dist/`: a zip on Windows, a tar.gz on
Linux (stripped; needs only libc; build on Ubuntu 22.04 for SteamOS). Release builds
always log to `ortarecomp.log` in the data folder (the run before kept as
`ortarecomp-previous.log`); a crash (Windows: exception filter and a
message; Linux: fatal-signal handler) is reported there with executable
offsets and the nearest game function (`sub_XXXXXXXX`), no symbols needed.

## Open

1. Frame interpolation: the main source of reports to expect (beta). A
   frame's pairing logs its stages when over 8 ms; blending holds off after
   two slow seconds. Pairing runs on its own thread; on the RP6 it is
   136-191 ms a second at 120 Hz.
2. A full play on the release build with no `[ICALL] Failed` in the log.
   The title's main thread runs without the guest CPU lock (run inline by
   PsCreateSystemThreadEx, the lock given up by that kernel call). Mad Dash
   Recomp makes it take the lock (its own patch 0045); not taken here: Orta plays
   through as it is, and it would serialise the main thread with the sound,
   movie and file threads (speed, and hangs where a loop waits without a
   kernel call). Its 0044 (IO status order) is in.
3. First-time pipeline stalls (kept in `pipelines.bin` after; the
   driver's work in `pipelines.vkcache`, `patches/SDL/0002`). An update
   that changes our shaders makes them again at the start (`setups.bin`,
   `shader_store.c`). A first start makes those of `shader_list.inc`,
   from a play through episode 1, part of every other, the bosses and
   Pandora's Box (58 programs, 589 pipelines; more with `--shader-list
   NAME`, then `tools/shader_list.py`; none of pd1's). On the RP6 all of it was
   ready in 15 s, and no draw waited.
   Issue 10 (dirty disc at the episode 7 boss after a long session): heap
   overflow area (patch 0041), to confirm in a full play on Windows.
4. Movies at 15-20 fps on slow PCs (issues 11 and 80, an i3 at 2.3 GHz):
   the lifted MMX/SSE operations were C loops that MSVC and the release's
   GCC 11 (-O2) do not vectorise; the picture's colour conversion
   (0x00254520, 0x00254A30) took 6-10 ms a frame here, 0.4 ms with
   patch 0052 (SSE2 on x86-64; ARM keeps the loops). Results are bit for
   bit the same. To confirm by both reporters.
5. Android (`android/`, `android/PLAN.md`): touch controls, pd1, other
   GPUs' fallbacks and a custom GPU driver (Turnip, libadrenotools) are in;
   on the RP6 with Turnip, 4x with 4x MSAA holds 60 fps, and interpolation
   at 120 Hz mostly holds 120 (the vertex pre-pass, PDO_VOUT). Lossless Scaling
   was tried and taken out (too slow on Adreno). The game file picker now
   draws in the launcher's window. In the background the game is held as the
   menu holds it (renderer.c background_watch; a lost window:
   patches/SDL/0004; a resize missed as the swapchain is made: 0005, 0006).
   OrtaActivity checks that the system bars stay hidden (Restart now left them up).
   Released with v0.1.13 (a preview). Next: which of the
   Android renderer work helps on PC (setups' own fragment shaders,
   background pipelines, the CPU stand-in), and later Concept of Love.
6. Sound: the mixbins' -6 dB headroom, the reverb send by distance and
   the HRTF filters (the chip's minifloat taps / 2048, from GunValkyrie
   Recomp's v0.1.4 with the APU's resampler, gain curve and glides, pitch
   steps, LFE low-pass, Mono, the guest CPU's time slice) are in, and the
   game's DSP image as the Xbox runs it: 3D voices on the 3D bins, the
   image's chain (measured on Orta's image) and its reverb in C
   (src/audio/xreverb.c) on DirectSound's own conversion, which in Orta
   converts once (GunValkyrie's twice), and DirectSound's Doppler
   (0x002C53D5; in use, and matches Emusyne in the opening cutscene).
   With no device at the start a pacer mixes silently and the main thread
   opens one that comes later (`pdo_mixer_poll`).
   Deferred 3D settings wait for the commit (v0.1.22). Up to 12
   machine-gun copies at once are the game's own. To check by ear on the
   owner's machine.
7. The original Panzer Dragoon (Pandora's Box, `pd1.xbe`): a second
   program, generated on its own into `gen-pd1/` (`recomp.py --program
   pd1`), linked in beside Orta, run alone with `--boot --program pd1`.
   Shares Orta's D3D/DSound/CRI/input hooks (`src/hle/`, mapped by
   `tools/program_map.py`); playable. Pandora's Box launches it and its
   title's EXIT returns, by restarting OrtaRecomp with the launch data
   (`src/guest/relaunch.c`, patch 0037). Next: pd1 play-testing; an
   in-process switch (for Android). All in `docs/two-programs.md`.
8. Wishlist: the European (PAL) disc. Only the USA default.xbe is
   recognised now (its hash in `src/xbe.c`, `tools/recomp.py`); PAL is a
   different XBE, so its own recompile, addresses and hooks. Asked for by
   a player; the owner has the ISO.
   Dual-stick aiming (experimental, v0.1.16): Controls > Dual stk.
   Right stick turns the aim (input_hle.c dual_stick()); the camera's
   angles are put on it, its yaw lean off, the quarter's yaw clamp
   widened after its springs and the left stick's aim bits off for the
   aim update (src/guest/mouse_aim.c); RT is A, LT is Y.
   pd1 mouse aim: tried and not kept; what was learnt is in
   docs/orta-facts.md (pd1's input). pd1's mouse tilts the stick.
9. Stereoscopic 3D (experimental, v0.1.18; Display > 3D / VR; from
   Concept of Love): `shaders/stereo.frag` makes each eye from the
   finished picture and the view's depth. renderer.c `stereo_find_view`
   finds the view's target (512x384), the frame is copied right after its
   paste (the HUD is what differs), the depth after its last solid draw;
   depth terms from d3d_hle.c `stereo_candidate`. Screen plane: second
   nearest of a grid at the middle, eased (`stereo_conv`). The reticle
   (drawn in the view with the HUD's sheet) is drawn after the paste
   (`stereo_hud`). `PDO_STEREO_DEBUG=1`: flat parts magenta, depth gray.
   pd1 stays flat (no depth); the owner chose not to fake it.
10. Aspect 16:10 (issue 59; the 16:9 mode narrowed, HUD sprites widened
   about their edge in `hud_squeeze`) and Display > Black bars:
   Original is the console's picture (10/11 of the screen's width,
   `tv_pixels`, not for pd1, which is 4:3; patch 0051; cutscene letterbox up to 16:9), Reduced zooms
   play, cutscenes and the pause menu 480/447 (`sub_0004DEC0` marks them):
   the bars above and below go, nothing of the view does, thin ones stay at
   the sides; menus and movies as Original. Display > Cutscene bars is the
   real-time cutscenes' letterbox on its own (`cutscene_bars`; none at 21:9).
   Issue 60, no dragon on a Mali-G57: its logs show all three background
   makers stuck (35 s and more) on the interpreters' pipelines, the
   dragon's draws waiting behind. Now fs_wait on Mali from the start, and
   anywhere a pipeline is out 3 s (`bg_watch`: queued vertex interpreter
   jobs dropped, makers added while all are stuck). v0.1.18 there: a
   black screen in play: a pipeline made in place on the render thread
   (seconds on Mali), and draws with their setup's shader to come asking
   for the fragment interpreter's. v0.1.19: neither on Mali
   (`fs_no_in_place`): the dragon showed, without wings or enemies, every
   maker stuck for good (over 200 s) on setups' own pixel-shader
   pipelines. Their shader was ff.frag's combiner loop over constants
   (as large as the interpreter); now written out per setup (vsh_spec.c
   `put_ps_combiners`, ff.frag `PDO_PS_GEN`), checked equal to the loop
   on lavapipe over random setups; v0.1.20, fine on Adreno and Windows.
   To confirm on Mali.
11. xboxrecomp upstream (v0.19.0, December): reviewed against our pin.
   Taken as patches: TryEnter on Enter/Leave's lock (0047, its #379),
   read-only opens cached (0048, #366), thread priorities reaching the
   host thread (in 0015, #267; Windows only, POSIX records them). Not
   taken: flags across calls (#311; Orta's reads of the unset flag are
   all in duplicate entries or data decoded as code; in pd1 one is live,
   its C runtime's math helpers, which answer "infinite or NaN" in ZF
   across a call (0x0020FBF3): only those inputs take the wrong branch),
   the full rebase
   (34 of our patches conflict; it also brings its APU and USB in).
   0049 (from Concept of Love): rcpss/rsqrtss as the Pentium III's 12-bit
   approximations (equal to an Intel CPU on all 2^32 inputs); 111 sites in
   Orta, 11 in pd1, mostly used unrefined. To watch in play: anything
   that hangs on a fast reciprocal (normals, culling, particles).
   0050 (from Loons, its 0051, **changed**): starts behind switch tables,
   and loops cut in two. Loons' own test for a start (the bytes before it
   look like a ret) cut 3 real functions here and 17 in pd1; ours asks for
   the switch table. Stubs 41 -> 39 (pd1 39 -> 32), all that are left data
   read as code; nothing that was lost had an effect in play.

## Testing

- Cloud: `PDO_NO_DRAW=1 PDO_FAST=4`, `PDO_SCREENSHOT=dir`, `PDO_CAPTURE=frame`
  (+ `PDO_CAPTURE_INTERP`, `_SEQ`), `PDO_INPUT_SCRIPT` for buttons (the
  standard script reaches episode 1 by frame ~11000). Interpolation never
  runs offscreen.
- Windows: build from a Developer PowerShell; `--log run.log`, not
  PowerShell redirection. F12 captures a frame, F11 dumps threads.
