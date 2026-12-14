# Hostile Scaling

A Satisfactory mod (SML 3.12.1 or a later 3.x version, game build 520140 / Satisfactory 1.2.6 or
later) that scales hostile creature **health**, **damage**, **pack size** and **respawn speed** as
you progress through milestone tiers. The multipliers and on/off options are set in the in-game Mod
Config menu.

## How it works

| System | Mechanism |
|---|---|
| Health | Hostile creatures get real scaled health: max health is set to `vanilla class default × multiplier` (current health percentage preserved), applied instantly on spawn via an `AFGCreature::BeginPlay` hook and reconciled every 10s for live creatures on tier-ups. Computing from the class default makes it idempotent — values never compound across saves. Health-display mods show the true scaled numbers. Max health is set from the creature type's default value times the health multiplier, so a health change another mod makes to an individual creature can be replaced by Hostile Scaling's value. This is what the code does. One test session with Combat Encounters logged no such replacement, but that log records only some of the session's health writes and does not rule one out. |
| Damage | Damage dealt **by** hostile creatures is multiplied. Hostile = any `AFGCreature` that is neither passive nor tamed (doggos and ambient fauna untouched), checked per instance so it works for every creature blueprint. By default only damage to players is scaled; a config toggle extends it to buildings/vehicles. |
| Damage paths | All three `UFGHealthComponent` entry points are hooked (`TakeDamage`, `TakePointDamage`, `TakeRadialDamage`) so melee, projectile/hitscan, and explosion damage are all covered. |
| Respawn wait | The subsystem divides a **hostile** spawner's recorded vanilla respawn time (whole in-game days) by the **Respawn** multiplier and rounds the result. A spawner the map marks as never-respawn is not changed. |
| Pack size | With **Scale Hostile Pack Size** on (default), the subsystem grows a **hostile** spawner's spawn list toward `round(recorded original count × Pack Size multiplier)`. When that target drops it removes trailing entries that have no live creature, never going below the recorded original count. Since v1.2.0 the **Pack Size** multiplier is separate from the **Respawn** one; through v1.1.2 one multiplier drove both. |
| Hostile only | A spawner counts as hostile when its creature class's default object is not passive — passive spawners (doggos, ambient fauna) are left at vanilla respawn time, and their pack size is returned to the size the mod recorded the first time it saw the spawner. Spawners the mod leaves alone (last bullet of the design notes below) are excepted. |
| Keep respawning | Vanilla suppresses spawners near your base and eventually stops repopulating cleared areas, so the world empties out as you build. With **Keep Hostiles Respawning Near Factories** on (default), the mod bypasses near-base suppression **on hostile spawners**, re-arms their cleared packs on their normal (already-scaled) respawn schedule, and — if such a spawner can't find a valid spot (e.g. you floored over it) — gradually widens its search radius (up to 3×) so the game has more room to place them. Passive spawners keep vanilla near-base suppression. Toggle it off for vanilla behavior everywhere. |
| Tier progression | Highest unlocked **milestone** tier is read from the schematic manager. Each multiplier = `Base + PerTier × Tier`, clamped to `[0.1, Max]`. |

Original spawner values are stored **in the savegame** (keyed by spawner path), so scaling is
always recomputed from vanilla numbers — it never compounds across sessions, and lowering the
config later actually lowers the result. Creature health and spawner changes are made only by the host or server; install the mod on the host or server and on every player's game.

### Default configuration

With defaults (`PerTier` 0.15 for health and damage, 0.10 for pack size and respawn), at tier 9 the
health and damage multipliers are 2.35× and the Pack Size and Respawn multipliers are both 1.9×.
**Scale Hostile Pack Size** and **Keep Hostiles Respawning Near Factories** are on by default;
**Troubleshooting: Detailed Spawner Log** (a debugging aid that writes per-spawner detail to the
game log) is off. Config file is written to `<game>/FactoryGame/Configs/HostileScaling.cfg`; the same
values are editable in-game under **Main Menu → Mods → Hostile Scaling** (SML's Mod Config UI).

## Building the mod

This is C++ source for the SML starter project. You cannot build it standalone — it compiles
inside the SatisfactoryModLoader project. One-time environment setup (full guide:
https://docs.ficsit.app/satisfactory-modding/latest/Development/BeginnersGuide/dependencies):

1. Install **Visual Studio 2022** with "Game development with C++" workload.
2. Install the **Unreal Engine — CSS** custom engine build (linked from the modding docs;
   requires linking your GitHub account to Epic).
3. Install **Wwise** (version specified in the docs) into the engine.
4. Clone the starter project: `git clone https://github.com/satisfactorymodding/SatisfactoryModLoader.git`

Then:

5. Copy this whole `HostileScaling` folder into `<SatisfactoryModLoader>/Mods/HostileScaling`.
6. Right-click `FactoryGame.uproject` → **Generate Visual Studio project files**.
7. Build the `FactoryGame Editor` target (Development Editor / Win64), then open the project
   in the editor.
8. Open **Alpakit** (toolbar), find `HostileScaling`, set your game path
   (`C:\Program Files (x86)\Steam\steamapps\common\Satisfactory`) and click **Alpakit!**
   to build + install directly into your game's `FactoryGame/Mods` folder.
9. Build the `Shipping` client target when you want a distributable `.zip` for ficsit.app.

## Header verification status

All game/SML symbols used by this mod were verified against the actual starter project
headers (SatisfactoryModLoader `master`, July 2026): `UFGHealthComponent::TakeDamage`
signature, `mMaxHealth`/`mCurrentHealth`, `AFGEnemy`, `AFGCreatureSpawner::mSpawnData`/
`mRespawnTimeIndays` (int32), `FSpawnData` fields, `GetPurchasedSchematicsOfTypes`,
`UFGSchematic::GetType`/`GetTechTier`, SML config classes (`FText` display strings),
module registration properties, and `IFGSaveInterface` signatures. Added in v1.1.0:
`AFGCreatureSpawner::TraceForNearbyBase`/`mCachedIsNearBase`/`mSpawnRadius`,
`AFGTimeOfDaySubsystem::GetPassedDays`, and `AFGWaterVolume::EncompassesPoint`.

Runtime-verified: `TakeDamage` is virtual, so its hook uses `SUBSCRIBE_UOBJECT_METHOD`
(plain `SUBSCRIBE_METHOD` asserts at startup with "Attempt to hook virtual function
override without providing object instance for implementation resolution"). By contrast
`TraceForNearbyBase` is non-virtual, so its re-pin hook correctly uses the plain
`SUBSCRIBE_METHOD_AFTER`. In-game testing confirmed the engine re-runs `TraceForNearbyBase`
roughly every 30 seconds per active spawner, which is why the re-pin hook is required in
addition to the periodic sweep.

`Config/AccessTransformers.ini` grants the subsystem friend access to `UFGHealthComponent`
and `AFGCreatureSpawner`; invalid entries show up as errors in the build log.

## Design notes / known behavior

- While the mod is enabled, a sweep every 10 seconds re-reads the tier and the settings and
  recomputes live hostile creatures' health, the damage multiplier, respawn waits and pack-size
  targets. A pack above its new target loses only trailing entries that have no live creature.
- Spawn-count growth reuses existing spawn locations, so packs get denser rather than wider.
- **Keep Hostiles Respawning Near Factories** changes only spawner values the game itself uses
  (the near-base flag, killed-creature bookkeeping and the search radius); turning it off hands
  the near-base check back to the game and resets the search radius it widened on the spawners
  currently loaded around you.
- Spawners flagged **never-respawn** in the map data (rare) stay never-respawn. Through v1.0.3
  a spawn-scaling bug clamped these to a 0-day respawn, making them respawn daily; v1.1.0
  restores their intended behavior (see the changelog).
- Versions up to v1.1.0 scaled **every** spawner, passive ones included. Since v1.1.1 the mod
  scales hostile spawners only (since v1.2.0 with the exception in the last bullet of this list)
  and, on saves made by v1.1.0 or earlier, walks passive spawners back:
  creature-less extra pack slots are removed until the pack is back at the size recorded when the
  spawner was first seen (never below it, and never on a spawner whose recorded size is 0), and the
  near-base flag is handed back to the game to recompute. With **Enable Hostile Scaling** off
  this walk-back does not run, so that residue is left as-is until it is turned back on.
- The mod never edits creature assets. Removing it does not undo everything: spawn lists it grew are stored in the save and can keep their extra entries,
  creatures saved with scaled health can keep that health, and its own records in the save are no longer used.
- Other mods' spawners (since v1.2.0): a spawner is left alone when its class chain, below the
  game's `AFGCreatureSpawner`, holds a native (C++) class that is not on the mod's built-in
  allowance list. Left alone means no spawn-list growth or trimming, no respawn-time write, no
  near-base pin, no slot re-arm, no radius widening or restore, and no use of the mod's saved
  records for that spawner. Blueprint children of the game class are scaled as before. The
  allowance list holds one class, PrimalFauna's nest spawner (`/Script/PrimalFauna.PFANestSpawner`),
  which stays scaled. Health and damage scaling are per creature and still apply to hostile
  creatures of a left-alone spawner. Checked in game, on a test build of this code, for three kinds only: Combat Encounters
  spawners (left alone), `BP_CreatureSpawner_C` and PrimalFauna nests (both still scaled). For any
  other mod this is the rule in the code, not a tested result. Spawn lists that v1.1.2 or earlier
  already changed in a save are not repaired.

The respawn-keeper technique — resetting a spawner's cleared-kill bookkeeping so vanilla
repopulates it naturally — was inspired by **Blood Moon** by Chris Cavalluzzi as prior art.
No code was copied; HostileScaling's implementation is independent.
