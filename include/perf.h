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
 *   red     = audio update (audio thread)
 *   yellow  = gfx task sent -> next task ready (minus audio update)
 *   magenta = total graph update period
 *
 * The RSP audio timing is still measured (`gRSPAudioTimeTotal`) but is not
 * drawn. RSP graphics and RDP timings are shown as bars 19 and 20.
 *
 * Every bar also has its array index drawn to its left (white digits on a black
 * backing), so the bars can be told apart even when their colours look similar.
 * The indices are:
 *
 *   0  red          audio update (audio thread)
 *   1  yellow       gfx task sent -> next task ready (minus audio update)
 *   2  magenta      total graph update period
 *   3  cyan         Play_Update
 *   4  orange       Play_Draw
 *   5  white        Actor_UpdateAll (inside cyan)
 *   6  purple       Actor_DrawAll (inside orange)
 *   7  teal         Environment_Update (inside cyan)
 *   8  lilac        actor draw loop (inside purple)
 *   9  azure        Effect_DrawAll (inside purple)
 *  10  peach        EffectSs_DrawAll (inside purple)
 *  11  periwinkle   Environment_DrawRain (inside orange)
 *  12  salmon       AudioSeq_ProcessSequences (inside red)
 *  13  mint         AudioSynth_* note synthesis / Acmd building (inside red)
 *  14  sky          audio sample/script loading + DMA waits (inside red)
 *  15  lemon        audio command processing (inside red)
 *  16  blush        note synthesis (subset of mint)
 *  17  ember        sequence script/channel processing (subset of salmon)
 *  18  lime         Audio_ProcessNotes note lifetime (subset of salmon)
 *  19 pale red     RSP graphics task
 *  20 green        RDP task
 *  21 blue         file-select update dispatch
 *  22 orange       file-select draw dispatch
 *  23 lavender     file-select window vertex generation (subset of 22)
 *  24 pink         file-select window-content vertex generation (subset of 22)
 *  25 gold         file-select window-content drawing (subset of 22)
 */
#ifndef PERF_SHOW_SPEED_METER
#define PERF_SHOW_SPEED_METER 0
#endif

/**
 * Maximum number of simultaneous audio "notes" (voices), from the vanilla 24.
 *
 * The audio thread processes the note pool every update, and each active note
 * costs a batch of RSP commands to build. Lowering this caps polyphony; music
 * that requests more notes than this will have the lowest-priority voices
 * stolen (and therefore drop out). 24 = vanilla.
 */
#define PERF_AUDIO_MAX_NOTES 16

/**
 * Number of reverb buses, from the per-scene vanilla value (usually 2).
 *
 * Each reverb bus adds a fixed batch of RSP commands (ring-buffer load/mix/
 * save and filtering) to every audio update. 0 = vanilla, 1 = single bus,
 * 2 = vanilla two buses. Dropping to 1 makes sounds assigned to the second bus
 * play dry.
 */
#define PERF_AUDIO_NUM_REVERBS 2

/**
 * Development/test harness: let a handcrafted save choose its spawn entrance.
 *
 * `Sram_OpenSave` normally ignores `save.entranceIndex` and rewrites it from
 * `playerData.savedSceneId`, so a save can only start at a dungeon entrance or
 * at Link's House / the Temple of Time. With this enabled, a save whose
 * `playerData.unk_58` starts with "OOTW" keeps the `entranceIndex` it was
 * created with instead.
 *
 * This exists so the saves produced by `tools/perf_saves` can start a test run
 * directly in Hyrule Field, the Market, a weather scene or a boss arena. Normal
 * saves never contain the marker, and the check runs once per file load, so it
 * has no effect on gameplay or on measured frame times. 0 = vanilla behavior.
 */
#define PERF_DEV_SAVE_WARP 1

#endif
