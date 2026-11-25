#ifndef PERF_H
#define PERF_H

/**
 * Optional performance tunables for stabilizing the game's intended 20 FPS
 * (a graphics task every `R_UPDATE_RATE` = 3 VI fields, i.e. a ~50 ms budget).
 *
 * These knobs only reduce purely cosmetic work: weather particles and
 * soft-sprite lighting. They do not change gameplay logic, actor behavior,
 * timers or collision, so game speed and progression are unaffected.
 *
 * Set any value to 0 to keep the original vanilla behavior for that item.
 */

/**
 * Maximum number of raindrops drawn per frame.
 *
 * Vanilla draws `precipitation[PRECIP_RAIN_CUR]` drops, up to 30. Every drop
 * costs a full matrix build (translate + two rotations + scale, all soft-float
 * on the N64) plus a display list. Heavy rain is one of the most common causes
 * of framerate dips in Hyrule Field and around Lake Hylia.
 */
#define PERF_MAX_RAIN_DROPS 24

/**
 * Maximum number of ground raindrop ripple rings drawn per frame.
 *
 * Vanilla ties this to the raindrop count. The rings are almost entirely
 * covered by the ground and contribute little to the effect at high density.
 */
#define PERF_MAX_RAIN_RINGS 16

/**
 * Maximum number of snowflakes simulated and drawn per frame.
 *
 * Vanilla uses up to 64. Each flake does per-frame sine/cosine math and a full
 * matrix build, making dense snow unnecessarily expensive.
 */
#define PERF_MAX_SNOWFLAKES 40

/**
 * Skip setting up and drawing the soft-sprite effect lights when no soft
 * sprites are alive. This saves an allocation plus a light setup/display list
 * on every frame that has no active effects (which is most of them).
 * 1 = enabled, 0 = vanilla behavior.
 */
#define PERF_SKIP_IDLE_EFFECT_LIGHTS 1

/**
 * Skip building a display list for small actors that are entirely behind the
 * camera plane.
 *
 * OoT only culls actors by their culling volume; an actor standing behind the
 * camera is still fully "drawn", with all of its matrix setup and display list
 * emission, and is then clipped away by the RSP. This is pure wasted work in
 * crowded areas (Castle Town, Hyrule Field, boss arenas).
 *
 * Only actors that are at least PERF_ACTOR_BEHIND_CAMERA_MARGIN world units
 * behind the camera plane are skipped, and only for small actor categories
 * (NPCs, enemies, props, item actions, misc, explosives). Large or important
 * actors (background geometry, bosses, doors, chests, the player) and actors
 * that opt out of draw culling are never skipped, so nothing visible pops.
 *
 * 1 = enabled, 0 = vanilla behavior.
 */
#define PERF_CULL_ACTORS_BEHIND_CAMERA 1

/**
 * Distance (in world units) behind the camera plane before an actor is
 * considered fully off-screen. Larger is safer but culls less.
 */
#define PERF_ACTOR_BEHIND_CAMERA_MARGIN 200.0f

/**
 * Number of soft-sprite effect slots.
 *
 * Vanilla allocates 85. A smaller table frees arena memory and caps the
 * worst-case number of simultaneously simulated and drawn particles, which
 * helps effect-heavy fights. Effects are already evicted by priority when the
 * table is full, so this only changes how many can coexist.
 * 0 = vanilla (85).
 */
#define PERF_EFFECT_SS_TABLE_SIZE 64

/**
 * Development profiling overlay.
 *
 * Set to 1 (preferably with `make PROFILING=1 ...`) to draw the SpeedMeter
 * frame-time bars in the top-left corner. Each bar is scaled so that 64 px is
 * one 60 Hz VI field, so the game's 20 FPS frame budget (`R_UPDATE_RATE` = 3)
 * is 192 px. A frame that pushes a bar past that has missed the 20 FPS target.
 *
 *   red     = audio update on the main thread
 *   yellow  = gfx task sent -> next task ready (minus audio update)
 *   blue    = RSP audio time
 *   pink    = RSP graphics time
 *   green   = RDP time
 *   magenta = total graph update period
 */
#ifndef PERF_SHOW_SPEED_METER
#define PERF_SHOW_SPEED_METER 0
#endif

#endif
