# PMM JIP mod log

Facts learned while building PMM JIP F4SE. Newest first.

## 2026-12-02: 0.5.2, return type fix

Self-test in game: 59 of 59 passed.

- First full in-game test found that forms returned as `Form` were refused ("Mismatched types") when
  the game already held an object of a more exact type (a quest, the player). CommonLibF4 stores that
  object's type; the game's own code stores the declared one. Fixed in src/RE/B/BSScriptUtil.h.

## 2026-12-02: 0.5.1, fix for the self-test crash

- `cgf "PMMJIPTest.Run"` crashed in GetCurrentClimate. CommonLibF4 5bf0ee9 declares the two
  `IVirtualMachine::CreateObject` overloads in the wrong order, so it called vtable slot 16 (3
  arguments) instead of 17. Any native returning a form with no script object yet could crash.
  Confirmed in Fallout4.exe: CastObject itself uses slot 17 (call [rax+B8]). Fixed by the
  corrected header copy in src/RE/B, which must come before CommonLibF4 in the include path.
- `Actor` has no TYPE_ID and inherited ObjectReference's, so 35 natives failed to bind (see
  Papyrus.0.log). Fixed by the GetVMTypeID<Actor> specialization in pch.h.
- Big Iron uses the same CommonLibF4 commit and has both problems.

## 2026-12-02: 0.5.0, perk entries (9 more JIP functions, 196 total)

The JIP archive (57.30) is the release the source clone already matches; its INI holds only New
Vegas patches. So the layouts below come from Fallout4.exe 1.11.240, found through RTTI. Not
tested in game.

| Class | Vtable RVA | Fields |
|---|---|---|
| BGSQuestPerkEntry | 24D2368 | quest 10, stage (u16) 18 |
| BGSAbilityPerkEntry | 24D23D8 | ability 10 |
| BGSEntryPointPerkEntry (size 30) | 24D2448 | entry point 10, function 11, condition tabs 12, function data 18, conditions 20, perk 28 |
| BGSEntryPointFunctionDataOneValue | 24D0570 | float 18 |
| BGSEntryPointFunctionDataTwoValue | 24D05A8 | floats 18, 1C |
| BGSEntryPointFunctionDataLeveledList | 24D0618 | list 18 |
| BGSEntryPointFunctionDataSpellItem | 24D0650 | spell 18 |
| BGSEntryPointFunctionDataActivateChoice | 24D06F8 | label 18, spell 20, flags 28 |
| ExtraCellImageSpace | 246FD58 | image space 18 |
| ExtraNorthRotation | 246FDB8 | float 18 |

Not ported: `SetNthPerkEntryFunction` (changing an entry point on a live perk may desync the
game's perk lists) and `SetNthPerkEntryString`.

## 2026-12-01: 0.4.0, batch 4 (24 more JIP functions, 187 total)

New module `Batch4.cpp`, plus the additions GetWaterColor/SetWaterColor (RRRGGGBBB doesn't fit a
float). Image space, water and weather trait ids follow FO4's record order. Not tested in game.

- Climate weather-list edits are queued to the main thread; removed entries aren't freed.
- `GetCellImageSpace` and `GetCellNorthRotation` read the value at 0x18 of extra data CommonLibF4
  has no class for. Confirmed from both constructors in Fallout4.exe (see 0.5.0).
- `GetObjectiveTargets` doesn't test target conditions.
- `GetImageSpaceModTrait` covers ids 0-2 and 64-67; the animated curves aren't ported.
- `GetPlayerPerks` asks the engine for the rank of every perk form.
## 2026-12-01: startup crash fixed

`RegisterListener(cb, "BigIron")` during load crashed inside F4SE 0.7.9 (`LookupHandleFromName` ->
`_stricmp(null)`): plugin names are only filled in by `LoadComplete`, after every plugin loads.
PMM JIP now listens with a null sender and checks `msg->sender` itself. This replaces the
registration step described under "Link to Big Iron" below.

## 2026-12-01: 0.3.0, batch 3 (99 more JIP functions, 163 total)

New modules: `AI.cpp` (actor base setters, combat styles, packages, processing levels, spell
lists, magic item effects), `Sky.cpp` (climate, weather, water, grass, land textures,
activators), `Effects.cpp` (active effects, enchantments, addiction, decal data, perks) and
`Nodes.cpp` (nif blocks).

**Nif blocks.** Getters read `TESObjectREFR::Get3D(firstPerson)` and `GetObjectByName`
directly. Setters go through `F4SE::GetTaskInterface()->AddTask` so the scene graph is only
edited on the main thread (JIP's commands already run there; Papyrus natives don't). The task
holds a `NiPointer<TESObjectREFR>`, looks the node up again when it runs, edits `local`, then
calls `NiAVObject::Update(NiUpdateData{})`. Rotation uses `NiMatrix3::To/FromEulerAnglesXYZ` in
degrees; JIP used FNV's pitch-roll-yaw helpers, so mixed-axis readings can differ.

**Where FO4 numbering replaced JIP's**
| Function | Why |
|---|---|
| Get/SetCombatStyleTraitNumeric | FO4 CSTY layout differs; ids 0-47 follow FO4 record order (table in PMMJIP.psc) |
| Get/SetWeatherRGBColor | FO4 has 19 colour types x 8 times of day (FNV 10 x 6). Colours keep JIP's RRRGGGBBB decimal packing; FO4 stores R in the low byte |
| Get/SetWeatherImageSpaceMod | FO4 weathers hold an image space per time of day, not an image space modifier |
| Get/SetWeatherTexture | 32 cloud layers (FNV 4) |
| Get/SetWaterNoiseTexture | 3 noise layers, extra optional index |
| GetWaterFormEffect | FNV drink effect = FO4 `consumeSpell` |
| GetAddictionEffect | FNV withdrawal effect = FO4 `addictionItem` |
| StringToActorValue | FO4 actor values are forms: returns the AVIF by editor ID instead of a code |
| GetLandTextureTraitNumeric | id 0 (havok material number) has no FO4 equivalent (material type form) |

Same layout as FNV, ported as-is: climate TNAM traits (0-6), grass DATA traits (0-9), decal
data traits (0-8), effect item magnitude/area/duration, idle loop min/max, actor leveling data.

**CommonLibF4 bug found.** `BSSimpleList<T>::begin() const` and `cbegin()` have no return
statement (C4716 when instantiated). Range-for over a non-const list works; use `before_begin()`,
`begin()` and `end()` on a non-const list, and `insert_after(before_begin(), x)` to prepend. The
list keeps its first element inline in `_root`; `erase_after(before_begin())` handles that by
moving the second node into the root (checked in the source).

**Not ported, with reasons** (in docs/FUNCTION_MAP.md): 17 `SetOn*EventHandler` need an
event-dispatch system; 16 more are New Vegas systems (age races, reputation, FNV load-screen
types, dive breath, DT, unarmed effect). `GetAddictionChance` falls in Big Iron's Items area
by the shared rules, so PMM doesn't bind it. `GetNumEffects` is covered by F4SE.

## 2026-12-01: 0.2.0, batch 2 (31 more JIP functions)

| Function | JIP behaviour (file) | FO4 port |
|---|---|---|
| GetCellWaterForm | Cell's ExtraCellWaterType, else worldspace water (ln_fn_cell.h) | `TESObjectCELL::GetWaterType()`, which also falls back to the game default water |
| SetCellWaterForm | Adds/removes the extra data (jip_fn_cell.h) | Only edits an existing ExtraCellWaterType (None = null water, so the worldspace's applies). Creating extra data from the plugin isn't done yet; returns False then |
| Get/SetWorldspaceWaterType | Raw `waterFormFirst`, no parent walk | Raw `worldWater` |
| Get/SetWorldspaceFlag | Bits 0-7 of `worldFlags` | Same |
| Get/SetLightFlag | Bits 0-31; JIP also refreshes loaded lights | Bits 0-31 of `OBJ_LIGH::flags`; no refresh yet (new lights only) |
| Get/SetLightTraitNumeric | 0 radius, 1-3 R/G/B, 4 falloff, 5 FOV, 6 fade | Same ids. FO4 packs colour as one uint32, low byte red. Added 7 near clip, 8/9 flicker amplitudes |
| IsMapMarker | Base form 0x10 | Same (FO4's MapMarker static is also 0x10) |
| Map marker flags | 1 visible, 2 can travel, 4 hidden | Same bits in FO4's `MapMarkerData::flags` (xEdit names them identically for FNV and FO4) |
| Get/SetMapMarkerType | FNV types 0-14 | FO4 `MARKER_TYPE` 0-90 (`kCountTotal` = 0x5B) |
| GetRaceVoice | `voiceTypes[gender != 0]` | `defaultVoiceType[2]` |
| GetPerkFlag | 0 trait, 1 playable, 2 hidden | Same, from `PerkData` |
| GetActorLeveledList | ExtraLeveledCreature base's template, if a leveled list | `originalBase->baseTemplateForm` if kLVLN |
| Get/SetBaseEffectFlag | Bit index on effect flags | Bit index on `EffectSettingData::flags` (FO4 bit meanings) |
| SetObjectiveText | Format string args | Plain string assigned to the localized `displayText` |
| GetTextureSetTexture | Maps 0-5 | FO4 has 8 maps (0-7). Setter not ported: FO4 also caches a `BSResource::ID` per map |
| Get/SetTextureSetFlag | 0 = any tex flag, 1-3 decal flags | FO4 16-bit flag field, bit index 0-15 |

Moved to Vanilla in the shared map: IsRaceInList (`FormList.HasForm(actor.GetRace())`) and
GetLeveledActorBase (`Actor.GetLeveledActorBase()`).
PMM additions: GetMapMarkerVisible, GetPerkNumRanks.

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
