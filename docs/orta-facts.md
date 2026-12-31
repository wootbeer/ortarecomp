# Panzer Dragoon Orta: facts

Facts about the game's executable that the port depends on. Addresses are
virtual addresses in the USA `default.xbe`.

## The executable

- Panzer Dragoon ORTA (USA), title ID 53450007 (SE-007), North America,
  retail build, version 1. One dump known (hash in `src/xbe.c`).
- Entry 0x00231E6C, kernel thunk table 0x0030C8A0 (start of `.rdata`).
- **XDK 4928** (QFE 1) for every library: XAPILIB, D3D8, D3DX8, DSOUND,
  XGRAPHC, LIBCMT, LIBCPMT, XBOXKRNL. JSRF is 4134, so D3D render-state and
  texture-stage-state numbering must be re-derived from Orta's setters.

| Section | VA | Size | Notes |
|---|---|---|---|
| .text | 0x00011000 | 2,732,144 | game code, CRT, likely CRI |
| MMATRIX | 0x002AC080 | 6,432 | XDK matrix library |
| D3D | 0x002AD9A0 | 78,224 | Direct3D 8 |
| D3DX | 0x002C0B40 | 1,520 | |
| DSOUND | 0x002C1140 | 126,684 | DirectSound |
| WMADEC | 0x002E0020 | 102,624 | WMA decoder (not in JSRF) |
| PSGSFD00, _I, _B, _P | 0x002F9100.. | ~17,900 | probably CRI Sofdec (SFD movies): to confirm |
| XGRPH | 0x002FD740 | 36,960 | XGraphics (swizzling) |
| XPP | 0x003067A0 | 24,821 | XAPI input (XInput) |
| .rdata | 0x0030C8A0 | 213,060 | |
| APPDATA | 0x00340900 | 1,895,388 | writable data (no `.data` section); flagged executable, excluded from disassembly |
| DOLBY | 0x0050F4E0 | 29,056 | Dolby Digital encoder microcode |
| $$XTIMAGE | 0x00516660 | 10,240 | title image |

## Recompilation (xboxrecomp v0.13.1 + patches 0001-0012)

- The CRT saves MXCSR with `stmxcsr` at boot (0x00269711): patch 0012.
- 16,647 functions, all translated; ~1.78M lines of C in 67 files; 382
  call targets not detected as functions (stubbed).
- APPDATA is data but flagged executable: swept as code it gave 129 junk
  "functions" (no prologues, calling only each other), one of which did not
  compile (`lahf` after `add`, patch 0011). `recomp.py` excludes it (patch
  0010, `--exclude-sections`); its vtables then add ~660 real functions.
- `mov eax, dr0` twice in .text near 0x00211199 (data decoded as code) broke
  the build: patch 0009. Untranslated-instruction sites (`out`, `in`,
  `lcall`, `aas`...) are linear-sweep reads over data, as in JSRF.

## Bring-up findings

- Missed functions are dangerous, not just missing: the recompiler stubs a
  direct-call target it did not detect with an empty function that pops no
  arguments. XInitDevices (0x003068D4, at the start of XPP, reached through
  a jmp thunk at 0x003075AF) was one; its caller's stack shifted 8 bytes
  and a COM call five frames later read a wrong slot as its object.
  `recomp.py` now seeds every direct call target in code sections and
  disassembles again (154 more functions). The 245 stubs left are calls
  decoded from data.
- Game init (0x00011820) creates DirectSound through 0x0021E1E0 (same code
  as JSRF's 0x001680D0) and downloads `dsstdfx.bin` through 0x0021DE70
  (JSRF's 0x00168130); a failure sends it back to the dashboard.
- D3D device fields moved by 0x124 from 4134 (vblank event +0x2554, vblank
  callback +0x2550).

- A function can also start right after the switch jump tables of the one
  before it: 0x00111BC0, reached only through a pointer, follows
  0x00111990's tables. Undetected, every call to it failed from the start
  of episode 2's second boss fight, and the boss was not drawn. `recomp.py`
  seeds such addresses too (6 functions).
- Alias entries (a tail jump into the middle of a function) are lifted as
  their own body from the entry to the enclosing function's end. 224 of
  Orta's had a loop back-edge to before the entry (0x000B7082 loops to
  0x000B7050 in sub_000B6EA0), which became a call to a stub: the loop ran
  once and esp came back 4 bytes off. Patch 0024 makes such targets
  aliases too, until no new one turns up, including from aliases in a gap
  once their end is measured: 0x0015EB10 (vtable 0x003207F8 +0x38, called
  through the thunk 0x0017BA10 as a render callback) was cut at a false
  start 0x0015EBAC after its first ret, and its `jle` to its own
  epilogue 0x0015EBBE skipped `pop esi; pop ecx`. That was the episode 4
  crash.

- Render callbacks: 0x00044830(list, func, arg, key) takes a 0x50-byte
  node (func +0, arg +4, next +8, key +0xC, matrix +0x10) from a pool of
  0x2000 nodes (base 0x419FBC, next free 0x419FB8, used 0x419FB4,
  capacity 0x419FB0; made by 0x00044790, reset every frame by 0x00044800,
  freed by 0x000447D0) without checking the capacity. Nine lists
  (head/tail pairs from 0x419F68) are sorted by key by 0x00044D50 (a
  merge sort, 0x00044970, through a static array at 0x3F8580) and walked
  by 0x00044A20, which keeps the node in esi across each callback. Episode
  1 uses at most about 340 nodes a frame; the pool is allocated once at
  boot (0x000118FD) and freed only at shutdown. The XAPI heap under the
  game's allocator: RtlAllocateHeap 0x00230435, RtlFreeHeap 0x00230BEC
  (both stdcall, 3 arguments), HeapFree wrapper 0x00231597.

- Played from episode 1 to 7 in one sitting, the kernel heap (48.5 MB,
  every guest address its own physical one) ends up fragmented: at the
  episode 7 boss (st07_boss.mtb just opened) the game asks for 5,949,536
  bytes with 20 MB free but no free block over 5.7 MB, retries 11 times,
  probes MmAllocateContiguousMemory from 32 MB down in 4 KB steps, then
  shows the "dirty or damaged disc" screen. About 1,090 threads have been
  started by then; each takes a stack slice from the heap (returned) and a
  KTHREAD copy and TIB (kept). On the console the pages need not be
  contiguous. Patch 0041 gives the heap an overflow area above the RAM
  mirrors (guest 0x74000000, 128 MB) for requests it cannot place.

- Orta's threads assume one CPU. Run truly in parallel, the sound request
  processor (0x000692C0) walked a list (0x0021E570, 0x00220520) another
  thread was reallocating and called through a stale entry (a crash after
  episode 4). guest.c turns xboxrecomp's guest CPU lock on: one guest
  thread at a time, switching at kernel calls. CRI's spin thread
  (0x00233CB0) loops without a kernel call and is overridden to give the
  CPU up; CRI's region mutex (cri_hle.c) is waited on without it. CRI
  also suspends and resumes its threads around every locked region; under
  the lock that suspension is cooperative (patch 0023), since a host
  SuspendThread froze threads holding the guest CPU or that mutex. Guest
  code the kernel runs itself (file I/O completion APCs, exception
  handlers, DPCs) takes the guest CPU too, and our vblank wait gives it
  up while it sleeps.
- Thread priorities: the XDK's SetThreadPriority is 0x0022D350
  (ObReferenceObjectByHandle, then KeSetBasePriorityThread through the
  thunk at 0x0030C908, 15 and -15 passed as 16 and -16), its
  GetThreadPriority 0x0022D3A2 (KeQueryBasePriorityThread, 0x0030C914).
  They reach the host thread since patch 0015's v0.1.22 change; before,
  none applied. RtlTryEnterCriticalSection (thunk 0x0030C8A4) is called
  at 0x0003F2B0 (then Leave, on 0x0042C458) and 0x00011780 (try, then
  enter, on 0x0041A1BC): patch 0047.

## Episode 1 music (checked against a longplay)

- Music keys map to sound numbers through the table at 0x00340F70 (key,
  sound). Episode 1: 0x2777 = stage music (`s01_bgm1`), 0x2774 = boss
  music (`s01_bgm2`), 0x2775 = a short cue started and faded by zone
  triggers 303/304.
- The canyon is silent by design: the ramp event (0xF6AEA, started by
  trigger 204) fades 0x2777 over 600 frames and its completion callback
  0x000D66F0 jumps to segment 6. Trigger 406 at 3500 in that segment's list
  (0x00373B20) creates a fader whose callback 0x000D68A0 requests the boss
  scene 0xF6B58. The scene table at 0x00340DD8 (scene, keys, count) starts
  0x2774 for that scene through 0x00013CC0.
- Requests go through the queue at 0x0046D480 (enqueue 0x00068F60 and
  0x00068FB0, processed by 0x000692C0 into sound manager vtable 0x0032D4A0).
- Orta passes IDs that look like code addresses (scene 0x000F6B58, the
  argument 0x00225574 to 0x001B25B0). The disassembler took 0x00225574 for a
  function and cut the play method 0x00225270 there; every sound played
  through that path left the stack 44 bytes low, and the queue processor then
  dropped the requests after it in the same frame, the boss music among them
  (patch 0022).

## Rendering

- No multisampling (MultiSampleType 0x11, D3DMULTISAMPLE_NONE), a 16-bit
  640x480 back buffer, presentation flags 0x2E. The 3D scene is drawn into
  a 512x384 R5G6B5 target and stretched over the screen by the game;
  on hardware the TV encoder's flicker filter then softens it.

- Episode 2's camouflaged creatures mix 64% of a 128x128 copy of the frame
  (copied from the back buffer each frame) into their texture, through a
  pixel shader with texture mode PROJECT2D; their vertex program writes
  screen coordinates as (x, y, 0, w), so the lookup needs the divide by q.
- Particles are point sprites (states 116-123, set by the reset code at
  0x0027D539): sparks in episode 1 come from a vertex program that writes
  oPts; runs of 15 and 30 points use a 32x32 sprite texture.
- Lights: the sun is light 0; per-object point lights 6-9 (picked by range
  against the object's bounding sphere, 0x0027F450); presets switch
  between the sun and lights 33-35 (episode 2's creatures: sun off, 33 and
  34 on). The device keeps the enabled ones in a list at +0x398.
- Episode 2 water uses bump environment mapping (V8U8 textures, texture
  modes BUMPENVMAP and BUMPENVMAP_LUM).

- Shadow map: each frame starts with a depth-only pass (a color surface
  without memory, 512x512, depth surface LIN_D16 at 0x00718000 in episode
  1, polygon offset 256 16-bit units) and then samples that depth surface
  as a texture on stage 1 of the scene's pixel shaders. The coordinates
  come from the fixed-function texture transform: s, t in texels, r in
  16-bit depth units, q 0. SHADOWFUNC (render state 156, set by
  SetRenderState_ShadowFunc 0x002AFA50, which also sends NV2A method
  0x1E6C the D3DCMP minus 0x200) is GREATER, and the texel is the stored
  depth compared with r/q in that order: lit reads 1. The pixel shader
  takes T1 + 0.5 (1 - T1) and multiplies diffuse and specular by it, so a
  shadow halves the light.

## Compared with JSRF (player notes)

- Not cel-shaded: no inverted-hull outlines to get right.
- Runs well on xemu: use it for reference screenshots and audio.

## Sound

- Every DirectSound buffer is created with no mixbins (DirectSound's
  default routing). 3D buffers (flags 0x40010) are most of the effects;
  the game calls SetI3DL2Source on them with direct 0, room 0 (full reverb
  send), occlusion LF ratio 0.25.
- SetI3DL2Listener in episode 1 (a full play, logged once per change):
  room -10000 (reverb off) from the stage's start; the I3DL2 Bathroom
  preset (-1000, -1200, 0, 1.49 s, 0.54, -370, 0.007, 1030, 0.011, 100,
  60, 5000 Hz) in zone 4, the canyon with the water channel (set as
  st01_suiro loads, about 78 s of play); room -10000 again before the
  boss cutscene (event st01_ev5b) and through the fight. Started at
  zone 5 from the menu, the reverb stays off. In the canyon the send
  peaks near 0 dB and the reverb's four channels -0.6 dB; with the dry
  sound the output clipped in 3 of 413 seconds (+2.1 dBFS at worst). DownloadEffectsImage gets a 30,720-byte
  image each stage; SetEffectData is not called.
- Headroom. A voice's default headroom is 600 mB unless it is 3D (flag
  0x10) or has flags 0x182000 (0x002C40C0), but the game sets 0 on every
  buffer itself. DirectSound's start-up gives mixbins 0-30 a headroom of 1
  (a shift right, -6.02 dB; table filled at 0x002C3B2A, written at
  0x002C67C6 through 0x002C6304 to APU method 0x200 + 4 * bin) and the HRTF
  headroom 0 (0x002C62CD, method 0x280); the game never changes either. Our
  DirectSoundCreate skips that start-up; src/audio/mixer.c halves the
  bins instead. 3D buffers with no mixbins (all of Orta's) go to bins 6, 8,
  7, 9 and 10 (default table at 0x002DF55C; 2D mono/stereo: 0, 1), so the
  headroom covers 3D sound too. xemu applies only the HRTF headroom (0) to
  a 3D voice's four bins ("not sure" in its source), and lists Orta's
  gunfire as too loud in its audio issue (xemu-project/xemu#904): its
  levels, which matched ours without the headroom, are not a reference.
  Without the headroom our dense episode 1 moments reach +10 dBFS before
  the final clamp (92 of 235 s clipping); with it +4.9 dBFS (58 of 234 s).
- A buffer's own rolloff factor is at +0x44 of its 3D state (the
  DS3DBUFFER layout: 4928's is 76 bytes, ending flDistanceFactor,
  flRolloffFactor, flDopplerFactor), 1.0 by default (template 0x2DF510).
  SetAllParameters (0x002C28D7) copies all of it; SetRolloffFactor
  (0x002C3985 -> 0x002C2C70) sets it alone. Orta calls SetAllParameters
  with a full 76-byte record (0x223894, 0x2267F6) and, for sounds with flag
  0x1000, SetRolloffFactor with that record's value (0x223A8C, 0x226A02).
- DirectSound's 3D voice volumes (0x002C6E40): the voice's mixbin volume
  plus, for a 3D voice, the distance attenuation (0x002C4FA9: 0 inside the
  minimum distance, else -2000 log10(1 + rolloff (d / min - 1)) mB, as
  ours; rolloff is the listener's times the buffer's own, 0x002C509E) with, per bin: 6/7 the front share, 8/9 the back share (0x002C520B
  splits a 3D voice between front and back by where it is), 10 the I3DL2
  room level, 2 a centre term when enabled. Left and right get the same
  volume: the APU's per-voice HRTF filter places a 3D voice left or right.
  Lookup (0x002C5497): elevation rounded to 6 degrees (columns 0-30 from
  -90), azimuth folded to 0-180 and rounded to 3 degrees (6 above 30
  degrees of elevation, 12 above 60, 0 at the poles; rows 0-60); a uint16
  index of 61 x 31 at 0x002DE590 gives a pair of 32-byte entries at
  0x002CCFD0 + index * 32 (2,222 entries). An entry is 31 taps, the
  newest sample first, then a byte that in the pair's first entry is the
  interaural delay in 48 kHz samples (0-32, 30 at 90 degrees). The first
  entry is the ear away from the sound (the delay, and 10 kHz all but
  gone at 90 degrees), the second the ear facing it. 0x002C7551 sends the
  bytes to the APU as they are: words 0x400-0x438 each hold taps 2i and
  2i+1 of both ears (far, near, far, near from the low byte), 0x43C the
  last taps in its low half and the delay in its top 7 bits (bit 25 on),
  negated when the sound is on the other side (s6.9 samples). So a tap is
  the chip's own format, as measured on retail hardware (found for
  GunValkyrie Recomp, the same APU): a minifloat, bit 7 the sign, 3 bits
  of exponent and 4 of mantissa, m or (16 + m) << (e - 1) in 2048ths.
  Read that way, at 90 degrees the far ear's filter is -19.6 dB in energy
  and the near ear's -6.7 dB; read as sign and magnitude (our first guess,
  taps / 512) they were -10.2 and -7.1 dB, and the far ear the louder at
  low frequencies (0.5 dB against -23.1 dB at DC). Straight ahead each
  ear is -11.9 dB at / 2048 (-8.7 dB at the old / 512). PDO_HRTF=n
  divides by n instead, 0 the old pan. The near ear hears a sound up to
  0.67 ms first (measured: the near channel leads in 9 of 10 windows).
- 5.1 (a flag in DirectSound's speaker state, +0x78 of [voice+0xD0]):
  the HRTF lookup folds an azimuth past 90 degrees onto the front
  (0x002C5553), and 0x002C520B shares the voice's power between the front
  (bins 6/7) and back (8/9) pairs: back = (1 - |el|/90)(|az|/90 - 1) + 0.5,
  held to 0..1, each share to a volume as 1000 log10 (0x002C4D46). When K
  (distance x the listener's distance factor x the buffer's own,
  flDistanceFactor at +0x40 of the DS3DBUFFER copy, also in Doppler) is under
  0.5, back becomes 0.5 + (back - 0.5) K / 2. Without the flag all goes
  front.
- Enemy machine guns (24,012 and 13,212-byte ADPCM samples, mono 44.1 kHz,
  0.97 s and 0.53 s): each sound has a template buffer; every burst moves
  the template and every copy still playing to the shooter, then starts a
  new copy (Play, looping) there, stopped after about one pass (55 and 30
  frames). Up to 12 copies of one sample play at once from one spot; cones
  are 360/360 and velocities 0, so neither cones nor Doppler separate them.
  Each copy is a new buffer (CreateSoundBuffer, then SetBufferData on the
  template's sample memory), played looping; the game polls its
  GetCurrentPosition every frame and stops it when the position wraps, so
  every copy plays exactly one pass (51-58 frames for the 0.97 s sample)
  and is then released. This is the game's own logic, so the Xbox starts
  as many copies.
- Deferred 3D settings: every 3D setter Orta calls, listener's and
  buffers', passes DS3D_DEFERRED (1): it stores the value and marks it
  (listener +0xA4, buffer's 3D state +0x78), no more. Applied by
  CommitDeferredSettings (0x002C26E9: every buffer, through 0x002C17CB),
  called by the sound layer's frame once all its sounds are updated
  (0x0021E5B1; also 0x002290EF, 0x0022A91D), and for one voice when it
  starts (0x002C82DF). DirectSoundDoWork (0x002C15A8) applies none.
- Effects image: `dsstdfx.bin` on the disc (30,720 bytes, the XDK's
  standard image, loaded each stage), scrambled as GunValkyrie's is
  (`tools/dsp_image.py` finds the key routine in Orta's XBE, one match).
  20 effects, laid out as GunValkyrie's (`tools/dsp_image.py`): 0 an
  I3DL2 reverb (1211 code words, 554 state) on bin 10 into bins 6-9, 1
  the crosstalk on 6-9, 2-9 the speaker mix, 10-16 effects on the FX
  sends, 17 a meter, 18-19 the fronts into the backs. Its chain
  (`tools/dsp_chain.py`), as GunValkyrie's: FL -> FL + 0.5 BL, FR -> FR +
  0.5 BR; C, LFE, BL, BR as they are; 3D FL (6) -> 0.5 FL, 0.5 C, 0.5 LFE,
  0.25 BL, 3D FR (7) likewise; 3D BL (8) -> 0.5 BL, 0.5 LFE, 3D BR (9)
  likewise; bin 10 nothing directly (effect 0 takes it); the crosstalk a
  -74 dB tail. src/audio/mixer.c chain() runs that matrix and
  src/audio/xreverb.c effect 0 (GunValkyrie Recomp's C port), once the
  game downloads the image; until then (and in pd1, which has no image)
  the 3D bins go to their corner speakers and our own reverb runs.
  In stereo that puts a 3D voice ahead at 0.69 of its level on each side
  (0.5 front, 0.35 centre, 0.18 back folded in) where the bins straight to
  the speakers gave 0.5.
- The I3DL2 commit (0x002C6078) reads effect 0's state words 0-69 from
  the DSP (0x002C5BE5), converts them (0x002CB022 with helpers
  0x002CA8CD-0x002CAF4B, x87), sets the flags word's bit 2 and writes
  words 70-135 back (0x002C5B3C). 0x002CB022 first turns the 14 delay
  lines' sizes from bytes into samples (0x002CAB36); the commit would do
  that once more before it only if the word at 0x002DF7E4 were non-zero,
  and nothing writes it (0 in the XBE, one reader). So Orta's reverb
  decays as asked: run on Orta's own DSP code and conversion
  (`tools/dsp_reverb_ir.py`, the Bathroom preset, decay 1.49 s), T20
  1.39-1.49 s, -11 to -12 dB under the send, onset 7 ms. GunValkyrie's
  4134 commit always converts twice: its reverb lasts 4x as long as asked.
  Our C effect 0 on the same words matches that DSP run to -42 dB, a
  32-sample frame later.
- Pitch (0x002C37B6 -> 0x002C28B3): XAudioCalculatePitch (0x002C1302,
  0x002C6926) is round(4096 log2(hz * (1 / 48000.0f))) with the x87's
  rounding, 0 at 48 kHz; 0x002C705C adds a 3D voice's Doppler pitch and
  holds the sum to -32767..8191, as GunValkyrie's 4134 does; flags
  0x182000 give 0. The mixer steps by 2^(pitch / 4096) on a 16.16 cursor.
- Doppler (0x002C53D5, the last step of the 3D update 0x002C573C):
  v = (unit vector listener -> source) . (source velocity - listener
  velocity; the source's alone when head-relative), times the listener's
  flDistanceFactor (+0x34), the buffer's (+0x40), the buffer's
  flDopplerFactor (+0x48) and the listener's (+0x3C); 0 gives 0, v >= 342
  gives -32767, v <= -342 gives +4096, else 0x002C6926 of (float)(1 -
  v / 342). Stored at +0x40 of the voice's 3D state, added by 0x002C705C
  unless the mode is disabled. Defaults are 1 (listener 0x2DF4A8, buffer
  0x2DF510). Orta's sound layer forwards velocities and both factors to
  the listener (0x22AC9E, 0x22ACFA, 0x22ABD7) and to its buffers
  (0x22394C, 0x223A7D, 0x223AD1; 0x2268B2, 0x2269F1, 0x226A49) when
  its own flags say they changed; the values are run-time. Its one
  stream (0x228FB5) is created with flags 0, so the stream 3D calls it
  makes (0x2299AC, 0x229A01) do nothing on the Xbox either.
- Default mixbins (0x002C15FE): a 3D buffer gets 0x002DF55C (6, 8, 7, 9,
  10); otherwise the table at 0x2CCA64 by channels / 2: mono and stereo
  the front pair (0, 1), 4 channels the corners, 6 all six speakers
  (Mad Dash's 3936 gives a mono voice all six). Orta creates every buffer
  with no mixbins (its description zeroed, 0x222B4F), so these are what
  it plays. The per-bin volumes (0x002C6E40) add the distance, the
  front/back shares and the I3DL2 source's lDirect/lRoom only for a 3D
  buffer whose mode is not disabled; a 2D voice takes its bin volumes
  alone.
- Not used in episode 1 (a play to the boss, 385 s, logged): envelopes,
  LFOs and voice filters (SetEG, SetLFO, SetFilter, buffers and streams),
  and SetI3DL2Source's HF levels, obstruction and occlusion (all 0; only
  lDirect and lRoom, which we play). Later episodes are not checked.
  It is in use: in episode 1 the listener (the player) moves at about 94
  units/s. Checked against an Emusyne recording (it runs the game's own
  DirectSound) of the opening cutscene, half a second at a time: from the
  title on for about 6 s, Emusyne's sound is up to a quarter octave
  (+3 to +13 48ths) higher than ours without Doppler and the same as ours
  with it (0 in most blocks); elsewhere all three agree.
- SetMixBinVolumes (0x002C2566 -> 0x002C17AE -> 0x002C15D9) stores the
  volume of each mixbin named in a table by bin number (+0x30 + 4 bin)
  and updates the voice: it never changes which bins a buffer feeds.
- Voices: DSOUND allocates hardware voices at Play for DSBCAPS_LOCDEFER
  (0x40000) buffers (0x002C8CBB, allocator 0x002C5DBB) from two pools, 64
  3D voices (slots 0-63) and 192 2D voices (slots 64-255), set at
  0x002C5D3E; when a pool is empty Play fails with 0x88780032. A deferred
  buffer gives its voice back on Stop. We do not cap voices; episode 1's
  busiest second has 24 playing.

## Movies

- The quad's builder (0x00068270) asks XGetVideoFlags (0x0022CFF1): with
  bit 0 (a widescreen TV), and for films played with a flag (0x0046D0A0),
  the picture goes over all 480 lines, anamorphic; else at its own size,
  with bars, as described next. `widescreen.c` sets the bit with the
  widescreen modes (our kernel's value has it in the low word, where the
  XDK does not look). The film text is laid out at line 414 in both: on
  the console in 16:9 its baseline is at about line 445, on the picture.
- The .sfd movies are MPEG; the opening's is 640 x 368 (640 x 360 shown,
  16:9). The game draws each picture as one screen-space quad (the draw
  returns to 0x000688E3), the decoded frames its texture with the picture
  at the top left: for the opening a 640 x 480 texture placed 56 lines
  down, so the 640 x 480 frame has 56-line black bars. It draws them the
  same way in its 16:9 mode for films without the flag.
  Pandora's Box has more movies (ALEL_ENDING, AZEL_opening, flash_azel,
  PDzewi_shortopening_snd, PDzwei_ending_snd, ins1_bs, ins2_bs), some
  smaller pictures; the original Panzer Dragoon's films are in P1Media
  (endingmv.sfd), and the setup gets bare names. The movie setup (0x000687B0) takes the .sfd name as
  its argument (at +0x1C at its GetSpeakerConfig call, returning to
  0x000687E9). A movie fades in and out under an untextured full-frame
  quad (0x0006A0A8). We show the picture's rectangle alone, its size from
  the .sfd's sequence header and placed through the quad's texture
  coordinates, when nothing but a fade is drawn over it.
- The player (0x000688F0) sets point sampling for the picture (display
  object method +0x158, 0x0027CCC0: mode 0 point, others linear) and its
  quad (built by 0x00068270) has half a pixel taken off each corner. We
  draw it bilinear and half a pixel back (`smooth_movie`).
- Some movies have text drawn over them, timed in seconds (tables at
  0x003CDB88, 8 bytes each by language x 13 + movie: a lead-in and a list of
  message, start, end; -1 ends it). The time is rdtsc since the movie began
  (0x001AF5F0, read through 0x00291930), not the movie's own: a hold is
  taken off it (`src/guest/movie_text.c`).
- CRI's file server (0x00237DC0) reads a movie 1 MB at a time with
  overlapped reads (an event, no APC), issued under CRI's lock, and polls
  them (0x00237CE0: GetOverlappedResult, 0x3E4 while pending). Our kernel
  does them on a thread (patch 0053; `RECOMP_BACKGROUND_READS=0` to
  compare): done in the call, a disk needing 0.8 s a MB gave 18 fps.
- The decoder's hot functions (0x00265BA0, the coefficients, then
  0x00262120, 0x00258E80, 0x00254520, 0x002FAF00, 0x002F9D80) call nothing:
  patch 0054 keeps their registers in locals. opening_bs is about
  13 Mbit/s, op_plus far less: a slow PC keeps up with the second only.
  CRI's lock is taken about 500 times a picture (`src/hle/cri_hle.c`).
- A movie's loop hands over 30 frames a second, not 60: anything that
  drops every other frame must go by time (`skip_odd_frame`).
- 5.1 soundtracks (opening_bs, ins1_bs, ins2_bs .aix): CRI routes one
  stereo buffer per stream (front to mixbin 0, back to 4, centre/LFE to 2)
  as the movie starts. Nothing marks the movie's end, and in play with 5.1
  output the game routes its voices to mixbin 2 as well (issue 37).

## Widescreen

Orta has an anamorphic 16:9 mode. The display setup (0x0003D020) asks its
display object (pointer at 0x0041A06C, query method 0x00281330, id 15) for
the video mode: the low byte (1 or 2) picks the pixel aspect stored at
0x00342724 (1.0 or 0.909), and with bit 8 set it multiplies that by 4/3 and
sets the widescreen flag at 0x00342754, which the camera and the screen
layout read (the HUD's radar is drawn narrow, to be stretched to 16:9).
Our kernel's video flags never set bit 8; src/guest/widescreen.c does when
the aspect setting is 16:9. The game reads it once, at start.

21:9: after the setup the aspect value is scaled by (64/27)/(16/9) and
handed to the display object again (method +0x208, stdcall this and the
value). That is only the picture's height: the projection (0x00280170)
takes the angle across the screen (65536 a turn), its focal length across
is half the viewport over its tangent, and down that times the aspect
value. The camera's setup (0x00041470, every frame, angle from 0x00447594)
widens the angle itself when the flag is on, its tangent by 4/3, and keeps
it at 0x004475C0, which all 3D passes and the culling use; the focal
lengths at 0x0041A13C and 0x0041A140 place the reticle and the lock-on.
Tangent up and down 0.578 at 4:3 and 16:9; at 21:9 too since
`sub_00041470` widens by a third more (0.433 before: issue 83). The HUD's
batches have a fixed angle (0x31C7, 70 degrees); the radar's cone is 9/16
of the camera's in widescreen (0x00031620). The HUD is laid out for 16:9 by about 20 functions reading the
flag (0x00011B90, 0x00032660 and 0x00069700 squeeze by 0.75 about x = 320,
constants 0x0030CAA8 and 0x0030CAAC, the 0.75 shared by 32 places; others
call helpers such as 0x0003E640), which queue sprites drawn later in one
batch (0x0006A340 from 0x00011B00 and 0x000121F0, each sprite drawn by
0x0006A120, the draw returning to 0x0006A24B). The reticle and lock-on
marks are not sprites of that batch: the aiming reticle is drawn into
the scene's own target (0x00788000) before its paste, as a sprite placed
by the camera (world identity, the view's projection), blended, without
depth writes, from the HUD's texture sheet (the draw from 0x00040415,
returning into 0x002B848E), so it is part of the scene picture. In play
the game also draws 16-line black bars at the top and bottom (0x0006A0A8,
as for movie fades); the scene under them is not rendered (its viewport
is 0,12 512x360 of the 384-line target).
The bars belong to that view, not to every frame: the frame's draw
(0x00011A10) finishes it in 0x0004DEC0 (which draws the bars) only while
0x0044782C is set and 0x00447828 is not 4 (0x0004A760). 0x0004A6C0 sets it
as a stage starts (0x00028CF0) and in the event players (scenes 87 and 90),
0x0004A730 clears it on leaving; menus, title and movies are drawn
straight to the screen. 0x0047BE3C points to the pause menu while it is
open (made by 0x001B4200, freed by 0x001B5C00).
The view goes on being drawn under it, bars and all (0x0004AB60, one quad
over the whole 640x480): it shows plainly in the opening animation, before
the items and their dimming come in, and again as the menu closes. The
menu's state is at +0x134 of the object: 0-1 opening, 4 items coming in, 6
in use, 0xD going out (Continue), 0xC fading out to leave.
The low byte of query 15 is 1 when CreateDevice was asked for the TV's
10:11 pixels (D3DPRESENTFLAG_10X11PIXELASPECTRATIO, Flags at +40 of the
present parameters), which the display object asks for when the console's
TV standard (XGetVideoStandard, setting 0x103) is NTSC: the value is then
0.909 (1.212 in 16:9), and 640 pixels are 10/11 of the screen's width.
Measured on a console on a 16:9 TV: the picture 0.89-0.90 of the screen's
width, centred, in play, cutscenes, menus and movies; the radar a circle;
16 black lines above and below in play, about 65 and 77 in a cutscene, none
in menus and movies. Our kernel left the setting at 0 (patch 0051), so the
game took square pixels. pd1 asks for the 10:11 pixels too, but has no
10/11 anywhere in its code or data: it draws for square pixels, and we show
it at 4:3 (`pdo_gfx_set_tv_pixels`).
Handing the display object a new value mid-game (from Swap) switches the
view at once; query 15's answer is read once, so 4:3 and widescreen do not
switch until the next start.
Widescreen is more than the flag: the game has widescreen versions of its
sprite layouts. Its file loader (0x0003E640) puts "w_" before the file
name of every `.spr` it opens while the flag is set (0x0003E590, prefix
at 0x00310888), so a screen's layout is fixed for the mode it was loaded
in. At boot (0x0003E9E0, from 0x00011820 through 0x0003EAE0) the game
copies the files it needs into its Z: cache (0x0003E8D0, `z:\`): a
common list (table 0x00359AA0), then by mode `Sprite\pdx_title.spr`,
`pdx_warning.spr` (4:3) or `w_pdx_title.spr`, `w_pdx_warning.spr` and
`pdtex_wide_add_01.txb` (widescreen), then `pdtex01.txb`. Readers of the
flag at 0x00342754 (21 functions) mostly test it where they draw; some
keep what they chose, e.g. 0x000B2BE0 stores an x position (-60 or 32)
in the object it sets up.

Real-time cutscenes are letterboxed by two black bars, 66 lines at the top
and 74 at the bottom of 480 (episode 1's opening), drawn as one untextured
draw of two quads by the same sprite routine. The scene is rendered to its
own 512x512 target (viewport 0,12 512x360) and stretched over the whole
640x480 (0x0004AA19) before the bars, so the picture is there under them.
Subtitles are several sprite draws of the batch, each with a dark outline.
Menus draw a full-screen sprite of the batch before their items: the pause
menu a dimming quad, the results screen its map.

## HUD and fog

The game draws its HUD and text as screen-space (XYZRHW) quads with fog
still on from the scene: table fog (LINEAR, 200-700 in the pod scenarios),
specular present with alpha 0, RHW 0.5. With table fog D3D fogs such
vertices by their w (1 / RHW = 2: none); taken as vertex fog, the specular
alpha 0 fogged them fully, in the fog colour (issue 48). Whether fog is
still on at HUD time depends on the scene's last draw, so on the camera.

## Input and the reticle

The pad state is copied per player each frame (0x0004F1D0) into blocks of
0x258 bytes at 0x004185A8: +0x00 buttons, +0x20/+0x24 left stick X/Y and
+0x28/+0x2C right stick, as floats -1..1. 0x00077CD0 scales the sticks into
an aiming object (+0x404/+0x408 left, +0x434/+0x438 right; the D-pad nudges
the same values). 0x00033960 records the sticks for demos (4096 entries at
0x0041CE28). The reticle object (pointer at 0x00472030) holds the reticle's
screen position in pixels at +0xB8/+0xBC, recomputed every frame (writing it
does not move the reticle). It is written by 0x00044C90 (a view-space point
to the screen) from 0x0007E6A0, which takes the aim angles, player+0xF8
(pitch) and +0xFC (yaw) in degrees, less the camera's ([player+0x3D0]+0xC0
and +0xC4, below), turns them into a direction from the dragon
(player+0x740..0x748) and projects it (found with a write watch).
The aim angles are updated in 0x0007E6A0 too, on the aim block at
player+0xB0: a rate per axis (+0xDC pitch, +0xD8 yaw; ramped towards what
the stick asks by a step each frame) is added to them, and they are
clamped to a range around the camera's angles; the camera then turns after
the aim (the spring above), so a released stick leaves the aim on its spot
in the world and the reticle back at the centre. Pitch grows downwards on
the screen, yaw to the right. Mouse aim writes the angles directly.

The left stick places the reticle: held at a tilt t it glides (about a
quarter second) to the centre plus t times its range and stays, and goes
back with the stick; full right settles about 155 pixels right of the
centre (x 320), full up or down about 200 from y 214 (a controller trace).

The camera follows the aim through a damped spring per axis in 0x0007B5D0
(thiscall on [player+0x3D0], player at 0x00472030; called from
0x00041880): the pull +0x120/+0x124 = +0x110/+0x114 + [player+0x380] x the
error to the target angle, the velocity +0x130/+0x134 takes the pull and
loses [player+0x384] of itself, and the angles take the velocity: +0xC0
pitch (degrees; it stopped at 40 up in a trace), +0xC4 yaw (not wrapped: past
404 in a trace, while the game keeps the aim's yaw in -180..180). The targets come
from the player's +0xF8/+0xFC. Run with stiffness 1 and no damping, the
camera turns with the aim at once (tried for mouse aim, issue 51: the
camera, not the reticle; it shook once round: the aim's yaw wraps and the
camera's does not, and the clamp of the aim around the camera then held the
aim a turn away. Stiffness and damping are read by the camera's position
springs in the same update too: undamped, they swung as the view turned round
(the shake); dual-stick aiming sets the camera's angles instead). The aim update clamps the aim's yaw between aim block
(player+0xB0) +0x94 and +0x104, the quarter the view faces, about 50 either
way.
[player+0x380]/+0x384 are read only here and by 0x0007B2D0, another
spring.

## Difficulty

The chosen difficulty is at 0x00342778 (from the save's 0x00424E70 by
0x00034120; 1 by default) and an offset at 0x00342788. Every
difficulty-dependent value (52 places: `difficulty - offset`, then
`cmovg` against 0) is a table entry at max(difficulty - offset, 0); tables
of three floats, e.g. 0x00363918 (18, 25, 30), 0x00385888 (3000, 2200,
1500). At boot 0x00011820 sets the offset from XGetGameRegion
(0x0022D0A3: ExQueryNonVolatileSetting 0x104, kept at 0x0034278C): 0 for
Japan (2), 1 for any other region, untouched for 0. 0x00033190 and
0x000335E0 also write it. xboxrecomp answered 0 for setting 0x104 until
patch 0042 (1, North America; XBOX_GAME_REGION=n to compare);
src/guest/difficulty.c logs all three when they change. Checked on
Normal (difficulty 1), episode 2's Golegs at Base Wing level 1: region 1
gives offset 1, tables read at 0, two volleys each as on the console;
region 0 gave offset 0, tables at 1, one volley (issue 8: Normal played
like Easy).

## Hard disk partition images

At each boot Orta reads the partition table (\Device\Harddisk0\partition0,
512 bytes at 2048) and formats Z: (\Device\Harddisk0\Partition5): 29
writes of 4 KB from offset 0 to 118,784 (boot sector, a 96 KB cluster
table, a 16 KB root folder). Nothing else touches the partition devices in
a session (episodes 1 to 7, Pandora's Box, pd1 and back, saving); its files
go through the folders. Patch 0043 keeps the images at what is written.
Started again with launch data (back from pd1, Pandora's Box), Orta still
formats Z: but makes none of its cache folders (event, menudata, sprite,
the stage folders): it expects them from the boot before. On Windows the
folders were never removed; on Linux and Android the format emptied the
folder, folders included, and Pandora's Box's first copy into sprite\
failed until the "disc may be dirty" screen. The format now removes files
only (patch 0033).

## Saves and Pandora's Box

PDOSYSTEM.DAT (16 KB) is a 20-byte signature, then the block the game keeps
at 0x00424E48: "PDOD", size 0x3B8C, version 0x100 (defaults: 0x00033F00).
File offset X is address 0x00424E34 + X. 0x00034120 copies it into the
game's working state and 0x00034340 back: options from 0x00424E78, play
statistics from 0x004255C0 to 0x003427F4 (total play time in frames at
0x003427F8, main game at 0x003427FC; 216000 frames an hour), the stage
records (0xB0 bytes each) from 0x00425604 to 0x00342838, Box unlock bits
from 0x00428994 to 0x00345D90 and Box "seen" bits from 0x004289A0 to
0x00345D9C. The story save (episode at 0x00424EA0, difficulty 0x00424E70,
shown as "EPISODE n" in the save's description) loads only with bit 1 of
0x00034120's argument.

Box item n (347, table of {bit, hours index} at 0x003CE0A8) is open when its
bit is negative, set in 0x00345D90, or when the total play time reaches its
hours (byte table at 0x00346418): 0x000309B0. Every Box check goes through
it, the Box menu's too (entries of 0x40 bytes at 0x0036D0B0, item number at
+0x38, set open at +0x3C by 0x000B6E60 through 0x000B5A70). 0x00030B60 is
"new" (open, not seen); 0x00030A10 counts items still waiting on play time
(for "new pandra's box added!"). src/guest/unlocks.c opens them all when
the launcher's Pandora's Box setting is on.

0x0034277C, set from launch data tagged "PDLD" (0x00011620), is a kiosk
mode: everything open, but saving is skipped (0x00034050, 0x000340A0) and
menus change; not used.

## Boot logos

Scene 10 (current scene at 0x0034271C, next at 0x00342718, a table of
16-byte entries at 0x00341E30) is the title, logos included. Its object
(pointer at 0x004741B0) keeps a state at +0x1A0: 0 Sega, 1 Smilebit, 2
Sofdec, 3 the title; 0x000C0940 runs the state's handler (table at
0x0036E56C) and moves to the state it returns (old state to +0x1A4, +0x10
to 0, +4 counted). A card (0x000BF690, 0x000BF740, 0x000BF7F0) fades in
and starts its sprite animation (step 0), shows until the animation's time
(sprite +0x24, +0x50, +8) reaches 300.0 (0x00314D88; Sofdec 0x00315150),
fades out (step 2) and frees it (step 3). A press does nothing on the
console. Going straight to state 3 leaves the title without its logo, so
src/guest/intro_skip.c ends each card's animation instead (skip_logos).

## The original Panzer Dragoon (pd1.xbe)

Pandora's Box's APPENDIX > PANZER DRAGOON is another program on the disc,
d:\pd1.xbe. Confirming it ("Begin playing PANZER DRAGOON?", No by default)
leaves the Box (0x000B8080) with next scene -2 (Box object at 0x00474058,
+0x7D4): it takes everything down, saves and tail-jumps to 0x000120D0, which
shuts down sound and graphics and calls XLaunchNewImageA (0x0022CE3C) with
"d:\pd1.xbe". EXIT leaves for scene 9 (the main menu, started in mode
0x20003); scene 10 is the title as at boot. With pd1 in the build the launch
goes through (src/guest/relaunch.c restarts on it); without it,
src/guest/launch_guard.c sends -2 to scene 9. Box
navigation from FLIGHT RECORDS: right goes EXIT, APPENDIX, ENCYCLOPEDIA, BOX
GAME; left SUB SCENARIOS.

pd1.xbe itself: title "Panzer Dragoon(Xbox)", the same title ID as Orta
(53450007), XDK 4928 QFE 1 for every library (as Orta), entry 0x001A64E3,
kernel thunks 0x00277740. Sections: .text 0x00011000 (2.1 MB), D3D
0x00219280, DSOUND 0x0022C3A0, MMATRIX, Sofdec (PSGSFD00/_I/_B/_P from
0x0024AEA0), XGRPH 0x0024F4E0, WMADEC 0x00258540, XPP 0x00271620, .rdata
0x00277740 (5.5 MB), .data 0x007C0C00 (6.9 MB), DOLBY 0x00E599A0; the image
ends at 0x00E60B20, over xboxrecomp's default kernel data and stack
addresses (patch 0034 moves them). Its files are under D:\P1MEDIA\ (the
first it opens: TNRoman.bin); movies ALL_OP.SFD, SPECL1MV.SFD,
ENDINGMV.SFD; music bgm02..16.wma, decoded by the XDK's WMA decoder in the
guest; saves on TDATA/UDATA. Its title (press a button for the menu:
NORMAL GAME, UP/DOWN REVERSE, EXIT) returns to Orta from EXIT, launching
\Device\CdRom0;default.xbe with launch data type 0. 3830 of its
functions are identical to Orta's (tools/xbe_match.py), among them most of
D3D, DSOUND, XPP and WMADEC.

pd1's frame: its software renderer fills layer 0 of a 640x1440 A1R5G5B5
texture (tex 0x00250000) and the frame is composed from it in Direct3D:
layer 0 opaque, a multiply and an add of the vertex colour (a fade), layer 1
(rows 480-960) blended by its alpha bit, then the multiply and add again;
layer 1 was empty in play. Its span routines (0x0012B650, 0x0012D786,
0x00129B50 among them) draw meshes and fades by a dither mask at
[ebp-0xA4] rotated one bit per pixel (`ror ..., 1; jb skip`), and some
brighten a quarter toward white (`~((~c >> 2) & 0x39E7)`).

pd1 at run time: it counts vblanks with its vertical-blank callback
(0x001A39E0 adds 1 to 0x0098D6C0) and paces frames with 0x00124437 (cdecl,
n: spins until n vblanks since the last call, kept at 0x0092D4A4); its
opening runs at 60 fps. Movies start through 0x00124D99 (cdecl, the .sfd
name, e.g. ALL_OP.SFD); every 2D quad, movie picture included, is drawn by
one list renderer (0x001B6AE0, from the main loop 0x00121B10) through
0x001A8500. It loads TNRoman.bin, pad_alert.bmp, wave_00.cmp and
NARATION.CGZ first, then OPENING.CGZ before the opening movie.

pd1's movies: 0x00124DDE decodes each picture into texture 2 (640x480,
32-bit, object at *0x0096D4B0) and keeps its size at 0x0096D628/0x0096D62C;
0x0096D4C8 is 1 while a movie is open. The frame's composition (0x00123553)
then draws it over layer 0 as the quad at 0x007C5BC0: x 51..589, y
116.5..363.5, texels 0.5 to the size + 0.5 (512 x 288 by default), blending
off. Its filter is mode 1 (method +0x158, 0x001ABDC0: bilinear, both ways),
which pd1 sets for everything it composes. Over the movie go layer 2
(0x007C5AC0, rows 960..1440 of the texture, if [0x008ECD08]), two fades,
layer 1 (0x007C5B20, rows 480..960, if [0x008ECD0C]) and more fades.

pd1's screen quads put texel n + 0.5 at x = n: they count on the Xbox's
pixel centres being at whole numbers. Ours are at n + 0.5, so `src/pd1/movie.c`
takes half a pixel off their texture coordinates (without it one-pixel
stripes drew as flat grey at 1x). The two-corner quad writer (0x001B6760)
gets the top right vertex's v from the second corner's specular colour (0),
not from the first corner's 0.5: a half-texel slant the console has too,
kept. The quads whose rows don't start at 0 use the four-corner writer
(0x001B66E0).

pd1's thread priorities are all
CRI's (13 calls of SetThreadPriority, 0x001A7196), and it never calls
RtlTryEnterCriticalSection.

pd1's input: 0x001C39B0 reads XInput and fills a DirectInput style joystick
state (lX = left stick x, lY = -y, ...), as the PC version it was ported
from. Its cursor is moved by 0x0005EA44 (cdecl, an object whose +0x1C is
the cursor block: +0 the mode, 0 in flight, 0xA and 0xC switch it off; +0xA
x and +0xC y as 16-bit values, -1020..1020, x growing to the left and y
downward, about 60 a frame at full tilt; at 0x00D49208 in a stage). The
dragon follows it (0x00D49204, to about +-682, easing back to the middle),
and 0x00D2446C ramps a turn rate to +-128. [0x00D24478] selects the control
scheme.
0x0005EA44 moves the cursor from four direction bits of the button word
[0x00D24440], tested through masks the controls set ([0x00D246BC] x+,
[0x00D246C0] x-, [0x00D246C4] y+, [0x00D246C8] y-; Up/Down Reverse and
other setups change only the masks): the block's +0x16/+0x18 count how long
each way is held, +0x12 ramps by 3 to 60 and steps the cursor through a
table at 0x00435968, the object's +0x17E/+0x17C (the dragon's lead) move
by 30 to +-1020 with it, and with no direction held the cursor eases back
to the middle. On screen the cursor's limits sat at about 16-70 % across
and 8-80 % down (x +1020 left, y +1020 down; two captures). With none held
the cursor eases back by 3 a frame and the lead is left.

Mouse aim on that cursor was tried several ways and not kept (pd1's mouse
still tilts the stick): written into the cursor, the dragon did not follow
and the game pulled it back; a stick tilted towards a target went the wrong
way with Up/Down Reverse; the direction bits set through the masks, the
cursor placed and its lead moved after it, fought the view; holding the
bits a frame at a time from the mouse's motion went at a slant, and shared
between the axes lost left and right. A held direction is what pd1's view
is built on; a later try should start from there.

## Boost and brake ends

At the end of a boost or a brake the game renders the scene at another
size: the draws into the scene target (0x00788000, 512x384) go from a
512x360 viewport at 0,12 to 426x320 at 0,0, and the full-screen paste
scales it up. On the same frame the models on screen go to other vertex
programs (ids keep growing: new programs each time). A dragon form change
also switches programs, but not the size. The dragon is skinned through
its program's constants, read through a0 (all 192 registers). The seven
3D draws that read a render target in play are the dragon's parts reading
the shadow map (0x00708000).

The view's 512x384 target is at another address from one episode to the
next (nine in a play through all of them), the effects' small ones too:
about 24 targets in all, each in use for a while (`targets_trim`). Some
effects' come and go in play: the laser berserk's second 512x384 one (at
0x011B8000 in episode 1) for about three seconds, episode 2's 128x128 one
(A8R8G8B8) for a second or two at a time.

The camera update also leans the camera sideways and up or down: a spring
at camera +0x230/+0x234 towards +0x140/+0x144, which are the camera's yaw x
0x0035F840 (0x0035F838 when player +0x1C is not 9) and its pitch x
0x0035F83C (0x0035F834), zero while a quarter turn runs (player +0x3D8 not
0). The aim update builds the reticle's and the shots' direction from that
lean (a vector from -k x +0x230, -k x +0x234), turned by the aim less the
camera. About 1/15 of the yaw: small within a quarter, but past 120 degrees
it points the aim sideways and behind the camera.
