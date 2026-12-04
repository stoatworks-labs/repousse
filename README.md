# repousse

> **AI-assisted project.** This codebase was created with [Claude](https://claude.com/claude-code)
> (Anthropic), directed and reviewed by a human author. The physics is measured rather than
> asserted: an offline harness drives the real plugin code and reads each claim back out of the
> picture (the lamp's falloff, the highlight, each metal's reflectance, the shadows, the punch,
> and the pendulum's period and decay), with seventeen negative controls that prove each check
> can fail. In Resolume on macOS it's only been driven through Arena's REST API: v0.1.2 loads in
> Arena 7.29, and its six presets are listed, recalled exactly and drawn there as stills on a
> test picture, never watched moving. On Windows a build of v0.1.0's source has run in Resolume
> Arena 7.27.1, on software rendering; v0.1.2 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 6 presets exactly; the gate passed 8 checks, and its one failure was controls that can't act on its single still picture (1 skipped). The numbers are
> under [Status](#status).

Your clip hammered into a sheet of metal and lit by a lamp on a swinging cord, as an FFGL
effect for [Resolume](https://resolume.com) Arena and Avenue. Give the lamp a kick (or let the
music do it) and the highlights slide across the relief.

![A synthetic relief card rendered as chased copper: a dome, a ring, a raised block with a shadow off its lower edge, a comb of fine lines the punch has flattened, and a rough patch, under a lamp hung up and to the left whose pool of light sits on the sheet](docs/hero.png)

<sub>One frame, rendered by `rptest`, the offline harness, rather than captured from
Resolume: the defaults, on the harness's moving relief card, a quarter of a second after a
kick.</sub>

<!-- downloads:start -->

## Download

**[v0.1.1](https://github.com/stoatworks-labs/repousse/releases/tag/v0.1.1)** — prebuilt for macOS and Windows. Pick your platform:

<details>
<summary><b>macOS</b> — Universal (Apple Silicon + Intel)</summary>

| Build | Download | Size |
| --- | --- | --- |
| Universal (Apple Silicon + Intel) · .dmg disk image | [`repousse-0.1.1-macos-universal.dmg`](https://github.com/stoatworks-labs/repousse/releases/download/v0.1.1/repousse-0.1.1-macos-universal.dmg) | 210 KB |
| Universal (Apple Silicon + Intel) · .zip archive | [`repousse-macos-universal.zip`](https://github.com/stoatworks-labs/repousse/releases/latest/download/repousse-macos-universal.zip) | 172 KB |

</details>

<details>
<summary><b>Windows</b> — x64</summary>

| Build | Download | Size |
| --- | --- | --- |
| x64 · .exe installer | [`repousse-0.1.1-windows-x86_64-setup.exe`](https://github.com/stoatworks-labs/repousse/releases/download/v0.1.1/repousse-0.1.1-windows-x86_64-setup.exe) | 220 KB |
| x64 · .zip archive | [`repousse-windows-x86_64.zip`](https://github.com/stoatworks-labs/repousse/releases/latest/download/repousse-windows-x86_64.zip) | 111 KB |

</details>

All builds, checksums and release notes: [github.com/stoatworks-labs/repousse/releases](https://github.com/stoatworks-labs/repousse/releases).

macOS builds are signed and notarised and open normally. The Windows builds are unsigned, so SmartScreen warns once.

<!-- downloads:end -->

[![Repousse — the picture hammered into metal, lit by a swinging lamp, for Resolume](docs/video-thumb.png)](https://www.youtube.com/watch?v=qEwOv_7uCkI)

*[Watch it](https://www.youtube.com/watch?v=qEwOv_7uCkI) (55 seconds): the sheet at the
defaults with the lamp kicked into a swing, the punch at 4, 16 and 1 px, the lamp lowered
into raking light and Depth doubled, the five metals, Roughness tightening the sheen and
Patina darkening the recesses, a painted sheet on a 2 m cord, Show Height and Mix back to the
clip. It's all the plugin's own output. An FFGL plugin doesn't have a window to film, so the
footage comes from this repo's own offline harness (`rptest --pipe`, driven by a cue sheet)
rather than a screen recording, and the clips are Resolume's bundled demo media, flattened
onto black before the plugin. (That take is v0.1.0's, and the one line v0.1.1 changed is the
very alpha that the flattening removed.)*

## The one idea

Repoussé is a sheet of metal worked from behind with punches. Two physical facts make the
look, and both are in the model rather than bolted on as a filter:

1. **The punch sets the finest detail.** A sheet can only be pushed as sharply as the tool
   that's pushing it. The brightness is read as height, then opened and closed by the
   punch's profile. Detail narrower than the punch isn't blurred away, because it never gets
   formed in the first place.
2. **Metal is lit, not shaded.** There's a point lamp at an actual position with
   inverse-square falloff, a microfacet highlight (GGX, height-correlated Smith, Schlick
   Fresnel) with the reflectance of copper, brass, silver, gold or steel computed from
   published refractive indices (`tools/f0.py`), a small diffuse term for the patina, and
   self-shadowing by a march over the same height field.

The lamp hangs on a cord. It's a damped pendulum with the period its length gives it, and an
onset in the audio (or the Kick button) gives it a push. That's the only way the audio gets
in.

## What falls out

None of these is painted in by hand:

- **Raking light.** Lower the lamp and every ridge throws a long shadow, and the relief
  reads far deeper than its sixteen pixels.
- **Highlights slide across the relief as the lamp swings**, on the mirror points the
  microfacet model puts them at, and the pool of light under the lamp moves with it.
- **Worn metal.** Roughness spreads the highlight into a sheen; Patina darkens the
  recesses, because the recesses are where the horizon is high.
- **Punch size is style.** A big punch gives soft chased work; a fine one gives crisp
  engraving. A ridge narrower than the punch is lowered to d²/2R, whatever its height.
- **The swing is the music's.** A hard hit swings the lamp further and, as a real
  pendulum does, a little slower; a run of hits swings it round in a rosette.

### The honest limit

The relief is the picture's brightness. A bright shirt is a bump whether or not it's in
front of anything, and a dark frame is a flat sheet with a lamp on it. The punch is a
rounded tip on a square shank rather than a ball on a round one: on ridges and edges it's
the sphere to within the profile error stated in `AGENTS.md`, and on an isolated dot it's a
little squarer. And the lamp has never met Resolume's FFT. Nobody's measured what its 64 bins
carry, so the detector listens to the lowest eight of them and assumes nothing about their
law.

## Controls

| Group | |
| --- | --- |
| **Sheet** | Depth (the height of a white pixel, 0–64 px), Invert, Punch Radius (0–16 px), Smooth (σ 0–3 px, against 8-bit terraces), Metal (Copper, Brass, Silver, Gold, Steel), Roughness, Patina, Colour (Metal: the metal's own colour; Clip: the clip as a painted sheet). |
| **Lamp** | Lamp X, Lamp Y (fractions of the frame), Lamp Height (0–2 frame heights), Intensity (0–2; 1 is a white sheet directly under the lamp), Ambient, Shadows. |
| **Pendulum** | Cord Length (0.05–2 m; 1 frame height is 1 m, so the period is 0.45–2.8 s), Damping (ζ; Q = 1/2ζ), Swing (how hard a kick pushes), Kick (a button), Audio (the FFT input). |
| **Output** | Mix (over the clip), Show Height (the worked relief as grey, for setting the punch). |

With no audio routed the lamp hangs still. The onset detector is primed on the first
frame and after every jump in the clock, so triggering a clip with the music already
playing doesn't kick the lamp.

From v0.1.2 each beat kicks the lamp once. Resolume draws every frame more than once (for
the preview, the output and the thumbnails), and a falling hit used to kick the lamp
again on a later draw of the same frame.

## Presets in Resolume's preset menu

From v0.1.2, Resolume's own preset menu (the dropdown at the top of the effect's panel)
has six presets for SW Repousse. Repousse has no Preset control, so all six are
Arena-only:

- **Raking Brass**: brass under a low lamp from the far left, so the relief rakes long
  shadows.
- **Silver Coin**: shallow silver under a fine punch, lit from above.
- **Old Gold**: deep, broad gold under a big punch, heavily patinated.
- **Painted Tin**: Colour on Clip, so the clip paints the sheet (Metal has no effect
  there), with brighter ambient.
- **Long Cord Steel**: steel on a 2 m cord (a 2.8 s period), light damping (Q 25) and a
  smaller swing.
- **Debossed Copper**: copper with Invert on, so the picture is pressed in rather than
  raised.

`presets/arena.json` has the exact names and values; the
[user guide](docs/USER-GUIDE.md) says what each control does. Every preset sets the
Pendulum group's Cord Length, Damping and Swing too, and those only show once the lamp
is kicked.

There's nothing to install: the first time Arena or Avenue loads Repousse, it writes
them into `Documents/Resolume Arena/Presets/Video Effects/SW Repousse/` (Avenue's own
folders in Avenue) before Resolume reads that folder. Loaded anywhere but Resolume, it
writes nothing. No preset touches Kick (a button), the Audio routing, Mix, Show Height
(a diagnostic view) or Arena's Opacity. Repousse only replaces a preset it wrote and you
haven't changed: edit one and yours stays, delete one and it stays gone. Delete the
`SW Repousse` folder to get them all back, or set `STOATWORKS_ARENA_PRESETS=off` to stop
it writing anything.

## Status

**v0.1.2, and still early days.** v0.1.0 and v0.1.1 came out on 24 September 2026; v0.1.1
makes the sheet opaque, where v0.1.0 kept the clip's alpha and cut the sheet to a
transparent clip's silhouette. v0.1.2 adds the presets above, and:

- **One kick a beat.** With music routed, the lamp could be kicked extra times, because
  Resolume draws every frame more than once. Each beat now kicks once, however many
  times the frame is drawn.
- **A steady start.** The lamp's swing in the first frames no longer depends on how many
  previews and outputs are open, and locking on to Resolume's clock no longer throws the
  lamp up to half a second ahead or drops a beat that lands on that frame.
- **Quick to add.** Adding the effect no longer runs a shell command (about 3 ms; it now
  takes microseconds), and the log works with an apostrophe in its path, where before no
  log at all was written.
- **Resolume's drawing state given back.** The effect hands back Resolume's OpenGL state
  exactly as it found it, and a host that leaves blending on no longer darkens its
  half-transparent output.

On an opaque clip the picture is unchanged: every physics check below gives the same
numbers as v0.1.1's.

**macOS, v0.1.2 in Resolume Arena 7.29**: Resolume has only driven it through its REST
API. It loads, and every one of the six presets is listed under SW Repousse and recalls
exactly the values `presets/arena.json` asks for, read back through the API. Each was
drawn there as a still on a test picture; none was watched moving, so the swing, and the
fixes above, are proven by the harness, not in Resolume.

### Measured offline, on macOS

`tools/verify.sh` passes on this Mac (M4 Max, macOS 26.4.1 for v0.1.2; 26.4 for v0.1.1)
against a fresh universal Release build, running every rendered check at two rasters,
320×180 and 1280×720. Here's what it shows:

| check | result |
| --- | --- |
| `--lambert` | five planes (flat, three slopes, one through Smooth at σ 2 px) under five lamps each read `Intensity (Lref/r)² n·l kd F0` at every pixel and channel — worst error 1.8e-7 against a derived tolerance of 4.6e-6 |
| `--specular` | on a 64 px hemisphere the highlight's brightest pixel is **exactly** the pixel holding the half-vector point (three whole-pixel cases); three fractional cases land within 0.36–0.50 px against the lattice's half pixel plus a derived 0.083 px shift |
| `--fresnel` | copper, brass, silver, gold and steel, at α 0.5 and 0.25, reflect their tabulated F0 per channel to 5e-8 (tolerance 32 ulps) |
| `--shadow` | four steps (8–32 px) under four lamps (32°–80°) cast shadows whose end is `h (xe − Lx) / (Lz − h)` on three rows, within one march step and half a pixel: worst 0.30 of 0.60 px at 1280×720, 2.03 of 2.06 px at 320×180 |
| `--punch` | eleven ridges and eleven squares, 1–15 px wide, come out **exactly** `min(H, d²/2R)` tall under the punch and exactly H beyond it; three grooves match the stated 1-D open-close in double, all to 0.0e+00 |
| `--pendulum` | the lamp's position read from the picture over 360 frames: three full cycles within **3.9e-5** of 2π√(L/g) × (1 + θ²/16 + 11θ⁴/3072 + …) / √(1−ζ²) at θ₀ = 0.65 rad (a 2.7% correction); the log decrement within 1.2e-3 of 2πζ/√(1−ζ²) = 0.3146 (Q 10); y never moves |
| `--prime` | loud audio from frame 0 leaves the lamp at rest to 0.0000 px over 60 frames; a step at frame 30 kicks once, on that frame; a 5 s scrub back re-primes |
| `--resize` | a resize mid-run with the punch, patina and shadows on matches a fresh instance in every one of 4,157,044 values on this GPU (within 4 ulp on Apple's software renderer, which is not itself repeatable at the last bit); a swinging lamp follows an unresized run through it exactly |
| `--repeats` | from v0.1.2: 120 frames of the moving card with its bass hits and two presses of Kick, each frame drawn three times at one host time, against the same drawn once, under the harness's seconds and under Resolume's milliseconds through the unit vote: the lamp **0** px apart, the same 5 kicks, and the last frame equal **bit for bit**, at both rasters and on Apple's software renderer too. v0.1.1: the lamp 52.6 px apart, 11 kicks against 5, and 170,151 of 230,400 values different at 320×180 (210 px and 2,756,079 of 3,686,400 at 1280×720) |
| `--glstate` | from v0.1.2: a default host and a dirty one (textures on four units, another unit active, its own program, vertex array and buffer, blending and scissor on), the punch, patina and Mix 0.5 over a half-transparent clip: after every draw **0** items of the host's state changed, and the dirty host gets the default host's picture, at both rasters and on Apple's software renderer too. v0.1.1 left 1 item changed on the default host (the clear colour) and 17 on the dirty one, with a different picture |
| constructor | from v0.1.2, in a process of its own: the first constructor takes **12–18 µs** (bound 1 ms) and touches no disk in the harness (inside Resolume the first one also installs the bundled presets); InitGL makes the log folder, through a path with an apostrophe and a space in it. v0.1.1: 3,136 µs, a shell syntax error, and no log at all |
| offline | nine control mappings and the metal table against this README; the paraboloid–sphere bound in closed form; the detector's priming, one kick per hit and its release, and from v0.1.2 the same kicks on the same instants with every instant called once, twice or three times (v0.1.1: 3, 3 and 9 kick frames); the pendulum model's period (3.4e-5) and decay; a six-day millisecond clock swings the lamp as a fresh one does (6e-11 m); from v0.1.2 the hand-over from the plugin's own clock to the host's is one ordinary frame on three hosts, within 3.9e-16 s on a seconds host a quarter second ahead (v0.1.1: 0.250 s off, the lamp 0.43 m out) and with no jump and no lost kick on Resolume's milliseconds (v0.1.1: a jump, 1 kick of 2, the lamp 0.57 m out); names within 16 characters |
| `--negative` | seventeen perturbed models — no 1/r², no shadow march, the lobe on n·l, F0 grey, a flat punch, the punch 10% wide, sin θ → θ, g 3% high, ζ 15% high, an unprimed detector, stale buffers and a reset pendulum on resize, a float clock — each **fails** its check, at both rasters |
| mutation | one character of the shipped GLSL (the GGX denominator, `+ 1.0` → `+ 1.1`) was caught by `--fresnel` and `--specular`, then reverted |
| `tools/sweep.py` | all **20** controls measurably change the picture |
| shaders | all 5, as the plugin compiles them, through `glslc` |
| `--pipe` | 2.5 frames in, exactly 2 out; an unknown cue refused (2); a failed render and a closed stdout (`head -c 1`) each exit 1 |
| the bundle | universal (`x86_64 arm64`), exports `plugMain`, carries `RP01`, ad-hoc signs; `oxbow` reports `SW Repousse` / `RP01` / `effect` and renders 120 frames through `plugMain` |
| Arena presets | from v0.1.2: the preset XML compiled in is what `presets/arena.json` says (the preset kit's `build . --check`) |

Render cost at the defaults for v0.1.2, best of three runs of 60 frames after a warm-up,
`glFinish` both sides, on a GPU shared with other work: **0.23 ms** at 720p,
**0.52 ms** at 1080p, **2.65 ms** at 4K (v0.1.1: 0.31, 0.51, 2.61). With the punch at
its maximum (16 px, 33 taps an axis): **0.56 ms**, **1.22 ms**, **5.47 ms**. These are
macOS figures only.

### Not established

**In Resolume on macOS it's only been driven through Arena's REST API** (above): v0.1.2
loads, and its presets list, recall exactly and draw as stills. Nobody has watched the lamp
swing in Arena, pressed Kick there or routed audio to it. Everything in the table was
compiled, rendered and measured offline against the real plugin class in a headless CGL
context, plus an `oxbow` load; the v0.1.2 fixes are proven by the harness drawing and
clocking the plugin as Resolume does, not in Resolume. How it looks on real footage was
checked on six of Resolume's bundled demo clips through `--pipe` (the defaults don't flood
dark clips; a dark frame is a flat sheet with the lamp's pool on it), not in Arena. How 21
controls read in the inspector, what Resolume's FFT bins actually carry, and how the Kick
event arrives are all untested.

On Windows, a build of v0.1.0's source (the release workflow's DLL at 844d25d) loads,
registers and renders in Resolume Arena 7.27.1 on software rendering
(win-lab, Mesa llvmpipe, no GPU, 2026-09-24), with all 27 host controls matching the
declaration, and Arena's log stays clean. That's 8 of the fleet Arena gate's 9 checks. The
ninth, controls, read Cord Length, Damping and Swing as dead, because the gate holds a still
picture and never presses Kick, and a pendulum nobody pushes hangs still whatever its cord,
damping and swing. The harness's `--pendulum` and `--resize` checks measure all three from
the picture. The Audio input was skipped, as win-lab hasn't got a sound device. Software
rendering says nothing about a GPU or about speed. v0.1.2 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 6 presets exactly; the gate passed 8 checks, and its one failure was controls that can't act on its single still picture (1 skipped).

There's no OpenFX port, and no Preset control: the six presets are only in Resolume's own
menu. There is a
[user guide](https://stoatworks-labs.com/software/repousse/guide/). The
[browser demo](https://repousse-demo.stoatworks-labs.com/) runs the plugin's own five
shaders, but its CPU half (every control's units, the Runge-Kutta pendulum and the pass
order) is a hand port to JavaScript that nothing checks except a person reading it, and no
audio reaches it, so only its Kick button swings the lamp.

## Build

Needs CMake 3.15+, a C++17 compiler, and the FFGL SDK submodule.

```bash
git clone --recursive https://github.com/stoatworks-labs/repousse
cd repousse
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
cmake --install build     # into ~/Documents/Resolume Arena/Extra Effects
```

macOS builds are universal (Apple Silicon + Intel) by default; add
`-DCMAKE_OSX_ARCHITECTURES=arm64` for a faster dev build. Windows needs GLEW via vcpkg.

## Building and testing

The offline harness renders the real plugin class headless:

```bash
./build/rptest --out /tmp/frame.png --size 1920x1080   # the moving relief card
./build/rptest --list                                  # every control, kind and default
./build/rptest --lambert --specular --fresnel          # the lamp, measured
./build/rptest --shadow --punch --pendulum             # the relief and the swing
./build/rptest --prime --resize
./build/rptest --repeats --glstate                     # three draws an instant; the host's GL state
./build/rptest --construct                             # the first constructor (runs alone)
./build/rptest --negative                              # and the checks can fail
./build/rptest --offline                               # what needs no GL (CI), --handover included
./build/rptest --bench                                 # 720p, 1080p and 4K
python3 tools/sweep.py                                 # no control is silently dead
python3 demo/tools/check_shaders.py                    # the browser demo's shaders are the plugin's
tools/verify.sh                                        # all of it, on a fresh universal build
```

`--repeat N` draws every frame N times at one host time, and `--host-clock ms` sends the
time as Resolume does (milliseconds, the unit left to the plugin's vote), so
`./build/rptest --out /tmp/frame.png --frames 90 --host-clock ms --repeat 3` is a picture
as Arena would draw it.

Every check takes `--size`; run it at 320×180 as well as the raster you care about.
Footage goes through the real shaders with `--pipe`, in the fleet's frame format:

```bash
ffmpeg -i in.mov -f rawvideo -pix_fmt rgba - \
  | ./build/rptest --pipe --size 1920x1080 --script cues.txt \
  | ffmpeg -f rawvideo -pix_fmt rgba -s 1920x1080 -r 60 -i - out.mov
```

The presets in Resolume's menu are written by hand in `presets/arena.json`.
`arena_presets.py build .`, from the fleet's preset kit
(stoatworks-backend/resolume-presets), turns that into the XML under `presets/arena/`,
which is committed and compiled into the plugin, and `tools/verify.sh` checks it is
current.

[`CLAUDE.md`](CLAUDE.md) has the full command reference, and [`AGENTS.md`](AGENTS.md) the
model and the traps.

<!-- attributions:start -->
This project is built on other people's work — see [ATTRIBUTIONS.md](ATTRIBUTIONS.md).
<!-- attributions:end -->

## Licence

MIT — see [LICENSE](LICENSE).
