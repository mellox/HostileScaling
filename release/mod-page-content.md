# ficsit.app Mod Page Content — HostileScaling

Copy-paste material for the SMR mod page and version uploads. Full version
history lives in [CHANGELOG.md](CHANGELOG.md); the per-version block below is the
text to paste into the SMR "changelog" field when uploading a version.

---

## Name

Hostile Scaling

## Mod Reference (set at creation — do not change)

HostileScaling

(matches the plugin folder, the C++ source folder, the uplugin, and the ConfigId.)

## Short description (shown under the icon in the mod list) — max 128 chars

Hostile creatures scale with your milestone tier and keep respawning near your base. Passive wildlife is never scaled.

## Full description (Markdown)

```markdown
Hostile creatures grow tougher and hit harder as you unlock milestone tiers. Pack size and respawn speed scale with your tier too, and hostile creatures keep coming back near your factories, where the vanilla game stops them.

Lizard doggos and other creatures the game marks as passive, and tamed creatures, get no extra health and deal no extra damage. Spawners of passive creatures get no faster respawns or bigger packs.

Every multiplier is adjustable in the Mods menu.

## What it does

- **Health.** Hostile creatures get a real scaled max health, set on the creature itself: the creature type's default value times the Health multiplier.
- **Damage.** Damage that hostile creatures deal to players is multiplied. With **Scaled Damage Also Hits Buildings** on, damage they deal to anything else is multiplied too.
- **Pack size.** With **Scale Hostile Pack Size** on (the default), each hostile spawner's pack grows to its original size times the Pack Size multiplier, rounded to a whole number. A small pack may not change: a one-creature pack stays at one at any multiplier below 1.5×. A multiplier below 1× does not shrink a pack below its original size.
- **Respawn speed.** A hostile spawner's respawn wait is its vanilla wait divided by the Respawn multiplier. Waits are kept in whole in-game days and rounded, so a short wait may not change: a 1-day wait stays 1 day at any multiplier from 1× to 2×.
- **Keep Hostiles Respawning Near Factories** (on by default). The vanilla game stops respawning creatures near your base; this switch keeps **hostile** spawners near your base active. A killed creature's place in the pack is made ready to respawn again once its (scaled) respawn wait has passed. A spawner that cannot find a place to spawn widens its search radius step by step, up to three times its original size. Passive wildlife keeps vanilla behavior.
- **Tiers.** Each multiplier starts at its **Multiplier at Tier 0** value and gains its **Multiplier + Per Tier** value for each tier up to your highest unlocked milestone tier, stopping at its **Multiplier Cap**.

## Settings

Everything in the two tables below can be changed in the mod's panel in the **Mods menu** (main menu or pause menu). Most changes apply to a running game within about 10 seconds, no restart needed.

| Group | Multiplier at Tier 0 | Multiplier + Per Tier | Multiplier Cap |
|---|---|---|---|
| Health: | 1.0 | +0.15 | 5× |
| Damage: | 1.0 | +0.15 | 5× |
| Pack Size: | 1.0 | +0.10 | 4× |
| Respawn: | 1.0 | +0.10 | 4× |

In the game a row is named group, then column, for example **Health: Multiplier Cap**. The default 1.0 is vanilla at tier 0.

| Switch | Default |
|---|---|
| Enable Hostile Scaling | on |
| Scaled Damage Also Hits Buildings | off |
| Scale Hostile Pack Size | on |
| Keep Hostiles Respawning Near Factories | on |
| Troubleshooting: Detailed Spawner Log | off |

With the defaults, at tier 9 hostile creatures have 2.35× health and damage (1.0 + 0.15 × 9), and the Pack Size and Respawn multipliers are both 1.9× (1.0 + 0.10 × 9). Raise the per-tier values and the caps for a true nightmare planet.

## Before you install

- **Multiplayer:** install the mod on the host or server and on every player's game. Creature health and spawner changes are made only by the host or server.
- **Saving and loading:** scaling does not stack when you save and load. Health is recomputed from each creature type's default, and respawn wait and pack size from the values the mod recorded the first time it saw each spawner.
- **Turning the mod off** with the **Enable Hostile Scaling** switch stops the scaling within about 10 seconds but does not undo it: packs that already grew keep their extra creatures, and creatures that are already alive keep their scaled health. Damage returns to vanilla, and hostile creatures that spawn afterwards get vanilla health.
- **Keep Hostiles Respawning Near Factories** changes only spawner values the game itself uses (the near-base flag, killed-creature bookkeeping and the search radius). Turning it off hands the near-base check back to the game and resets the search radius it widened on the spawners currently loaded around you.

## Updating from an older version

- Since v1.2.0, pack size and respawn speed have separate settings. The v1.2.0 changelog has the details.
- The first time the game starts with v1.2.0, if your settings file has no Respawn values yet, the mod copies your three saved Respawn + Packs values into the Respawn rows. Check once: right after the upgrade the three **Respawn** rows should show the same numbers as the three **Pack Size** rows; if they do not, set them by hand.
- Saves made by v1.1.0 or earlier get a one-time cleanup, the one exception to the passive rule above: the mod trims passive packs back toward the size it first recorded and hands their near-base flag back to the game (see the v1.1.1 changelog).

## Other mods

- If a spawner's class is built on a C++ spawner class that is not the game's own, Hostile Scaling leaves it alone: its pack size and respawn wait are not changed, and **Keep Hostiles Respawning Near Factories** does nothing to it. Hostile creatures from such a spawner still get health and damage scaling.
- PrimalFauna nests are the one built-in exception: although built on PrimalFauna's own C++ class, they stay scaled.
- Spawners another mod makes from the game's own spawner class are scaled like the game's own spawners.
- Checked in game, on a test build of this code, with Combat Encounters (left alone) and PrimalFauna (scaled) only. For any other mod this is what the code does, not a tested result.
- Max health is set from the creature type's default value times the Health multiplier, so a health change another mod makes to an individual creature can be replaced by Hostile Scaling's value. This is what the code does. One test session with Combat Encounters logged no such replacement, but that log records only some of the health changes made in that session, so it does not rule one out.
- For modders: the mod hooks the game's general, point and radial damage functions.

## Credits

The technique behind **Keep Hostiles Respawning Near Factories** was inspired by **Blood Moon** by Chris Cavalluzzi, as prior art. No code was copied.

## Bug reports

Report issues on the mod's GitHub issues page (link on this page), or message me on the Satisfactory Modding Discord.
```

## Changelog for this version (v1.2.0) — paste into the SMR version-upload form

```
Changed: pack size and respawn speed are now separate settings. Through v1.1.2 the three Respawn + Packs rows set one
multiplier that drove a hostile spawner's respawn wait and, while the pack-size option was on, its pack size too.

- Those three rows are now the Pack Size rows. They set pack size only, apply only while Scale Hostile Pack Size is on
  (the default), and keep the values saved in your settings file.
- Three new Respawn rows set the respawn wait only, whether that option is on or off: a hostile spawner's vanilla wait is
  divided by the Respawn multiplier and rounded to whole in-game days.
- Both groups have the old rows' defaults: 1.0 at tier 0, +0.10 per unlocked milestone tier, cap 4.0.

Upgrading. The first time the game starts with v1.2.0, if your settings file has no Respawn values yet, the mod copies your
three saved Respawn + Packs values into the Respawn rows and saves the file, so respawn speed starts where it was. It never
overwrites a Respawn value already in the file. Check once: right after the upgrade the three Respawn rows should show the
same numbers as the three Pack Size rows; if they do not, set them by hand. If you go back to v1.1.2 and then return to
v1.2.0, the copy can run again and replace Respawn values you had set separately.

Changed: every row in the config panel has a new label. No settings-file key was renamed or removed and no default changed;
the file gains RespawnBase, RespawnPerTier and RespawnMax. Enabled is now Enable Hostile Scaling. After the Health:
and Damage: prefixes, Base Multiplier, Added Per Tier and Maximum Multiplier are now Multiplier at Tier 0,
Multiplier + Per Tier and Multiplier Cap; the Respawn + Packs rows are now Pack Size: with those three names.
Damage Also Applies To Buildings is now Scaled Damage Also Hits Buildings, Also Apply Spawn Scaling to Pack Size is
now Scale Hostile Pack Size, Respawn Near Factories is now Keep Hostiles Respawning Near Factories, and
Diagnostics - Verbose Respawn Logging is now Troubleshooting: Detailed Spawner Log.

Fix: spawners made from another mod's own C++ spawner class are left alone (GitHub issue #1, reported with the Combat
Encounters mod). Through v1.1.2 Hostile Scaling treated those like the game's spawners; in a v1.1.2 test session it removed
entries from one Combat Encounters spawner's creature list, which is what the issue reported. From v1.2.0, on a spawner whose
class is built on a C++ spawner class other than the game's own, Hostile Scaling does not grow or trim the creature list, does
not change the respawn wait, and Keep Hostiles Respawning Near Factories does not clear its near-base flag, re-arm its killed
creatures' slots or widen its search radius.

- Its hostile creatures still get health and damage scaling, which look at the creature, not the spawner. Max health is set from
  the creature type's default value times the health multiplier, so a health change another mod makes to an individual creature
  can be replaced by Hostile Scaling's value. This is what the code does. One test session with Combat Encounters logged no such
  replacement, but that log records only some of the session's health writes and does not rule one out.
- Spawners another mod makes from the game's own spawner class are scaled as before. PrimalFauna nests, although built on
  PrimalFauna's own C++ class, are the one built-in exception to the left-alone rule and stay scaled. There is no setting for this.
- While Enable Hostile Scaling is on, the host's or server's log names each left-alone spawner once per world load, when it
  first finds it loaded, in a line containing [SpawnScale] Hands-off spawner.

What this fix does not do.

- It does not undo what v1.1.2 or earlier already did to such a spawner. A creature list an earlier version changed is stored in
  the save, and v1.2.0 does not change it back; whether an encounter that was already stuck recovers was not tested.
- It is not a fix for every stalled or timed-out encounter. In one test session with a test build of this code and Combat
  Encounters installed, the log showed no list trim and no near-base change by Hostile Scaling on that mod's spawners, the player
  reported that waves completed and rewards could be collected, and Combat Encounters still logged 25 encounter-timeout warnings
  whose cause was not looked into.
- Only Combat Encounters spawners (left alone), the game's own spawners and PrimalFauna nests (both still scaled) were checked in
  game. For other mods' spawners this is the rule in the code, not a tested result.

Also changed. The reporting functions for other mods now also return the three Respawn settings and separate pack-size and
respawn multipliers (the existing spawn multiplier now equals the pack-size one), and mark each left-alone spawner, whose
Hostile Scaling record fields are null. The log's tier line prints the two multipliers separately, and new lines record the
settings copy ([ConfigCarryOver]), the respawn waits applied, and how many loaded spawners are left alone.

Requirements are unchanged from v1.1.2: game build 520140 (Satisfactory 1.2.6) or later and SML 3.12.1 or a later 3.x version.
```

(Same sentences as the `## v1.2.0` section of CHANGELOG.md, with the bold and code marks
removed. Change one, change the other.)

## Compatibility info to set after upload

- Stable branch: set **Works** only after the v1.2.0 PACKAGE downloaded from ficsit.app has passed an in-game check on game build 520140. Test build v1.2.0-dev4 (same source, only the build marker differs) ran in game on 2026-12-13, but that is a different binary from the package.
- Experimental: untested — set "Works" only if tested, else leave unknown

## Form fields

- Source link: https://github.com/mellox/HostileScaling
- Icon: `C:\Claude\Projects\HostileScaling\Resources\Icon128.png`
- Hidden: NO (leave visible, or the release announcement won't post)
