# repousse

The picture hammered into a metal sheet and lit by a lamp on a swinging cord. FFGL
**effect** for Resolume Arena/Avenue. C++/GLSL, CMake MODULE → universal `.bundle`
(macOS) + Windows `.dll`. MIT, home `github.com/stoatworks-labs/repousse`; v0.1.1 released
2026-09-24 (v0.1.0 the same day; v0.1.1 makes the sheet opaque). v0.1.2 next: one kick a
beat however often a frame is drawn, the repeat guard and a seamless hand-over in `Clock`,
`HostGLState`, a constructor with no shell, six Arena presets. On Windows the DLL of v0.1.0's source ran in Arena 7.27.1 on win-lab (software rendering): 8/9 on the fleet gate, Cord Length, Damping and Swing unprovable on a still with no Kick. v0.1.2 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 6 presets exactly; the gate passed 8 checks, and its one failure was controls that can't act on its single still picture (1 skipped).

Read `AGENTS.md` before changing the punch, the lamp's law or the pendulum.

## Commands (CMake)
- Configure: `cmake -B build -DCMAKE_BUILD_TYPE=Release`
- Fast dev build: add `-DCMAKE_OSX_ARCHITECTURES=arm64`
- Build: `cmake --build build`
- Install into Arena: `cmake --install build`
- Render a frame offline: `./build/rptest --out /tmp/frame.png --size 1920x1080`
- Render it MOVING (the lamp is a pendulum; a single frame cannot show a swing):
  `./build/rptest --out /tmp/frame.png --frames 90`
- Set anything by name: `--set "Punch Radius=0.5" --set "Metal=3" --set "Kick=1"`
- As Arena draws it: `--host-clock ms` (SetTime in ms from 1e8, the unit left to the
  vote, a wall clock the harness paces) and `--repeat N` (every frame drawn N times at
  one host time); both apply to every session the harness makes (`--out` included),
  but verify.sh runs the physics checks without them
- List parameters: `./build/rptest --list`

## Verify
- Everything (~1 min on a fresh universal build; 48 s for v0.1.2): `tools/verify.sh`
  (glslc, the demo's shaders, the offline checks, every rendered check at 320x180 AND 1280x720, the
  constructor in its own process, the --pipe contract, the software renderer, the
  sweep, the bench, the bundle and oxbow, the Arena presets)
- No GPU needed: `./build/rptest --offline` (`--controls`, `--profile`, `--detector`,
  `--model`, `--clock`, `--handover`, `--names`, and their negative controls)
- One kick a beat: `--detector`'s sixth case calls each instant 1, 2 and 3 times
- The hand-over from the wall clock to the host's is one ordinary frame:
  `./build/rptest --handover` (three hosts against a declared clock)
- Three draws an instant = one, bit for bit, under the harness's clock and Arena's:
  `./build/rptest --repeats`
- The host's GL state survives every draw (default and dirty hosts):
  `./build/rptest --glstate`
- The first constructor takes microseconds and touches no disk; InitGL makes the log
  folder through a path with a quote: `./build/rptest --construct` (RUNS ALONE: it
  refuses any other check, because it must time the process's first `Repousse`)
- The lamp's law on planes: `./build/rptest --lambert`
- The highlight at the half-vector point: `./build/rptest --specular`
- Each metal's F0 at normal incidence: `./build/rptest --fresnel`
- The shadow behind a step: `./build/rptest --shadow`
- The punch's ridge law: `./build/rptest --punch`
- The period and decay, read from the picture: `./build/rptest --pendulum`
- Primed on the first frame: `./build/rptest --prime`
- A resize mid-run: `./build/rptest --resize`
- Every check can fail: `./build/rptest --negative` (`--perturb BITS` runs one verbosely)
- Every check takes `--size`; run at 320x180 (CI's raster) as well as your own.
- CI's renderer: `RPTEST_RENDERER=software ./build/rptest --resize --size 320x180` (Apple's
  software renderer, not repeatable at the last bit; verify.sh runs this too).
  `--repeats` and `--glstate` are bit-exact on it as well (by hand; not in verify.sh).
- CI (`ci.yml`, public repo) names its rendered checks one by one: `--repeats`,
  `--glstate` and `--construct` are not in it; `--handover` is, through `--offline`.
- The Arena presets are current: verify.sh's "Arena presets" step runs the kit's
  `arena_presets.py build . --check` (kit path overridable with `ARENA_PRESETS_KIT`;
  skipped loudly without the backend checkout)
- No dead controls: `python3 tools/sweep.py` (`--size WxH`, `--jobs N`)
- The shaders through glslc: `tools/check-shaders.sh build/rptest`
- The browser demo's shaders are the plugin's, character for character: `python3 demo/tools/check_shaders.py`
  (in verify.sh). The demo's CPU half (`demo/plugin.js`) is a hand port; only a reader checks it.
- Deploy the demo: `cf-run npx wrangler deploy` from the repo root (a push to main also deploys it);
  verify by content: `curl -s 'https://repousse-demo.stoatworks-labs.com/?cb=1' | grep -o '<title>[^<]*'`
- Footage: `ffmpeg ... -f rawvideo -pix_fmt rgba - | ./build/rptest --pipe --size WxH --script cues.txt | ffmpeg -f rawvideo -pix_fmt rgba -s WxH -i - out.mov`
- Render cost: `./build/rptest --bench` (v0.1.2: 0.23 / 0.52 / 2.65 ms at 720p / 1080p / 4K)

## Arena presets
- SW Repousse (`presets/arena/Video Effects/SW Repousse/`) has six, all Arena-only
  (there is no Preset control): Raking Brass, Silver Coin, Old Gold, Painted Tin, Long
  Cord Steel, Debossed Copper. Ledger `RP01`
  (`arena_presets_embed(repousse_core … RP01)`).
- **`presets/arena.json` is hand-written.** Edit it, then
  `python3 ~/Projects/infrastructure/stoatworks-backend/resolume-presets/arena_presets.py build <worktree>`
  for `presets/arena/**.xml`, compiled in by `cmake/ArenaPresets.cmake`. Commit both:
  the build only embeds the XML. Values are the host's 0..1; choices are by option
  NAME, looked up in `presets/arena-schema.json`.
- `keep`: Audio, Mix, Show Height, Opacity. Kick is a button and the About block is
  text: the kit never carries either.
- Cord Length, Damping and Swing only show once the lamp is kicked; a still of a
  preset can't show them.
- `presets/arena-schema.json` is `arena_presets.py harvest <worktree>` against a
  running Arena; redo it when a control changes. `check` and `shots` need Arena
  restarted on the new build.
- `source/ArenaPresets.{h,cpp}` and `cmake/ArenaPresets.cmake` are vendored by the
  kit's `sync.sh`; edit the master. The constructor calls `installBundled`, which
  writes only inside Arena/Avenue, once per process, and never deletes: keep preset
  names stable once shipped.

## Notes
- **Every conversion is on the CPU in double**; the shaders get pixels, a lamp
  position in pixels and float uniforms. `Controls.cpp` is the one place a control
  becomes a unit. One frame height is one metre (that ties the pendulum's period to
  the distance it swings).
- **The punch is a paraboloid tip on a shank of half-width R**, not a ball. It is
  exactly separable (eight 1-D passes), has the sphere's tip curvature, and ends at
  R, so anything wider than the punch keeps its full height. AGENTS.md has the
  profile error against the sphere in closed form.
- **Normals read texels with `texelFetch`; the shadow march and the occlusion read
  between texels** (bilinear). Both are the stated model; do not "fix" one to match
  the other.
- **The shadow is cast from the centre of the last high texel**, because the surface
  between texels is bilinear. `--shadow` predicts from there.
- **The kick lands on the frame the hit arrives.** `--prime` expects rest the frame
  before and motion on it.
- **A Kick pressed before `InitGL` survives it.** InitGL used to clear it and the
  harness's `--pendulum` silently measured a lamp at rest; it now presses after.
- **Repeat draws:** Resolume draws every instant 2+ times at one SetTime. The
  detector's "still rising" test, `flux >= lastFlux`, **passes on equality**, so a
  repeat call must return before touching any state: `OnsetDetector::Update` returns
  0 on a `now` not past the last call's. In `Clock::Update`, before the vote, a step
  under `kRepeatSeconds` (0.0005) holds the clock and the vote's readings, for up to
  `kMaxRepeats` (8) in a row; more is a stopped clock.
- **The frame the unit is settled on steps by its own wall time** and takes the
  host's reading as the new origin, never a step across the two clocks (their
  difference is the host's origin, which is anything). `--handover`.
- **The harness's declared clock never meets the vote.** Anything about the vote or
  the hand-over needs `--host-clock ms` (or `--handover`, which paces the wall clock
  with `SetWallForTest`).
- **`HostGLState` (`GLState.h`)** wraps `ProcessOpenGL` (not InitGL or DeInitGL):
  viewport, clear colour, blend/depth/cull/scissor, program, VAO, array and unpack
  buffers, both framebuffers, unpack alignment, the active unit and units 0-1, saved
  on entry and put back on every return; blend, depth, scissor, cull and the unpack
  buffer off for the passes. `--glstate`.
- **Never call `diag::init` from the constructor** (Arena 7.29 constructs one plugin
  while it deinitialises another, and deletes the SDK's prototype behind a slow
  constructor). InitGL calls it; the folder is mkdir(2), never a shell. The one
  exception is the preset installer's logger (`presetLog`), inside Arena/Avenue only.
- **Swapping an old `.cpp` back in the same second as the last build doesn't rebuild
  it** (make's whole-second times): delete the `.o` before an old-code comparison.
- **The lamp's intensity is normalised at the lamp's nominal height**: a white
  Lambertian sheet directly under the lamp reads `Intensity`. The pendulum's rise
  changes `r`, not the reference.
- Every host parameter is 0..1; `SetParamInfo` clamps a STANDARD default before
  `SetParamRange` can widen it. Options are their element index.
- `patch`, `sample`, `input`, `output`, `filter`, `common`, `active`, `half`,
  `layout`, `flat` are GLSL reserved words. A shader that will not compile is
  `InitGL FAILED` in `rptest` and a black clip in the host; `Diag` logs which pass.
- Override `SetTextParameter` to return FF_SUCCESS for the About block or no host can
  instantiate the plugin at all.
- `repousse_core` is an OBJECT library, not STATIC: the plugin registers itself from a
  file-scope constructor nothing references by name.
- `ScopedFBOBinding` does not restore the viewport; every `ffglex::Scoped*` clears to 0
  on exit; `FFGLFBO::Release()` leaks the colour texture. `PassBuffer` and the order of
  `ProcessOpenGL` exist because of those three, and `HostGLState` puts back what the
  `Scoped*` zero. `PassBuffer::Ensure` binds on the host's active unit.
- Resolume's clock overflows a float (~499 million ms). `Clock` keeps it in double,
  frame-relative; nothing absolute reaches a shader.
- macOS build must be universal. Verify with `lipo`, never the build log.
- FFGL id is `RP01`, name `SW Repousse`.

## Not done yet
- **In Resolume on macOS, only driven through REST**: v0.1.2 loaded in Arena 7.29, all
  six presets listed and recalled exactly (`arena_presets.py check`) and drawn as stills
  (`shots`), never watched moving or kicked. The v0.1.2 fixes are proven by the harness,
  not in Arena. On Windows the DLL of v0.1.0's source ran in Arena 7.27.1 on win-lab (software rendering): 8/9 on the fleet gate, Cord Length, Damping and Swing unprovable on a still with no Kick. v0.1.2 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 6 presets exactly; the gate passed 8 checks, and its one failure was controls that can't act on its single still picture (1 skipped).
- The v0.1.2 checks have no perturb bit: v0.1.1's code is their failing case (AGENTS.md,
  *Added for v0.1.2*).
- `StoatworksAbout.h` and `ATTRIBUTIONS.md` are GENERATED by the backend's sync scripts;
  do not hand-edit them. The user guide is `docs/USER-GUIDE.md`, rendered to the site and
  `docs/USER-GUIDE.pdf` by the website's `build_guides.py`.
- No OpenFX port, no Preset control (the six presets are Arena-only).
- **The browser demo's CPU half is a port**: `Controls.cpp`, `Pendulum.cpp`, the blur
  weights and the pass order of `ProcessOpenGL` are a hand port in `demo/plugin.js`, and
  nothing checks it. Change any of those and change `demo/plugin.js` by hand. The five
  shaders themselves are checked (`demo/tools/check_shaders.py`). No audio reaches the
  page; the onset detector is not ported and only the Kick button swings the lamp.
  v0.1.2's repeat guard and hand-over are not ported (the page declares seconds and
  draws once, so neither arises).

## Browser demo

`demo/` is the page at **repousse-demo.stoatworks-labs.com**, deployed from
`wrangler.toml` with `cf-run npx wrangler deploy` and by `deploy.yml` on a push to
main — no build step; what is committed is what is served. The host is a Worker
route plus a proxied `AAAA 100::` record (the zone is at its custom-domain limit).
`demo/vendor/` is copied in by
`~/Projects/infrastructure/stoatworks-backend/resolume-demo/sync.sh repousse` and is not
a place to edit. The shader literals in `demo/plugin.js` must stay the plugin's:
`python3 demo/tools/check_shaders.py` (run by `tools/verify.sh`); after a change to
`source/Shaders.cpp`, re-splice them by script rather than by hand (see AGENTS.md,
*The browser demo*). Serve it locally with `python3 -m http.server` in `demo/`.

## Diagnostics

`source/Diag.{h,cpp}` — log file only, no crash handler (this runs inside Resolume).
From v0.1.2 the folder (mkdir(2), never a shell) and the file are made at the first
InitGL, never by the constructor's own code; inside Arena/Avenue the preset installer's
one line may open it first. A line logged before `diag::init` is dropped.

    ~/Library/Logs/repousse/repousse.YYYY-MM-DD.log
    %LOCALAPPDATA%\repousse\logs\                      (Windows)

`REPOUSSE_LOG_DIR` overrides the location. It records the GL strings, which pass
failed to compile if one did, and one line at frame 60 with the host's raw clock.
