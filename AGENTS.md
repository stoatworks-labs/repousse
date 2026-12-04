# repousse — orientation for another LLM (or a newcomer)

**What it is:** an FFGL 2.1 effect for Resolume Arena/Avenue that hammers the
picture into a metal sheet and lights it with a lamp on a swinging cord. C++17 +
GLSL 4.10, CMake, universal macOS `.bundle` and a Windows `.dll`. MIT, home
`github.com/stoatworks-labs/repousse`, released at v0.1.0 and v0.1.1 on 2026-09-24 with a user guide,
a browser demo and a project video. Built 2026-09-24 as tranche four of the
Resolume plugin ideas; the idea was Allan's own pick.

**v0.1.2**, the next release (its code done 2026-11-29), adds six Arena-native
presets (*Arena-native presets*, below) and the fixes under "Resolume's habits, found
for v0.1.2" in the traps: one kick a beat however many times a frame is drawn, the
fleet's repeat guard and a seamless hand-over in the clock, the host's GL state given
back, and a constructor that runs no shell. On macOS Resolume has only driven it
through its REST API (the presets).
v0.1.2 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 6 presets exactly; the gate passed 8 checks, and its one failure was controls that can't act on its single still picture (1 skipped).

`CLAUDE.md` is the command reference — build, install, verify. This file is the
*why*: read it before touching the punch, the lamp's law, the shadow march or the
pendulum.

---

## The one idea

Repoussé is a sheet of metal worked from behind with punches. Two physical facts make
the look, and both belong in the model rather than in a filter:

1. **The punch sets the finest detail.** A sheet can be pushed only as sharply as the
   tool that pushes it, so the relief's curvature is bounded by the punch's tip. The
   height field built from luma is opened and closed by the punch's profile, and
   detail narrower than the punch is never formed. It is not blurred away.
2. **Metal is lit, not shaded.** A point lamp at a real position with inverse-square
   falloff, a GGX microfacet highlight with the tabulated F0 of a real metal, a
   small diffuse term for the patina, and self-shadowing by a march over the same
   height field.

The lamp hangs on a cord: a damped large-angle pendulum with the period its length
gives it. An onset in the audio, or the Kick button, adds angular velocity. That is
the only audio coupling.

### The model, written down

**Height.** `h = Depth · luma`, Rec. 709 luma clamped to 0..1, `Invert` takes
`1 − luma`. Depth is in **pixels of height**, so the relief is a thing done to the
picture's pixels: the same clip at 4K is hammered finer, not deeper. Then, if
`Smooth` > 0, a separable Gaussian of σ = 3p px (radius ⌈3σ⌉ ≤ 9, weights normalised
in double so a plane stays a plane). That pass is not detail control — the punch is —
it is the answer to 8-bit footage (see the traps).

**The punch.** The spec says a spherical profile. The sphere is not separable, and a
2-D disc footprint costs O(πR²) per pass per pixel — with four passes at R = 10 that
is 1,268 taps a pixel, tens of milliseconds at 1080p. So the punch is **the
paraboloid osculating the sphere at its tip**, `b(k) = −k²/2R`, which IS exactly
separable (`b(u,v) = b(u) + b(v)`), has the sphere's tip curvature `1/R` — the
physical claim — and is truncated at `|k| ≤ ⌊R⌋` per axis: a rounded tip on a shank
of half-width R. Beyond R the shank meets the sheet, so a slot wider than the punch
lets the whole tool in and a ridge wider than the punch keeps its full height, which
is what the spec's ridge claim says.

Against the sphere `s(r) = √(R² − r²) − R`, the tip's error is, in closed form,

    p(r) − s(r) = r⁴ / ( 2R ( R + √(R² − r²) )² )        0 ≤ r ≤ R

which is `r⁴/8R³` near the tip, **0.9% of R at r = R/2**, and R/2 at the rim
(`rptest --profile` verifies the identity to 1.7e-16 R). Off the axes the separable
support is the square `|u|,|v| ≤ R` rather than the disc: on a ridge, an edge or a
scratch (anything constant along one axis) the punch is exactly the 1-D profile; on an
isolated dot it is a little squarer than a ball. That is the honest deviation, and it
buys eight cheap 1-D passes.

The opening (erode then dilate) is the punch from behind; the closing (dilate then
erode) is the chasing tool from the front. Erosion is `min_k h(p+k) + k²/2R`,
dilation `max_k h(p+k) − k²/2R`, each in x then y. The closed form the harness
predicts from: a ridge or square of width w has `d = ⌈w/2⌉` from its middle to the
nearest outside pixel, and comes out `min(H, d²/2R)` tall if `d ≤ ⌊R⌋`, else `H`.
The closing does not move a peak (an upturned paraboloid touching a downturned one
touches it at the apex only).

**The lamp.** Position in pixels: `(Lamp X · W, Lamp Y · H, Lamp Height · H)` plus
the pendulum's displacement. One frame height is one metre — that single scale ties
the pendulum's period (seconds, from metres and g) to the distance the lamp is seen
to swing. Irradiance `E = Intensity (Lref / r)²`, `Lref` the lamp's nominal height,
so **a white Lambertian sheet directly under the lamp reads Intensity** whatever the
raster; the pendulum's rise changes r, not the reference.

**The BRDF.** Viewer straight down, `v = (0,0,1)`. Diffuse `E · n·l · kd · albedo`
(the `1/π` folded into the lamp's normalisation, with the specular scaled by π to
match); GGX `D = α²/π(n·h²(α²−1)+1)²`, height-correlated Smith
`V = 1/2(n·l √(n·v²(1−α²)+α²) + n·v √(n·l²(1−α²)+α²))`, Schlick
`F = F0 + (1−F0)(1−v·h)⁵` written out as a product (no `pow`). Metal mode: F0 the
metal's, albedo the metal's F0 with `kd = 0.2` (the patina's share); Clip mode:
F0 = 0.04, albedo the clip, `kd = 1`. At normal incidence the whole specular is
`E F0 / 4α²`, which is what `--fresnel` reads. Ambient `Ambient · albedo`. Patina
multiplies the diffuse and the ambient by `mix(1, AO, Patina)` and never the
highlight: polished high points still gleam.

**Visibility.** From `P = (pixel centre, h)` march toward the lamp in 32 equal steps
over the span where the ray is still below Depth (`fD = (Depth − h)/(Lz − h)` of the
way), reading the sheet **between texels** (bilinear) with a bias of 0.01 px of
height. The normal reads texels exactly (`texelFetch`); the march reads the surface
between them. Both are the model.

**Occlusion.** Eight directions, radii 2, 5, 9, 14 px, the maximum tangent of the
horizon per direction, `AO = 1 − mean(sin horizon)`.

**The pendulum.** Two planar pendulums, x and y, each
`θ'' = −(g/L) sin θ − 2ζω₀θ'`, classical Runge-Kutta at a fixed 1/480 s substep in
double, the elapsed time clamped to 0.5 s. A kick adds `Swing · strength` rad/s along
a direction that steps round the golden angle per kick, so a run of hits swings a
rosette and the same music swings the same way on every machine. The picture sees
`L sin θ` per axis and a rise `L(2 − cos θx − cos θy)`.

**Onsets.** The mean of √bin over the lowest 8 of the 64 bins, a 0.1 s baseline,
flux = the rise above it, strength = min(1, 4·flux). A kick is the *arrival* of a
hit: the frame on which the flux is still rising, above 0.15, and above what is left
of the last kick's 0.3 s envelope; its size is how far above. A held note kicks
once. **Primed** on the first frame and after every clock jump.

---

## Shape of the code

    source/Controls.*       0..1 host parameters to units; the metal table; the
                            perturb bits
    source/Audio.*          OnsetDetector, CPU only; from v0.1.2 a call whose time
                            has not moved past the last one's changes nothing and
                            returns 0
    source/Pendulum.*       the lamp on its cord, CPU only
    source/Clock.*          the host's clock, unit voted, kept in double (contour's);
                            from v0.1.2 the fleet's repeat guard (kRepeatSeconds
                            0.0005, kMaxRepeats 8) and a hand-over, on the frame
                            the unit is settled, that steps by its own wall time
                            and takes the host's reading as the new origin;
                            SetWallForTest paces the vote's wall clock
    source/Shaders.cpp      the five stages: height, blur, morph, shade (+ vertex)
    source/PassBuffer.*     FFGLFBO with the leak fixed (tinsel's)
    source/GLState.h        HostGLState (v0.1.2): the host's GL state saved on the
                            way into ProcessOpenGL and put back on every way out;
                            blend, depth, scissor, cull and the unpack buffer off
                            for the passes
    source/Repousse.*       the plugin: parameters, buffers, the passes
    source/Diag.*           a log file, for the shader that will not compile; the
                            folder is made by mkdir(2) at the first InitGL (inside
                            Arena or Avenue the preset installer's one line can
                            open it first), never by the constructor's own code
    source/ArenaPresets.*   the fleet kit's preset installer, vendored (v0.1.2)
    cmake/ArenaPresets.cmake  arena_presets_embed(), vendored: compiles in
                            presets/arena/**.xml under the ledger key RP01
    presets/arena.json      the six Arena presets, written by hand
    presets/arena/          their XML, built by the kit, committed
    presets/arena-schema.json  Arena's own control list, harvested from Arena 7.29
    tools/rptest/           the offline harness: ten rendered checks, seven offline,
                            --construct (alone), seventeen negative controls,
                            --pipe, --bench; --repeat N and --host-clock ms for
                            any session
    tools/sweep.py          no control is silently dead
    tools/check-shaders.sh  the exact GLSL through glslc (CI's only look at it)
    tools/verify.sh         all of it, on a fresh universal build
    demo/                   the browser demo: plugin.js holds the five shader
                            strings verbatim and a hand PORT of the CPU half
                            (Controls, Pendulum, the blur weights, the pass
                            order); tools/check_shaders.py keeps the shaders
                            identical; vendor/ is the shared kit (never edit it)

Twelve passes at the defaults: height, two blur axes, eight morphology axes, shade.
Nothing on the GPU outlives a frame; the pendulum and the detector are the only state,
on the CPU, and a resize leaves them alone. Both advance on host time, never on calls:
a repeat draw of an instant changes neither.

---

## The traps

Ordered by how much time they cost, all hit here on 2026-09-24.

**`InitGL` cleared a pending Kick, and `--pendulum` measured a lamp at rest for a
while without saying so.** The harness pressed Kick before `begin()` (InitGL), InitGL
zeroed `kickPending`, no swing happened, and the check reported "0 full cycles". Worse,
the swinging half of `--resize` compared two motionless lamps and passed with a
difference of exactly zero. InitGL no longer touches `kickPending` (a press before the
first frame is a press), and every harness press now comes after `begin()`, as an
operator's does. Lesson: a check that passes with 0.00e+00 on a *dynamic* claim
deserves a second look.

**The flat sheet under the lamp is a second, correct highlight.** On a flat sheet
`n = l = v` directly beneath the lamp, so the GGX lobe peaks there too. `--specular`
searched the whole frame for the brightest pixel; at 320×180 the dome's highlight won,
at 1280×720 a lamp placed in frame heights sat 864 px up and the ground's highlight
won by 514 px. The check now blacks out everything off the dome before searching, and
places the lamp in **pixels** so the geometry is identical at every raster.

**A wider raster made two Lambert planes not fit under Depth, and a `continue`
skipped them silently.** Four planes at 320×180, two at 1280×720, both "0 failed".
The planes are now defined by their rise across the frame as a fraction of Depth, so
all five exist at every raster, and a plane that does not fit is a FAIL.

**The unbounded paraboloid is a bullet, not a ball.** The first design used the
paraboloid without truncation, with the taps chosen so truncation was exact against
the height range. Working the ridge law through showed a tall ridge 9 px wide under a
4 px punch coming out 3 px tall: the paraboloid keeps constraining beyond R, a ball on
a shaft does not. Truncating at `|k| ≤ ⌊R⌋` gives the sphere's threshold exactly and
makes each pass cheaper (⌊R⌋ taps, not ⌈√(2RD)⌉).

**8-bit footage is terraces under a raking lamp.** A one-code step in a gentle
gradient is a 0.06 px riser, and a lamp at 45° lights every riser: the card's dome
came out as concentric rings. Contour hit the same thing. `Smooth` (σ 1 px by
default) exists for this and nothing else; the spec's control list did not have it.

**The pool under the lamp clips.** At normal incidence the specular is `E F0/4α²`;
at α 0.35 that is 1.9 for copper at Intensity 1. Defaults moved to α 0.5 and Intensity
0.9 (peak 0.86). Real footage is mostly dark, so on a dark clip the sheet IS a flat
copper sheet with a pool of light on it; the operator has Intensity and Roughness.

**The kick lands on the frame the hit arrives.** The onset is detected, the kick
applied, and then the frame's dt integrated, so the lamp has already moved 4.5 px on
the frame of a 3 rad/s kick at 180 rows. `--prime` first expected rest on that frame.
It is the intended latency; the check now expects rest the frame before.

**Apple's software renderer is not repeatable at the last bit, and CI's macOS runner is
that renderer.** The first CI run failed `--resize` with 14,881 of 261,664 values differing
between a resized instance and a fresh one; locally, `RPTEST_RENDERER=software` (wipe's
switch, now in rptest) reproduced 14,881, then 94, then 0. Two *fresh* instances of the same
frame differ on that renderer by one ulp on a few dozen values (1.49e-8 at 0.104), so the
plugin was never the cause: "every value equal" is a claim only a repeatable renderer can
meet. The check now allows 4 ulp + 2⁻²⁴ and reports the bit-exact count beside it (0 on this
GPU), and verify.sh runs it on the software renderer too. Lesson, the fleet's again: run
CI's exact command on CI's renderer before tagging.

**Inherited from the fleet, and all still true here:** `ScopedFBOBinding` does not
restore the viewport; every `ffglex::Scoped*` clears to 0 on exit, so every `Ensure()`
happens before anything binds (and from v0.1.2 `HostGLState` puts the host's bindings
back after); `FFGLFBO::Release()` leaks the colour texture; a
ranged parameter cannot have a ranged default; `SetTextParameter` must be overridden
for the About block; the core is an OBJECT library; `FFGLScopedFBOBinding.h` is not in
the umbrella header; Resolume's clock overflows a float; `layout`, `flat`, `half` and
friends are reserved. None of them bit in the first build because contour's code
carried the answers in; the `Scoped*` reset to 0 bit the host instead, in v0.1.2
(below).

### Resolume's habits, found for v0.1.2

Each was a real defect, and each has a check that fails on v0.1.1's code (the
numbers are under *Added for v0.1.2*, below). Resolume draws every instant two or
more times (the preview, the output, the thumbnails) with SetTime repeating the same
time; the harness had only ever drawn once, at a declared clock in seconds.

**The detector kicked again on a repeat draw.** The first draw of an instant moved
the 0.1 s baseline; the second compared the flux with itself, and the "still rising"
test, `flux >= lastFlux`, **passes on equality**, so the third draw of a falling hit
kicked the lamp again. **A repeat call must return before it touches any state**:
`OnsetDetector::Update` now returns 0 on a `now` that has not moved past the last
call's, before the baseline, the envelope or `lastFlux`. `--detector`'s sixth case
calls each of 120 instants once, twice and three times: 3, 3 and 9 kick frames and
8 instants differing on v0.1.1, 3/3/3 and 0 now.

**Repeats moved the clock before the unit was voted.** Until the vote settles,
`Clock` runs on the wall clock, which moves between the draws of one instant, so the
lamp's phase depended on how many times Arena drew each frame; and the vote's
readings moved per draw, not per instant. **The fleet's repeat guard is in
`Clock::Update`, before the vote**: a step under `kRepeatSeconds` (0.0005; in raw
units until the unit is known, where a repeat is exactly 0 in either) holds the clock
and the vote's last readings, for up to `kMaxRepeats` (8) in a row; more is a stopped
host clock and every call counts again. `--repeats` draws the moving card three times an instant against once.

**The hand-over was a step across the two clocks.** On the frame the unit settled,
the clock stepped by the host's reading minus the wall's last, the difference of two
unrelated origins: believed whenever it fell inside half a second (a seconds host a
quarter second ahead threw the lamp a quarter second on), otherwise a jump, which
re-primed the detector and dropped a hit landing on that frame (Arena's milliseconds
from ~1e8). **The settling frame now steps by its own wall time and takes the host's
reading as the new origin** (a jump only if that step is backwards or over 0.5 s).
`--handover` (offline) runs three hosts against a declared clock.

**The constructor ran a shell.** `diag::init()` made the log folder with
`std::system("mkdir -p '…'")`: 3,136 µs inside the host, and a quote in the path
(a `$HOME` can have one) ended the shell's quoting, a syntax error, so no folder and
no log, ever. Arena 7.29 constructs a plugin on one thread while it deinitialises
another, and deletes the SDK's prototype mid-instantiateGL behind a slow constructor.
**Never call `diag::init` from the constructor**: InitGL calls it first thing, and the
folder is made by mkdir(2) per component. The one constructor path that may touch the
disk is `installBundled` (the presets), only inside Arena or Avenue, and its logger
(`presetLog`) calls `diag::init` itself so its line isn't lost. `--construct` must time
the **process's first** `Repousse`, so it refuses to run with any other check and
verify.sh gives it a step and a process of its own.

**Every frame left the host's GL state changed.** Every `ffglex::Scoped*` resets to
0 on exit rather than restoring, so each frame left units 0 and 1 empty, unit 0
active, no program and no VAO; `PassBuffer::Clear` set its own clear colour on every
allocation frame; and **`PassBuffer::Ensure` binds on the host's active unit**, so an
allocation left nothing bound on whichever unit the host had active. `HostGLState`
(`GLState.h`) now wraps `ProcessOpenGL` only: it saves the viewport, clear colour,
blend (enable, functions, equations), the depth, cull and scissor enables, program,
VAO, array and unpack buffers, draw and read framebuffers, unpack alignment, the
active unit and the textures on units 0 and 1; turns blend, depth, scissor and cull
off, unbinds the unpack buffer and sets the unpack alignment to 4 for the passes; and
puts it all back on every return. A blend left on by a host darkened every
half-transparent pixel of the output. `--glstate` runs a default host and a dirty one.

**The new checks have no perturb bit.** `--repeats`, `--glstate`, `--construct`,
`--handover` and `--detector`'s sixth case were each run against v0.1.1's code (all
of it, and old `Audio.cpp` or old `Clock.cpp` alone against the new rest), and
failed as stated; that is their negative control, and it is not in `--negative`.
**Swapping a `.cpp` back and touching it in the same second as the last build doesn't
rebuild it**: make compares whole-second times, the old object stays, and the "old"
run is the new code. Delete the `.o` (or the build) after a swap.

---

## Would this hold on another rasteriser, at another raster?

One line per check. Every tolerance is derived, not fitted; every rendered check ran at
320×180 and 1280×720 in `verify.sh` (`--construct` once, at 320×180, in its own step).

What makes them rasteriser-proof by construction: **every coordinate is an integer**
(`gl_FragCoord` and the viewport, never an interpolated uv); **every read that decides
a normal is `texelFetch`**; **every conversion is done on the CPU in double** and
handed over as a float uniform; **the input is a float texture**, so the height the
shader sees is the float the harness wrote times Depth; and the two reads that ARE
filtered (the shadow march and the occlusion) are declared as the model of the surface
between texels, and their checks carry the filtering's consequence (the cliff top at
the last high texel's centre). What a driver can still do differently is arithmetic:
GLSL 4.10 §8.2 bounds it, and each tolerance carries its share. Deliberately not
relied on: `pow` (Schlick is a written-out product), exact cancellation, `mix(a,b,1)`.

| check | what it measures | tolerance and where it comes from | raster dependence |
| --- | --- | --- | --- |
| `--lambert` | every pixel and channel of five planes under five lamps against `I (Lref/r)² n·l kd F0` | 3 float roundings per height sample (the picture's value, the luma dot, ×Depth) → 3 ulp(h_max) per gradient component through a two-pixel central difference; `\|∂n/∂g\| ≤ 1` → `3√2 ulp(h_max)` in n·l, times `I kd`; plus 64 × 2⁻²⁴ for normalize, dot, r, the division and the products. The Smooth plane excludes the kernel's 7-px reach off the clamped border | planes are a fraction of Depth across the frame, so slopes in px/px shrink at wider rasters and h_max is the same; measured 1.8e-7 against 4.6e-6 at both |
| `--specular` whole | the brightest dome pixel against the pixel holding the half-vector point | **exact pixel**. The product's peak is displaced from the half-vector point by the smooth factors by at most `a²G/4` rad (the GGX log-slope is `4θ/a²` near the axis; `G ≤ 4` rad⁻¹ for a lamp ≥ 45° up and ≥ 2R away, from `n·l`, `1/r²`, Smith and a negligible Fresnel), i.e. `a²·4R/3` px on a sphere of radius R with the lamp ≥ 2R away: **0.083 px at a = 1/32**; plus ~3e-3 px for the central difference against the analytic normal | none: the dome is 64 px and the lamp is placed in pixels at both rasters; the check asserts the geometry it assumes |
| `--specular` fractional | the same, the point off pixel centres | the lattice's half pixel plus the 0.083 px shift; measured 0.36, 0.50, 0.50 px | none |
| `--fresnel` | the pixel under the lamp on a flat black sheet, diffuse off, against `I F0/4α²` | 32 × 2⁻²⁴ × max(1, scale): the lamp lands within 1e-4 px of the pixel centre (a float parameter), so every cosine is 1 to under an ulp; what is left is π, the division and the products. Measured 5e-8 | none |
| `--shadow` | the run of exactly-zero pixels from the step on three rows against `xe + h(xe − Lx)/(Lz − h)` | **one march step + half a pixel**: the march samples the ray at 32 points over `fD·\|d_xy\|`, so the boundary is placed within `fD \|d_xy\| / 32` at the boundary pixel; the boundary is read from the pixel lattice, ±0.5. Zero is exact (no ambient; visibility multiplies both direct terms) | the lamp's height is in frame heights, so its elevation rises with H (36°→74°) and the step shrinks: worst 2.03 of 2.06 px at 320×180, 0.30 of 0.60 at 1280×720 |
| `--punch` | the peak of the worked ridge/square via Show Height against `min(H, d²/2R)` or H; a groove's floor against the stated 1-D open-close in double | 8 ulp(Depth)/Depth: k² exact, 1/2R exact at R = 4, one rounding per candidate per pass, eight passes. Measured **0.0e+00** | none: features are in pixels |
| `--pendulum` period | same-direction zero crossings of the lamp's x read from the picture against `T₀ S(θ̄)/√(1−ζ²)`, θ̄ the cycle's mean amplitude | 3e-4: a crossing time is off by the position's error (a parabola through a smooth even peak on a float readback, under 1e-3 px) over the velocity at the crossing (~250 px/s at 180 rows), plus the interpolation's cubic term (~1e-5 s); the series' next term is 2e-5 θ⁸; the decay across a cycle at ζ 0.01 moves the mean-amplitude period ~1e-5. Measured 3.9e-5 | the swing scales with H (57 px at 180) so the position term shrinks at wider rasters; measured alike |
| `--pendulum` decay | the log decrement between same-sign peaks against `2πζ/√(1−ζ²)` | `ζθ₀²/4` for the nonlinear pendulum's departure from exponential decay (an O(θ²) effect; the coefficient is a bound, not a derivation) + 2e-3 (a sampled peak is low by up to (ωΔt)²/8 = 6e-4 of itself, twice, in a log). Measured 6.1e-4 / 1.2e-3 | none beyond the above |
| `--prime` | the lamp's x over 60 frames of loud audio, a step, a scrub | 0.01 px on a lamp a kick moves by tens of pixels; the kick count exactly | none |
| `--resize` | the frame after a resize against a fresh instance; the swinging lamp's x/W against an unresized run | **every value equal on an accelerated renderer** (measured 0 of 4,157,044); on Apple's software renderer, which is not repeatable at the last bit itself (two FRESH instances of one frame differ on 5–44 values by one ulp, 1.49e-8 at 0.104, measured six times), 4 ulp + 2⁻²⁴; one pixel of either raster for the swing (measured 0: the same radians, the same fraction) | resizes to 1.5W+1 × 0.75H+1 at any raster |
| `--repeats` (v0.1.2) | 120 frames of the moving card with its spectrum (a bass hit every half second) and Kick pressed on frames 0 and 70, every frame drawn three times at one host time against once; under the harness's declared seconds and under Arena's clock (`--host-clock ms`: ms from 1e8, the unit voted, the wall clock 2 ms on per repeat draw) | **exact**: the lamp after every frame, no move between draws of one instant, the kick count, the last frame's float readback bit for bit. A repeat that moved anything moves it by far more than a float's last bit. Bit-exact on Apple's software renderer too (by hand; verify.sh's software step runs `--resize` only) | its own `--size`; the guard is on host time, not pixels |
| `--glstate` (v0.1.2) | a default host (FFGL's bindings plus a clear colour and pack/unpack alignments) and a dirty one (textures on units 0–3, unit 2 active, a program, a VAO, an array buffer, blend and scissor on), the punch, patina and Mix 0.5 over the card with its lower half at alpha ½, three frames, the first allocating every buffer | **exact**: every item as the host set it after every draw, no GL error, and the dirty host's float picture equal to the default host's. Bit-exact on Apple's software renderer too (by hand) | the picture is compared at the raster given; restoring state is API, not raster |
| `--construct` (v0.1.2) | the process's first `Repousse` constructor, timed; `REPOUSSE_LOG_DIR` pointed under a folder named `it's logs` | under 1 ms (a shell's fork and exec costs milliseconds, the parameter table microseconds), the folder still absent after the constructor and holding the log after InitGL. Measured 12–18 µs | none; needs a GL context for InitGL, and runs alone |
| `--controls` | nine mappings at 21 points, the metal table, the constants, the defaults | 1e-12 relative (two statements of one definition in double); the table exact | none (no GL) |
| `--profile` | the paraboloid against the sphere | the closed form to 1e-12 R; < 1% R to R/2; R/2 at the rim | none (no GL) |
| `--detector` | priming, one kick per hit, the second hit's size, the release τ, a jump, dt = 0; from v0.1.2 a train of 120 instants (a hit every half second decaying in 0.08 s) with each instant called once, twice and three times | exact where exact (kick 1.0, none while held), τ to 1e-9 from two frames' envelope ratio, the second kick to 1e-9; the repeated trains' kicks equal the single train's on every instant, exactly | none (no GL) |
| `--model` | the pendulum's own trace, at 0.5 m and 1 m | 1e-4 on the period, 1.5e-3 on the decrement (no picture in the way); a 200-second run of one-second frames stays finite | none (no GL) |
| `--clock` | a six-day millisecond clock against a fresh seconds one driving detector + pendulum over 3,000 frames | 1e-6 m: a double at 1.02e6 s resolves 1.2e-10 s; a float resolves 0.0625 s and a 1/60 s frame reads as 0 or 0.0625. Measured 6e-11 | none (no GL) |
| `--handover` (v0.1.2) | the clock, the detector and the pendulum through the vote and the hand-over on three hosts (seconds 0.25 s ahead of the wall, Arena's ms from 1e8, seconds 0.1 s behind), the wall stepping exactly 1/60 s, against the same rig on a clock declared from the start; a kick at frame 0, bass hits on the hand-over frame and frame 40, 120 frames | every step 1/60 s to 1e-9 s, no jump, the declared clock's kicks, the declared clock's lamp to 1e-9 m. Measured 3.9e-16 s on the seconds hosts, 1.1e-11 s and 7e-12 m on Arena's | none (no GL); in `--offline`, so in CI |

What might still differ on another rasteriser: a driver whose bilinear filter is not
the bilinear the spec describes would move the cliff top the shadow is cast from by a
fraction of a texel — within the half-pixel already allowed; and a driver whose `sin`
differs (the occlusion's eight directions) is not on any check's path. A software
context is a different compiler for the same GLSL; `check-shaders.sh` covers syntax on
the GL-less runner and the rendered checks run with `--allow-no-gl` so a runner without
a context skips loudly.

### The negative controls

`rptest --negative` runs twelve against rendered checks and `--offline` five against
the model; `--perturb BITS` runs any check verbosely against one. Each perturbs the
*plugin's* model — a bit in `repousse::perturb`, zero in the shipped plugin — never
the harness's expectation. Two further bits, `kNoSpecular` and `kNoDiffuse`, are not
perturbations but isolations: `--lambert` runs with the specular off and `--specular`
and `--fresnel` with the diffuse off, so one term can be measured on its own.

| perturbation | what fails, measured at 320×180 |
| --- | --- |
| the 1/r² dropped (the spec's) | `--lambert`: every plane, errors of order 1 where r ≠ Lref |
| the GGX lobe evaluated on n·l instead of n·h | `--specular`: the peak moves to the point whose normal points AT the lamp, ~half the lamp's zenith angle away (tens of pixels) |
| every F0 replaced by 0.5 | `--fresnel`: every metal reads 0.5 |
| no shadow march (the spec's) | `--shadow`: the shadow run is 0 px on every row |
| a flat punch (b = 0) | `--punch`: every ridge narrower than the punch vanishes to 0 instead of d²/2R |
| the punch radius 10% wide | `--punch`: d²/2R off by 10% (2.8e-3 of Depth at d = 1) and the 9 px ridge now under the punch |
| sin θ → θ | `--pendulum`, `--model`: periods 2.7% short of the large-angle prediction |
| g 3% high | `--pendulum`, `--model`: periods 1.5% short |
| ζ 15% high | `--pendulum` (decay), `--model`: the decrement 0.36 against 0.31 |
| onset detector unprimed | `--prime`, `--detector`: a kick on frame 0 from a constant spectrum, and after the scrub |
| the old height buffers kept on resize | `--resize`: the frame after differs in most values |
| the pendulum reset on resize | `--resize`: the lamp snaps to rest and leaves the unresized run |
| the clock kept in float | `--clock`: the two lamps part company by centimetres |

Read what each failed on, not only that it did: the list above is from `--perturb`
runs, and every one fails for the reason it was built for.

The v0.1.2 checks (`--repeats`, `--glstate`, `--construct`, `--handover` and
`--detector`'s repeat case) add no bit: v0.1.1's own code is their failing case,
measured under *Added for v0.1.2* below, and `--negative` does not run it.

### The mutation

One character of the shipped GLSL, on a clean committed tree (3fbdec1): in the shade
pass, `float dd = ndh * ndh * ( a2 - 1.0 ) + 1.0;` → `+ 1.1` — the GGX denominator's
constant. Caught at both rasters by `--fresnel` (all ten cases: every F0 read back at
about half, 0.487 for copper's 0.955 as the table then stood) and by `--specular` (two of six cases: the
broadened lobe let the smooth factors move the peak one pixel, past the whole-pixel
exactness and the fractional half-pixel bound). `--lambert` and `--shadow` passed,
correctly: the first runs with the specular off, the second measures a shadow.
Reverted with `git checkout source/Shaders.cpp`; the tree was clean before and after.

---

## Decisions taken without asking

- **The punch is a paraboloid tip on a square shank**, not a sphere on a round one.
  Reasoned above; the profile error is in closed form and `--profile` checks it.
- **Smooth was added** to the Sheet group, σ = 3p px, default σ 1 px. Not in the
  spec's control list; there for 8-bit terraces. Every physics check runs it at 0
  except the one Lambert plane that proves it leaves a plane a plane.
- **Units.** Depth and Punch Radius in pixels; Lamp X/Y fractions; Lamp Height and
  the cord in frame heights = metres; Swing in rad/s. All mappings linear or a clamp:
  Depth 64p, Punch 16p, Smooth 3p, α = max(1/64, p), Lamp Height max(0.02, 2p),
  Intensity 2p, Cord max(0.05, 2p), ζ = max(0.005, p), Swing 3p.
- **Intensity is normalised at the lamp's nominal height**: 1 is a white sheet under
  the lamp, at any raster.
- **Shadows is a strength (0..1)**, not a switch, and multiplies the diffuse and the
  specular; the ambient is unshadowed. Patina darkens diffuse and ambient only.
- **Metal mode** loses the clip's colour entirely (that is what a metal sheet does);
  the sheet is opaque: a clip's transparent parts are flat sheet (luma 0), and only Mix
  brings the clip's alpha back (v0.1.0 kept the clip's alpha, a sheet with holes, which cut
  the sheet to the silhouette of Resolume's own alpha demo clips; v0.1.1 changed it). **Clip
  mode** is a painted sheet: dielectric F0 0.04, the clip as albedo.
- **The metal table is computed, not quoted.** `tools/f0.py` derives each F0 from
  published complex refractive indices — Johnson & Christy 1972 for copper, silver and
  gold, Johnson & Christy 1974 for iron (the plugin's steel), Querry 1985 for 70/30
  brass (C260) — as tabulated in the refractiveindex.info database (CC0), integrated
  against the CIE 1931 2° observer under D65 and taken to linear sRGB; the data is
  committed under `tools/f0-data/` so the run is offline and reproducible. Gold's red
  comes out 1.038 (outside the sRGB gamut) and is clamped to 1. The first build quoted
  the widely reproduced *Real-Time Rendering* 4th ed. Table 9.2 from memory; the
  computed brass agrees with it to three decimals, copper and gold are within 0.03,
  silver and iron differ more (0.06 in blue for silver, 0.08 for iron), which is the
  choice of n,k dataset, not an error in either. `f0.py --check` runs in verify.sh.
- **The detector listens to bins 0–7 of 64** (regauss's Bass band) and assumes nothing
  about their law. There is no band control; the spec had none.
- **Kick direction** steps round the golden angle per kick, the first along +x.
- **Kicks land on the frame the hit arrives**, and the frame's dt is integrated after
  them.
- **Defaults:** Depth 16 px, Punch 4 px, Smooth σ 1 px, Copper, α 0.5, Patina 0.6,
  Metal colour; lamp at (0.3, 0.75) half a frame up, Intensity 0.9, Ambient 0.12,
  Shadows 1; cord 0.5 m (1.42 s), ζ 0.05 (Q 10), Swing 1.2 rad/s. Checked on six of
  Resolume's bundled demo clips through `--pipe`: dark clips are a flat sheet with a
  pool of light and the relief where the picture is. None flooded.
- **No OpenFX, no Preset control.** v0.1.2 adds six Arena-native presets in
  Resolume's own menu, written by hand in `presets/arena.json` (see *Arena-native
  presets*). The browser demo's
  pendulum, control units and pass order are a hand port nothing checks; see *The
  browser demo*.
- **`HostGLState` wraps `ProcessOpenGL` only** (v0.1.2) and saves units 0 and 1, the
  two the shade pass binds. InitGL and DeInitGL are not wrapped, and `--glstate`
  checks draws only.
- `StoatworksAbout.h` and `ATTRIBUTIONS.md` are generated by the backend's `sync-about.py`
  and `sync-attributions.py`; the user guide is `docs/USER-GUIDE.md`, rendered to the site
  and `docs/USER-GUIDE.pdf` by the website's `build_guides.py`.

---

## What is genuinely verified, and what is assumed

**Verified, by measurement, on this machine (M4 Max, macOS 26.4, 2026-09-24):**

Everything in the table above but the v0.1.2 rows, at 320×180 and 1280×720; the seventeen negative
controls; the mutation; all 20 controls live (`tools/sweep.py`); five shaders through
glslc; the `--pipe` contract including `head -c 1` giving exit 1; a universal bundle
(`x86_64 arm64`) exporting `plugMain` and carrying `RP01`; `oxbow probe` reporting
`SW Repousse` / `RP01` / `effect` and `oxbow selftest` rendering 120 frames through
`plugMain`. Render cost at the defaults, best of three runs of 60 frames after a
warm-up, `glFinish` both sides, on a GPU shared with seven other builds:

| | ms/frame | % of a 60 fps frame | Punch 16 px |
| --- | --- | --- | --- |
| 1280×720 | 0.31 | 1.8% | 0.55 |
| 1920×1080 | 0.51 | 3.1% | 1.21 |
| 3840×2160 | 2.61 | 15.7% | 5.38 |

**Added for v0.1.2 (2026-11-29, same machine, macOS 26.4.1):**

`tools/verify.sh` green against a fresh universal build, its oxbow step and its
"Arena presets" step included. Each line is v0.1.1's code against v0.1.2's, on the
same check:

- **`--detector`**, each instant called once, twice and three times: 3, 3 and 9 kick
  frames, 8 of 120 instants differing → 3, 3 and 3, none differing.
- **`--repeats`**, the harness's seconds at 320×180: the lamp 52.6 px apart, 5 kicks
  against 11, 170,151 of 230,400 values different → 0 px, 5 and 5, 0. Arena's ms
  clock: 52.4 px, and 0.43 px between the draws of one instant → 0 and 0. At
  1280×720: 210 px, 2,756,079 of 3,686,400 values → 0.
- **`--handover`**, a seconds host 0.25 s ahead: a step off by 0.250 s and the lamp
  0.43 m off → 3.9e-16 s. Arena's ms host: 1 jump, kicks 1 against 2, the lamp 0.57 m
  off → no jump, 2 and 2, the lamp within 7e-12 m.
- **`--glstate`**: 1 item changed on the default host and 17 on the dirty one, with a
  different picture → 0 and 0, the same picture.
- **`--construct`**: 3,136 µs, a shell syntax error, no log → 12–18 µs, the log made
  by InitGL through a path with a quote in it.
- `--repeats` and `--glstate` are bit-exact on Apple's software renderer too.
- Every physics check (lambert, specular, fresnel, shadow, punch, pendulum, prime,
  resize) gives the same numbers as v0.1.1's, at both rasters; the seventeen
  negative controls all fail their check; all 20 controls live.
- **Arena presets:** the compiled-in XML is what `presets/arena.json` says.
- **In Arena 7.29 on macOS**, through its REST API: the plugin loaded, all six presets
  are listed and each recalls exactly (`arena_presets.py check`), and each was drawn
  there as a still on a test picture (`arena_presets.py shots`). None was checked
  moving, and the lamp was never kicked there.

Render cost, same method:

| | ms/frame | % of a 60 fps frame | Punch 16 px |
| --- | --- | --- | --- |
| 1280×720 | 0.23 | 1.4% | 0.56 |
| 1920×1080 | 0.52 | 3.1% | 1.22 |
| 3840×2160 | 2.65 | 15.9% | 5.47 |

**Assumed, or not done:**

- **In Resolume on macOS, only driven through REST.** v0.1.2's presets were
  checked in Arena 7.29 (above); the one kick a beat, the repeat guard, the hand-over,
  `HostGLState` and the quiet constructor are proven by the harness drawing and
  clocking the plugin as Arena does, not watched in Arena. How the 21 controls read
  in the inspector, how the Kick event arrives, whether the Pendulum group's five
  make sense next to each other — untested.
- **No audio has ever reached it.** The detector has only met the harness's synthetic
  spectra. Whether Resolume's bins carry the level the 0.15 threshold and the ×4 gain
  assume is the first thing to check in a host.
- **The F0 table is only as good as its n,k data.** Johnson & Christy's films and
  Querry's alloy are one measurement each; other datasets in the same database give
  silver 0.95–0.98 and copper 0.93–0.96 in red. The plugin's numbers are those
  datasets' numbers, computed as `tools/f0.py` states, not a measurement of any sheet.
- **Windows:** On Windows it has: a build of v0.1.0's source (the release workflow's DLL at 844d25d) loads, registers and renders in Resolume Arena 7.27.1 on software rendering (win-lab, Mesa llvmpipe, no GPU, 2026-09-24), with all 27 host controls matching the declaration, and Arena's log stays clean: 8 of the fleet Arena gate's 9 checks. The ninth, controls, read Cord Length, Damping and Swing dead, because the gate holds a still picture and never presses Kick, and a pendulum nobody pushes hangs still whatever its cord, damping and swing; the harness's `--pendulum` and `--resize` checks measure all three from the picture. The Audio input was skipped: win-lab has no sound device. Software rendering says nothing about a GPU or about speed. v0.1.2 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 6 presets exactly; the gate passed 8 checks, and its one failure was controls that can't act on its single still picture (1 skipped).
- **Footage has only been seen through `--pipe`** (the project video, on Resolume's bundled
  demo clips): a dark clip is a flat sheet with the lamp's pool, and a painted sheet (Colour:
  Clip) is as dark as its clip — the first take put the dancers-on-black clip through Clip
  mode and got a black sheet with a highlight too faint to see. Nothing in a host has shown
  footage.
- **The nonlinear decay bound `ζθ₀²/4`** is asserted as a bound on an O(θ²) effect,
  not derived; the decay check keeps θ₀ at 0.13 rad so it is 4e-4 of the decrement
  either way.
- **The specular shift bound's G ≤ 4 rad⁻¹** is an estimate of four log-derivatives
  under the geometry the check asserts, not a proof.
- Everything here comes from one M4 Max, never from CI — hosted macOS runners have no
  GPU, so `rptest`'s GL measurements cannot run there. The CI job compiles, runs
  `--offline`, and tries the rendered checks with `--allow-no-gl`. `ci.yml` names
  its rendered checks one by one, so `--repeats`, `--glstate` and `--construct` are
  not in CI; `--handover` is, through `--offline`.

---

## Open questions

- Should the punch be a true ball (a 2-D disc-footprint pass at small R, falling back
  to the separable tip beyond)? The only visible difference is on isolated dots.
- Is `Smooth` before the punch the right order? After it, it would soften the punch's
  own edges, which the model says are the tool's.
- The shadow march is 32 steps whatever the span; a long raking shadow at 4K spans
  hundreds of pixels and the boundary is placed to a few. A step length in pixels
  with a cap would be finer near the lamp and no worse far from it.
- Two planar pendulums are not a spherical pendulum; a kick off-axis while swinging
  precesses differently. Nobody will see it, but it is not the real thing.
- A band control for the detector, and a `Bin Law` option as needle has, once
  somebody measures Resolume's bins.
- Should `HostGLState` wrap InitGL and DeInitGL as well, as standards' does? Nothing
  measures what those two leave behind.
- **Stale code comments, found for v0.1.2 and left alone** (docs-only pass; fix them
  with the next code change): `Diag.h` speaks of "three passes" and of buffers for
  "the ground, and the two halves of the generalising blur", copied from another
  plugin (here: five shaders, twelve passes, the height buffer and two ping-pong
  buffers); `PassBuffer.h` says every buffer here is Nearest (and that "the ground is
  recomputed"), while `Repousse.cpp` allocates all three Linear, as the shadow march
  and the occlusion need; `rptest --offline`'s closing banner lists the rendered
  checks it skipped without `--repeats` and `--glstate`; and `demo/plugin.js` still
  says "The plugin ships no factory presets".

---

## The browser demo

`demo/` is the page at **repousse-demo.stoatworks-labs.com**, a static-assets Worker
deployed from `wrangler.toml` with `cf-run npx wrangler deploy` and by
`.github/workflows/deploy.yml` on every push to main (no build step; what is
committed is what is served). `demo/vendor/` is the shared kit from
`stoatworks-backend/resolume-demo/` and is not edited here. The host is a Worker
**route** plus a proxied `AAAA 100::` DNS record, not a custom domain: the zone
hit Cloudflare's 100-custom-domain limit on 2026-09-24. Delete that record and
the page goes dark while deploys stay green.

The page runs the plugin's five shaders, copied across unedited with their own
`#version 410 core` line (the kit's `port()` swaps it for ES 3.00 and adds the
precision qualifiers, nothing else): `demo/tools/check_shaders.py` compares the
five literals with `source/Shaders.cpp` character for character and
`tools/verify.sh` fails if one drifts. The literals were spliced in by a script
that replaces each `const NAME = \`…\`;` body from the C++ (tabs preserved);
after a shader change, do that again rather than paste by hand. The height buffers
are `R32F` with linear sampling, as the plugin's, so the page needs
`EXT_color_buffer_float` and `OES_texture_float_linear` and refuses to start
without either rather than render a plausible wrong sheet.

**What is a port**, and therefore checked by nobody but a reader: `Controls.cpp`
function for function (every 0..1 to pixels, frame heights, metres and rad/s, the
metal F0 table, `MorphTaps`), `Pendulum.cpp` (two planar large-angle pendulums,
classical RK4 at a fixed 1/480 s substep, the elapsed time clamped to 0.5 s, kicks
round the golden angle from +x), `Repousse::uploadWeights`, and the pass order of
`Repousse::ProcessOpenGL` (height; blur x, y; the opening then the closing, each
x then y; the lit sheet to the host framebuffer with the viewport mapped onto the
height buffer). JavaScript numbers are doubles, as the plugin's integrator is.
Change any of those and change `demo/plugin.js` by hand to match.

What the page does differently, all of it said on the page:

- **No audio.** The `Audio` FFT input is not shown and `Audio.cpp`'s onset detector
  is not ported: a browser has no host handing it bins. Only Kick swings the lamp.
- **Kick is a button under the canvas**, not an inspector row: the kit has no
  control for an `FF_TYPE_EVENT`. A press sets `kickPending` and the next rendered
  frame delivers it, as `SetFloatParameter` does; while paused, the kick is taken
  and the lamp moves when time next advances. In `?embed=1` there is no button, so
  the lamp hangs still.
- **The clock is the kit's**, declared seconds; `Clock.cpp`'s unit vote never runs.
  Restart sends it to 0, which reads as a jump and integrates no time, and does not
  reset the pendulum (the plugin does not either).
- **v0.1.2's clock changes are not ported.** `Clock.cpp`'s repeat guard and its
  hand-over are not in `demo/plugin.js`: the page declares seconds and draws each
  frame once, so neither can arise there. Nor are the Arena presets (they are
  Resolume's menu, not a control); the page keeps its own.
- The `Perturb` hooks are held at 0. The About block is absent, as on every page
  in the suite.

Decided without asking, for the page: the synthetic scene leads the clip list and
the geometry card is second (bold shapes are what the sheet shows best); the presets
are the page's own (the plugin has no Preset control; its six Arena presets live in
Resolume's menu), expressed entirely in its parameters;
and a line under the canvas reports where the ported pendulum put the lamp, its
angles, the kick count and the period its cord gives it.

Verified 2026-09-24 in Chrome on an M4 Max (ANGLE Metal): no console errors,
Metal → Silver changes the picture, Kick swings the lamp, and the live page at
the route answers by content. Never seen on a GPU other than this one.

---

## Arena-native presets (v0.1.2)

Six presets in Resolume's own preset menu, written by the fleet kit
(`~/Projects/infrastructure/stoatworks-backend/resolume-presets/`): Raking Brass
(brass, the lamp low at the far left: (0.08, 0.55), 0.36 frame heights up), Silver Coin
(silver, Depth 9.6 px, a 2 px punch, the lamp a frame height up), Old Gold (gold,
Depth 32 px, an 8 px punch, Patina 0.9), Painted Tin (Colour = Clip, so Metal is
inert; Ambient 0.25), Long Cord Steel (steel, a 2 m cord: 2.8 s, ζ 0.02 = Q 25, Swing
0.9 rad/s) and Debossed Copper (Invert on, Depth 22.4 px). Every one sets all eight of
the Sheet group, all six of the Lamp group and the Pendulum group's Cord Length,
Damping and Swing; five keep the default pendulum. Ledger keyed `RP01`.

- **There is no Preset control, so every preset is Arena-only and
  `presets/arena.json` is written by hand.** Edit it, then run
  `python3 ~/Projects/infrastructure/stoatworks-backend/resolume-presets/arena_presets.py build <worktree>`,
  which writes `presets/arena/**.xml`. `cmake/ArenaPresets.cmake`
  (`arena_presets_embed(repousse_core … RP01)`) compiles that in, so commit both:
  the build needs nothing but CMake. verify.sh's "Arena presets" step runs the
  kit's `build . --check` and fails if the XML is stale; it is skipped loudly
  when the kit is missing (`ARENA_PRESETS_KIT` overrides the path).
- **Values are the host's 0..1**, as Arena stores them (Depth 0.3 is 19.2 px); choices
  are written by option NAME ("Brass", "Clip"), looked up in
  `presets/arena-schema.json`'s stored values, never by position.
- **`keep` (no preset touches them):** Audio (the routing), Mix, Show Height (a
  diagnostic view) and Arena's Opacity. Kick is a button, and the kit never carries
  a button, an event or text (the About block), so it is not in `keep` and is never
  set either; the harvested schema doesn't list it.
- **Cord Length, Damping and Swing only show once the lamp is kicked.** A still of a
  preset says nothing about them (the Windows gate's lesson, above); `shots` draws
  stills, so the pendulum values were checked only by `check`'s read-back.
- **Against a running Arena:** `arena_presets.py harvest <worktree>` re-reads the
  control list into `presets/arena-schema.json` (redo it when a control changes);
  `check` and `shots` need Arena restarted on the new build, because it reads the
  preset folder once, at startup.
- **The install:** the constructor calls `installBundled` once per process, only
  inside Arena or Avenue. It replaces only a preset it wrote and the user hasn't
  edited, and never deletes one, so a renamed or dropped preset stays on users'
  disks: keep the names stable. `STOATWORKS_ARENA_PRESETS=off` stops it.
  `source/ArenaPresets.{h,cpp}` and `cmake/ArenaPresets.cmake` are vendored by the
  kit's `sync.sh`: fix the master, never here.
- Names are file names: Arena drops commas from a listed name, and the kit's `build`
  refuses one.
- In Arena 7.29 on macOS all six were listed, recalled exactly and drawn as stills,
  never watched moving.

---

## Siblings

The CMake shape, `Info.plist.in`, `Diag`, `Clock`, `PassBuffer`, the harness's session,
`--pipe`, `--offline`, the perturb bits, `check-shaders.sh`, `sweep.py` and `verify.sh`
come from **contour** (by way of standards, tinsel, rebate and pitch); the audio
declaration from **regauss**; the oscillator's shape from **gaffer**'s Rattle. The
`--pipe` frame format and the `--script` cue file are identical across the fleet on
purpose, so one build script can film any of them. From v0.1.2 the clock's repeat
guard and `HostGLState` are the fleet's (standards has both), and the preset
installer is the fleet kit's.
