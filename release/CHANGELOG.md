# Changelog — Hostile Scaling

All notable changes to this mod. Follows semantic versioning; the `.uplugin`
integer `Version` stays `1` (SemVer major) across all 1.x releases — only
`VersionName`/`SemVersion` change.

## v1.2.0

**Changed — pack size and respawn speed are now separate settings.** Through v1.1.2 the three **Respawn + Packs** rows set one
multiplier that drove a hostile spawner's respawn wait and, while the pack-size option was on, its pack size too.

- Those three rows are now the **Pack Size** rows. They set pack size only, apply only while **Scale Hostile Pack Size** is on
  (the default), and keep the values saved in your settings file.
- Three new **Respawn** rows set the respawn wait only, whether that option is on or off: a hostile spawner's vanilla wait is
  divided by the Respawn multiplier and rounded to whole in-game days.
- Both groups have the old rows' defaults: 1.0 at tier 0, +0.10 per unlocked milestone tier, cap 4.0.

**Upgrading.** The first time the game starts with v1.2.0, if your settings file has no Respawn values yet, the mod copies your
three saved Respawn + Packs values into the Respawn rows and saves the file, so respawn speed starts where it was. It never
overwrites a Respawn value already in the file. Check once: right after the upgrade the three **Respawn** rows should show the
same numbers as the three **Pack Size** rows; if they do not, set them by hand. If you go back to v1.1.2 and then return to
v1.2.0, the copy can run again and replace Respawn values you had set separately.

**Changed — every row in the config panel has a new label.** No settings-file key was renamed or removed and no default changed;
the file gains `RespawnBase`, `RespawnPerTier` and `RespawnMax`. **Enabled** is now **Enable Hostile Scaling**. After the Health:
and Damage: prefixes, **Base Multiplier**, **Added Per Tier** and **Maximum Multiplier** are now **Multiplier at Tier 0**,
**Multiplier + Per Tier** and **Multiplier Cap**; the **Respawn + Packs** rows are now **Pack Size:** with those three names.
**Damage Also Applies To Buildings** is now **Scaled Damage Also Hits Buildings**, **Also Apply Spawn Scaling to Pack Size** is
now **Scale Hostile Pack Size**, **Respawn Near Factories** is now **Keep Hostiles Respawning Near Factories**, and
**Diagnostics - Verbose Respawn Logging** is now **Troubleshooting: Detailed Spawner Log**.

**Fix — spawners made from another mod's own C++ spawner class are left alone** (GitHub issue #1, reported with the Combat
Encounters mod). Through v1.1.2 Hostile Scaling treated those like the game's spawners; in a v1.1.2 test session it removed
entries from one Combat Encounters spawner's creature list, which is what the issue reported. From v1.2.0, on a spawner whose
class is built on a C++ spawner class other than the game's own, Hostile Scaling does not grow or trim the creature list, does
not change the respawn wait, and **Keep Hostiles Respawning Near Factories** does not clear its near-base flag, re-arm its killed
creatures' slots or widen its search radius.

- Its hostile creatures still get health and damage scaling, which look at the creature, not the spawner. Max health is set from
  the creature type's default value times the health multiplier, so a health change another mod makes to an individual creature
  can be replaced by Hostile Scaling's value. This is what the code does. One test session with Combat Encounters logged no such
  replacement, but that log records only some of the session's health writes and does not rule one out.
- Spawners another mod makes from the game's own spawner class are scaled as before. PrimalFauna nests, although built on
  PrimalFauna's own C++ class, are the one built-in exception to the left-alone rule and stay scaled. There is no setting for this.
- While **Enable Hostile Scaling** is on, the host's or server's log names each left-alone spawner once per world load, when it
  first finds it loaded, in a line containing `[SpawnScale] Hands-off spawner`.

**What this fix does not do.**

- It does not undo what v1.1.2 or earlier already did to such a spawner. A creature list an earlier version changed is stored in
  the save, and v1.2.0 does not change it back; whether an encounter that was already stuck recovers was not tested.
- It is not a fix for every stalled or timed-out encounter. In one test session with a test build of this code and Combat
  Encounters installed, the log showed no list trim and no near-base change by Hostile Scaling on that mod's spawners, the player
  reported that waves completed and rewards could be collected, and Combat Encounters still logged one encounter-timeout warning
  whose cause was not looked into.
- Only Combat Encounters spawners (left alone), the game's own spawners and PrimalFauna nests (both still scaled) were checked in
  game. For other mods' spawners this is the rule in the code, not a tested result.

**Also changed.** The reporting functions for other mods now also return the three Respawn settings and separate pack-size and
respawn multipliers (the existing `spawn` multiplier now equals the pack-size one), and mark each left-alone spawner, whose
Hostile Scaling record fields are null. The log's tier line prints the two multipliers separately, and new lines record the
settings copy (`[ConfigCarryOver]`), the respawn waits applied, and how many loaded spawners are left alone.

Requirements are unchanged from v1.1.2: game build 520140 (Satisfactory 1.2.6) or later and SML 3.12.1 or a later 3.x version.

## v1.1.2

**Changed — compatibility update for Satisfactory 1.2.6.** This version requires game build 520140
(Satisfactory 1.2.6) or later and SML 3.12.1 or a later 3.x version.

- No change to how hostile creatures are scaled or kept respawning, and no setting was added,
  removed or renamed.
- **Added — two reporting functions for other mods.** Another mod can call them to read Hostile
  Scaling's current settings, multipliers and spawner state. They only read: they change no
  creature, spawner or setting. Nothing in Hostile Scaling calls them.

## v1.1.1

**Changed — scaling and the respawn keeper are now HOSTILE-only.** Through v1.1.0 the mod scaled
every creature spawner, passive ones included, so doggo and ambient-fauna packs grew and kept
respawning near your base. Health and damage scaling were always hostile-only; the spawner side now
matches.

- A spawner counts as hostile when its creature class's default object is not passive.
- Passive spawners are left at vanilla respawn time, vanilla pack size, and vanilla near-base
  suppression.
- **Migration:** on saves made by v1.1.0 or earlier, passive spawners are walked back — creature-less
  extra pack slots are removed until the pack is back at the size recorded when the mod first saw the
  spawner (never below it, never on a spawner whose recorded size is 0, and never a slot the game is
  mid-spawn on), and the near-base flag is handed back to the game to recompute.
- With the master **Enabled** switch off, nothing is reverted — that residue stays until you turn it
  back on.

**Fix — the near-base bypass is refused for passive spawners at the point that writes the flag,**
not merely skipped by the sweep, so passive wildlife keeps vanilla's near-base suppression even
while **Respawn Near Factories** is on.

**Changed — config panel clarity pass.** No setting value or saved config changes; labels and
descriptions only.

- The three spawn sliders are now labelled **Respawn + Packs**, because that one
  multiplier has always driven both.
- **Increase Spawn Counts** is now **Also Apply Spawn Scaling to Pack Size**, sitting directly under
  the sliders it gates.
- **Keep Creatures Respawning** is now **Respawn Near Factories**.
- Descriptions state the direction of the multiplier (1x = vanilla, 2x = half the vanilla wait,
  0.5x = twice the vanilla wait), and all three sliders carry a warning that large values produce
  very large packs while the pack-size toggle is on.
- **Verbose Respawn Logging** is grouped under Diagnostics and marked troubleshooting-only.

**Added — diagnostics.** The log now carries a hostile/passive/unclassified spawner census, a
per-spawner line naming any passive pack that was trimmed (with before, after, and the recorded
original), and per-sweep totals for both the passive migration and hostile pack shrinkage — so a
support log shows what the classification gate did without turning verbose logging on.

_Respawn-keeper technique inspired by **Blood Moon** by Chris Cavalluzzi as prior art; no
code was copied — this implementation is independent._

## v1.1.0

**New — Keep Creatures Respawning (on by default).** Vanilla Satisfactory stops
respawning creatures near your base and in areas you've cleared out, so the world
gradually empties as you industrialize. This feature keeps spawners active:

- Bypasses vanilla's near-base suppression, so spawners near factories and power keep working.
- Re-arms cleared-out packs on their normal respawn schedule — still governed by your
  spawn-frequency settings, so it does **not** make them respawn instantly.
- If a spawner can't find a valid spot (e.g. you've built over it), it gradually widens its
  search radius so creatures reappear on valid ground nearby.
- Server-side only and fully reversible — turn it off to restore vanilla behavior; the game
  re-suppresses near-base spawners within one re-trace cycle.

**New — Verbose Respawn Logging (off by default).** A debugging toggle that writes detailed
respawn-keeper diagnostics (re-arms, near-base pins, radius changes, water checks) to the
game log. Leave off for clean logs.

**Fix — never-respawn spawners.** A bug present since v1.0.1 clamped map-defined "never
respawn" spawners (respawn time `-1`) to `0`, making them respawn every in-game day. They now
correctly stay disabled once cleared. (Most worlds have very few or no such spawners.)

_Respawn-keeper technique inspired by **Blood Moon** by Chris Cavalluzzi as prior art; no
code was copied — this implementation is independent._

## v1.0.3

- Fixed an out-of-bounds crash in spawn-count scaling.

## v1.0.2

- Reset buttons now restore defaults instead of minimum values.

## v1.0.1

- Initial public release: tier-scaled hostile creature health, damage, and spawn frequency,
  all configurable in-game with live effect (no restart). Health scaling writes real health
  values so health-bar mods show the truth. Passive and tamed creatures are never affected.
