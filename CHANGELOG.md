# Changelog

## Unreleased

### Fixed

- A stutter at each use of the heavy form's laser berserk at very high
  settings (8x with 8x MSAA), new in v0.1.27. The attack draws into a second
  full view, whose buffers (1.1 GB there) were given back after five seconds
  and made again each time. One spare set is kept while playing now, and
  small effects keep theirs, so up to about 1.1 GB more is in use at those
  settings than in v0.1.27. The log says how long making buffers took.

## v0.1.27 (beta)

### Fixed

- Much less video memory at high resolutions with MSAA. The game puts its
  picture somewhere else in memory from one episode to the next, and each
  place kept its full buffers until the game was closed: about 10 GB by the
  end of a long session at 6x with 8x MSAA. They are given back when no
  longer in use, which leaves about 2 GB. The log says how much they take.
- 21:9 shows more to the sides, as it was meant to: it showed 16:9's width
  and cut a quarter off its height (issue 83). As much is seen up and down
  as at 16:9 and 4:3 now, and a third more across than at 16:9.
- 21:9 with HUD Edges and Fit to window: Zoom: in a window narrower than
  21:9 the gauges and the radar were cut off with the picture's sides. They
  stay at the window's edges now.
- Android: the system's bars stayed over the picture (and the HUD) after
  Restart now in the options menu. The game checks that they are gone and
  hides them again.
- Android: a crash on closing the game, in a system library of the Retroid
  Pocket 6.
- Android: the picture could have black bars at the sides and be stretched
  when the system bars hid just as the game's window opened. Not seen in
  Orta; the same SDL fault was found and fixed in Bulk Slash.

## v0.1.26 (beta)

### Added

- Display > Cutscene bars: the film bars of the in-game (real-time)
  cutscenes, Original or Removed, whatever Black bars is set to. At 21:9
  there are none, as before.

### Changed

- Display > Black bars: Reduced no longer takes the film bars off the
  in-game cutscenes as well. It is about the thin bars in play; Cutscene
  bars, above, is about the others.

### Fixed

- Movies need less of the processor, for computers where the opening ran at
  15-20 fps (issue 80). The movie decoder's code is generated in a form
  compilers make faster code from, and CRI's lock, taken hundreds of times
  a picture, no longer goes through the kernel. The log's `cri:` line says
  how much processor time movies and music take.
- At 21:9 with HUD at Edges (and at 16:10), a gauge's frame could stay in
  the middle of the screen while its bar went to the side (issue 83).
- Panzer Dragoon (Pandora's Box) is shown at exactly 4:3 again, nothing cut
  off. It had been narrowed to 10/11 of that, as Orta's picture is on the
  console, but its own is not drawn for it.
- On long pages of the options menu the chosen line's highlight covered the
  bottom of the line above.

## v0.1.25 (beta)

### Changed

- Display > Black bars: Removed is now Reduced, as thin bars stay at the
  sides, and it no longer cuts anything off or stretches anything. In play
  and cutscenes the picture is zoomed 7%, just past the bars above and
  below, in its own shape; it was 10%, which cut some of the top and bottom
  off. Menus and movies keep their shape and side bars; they were widened
  by 10%. Fit to window: Zoom or Stretch still fills the whole window.
- The first start makes most of the game's shaders ready in the background,
  from a recorded list of settings, instead of each as it first appears.
- An update that changes the renderer's shaders no longer brings the first
  time's stutter back: what your game has used is remembered (setups.bin in
  the data folder) and made again in the background at the start.

### Fixed

- With Display > Frame rate at 30, movies played at 15 fps: the option
  showed every other frame, and movies have only 30 a second. They play at
  their own 30 now (issue 80).
- A slow or busy disk no longer slows movies down. The game reads them in
  the background, 1 MB at a time; here it stood still for each read.
- Very quick taps of a key, mouse button or controller button are no longer
  lost. The game looks at what is held 60 times a second (the original
  Panzer Dragoon 20), and a press and release between two looks was never
  seen: of 8 ms taps, about half in Orta and five in six in the original.

## v0.1.24 (beta)

### Changed

- The picture has the Xbox's own black borders by default, checked against
  the console on a widescreen TV: thin ones at the sides everywhere, thin
  ones above and below in play, and the letterbox of the real-time
  cutscenes in 16:9 too, with the subtitles in it. The game draws for the
  slightly narrower picture: before, everything was 10% too wide.
- Display > Black bars: Zoom is now Removed and takes all of them away. In
  play and cutscenes the picture is zoomed evenly past them, like a TV's
  overscan; menus and movies are only widened to the sides, so nothing in
  them is cut off. The view stays the same as the pause menu opens and
  closes over it.

### Fixed

- In the widescreen modes movies fill the height of the screen, as on the
  console, with their subtitles low on the picture. They were drawn as on a
  4:3 TV: smaller, with bars and the subtitles in the lower one.
- With Movies at No bars, Stretch or Zoom, subtitles outside the picture
  keep the height the console shows them at.
- Movies could drop to 15-20 fps on slower computers (issue 80, and likely
  the Steam Deck's, issue 11). The game's movie decoder and 3D math use the
  Xbox CPU's instructions for several values at once; on a PC these now run
  as such instead of value by value. Turning a movie picture into colours
  takes about a twentieth of the time.

## v0.1.23 (beta)

### Fixed

- Android: coming back to the app during play could crash it.
- Android: the game pauses while the app is in the background and goes on
  where it was when you come back. It used to run on out of sight.
- Display > Black bars: Zoom now zooms only the game's own view, in play and
  in its real-time cutscenes. It also cut the edges off the menus, the pause
  menu and some moments of the movies.
- The text over some movies came too early, or not at all, after the options
  menu had been open during the movie.
- 3D side by side and VR: each eye's picture is placed in the middle of its
  own half of the window. With bars at the sides (4:3 in a wide window) the
  two were pushed towards the middle and did not line up. The menu is drawn
  once for each eye instead of across both.
- Started with no sound device (a TV or Bluetooth speaker still off), the
  game stayed silent. The sound now comes on when there is one.
- With two controllers connected, the button that closed the menu could
  still reach the game.
- CHD disc images made with `chdman createcd` are read too, not only those
  made with `createdvd`.
- Importing a disc image over game files already there: if the new copy
  turned out unusable, or could not be moved into place, the working one was
  already deleted. It now stays until the new one is checked and in place.
- A disc image kept inside the app's own `game` folder was deleted by its
  own import. The import now says to move it out first.
- A disc image or `game` folder put next to the program before the first
  launch is found again by itself. Only a start with `--boot` found it.
- A setting given twice on the command line (say, once by a shortcut) was
  saved to the settings file instead of counting for that run only.
- `--lsfg-dll` on the command line cut paths off after 63 characters.
- Windows: no log was written with the app in a folder with accents or
  non-Latin letters in its path.
- Building from source: generating the code again and building stopped with
  "multiple definition of sub_002C37F2" (v0.1.22's source only, not its
  downloads).

## v0.1.22 (beta)

### Added

- **CHD disc images.** Besides `.iso` and `.xiso`, the game files can
  come from a compressed `.chd` image (made with MAME's `chdman
  createdvd`), which takes about half the space. The files are extracted
  as from an ISO, so the game itself is unchanged.

- **Restart now** (Display, under Aspect): switching between 4:3 and
  widescreen still takes a restart, as the game sets that up once at
  start (it has separate widescreen layouts for its screens). The menu
  now offers it and starts the game again itself, settings kept.

- **Movies** (Display: No bars, Stretch, Zoom) works in the original Panzer
  Dragoon too.

### Changed

- Display > Movies: "Bars" is now called "No bars", as it takes them away.
  Your setting is kept.
- Movies are filtered smoothly (bilinear) when Resolution is above 1x,
  instead of showing each of their pixels as a hard square, and are no
  longer drawn half a pixel up and to the left. (The original Panzer
  Dragoon filters its own movies.)
- From xboxrecomp v0.17-v0.19 (upstream fixes taken as patches): a lock
  the game takes with a "try" is now really let go (it could stay held
  for good); files only read use Windows' disk cache (fewer stalls while
  streaming); the game's thread priorities now take effect on Windows.
- 3D sound: the listener and all the sounds now move together once a
  frame, as on the Xbox. They were moved one after another, so sound could
  be mixed for a moment with some moved and some not.
- Fast reciprocals (the SSE `rcp` and `rsqrt` instructions) now give the
  Xbox CPU's 12-bit approximations instead of exact values, as the game
  was made with (from Concept of Love).

### Fixed

- A setting given on the command line and then changed in the menu went
  back to the command line's when the game started the original Panzer
  Dragoon, or returned from it.
- The original Panzer Dragoon's whole picture was slightly blurred: it was
  drawn half a pixel off, so each pixel was a mix of four. It is now as
  sharp as the game's own.
- With Movies on No bars, in a window taller than the film (4:3, 16:10, the
  Steam Deck), subtitles showed twice: over the film and in the bar below.

## v0.1.21 (beta)

### Changed

- Sound, from GunValkyrie Recomp's sound work, checked against Orta's
  own sound library:
  - Sounds played at another rate than the output's are now resampled
    the way the Xbox's sound chip does it, and change pitch in the
    chip's steps: cleaner high notes, no dull or gritty edges.
  - Volume changes glide over a fraction of a millisecond as on the
    Xbox, so they no longer click, and quiet sounds fade out on the
    chip's own curve.
  - A sound starts on the chip's next 32-sample beat, as on the Xbox.
  - 3D sounds through the 3D filter: the filters are now read in the sound
    chip's own number format. The ear away from a sound is now the
    quieter one; before, its bass was louder than the near ear's.
  - 3D sounds and the reverb now reach the speakers through the Xbox's
    own effects program from the game disc, as on the console: 3D sounds
    spread a little into the centre and back speakers, and the echo in
    rooms (the canyon in episode 1) is the Xbox's own reverb, set up by
    the game's own code, instead of ours.
  - Doppler: a 3D sound you fly towards or away from (or that moves
    towards or away from you) now rises or falls in pitch as the Xbox's sound library works it out
    from the speeds the game gives it. Before, the speeds were ignored.
  - The sound mixer does the same work about a fifth faster (the same
    output to the bit).
  - 5.1: the subwoofer channel is low-passed at 120 Hz, as the Xbox's
    Dolby Digital encoder does.
  - Sounds the game makes without setting a volume headroom get the
    Xbox's default (6 dB down). The game sets its own on all its sounds,
    so nothing should change.
  - When the game changes a sound's speaker volumes, only the volumes
    change, as on the Xbox; before, the speakers it played from were
    replaced by the ones named.
- A thread that keeps the game busy (loading, for example) now lets
  waiting threads run every 20 ms, as the Xbox's scheduler does.

### Added

- Sound > Output: Mono (both speakers play the same sound).

## v0.1.20 (beta)

### Fixed

- Android, Mali GPUs (issue 60): the dragon's wings, enemies and other
  effects missing in play. Mali's shader compiler never finished the
  shaders for the game's pixel shaders, so those draws were never shown.
  These shaders are now written out step by step for each setup, much
  simpler for a GPU's compiler to build; the picture is the same.
- 3D sounds now use the rolloff factor each sound asks for (how fast it
  gets quieter with distance), times the listener's, as the Xbox does.
  Before, every 3D sound used the listener's alone.

## v0.1.19 (beta)

### Fixed

- Android, Mali GPUs (issue 60): a black screen in play. A few draws had
  their pipeline made while the frame was being drawn, which takes Mali
  seconds, and others waited behind slow pipelines they did not need.
  They are now left out for a moment while theirs is made in the
  background: some things may show a moment late when a scene starts.

## v0.1.18 (beta)

### Added

- Stereoscopic 3D (experimental, Display > 3D / VR): side by side, VR (side by
  side, its shape kept) or red/cyan, with 3D depth and 3D pop-out. Each
  eye's picture is made from the finished frame and its depth, so the game
  still draws once; the HUD stays at screen depth. Anti-aliasing is off
  while it is on. From Concept of Love.
- Aspect ratio 16:10 (Options > Display > Aspect ratio), for the Steam Deck
  and 16:10 monitors: the game's 16:9 mode with the view narrowed to fill
  the screen (as much seen up and down, a little less to the sides), the
  HUD's pieces kept their shape at the edges. Cutscenes keep the game's
  bars, as at 16:9.
- Display > Black bars: Zoom zooms the picture 7% so the thin black
  bars the game draws above and below its view in play are off the screen
  (as much is cut at the sides; the HUD stays inside). Off by default;
  not for movies or pd1.

### Fixed

- A rare crash after long, busy play with frame interpolation on.
- Android, Mali GPUs (e.g. Helio G99): the dragon was never drawn. The
  driver did not come back from building the large general-purpose
  pipelines, and the dragon's draws waited behind them for good. On Mali,
  and on any GPU where a pipeline takes over 3 s, draws now wait for their
  own smaller pipelines instead, with more builders while all are stuck.

## v0.1.17 (beta)

### Added

- **`--data-dir DIR` (or `--save-dir`) and `--log-dir DIR`:** keep the
  settings, saves and caches, or the logs, in another folder for that run.

### Fixed

- `xbox_kernel.log` is written next to `ortarecomp.log` (the data folder),
  no longer in the folder the game was started from.
- **Linux, Steam Deck and Android:** a game folder whose files are in
  capitals (DEFAULT.XBE, as some extraction tools write it) was turned away
  by the launcher.
- **Building from source:** the launcher-only build (before
  `tools/recomp.py` has made the generated code) links again.

## v0.1.16 (beta)

### Added

- Options > Advanced > Shader note: turn off the "Building shaders" note
  in the corner (on by default). Also `--shader-note 0` on the command
  line.
- **Lightgun aiming:** Controls > Mouse aim > Lightgun puts the reticle
  where the pointer is on the picture, for lightguns that act as a mouse
  (Orta; in the original Panzer Dragoon it works as Relative).
- **Dual-stick aiming (experimental):** Controls > Dual stk (off by default, or
  `--dual-stick 1`). Left stick flies the dragon, right stick aims and
  turns the view all the way round, RT shoots, LT changes the dragon.

### Fixed

- **HUD and text going dark** in Pandora's Box's extra pod scenarios (and
  anywhere the game leaves fog on while drawing its HUD), depending on where
  the camera looked (issue 48).
- **Mouse aim:** the mouse now turns the aim directly, like mouse-look in a
  shooter: precise, no drift or float, and smooth (issue 51).
- A white dot left where a main-menu entry was selected (the game's own
  speck of a draw, about a pixel; at higher resolutions it showed).
- A rare crash when a stage starts with frame interpolation on.

## v0.1.15 (beta)

### Fixed

- **A random crash on some graphics drivers** (seen on Intel HD 620): saving
  the driver's shader cache while new shaders were being built (issue 28).

## v0.1.14 (beta)

### Added

- **Portable by default:** new installs keep their settings, saves and game
  files in the app's own folder. If you already have them in your user
  folder, nothing changes. Delete `portable.txt` to go back to the user
  folder.
- **Command line settings:** any setting can be given when starting, for
  that run only, e.g. `--scale 4 --msaa 4 --aspect 16:9`. `--pd1` starts
  the original Panzer Dragoon straight away. `--import-iso FILE` imports a
  disc image and says when it's done. `--help` lists everything.

### Fixed

- **Linux, Steam Deck and Android:** "The disc may be dirty or damaged"
  when starting a stage from Pandora's Box after playing the original
  Panzer Dragoon.

## v0.1.13 (beta)

### Added

- **Android (preview):** an APK for Android 11+ with Vulkan. Touch
  controls, controller support, the original Panzer Dragoon, and custom GPU
  drivers like Turnip (Options > Advanced > GPU driver). Tested on a
  Retroid Pocket 6.
- Mouse and touch work in the menus and launcher.
- Options > Advanced > About.
- A small "Building shaders" note while new shaders are being built.

### Changed

- **Smoother first runs:** shaders build in the background, and the
  graphics driver's compiled shaders are saved too, so scenes you've seen
  start smooth. Shaders rebuild once with this version.
- **AMD on Windows:** the dragon's wings (and other models) no longer
  disappear for a moment the first time a stage plays.
- **Frame interpolation is much lighter:** 144 fps at 4x on a mid-range
  GPU.
- Less CPU and video memory used overall. Better for handhelds and battery.
- GPUs missing some features (some older Android ones) now run.
- Menu: Picture and Bloom moved to Display, Show FPS to Advanced. Smaller
  FPS counter.

### Fixed

- **Voices missing with 5.1 sound** after the opening movie and other
  movies with 5.1 audio: they were replaced by the movie's sound (issue 37).
- A `Lossless.dll` picked in the launcher wasn't used.

## v0.1.12 (beta)

### Fixed

- Difficulty: Normal played like Easy, and every difficulty was a step
  easier than on a USA console (issue 8). The game sets its difficulty
  from the console's region, and the port answered with no region at all;
  it now answers North America, as a USA console does. In episode 2 the
  wall plants (Golegs) take two Base Wing volleys on Normal again, not one.

### Changed

- The `Partition*.img` files in the save folder now hold only what the
  game writes to them, about 120 KB in all, instead of showing as several
  GB (issue 3). They were placeholders for the Xbox hard disk's
  partitions, stretched to the partitions' full sizes: almost empty on most
  drives, but shown at full size by file managers, and really taking that
  space on a drive without sparse files (a USB stick formatted FAT32 or
  exFAT). The game sees the same disk as before. Existing files are
  trimmed at the next start, keeping everything written to them.

## v0.1.10 (beta)

### Fixed

- "The disc may be dirty or damaged" at the episode 7 boss, after playing
  from episode 1 in one sitting (issue 10). It was not the disc: by then
  the game's memory was free in pieces too small for what the boss loads,
  which the console (whose memory need not be in one piece) never runs
  into. A request that finds no piece large enough now gets memory of its
  own.

### Changed

- Vertex programs (the game's 3D models) are each made into a GPU shader
  of their own, instead of all going through one that interprets them:
  much lighter on handhelds, laptops and integrated graphics. The first
  time a scene appears its shaders and pipelines are made in the
  background while it plays (the old way draws meanwhile), then kept in
  `shaders/` in the data folder and by the graphics driver, so it is
  smooth from then on. The saved pipeline list (`pipelines.bin`) starts
  again once.

## v0.1.9 (beta)

### Added

- Options > Display > Frame rate: 60 (the default) or 30. At 30 every
  other frame is shown, a steady 30 fps: smoother on a weak graphics chip
  than a rate that keeps dropping from 60, and half its work. The game
  still runs at full speed. Orta only; the original Panzer Dragoon keeps
  its own 20 fps (issue 28).

### Fixed

- The original Panzer Dragoon: the far sea was a flat pale band, distant
  objects did not fade in and the radar was not see-through (issue 7). Its
  renderer draws those through a dither pattern it rotates a bit per pixel,
  and the recompiler lost the bit each rotation reports; it keeps it now.
- Windows: switching between Orta and the original Panzer Dragoon, the new
  window could open behind another one (a browser, say) without the focus
  or the gamepad. The old window now hands the focus over before closing.

## v0.1.8 (beta)

### Added

- Pandora's Box: APPENDIX > PANZER DRAGOON plays the original Panzer
  Dragoon (pd1.xbe on the Orta disc), as on the console, and its title's
  EXIT goes back to Orta. The window closes and opens again at each switch;
  settings, the window's place and the log carry on. Its Direct3D, sound,
  movies and controls are Orta's own; it draws its frames itself, so the
  Options that change how the 3D world is drawn are greyed while it runs
  (Display > Fit Zoom keeps it whole, with bars). Building it needs
  `tools/recomp.py --program pd1` on your disc image (BUILDING.md).

### Fixed

- Two recompiler fixes for instructions Orta's code uses rarely: rounding
  float-to-integer conversions now round instead of truncating, and agree
  between compilers for values out of range.

## v0.1.7 (beta)

### Added

- Ultrawide: Options > Display > Aspect ratio 21:9. The game shows a wider
  view, as its own 16:9 mode does, and the HUD keeps its shape: Display >
  HUD Centered keeps its 16:9 layout in the middle of the screen, Edges
  moves the radar and gauges out to the screen's sides (menus and
  subtitles stay in the middle). Real-time cutscenes fill the screen,
  without the game's black bars above and below, the subtitles over the
  picture; movies follow Display > Movies (Zoom fills a 21:9 screen).
  Menus are shown at 16:9 in the middle (issue 13).
- Switching between 16:9 and 21:9 takes effect at once, mid-game too;
  between 4:3 and widescreen the next time the game starts (the menu says
  so), the picture keeping its shape until then.

### Changed

- 5.1: 3D sound now works on 5.1 too, as on the console: each sound goes
  through the Xbox's HRTF filters for left and right and is shared between
  the front and back speakers by the game's own rule (all front within 45
  degrees of ahead, all back within 45 degrees of behind, even overhead).
  Options > Sound > 3D sound Off keeps the earlier panning around the four
  speakers.

## v0.1.6 (beta)

### Added

- Movies: Options > Display > Movies. Original (the default) shows them
  as the game frames them, with its black bars, and in the game's 16:9
  mode widened with the rest of the picture, as on a widescreen TV. Bars
  shows the picture alone at its own shape (filling a 16:9 window edge to
  edge), Stretch and Zoom fill the window (issue 18). Subtitles stay
  whole, laid over the bottom of the picture.

### Changed

- Sound: 3D sounds (enemies, gunfire, explosions) are placed by the Xbox's
  own HRTF filters, read from the game: each ear hears its own filtered
  sound and delay, as on the console, on speakers or headphones (Stereo and
  Headphones outputs; 5.1 is unchanged). Gunfire is softer and less harsh.
  Options > Sound > 3D sound: On (the default) or Off (the earlier
  left/right pan).

### Fixed

- Windows: movies played at about 20 frames a second and Pandora's Box's
  opening could stop partway back to the box: the movie decoder was built
  without optimisation (the compiler skips very large functions unless
  told otherwise). They play at full speed now.
- Menu: long pages (Display in the launcher) ran past the bottom of the
  screen, hiding the help line; their rows now sit closer.

## v0.1.5 (beta)

### Added

- Vibration strength: Options > Gameplay > Vibration, Off or 10 % to
  100 % (the default) in steps of 10.
- Resolution scale 1.5x (Options > Display), between 1x and 2x: about
  half of 2x's work, for laptops and integrated graphics.
- VSync: Options > Display, On (the default), Fast or Off. Fast and Off
  show more frames when the PC cannot keep up with the display instead of
  dropping to half; Off may tear.
- Shadows: Options > Display, High (scaled with the resolution, the
  default) or Low (the game's own size, lighter on the GPU).
- 5.1 movie soundtracks: with Sound > Output on 5.1, the opening and the
  two story movies in Pandora's Box play their own 5.1 soundtracks, as on
  a console with Dolby Digital. Other movies are stereo on the disc.

### Fixed

- Controls: rebound buttons went back to the defaults when the launcher or
  the menu closed, or the window moved (issue 22).

## v0.1.4 (beta)

### Added

- Skip launcher: Options > Gameplay. Start the game at once with the save
  file and settings from last time. Hold Shift while starting to see the
  launcher once; the option is also in the in-game menu (F1).

### Fixed

- Windows: the log (ortarecomp.log) stayed empty when the game was started
  normally, so crash reports and logs could not be attached.
- Sound: the mix is 6 dB lower, as the Xbox's sound library sets it up; the
  busiest fights no longer distort. Distant sounds feed less reverb, as on
  the Xbox, in the stages that use it.

## v0.1.3 (beta)

### Fixed

- Linux and Steam Deck: "There's a problem with the disc you're using" could
  still appear on v0.1.2, going into a tutorial (or into one again), loading
  a save, or starting the next episode. The game keeps stage files in a
  hard-disk cache, and three things went wrong with it on Linux: a file
  opened through its folder was not found; looking a file up in a folder
  could carry on an earlier, finished search; and the cache was never
  emptied when the game formats it at every start, so new copies collided
  with old ones. The cache is now emptied at each start, as on the Xbox;
  the game fills it again as it goes. Thanks to nehobi for the second and
  third.
- Windows: opening a file through its folder no longer depends on Windows
  reporting the folder's path, which fails on some drives.

## v0.1.2 (beta)

### Fixed

- Linux and Steam Deck: "There's a problem with the disc you're using" at
  the end of an episode. The game clears old stages from its hard-disk
  cache to make room for the next; reopening a cleared stage folder got
  the wrong error back on Linux ("path not found" instead of "not found"),
  which the game takes for a bad disc.

### Added

- Bloom: Options > Picture > Bloom, Off (the default), Low or High. A glow
  on the bright parts of the scene, applied before the HUD is drawn, so the
  HUD, menus and text are untouched. Off costs nothing.
- Anisotropic texture filtering: Options > Display > Texture filter, Off
  (the original look, the default), 2x, 4x, 8x, 16x. Sharper textures at an
  angle and in the distance; point-filtered ones (menus, text) unchanged.
- 5.1 surround output: Options > Sound > Output now steps Stereo,
  Headphones, 5.1. In 5.1 the game's 3D sounds are placed around the four
  corner speakers by where they are, as the Xbox did on a surround setup;
  music, voices and menus stay on the front speakers; the room reverb comes
  from all around. Movies stay stereo for now.

## v0.1.1 (beta)

### Added

- Resolution scale up to 8x (was 4x), for high-end GPUs.
- Quit game in the in-game options menu (press it twice), for fullscreen
  play.
- Lossless Scaling frame generation (experimental), with your own copy of
  Lossless Scaling: Options > Advanced > Frame gen. now steps Off, Interp.
  (our frame interpolation, as before), LS 2x, LS 3x, LS 4x, with an LS mode
  (Quality or Performance) and a Lossless.dll line to choose the DLL.

### Fixed

- Linux and Steam Deck: the game could crash when starting (at the launcher's
  Start game, or at once), depending on where the system placed memory that
  run. The game's whole memory range is now reserved up front.

## v0.1.0 (beta)

The first release. Changes are listed against the original Xbox game.

### Added

- Native PC port: the Xbox game statically recompiled, running without an
  emulator.
- Windows and Linux builds; the Linux one runs on the Steam Deck.
- Launcher: pick your game files (disc image or extracted folder), save
  file and settings before starting.
- Three save files (the original keeps one).
- Resolution scale, 1x to 4x.
- Anti-aliasing: MSAA up to 8x, or FXAA.
- Frame interpolation above 60 fps (beta).
- Aspect ratio 4:3 or 16:9 (the game's own widescreen mode), with bars,
  stretch or zoom to fit the window.
- Fullscreen (Alt+Enter) and a resizable window.
- Picture settings: CRT look, brightness, contrast, gamma, saturation, and
  optional TV softening.
- 3D audio for headphones, and a master volume.
- Keyboard and mouse controls, with mouse aim; controller support; every
  button can be rebound.
- Options menu in game (F1, or Back + Start on a controller).
- Pandora's Box option to open every item, without touching the save.
- Skip the boot logos with a press.
- FPS counter.
- Portable mode (a blank portable.txt next to the executable).
- A log of every run, and a crash report in it, to attach to bug reports.

### Changed

- Graphics, sound and input are new PC code in place of the Xbox's.
- Settings are kept in ortarecomp.ini, saves in the data folder.
