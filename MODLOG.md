# PMM JIP mod log

Facts learned while building PMM JIP F4SE. Newest first.

## 2026-12-01: project start

**Split with Big Iron.** Big Iron had ported 58 functions and touched the forms, refs, weapons,
UI, items and misc areas. PMM JIP takes the JIP areas Big Iron hadn't started: actors & AI,
cells/world/weather, quests & messages, sound & music, models/nodes/textures and events.
JohnnyGuitar stays entirely in Big Iron. Ownership lives in Big Iron's `tools/triage.py`
(`PMM_AREAS`); both function maps are generated from it.

**Link to Big Iron.** F4SE messaging, no load-order dependency:
- PMM JIP calls `RegisterListener(cb, "BigIron")` during load.
- Big Iron, on `kPostLoad`, calls `Dispatch('BIAP', &interface, sizeof, nullptr)`. A null receiver
  broadcasts to every listener registered for "BigIron". `msg->data` points at the struct.
- PMM JIP self-tests the link on `kPostPostLoad` with a temporary (`*`-prefixed) global aux
  variable, so nothing reaches the co-save.

**Behaviour taken from JIP source (`%USERPROFILE%\nvse-reference\JIP-LN-NVSE`)**

| Function | JIP behaviour (file) | FO4 port |
|---|---|---|
| GetCellCoords | String map {x, y}; None = player's cell; interior gives 0, 0 (ln_fn_miscellaneous.h) | Int[2] |
| Get/SetCellFlag | Ids 0-7 are cell flags, 8-16 are FNV "inherit" flags (ln_fn_cell.h) | FO4 has 16 cell flag bits and no inherit flags: ids 0-15 |
| Get/SetCellWaterHeight | None = player's cell | Same |
| GetWorldspaceClimate | Climbs parents while parent flag 0x10 (climate) is set (jip_fn_worldspace.h) | Same, via `PARENT_USE_FLAG::kClimate` |
| SetWorldspaceClimate | Clears flag 0x10, sets climate, updates the sky's climate if the player's root worldspace matches | Same |
| GetZone | Reads the cell's ExtraEncounterZone only | `TESObjectCELL::GetEncounterZone`, which also falls back to the location |
| Get/SetZoneFlag | Bit mask | Same. FO4 bits: 1 never reset, 2 match PC below min, 4 no combat boundary, 8 workshop |
| GetActorValueModifier | Sums active value-modifying effect magnitudes; duration 1 = untimed, 2 = timed, 3 = both (jip_fn_actor.h) | FO4 keeps those sums as the Permanent/Temporary modifiers, read directly; bit 4 adds Damage (PMM extension) |
| GetFactions | Base factions plus runtime changes on the ref | Base record only for now |
| GetBaseFactionRank | -1 if not a member | Same |
| GetCombatStyle | Base form: base's style; ref only: `Actor::GetCombatStyle` | Same |
| Get/SetQuestFlag | 8 flag bits | FO4 `QUEST_DATA::flags` is 16 bits: ids 0-15 |
| GetQuestObjectives | `(status & 3) == 1` open-and-displayed, `== 3` completed-and-displayed | Same test on `BGSQuestObjective::state` (QUEST_OBJECTIVE_STATE values match) |
| SetMessageFlags | Only 0-3 accepted | Same |

**Left out on purpose until checked in game or in the decompile**
- Get/SetWindDirection: JIP converts FNV's `windDirection` (radians, negated) to degrees. FO4's
  `Sky::windAngle` units aren't confirmed.
- GetTeammates: FNV keeps a teammate list on the player; FO4 only has `teammateCount`, and the
  per-actor teammate flag isn't mapped in CommonLibF4.
- GetAllPerks: FO4 keeps the player's perks somewhere other than the NPC perk array.

**Build notes**
- xmake run from Git Bash picks the mingw/msys platform and spdlog's CMake install fails.
  Configure from PowerShell with `xmake f -p windows -a x64 -m releasedbg`.
- Climate and lighting template have no Papyrus type (no `TYPE_ID`), so they pass as `Form` and
  are checked with `GetFormType()` (kCLMT / kLGTM).
