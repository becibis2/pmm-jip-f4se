Scriptname PMMJIP Native Hidden
{PMM JIP F4SE: JIP LN NVSE functions for Fallout 4, companion to Big Iron Script Extender.
Requires PMMJIP.dll (F4SE plugin). Check PMMJIP.GetVersion() > 0 before relying on it.
Big Iron covers math, strings, files/INI, forms, refs, weapons, UI and aux variables;
PMM JIP covers actors, cells/world/weather, quests/messages, sound, nodes and events.
No function exists in both.}

; ---- Info -----------------------------------------------------------------------------
Int Function GetVersion() Global Native
String Function GetVersionString() Global Native
; True when Big Iron is installed and PMM JIP's link to it passed its load-time self-test.
; Aux variables are Big Iron's (BigIron.AuxVar*); PMM JIP reads and writes the same store.
Bool Function IsBigIronLinked() Global Native
; Big Iron's API version as seen through the link, 0 if not linked.
Int Function GetBigIronVersion() Global Native

; ---- Cells (JIP GetCellCoords/Get/SetCellFlag/WaterHeight/LightingTemplate) ------------
; [x, y] grid coordinates. None = the player's cell. Interior cells give [0, 0].
Int[] Function GetCellCoords(Cell akCell = None) Global Native
; FO4 cell flag bits 0-15 (0 interior, 1 has water, 9 warn to leave...).
Bool Function GetCellFlag(Cell akCell, Int aiFlag) Global Native
Function SetCellFlag(Cell akCell, Int aiFlag, Bool abValue) Global Native
; None = the player's cell.
Float Function GetCellWaterHeight(Cell akCell = None) Global Native
Function SetCellWaterHeight(Float afHeight, Cell akCell = None) Global Native
; Lighting templates have no Papyrus type, so they're passed as Form. None clears it.
Form Function GetCellLightingTemplate(Cell akCell) Global Native
Function SetCellLightingTemplate(Cell akCell, Form akTemplate) Global Native

; ---- Climate (JIP GetCurrentClimate, GetClimate*) ---------------------------------------
; Climates have no Papyrus type: they're passed and returned as Form.
Form Function GetCurrentClimate() Global Native
Int Function GetClimateNumWeatherTypes(Form akClimate) Global Native
Weather Function GetClimateNthWeatherType(Form akClimate, Int aiIndex) Global Native
Int Function GetClimateNthWeatherChance(Form akClimate, Int aiIndex) Global Native
GlobalVariable Function GetClimateNthWeatherGlobal(Form akClimate, Int aiIndex) Global Native

; ---- Worldspaces (JIP Get/SetWorldspaceClimate, GetWorldspaceParentWorldspace) ----------
; Follows "use parent climate" up to the worldspace that owns the climate.
Form Function GetWorldspaceClimate(WorldSpace akWorld) Global Native
; Stops inheriting the parent climate. Applies to the sky at once if the player is there.
Function SetWorldspaceClimate(WorldSpace akWorld, Form akClimate) Global Native
WorldSpace Function GetWorldspaceParentWorldspace(WorldSpace akWorld) Global Native

; ---- Encounter zones (JIP GetZone, Get/SetZoneFlag) -------------------------------------
EncounterZone Function GetZone(ObjectReference akRef) Global Native
; aiFlagMask bits: 1 never resets, 2 match PC below min level, 4 no combat boundary, 8 workshop.
Bool Function GetZoneFlag(EncounterZone akZone, Int aiFlagMask) Global Native
Function SetZoneFlag(EncounterZone akZone, Int aiFlagMask, Bool abValue) Global Native

; ---- Actors (JIP GetActorValueModifier, GetFactions, voice/combat style/death item/template)
; Functions taking (Actor akActor, ActorBase akBase = None) use akBase when given, else
; akActor's base, like JIP's optional base argument.
; aiDuration: 1 = permanent modifiers (abilities, perks), 2 = temporary (timed effects),
; 3 = both (JIP default). PMM extension: add 4 to include the damage modifier.
Float Function GetActorValueModifier(Actor akActor, ActorValue akAV, Int aiDuration = 3) Global Native
; Factions on the base record (runtime faction changes on the reference aren't included yet).
Faction[] Function GetFactions(Actor akActor, ActorBase akBase = None) Global Native
; Rank on the base record, -1 if not a member.
Int Function GetBaseFactionRank(Faction akFaction, Actor akActor, ActorBase akBase = None) Global Native
VoiceType Function GetActorVoiceType(Actor akActor, ActorBase akBase = None) Global Native
Function SetActorVoiceType(VoiceType akVoice, Actor akActor, ActorBase akBase = None) Global Native
; With akBase: the base record's style. With only akActor: the style the actor is using.
CombatStyle Function GetCombatStyle(Actor akActor, ActorBase akBase = None) Global Native
LeveledItem Function GetDeathItem(Actor akActor, ActorBase akBase = None) Global Native
; NPC or leveled-character template, or None.
Form Function GetActorTemplate(Actor akActor, ActorBase akBase = None) Global Native

; ---- Quests & messages (JIP Get/SetQuestFlag, GetQuestObjectives, GetObjectiveText, message flags)
; FO4 quest flag bits 0-15.
Bool Function GetQuestFlag(Quest akQuest, Int aiFlag) Global Native
Function SetQuestFlag(Quest akQuest, Int aiFlag, Bool abValue) Global Native
; Indices of displayed open objectives, or with abCompleted the displayed completed ones.
Int[] Function GetQuestObjectives(Quest akQuest, Bool abCompleted = False) Global Native
String Function GetObjectiveText(Quest akQuest, Int aiObjective) Global Native
; Bit 0 = message box, bit 1 = initial delay. SetMessageFlags accepts 0-3 only.
Int Function GetMessageFlags(Message akMessage) Global Native
Function SetMessageFlags(Message akMessage, Int aiFlags) Global Native
; Seconds. GetMessageDisplayTime is a PMM addition (JIP only has the setter).
Int Function GetMessageDisplayTime(Message akMessage) Global Native
Function SetMessageDisplayTime(Message akMessage, Int aiSeconds) Global Native

; ---- Water (JIP Get/SetCellWaterForm, Get/SetWorldspaceWaterType) ------------------------
; Water types have no Papyrus type, so they pass as Form.
; The cell's own water, else its worldspace's, else the game default. None = player's cell.
Form Function GetCellWaterForm(Cell akCell = None) Global Native
; Only works on cells that already have their own water entry; None clears it so the
; worldspace water applies. Returns False if nothing changed.
Bool Function SetCellWaterForm(Cell akCell, Form akWater) Global Native
; The worldspace's own water setting (parents not followed).
Form Function GetWorldspaceWaterType(WorldSpace akWorld) Global Native
Function SetWorldspaceWaterType(WorldSpace akWorld, Form akWater) Global Native

; ---- Worldspace flags (JIP Get/SetWorldspaceFlag) ---------------------------------------
; Bits 0-7 of the worldspace flags.
Bool Function GetWorldspaceFlag(WorldSpace akWorld, Int aiFlag) Global Native
Function SetWorldspaceFlag(WorldSpace akWorld, Int aiFlag, Bool abValue) Global Native

; ---- Light forms (JIP Get/SetLightFlag, Get/SetLightTraitNumeric) ------------------------
; Changes apply to lights loaded afterwards, not ones already in the scene.
; Flag: bit index 0-31 of the LIGH flags.
Bool Function GetLightFlag(Light akLight, Int aiFlag) Global Native
Function SetLightFlag(Light akLight, Int aiFlag, Bool abValue) Global Native
; Traits (JIP ids 0-6): 0 radius, 1 red, 2 green, 3 blue (0-255), 4 falloff exponent, 5 FOV,
; 6 fade. FO4 additions: 7 near clip distance, 8 flicker intensity, 9 flicker movement.
Float Function GetLightTraitNumeric(Light akLight, Int aiTrait) Global Native
Function SetLightTraitNumeric(Light akLight, Int aiTrait, Float afValue) Global Native

; ---- Map markers (JIP IsMapMarker, Get/SetMapMarker*) ----------------------------------
; JIP calls these on the marker reference; here it's the first argument.
Bool Function IsMapMarker(ObjectReference akRef) Global Native
String Function GetMapMarkerName(ObjectReference akMarker) Global Native
Function SetMapMarkerName(ObjectReference akMarker, String asName) Global Native
; GetMapMarkerVisible is a PMM addition (JIP only has the setter).
Bool Function GetMapMarkerVisible(ObjectReference akMarker) Global Native
Function SetMapMarkerVisible(ObjectReference akMarker, Bool abVisible) Global Native
Bool Function GetMapMarkerTravel(ObjectReference akMarker) Global Native
Function SetMapMarkerTravel(ObjectReference akMarker, Bool abCanTravel) Global Native
Bool Function GetMapMarkerHidden(ObjectReference akMarker) Global Native
Function SetMapMarkerHidden(ObjectReference akMarker, Bool abHidden) Global Native
; Icon type 0-90 (FO4's list, e.g. 12 Sanctuary, 15 Vault). -1 if not a map marker.
Int Function GetMapMarkerType(ObjectReference akMarker) Global Native
Function SetMapMarkerType(ObjectReference akMarker, Int aiType) Global Native

; ---- Races, perks, idles, leveled actors, magic effects ----------------------------------
VoiceType Function GetRaceVoice(Race akRace, Bool abFemale = False) Global Native
; JIP ids: 0 trait, 1 playable, 2 hidden.
Bool Function GetPerkFlag(Perk akPerk, Int aiFlag) Global Native
; Minimum character level.
Int Function GetPerkLevel(Perk akPerk) Global Native
; PMM addition.
Int Function GetPerkNumRanks(Perk akPerk) Global Native
String Function GetIdleAnimPath(Idle akIdle) Global Native
; The leveled character list the actor was spawned from, or None.
Form Function GetActorLeveledList(Actor akActor) Global Native
; Bit index 0-31 of the magic effect flags (FO4 meanings: 0 hostile, 1 recover, 2 detrimental...).
Bool Function GetBaseEffectFlag(MagicEffect akEffect, Int aiFlag) Global Native
Function SetBaseEffectFlag(MagicEffect akEffect, Int aiFlag, Bool abValue) Global Native

; ---- More quests (JIP SetObjectiveText) --------------------------------------------------
; Plain text (JIP's format specifiers aren't supported: build the string in Papyrus).
; Returns False if the quest has no objective with that index.
Bool Function SetObjectiveText(Quest akQuest, Int aiObjective, String asText) Global Native

; ---- Texture sets (JIP GetTextureSetTexture, Get/SetTextureSetFlag) ----------------------
; Maps 0-7: 0 diffuse, 1 normal, 2 wrinkles, 3 glow, 4 height, 5 environment,
; 6 multilayer, 7 smoothness/specular.
String Function GetTextureSetTexture(TextureSet akSet, Int aiMap) Global Native
; FO4 flag bits 0-15 (0 no specular, 1 facegen tinting, 2 model-space normals).
Bool Function GetTextureSetFlag(TextureSet akSet, Int aiFlag) Global Native
Function SetTextureSetFlag(TextureSet akSet, Int aiFlag, Bool abValue) Global Native

; =========================================================================================
; 0.3.0
; =========================================================================================

; ---- Actor base data setters (JIP SetRaceVoice, SetDeathItem, SetBaseFactionRank, templates, leveling)
Function SetRaceVoice(Race akRace, VoiceType akVoice, Bool abFemale = False) Global Native
; None clears the death item.
Function SetDeathItem(LeveledItem akItem, Actor akActor, ActorBase akBase = None) Global Native
; Adds the faction to the base record if missing; aiRank -1 removes it.
Function SetBaseFactionRank(Faction akFaction, Int aiRank, Actor akActor, ActorBase akBase = None) Global Native
; "Use template" flag mask: 1 traits, 2 stats, 4 factions, 8 spells, 16 AI data, 32 AI packages,
; 128 base data, 256 inventory, 512 script, 1024 def pack list, 2048 attack data, 4096 keywords.
Bool Function GetActorTemplateFlag(Int aiFlagMask, Actor akActor, ActorBase akBase = None) Global Native
Function SetActorTemplateFlag(Int aiFlagMask, Bool abValue, Actor akActor, ActorBase akBase = None) Global Native
; JIP LNSetActorTemplate: an ActorBase or leveled character list, or None to clear.
Function SetActorTemplate(Form akTemplate, Actor akActor, ActorBase akBase = None) Global Native
; aiID: 0 level (the multiplier when "PC level mult" is set), 1 calc min level, 2 calc max level.
Float Function GetActorLevelingData(Int aiID, Actor akActor, ActorBase akBase = None) Global Native
Function SetActorLevelingData(Int aiID, Float afValue, Actor akActor, ActorBase akBase = None) Global Native
; Skeleton model path of the actor's race for its sex.
String Function GetSkeletonModel(Actor akActor, ActorBase akBase = None) Global Native

; ---- Perks and idles ------------------------------------------------------------------------
; aiFlag: 0 trait, 1 playable, 2 hidden.
Function SetPerkFlag(Perk akPerk, Int aiFlag, Bool abValue) Global Native
Function SetPerkLevel(Perk akPerk, Int aiLevel) Global Native
Int Function GetPerkEntryCount(Perk akPerk) Global Native
; Perks on the base record (the player's chosen perks aren't read yet).
Perk[] Function GetAllPerks(Actor akActor, ActorBase akBase = None) Global Native
Function SetIdleAnimPath(Idle akIdle, String asPath) Global Native
Int Function GetIdleLoopTimes(Idle akIdle, Bool abMax = False) Global Native
Function SetIdleLoopTimes(Idle akIdle, Int aiTimes, Bool abMax = False) Global Native

; ---- Combat styles --------------------------------------------------------------------------
; Flags (bit index): 0 dueling, 1 flanking, 2 allow dual wielding, 3 charging, 4 melee retarget.
Bool Function GetCombatStyleFlag(CombatStyle akStyle, Int aiFlag) Global Native
Function SetCombatStyleFlag(CombatStyle akStyle, Int aiFlag, Bool abValue) Global Native
; FO4 numbering (record order; JIP's FNV ids don't apply):
;  General  0 offensive, 1 defensive, 2 group offensive, 3 melee score, 4 magic score,
;           5 ranged score, 6 shout score, 7 unarmed score, 8 staff score, 9 avoid threat,
;           10 dodge threat, 11 evade threat
;  Melee    12 attack incapacitated, 13 power attack incapacitated, 14 power attack blocking,
;           15 bash, 16 bash recoiled, 17 bash attack, 18 bash power attack, 19 special attack,
;           20 block when incapacitated, 21 attack when incapacitated
;  Ranged   22 accuracy
;  Close    23 circle, 24 fallback, 25 flank distance, 26 stalk time, 27 charge distance,
;           28 flip/throw chance, 29 sprint charge chance, 30 sideswipe chance,
;           31 disengage chance, 32 flank variance
;  Long     33 strafe, 34 adjust range, 35 crouch, 36 wait, 37 range
;  Cover    38 cover search distance
;  Flight   39 hover, 40 dive bomb, 41 ground attack, 42 hover time, 43 ground attack time,
;           44 perch attack, 45 perch attack time, 46 flying attack
;  47 throw max targets (whole number)
Float Function GetCombatStyleTraitNumeric(CombatStyle akStyle, Int aiTrait) Global Native
Function SetCombatStyleTraitNumeric(CombatStyle akStyle, Int aiTrait, Float afValue) Global Native

; ---- Packages and runtime actor state ------------------------------------------------------
Bool Function GetPackageFlag(Package akPackage, Int aiFlag) Global Native
Function SetPackageFlag(Package akPackage, Int aiFlag, Bool abValue) Global Native
; None if the actor is alive or the killer is unknown.
Actor Function GetKiller(Actor akActor) Global Native
; 0 high, 1 middle high, 2 middle low, 3 low; -1 if the actor isn't being processed.
Int Function GetActorProcessingLevel(Actor akActor) Global Native
Actor[] Function GetActorsByProcessingLevel(Int aiLevel) Global Native
; Any faction on the actor's base record is in the list.
Bool Function GetInFactionList(Actor akActor, FormList akList) Global Native
; Units per second; asAxis "X", "Y" or "Z", or "" for the total speed.
Float Function GetActorVelocity(Actor akActor, String asAxis = "") Global Native
; Actor values are forms in FO4: returns the ActorValue with this editor ID, or None.
ActorValue Function StringToActorValue(String asEditorID) Global Native
Float Function GetBaseActorValueAlt(ActorValue akAV, Actor akActor, ActorBase akBase = None) Global Native
Function ModBaseActorValue(Actor akActor, ActorValue akAV, Float afDelta) Global Native

; ---- Active effects and spell lists --------------------------------------------------------
Bool Function ActorHasEffect(Actor akActor, MagicEffect akEffect) Global Native
; Items with an effect running on the actor. aiFilter: 1 enchantments, 2 spells,
; 4 potions/food (add together); 0 = all.
Form[] Function GetActiveEffects(Actor akActor, Int aiFilter = 0) Global Native
; PMM addition: base magic effects running on the actor.
MagicEffect[] Function GetActiveMagicEffects(Actor akActor) Global Native
; akItem: a spell, potion, enchantment or other magic item.
Bool Function IsSpellTargetAlt(Actor akActor, Form akItem) Global Native
Bool Function IsSpellTargetList(Actor akActor, FormList akList) Global Native
; Spells on the base record's spell list.
Int Function GetNumActorEffects(Actor akActor, ActorBase akBase = None) Global Native
Spell Function GetNthActorEffect(Int aiIndex, Actor akActor, ActorBase akBase = None) Global Native
; Only bases that already have a spell list can be changed. Returns whether it changed.
Bool Function AddBaseEffectListEffect(Spell akSpell, Actor akActor, ActorBase akBase = None) Global Native
Bool Function RemoveBaseEffectListEffect(Spell akSpell, Actor akActor, ActorBase akBase = None) Global Native

; ---- Magic item effects (akItem: spell, potion, enchantment... passed as Form) --------------
MagicEffect Function GetNthEffectBase(Form akItem, Int aiIndex) Global Native
Function SetNthEffectBase(Form akItem, Int aiIndex, MagicEffect akEffect) Global Native
; aiTrait: 0 magnitude, 1 area, 2 duration. Applies to effects cast afterwards.
Float Function GetNthEffectTraitNumeric(Form akItem, Int aiIndex, Int aiTrait) Global Native
Function SetNthEffectTraitNumeric(Form akItem, Int aiIndex, Int aiTrait, Float afValue) Global Native
; Sets (or with None clears) an armor or weapon's base enchantment.
Bool Function SetObjectEffect(Form akArmorOrWeapon, Enchantment akEnchantment) Global Native
Spell Function GetAddictionEffect(Potion akItem) Global Native
Function SetAddictionEffect(Potion akItem, Spell akSpell) Global Native

; ---- Climate (forms passed as Form) ---------------------------------------------------------
String Function GetClimateSunTexture(Form akClimate) Global Native
Function SetClimateSunTexture(Form akClimate, String asPath) Global Native
String Function GetClimateSunGlareTexture(Form akClimate) Global Native
Function SetClimateSunGlareTexture(Form akClimate, String asPath) Global Native
String Function GetClimateNightSkyModel(Form akClimate) Global Native
Function SetClimateNightSkyModel(Form akClimate, String asPath) Global Native
; 0 sunrise begin, 1 sunrise end, 2 sunset begin, 3 sunset end (minutes after midnight,
; 10-minute steps), 4 volatility, 5 moon flags, 6 moon phase length (days).
Int Function GetClimateTraitNumeric(Form akClimate, Int aiTrait) Global Native
Function SetClimateTraitNumeric(Form akClimate, Int aiTrait, Int aiValue) Global Native
; Switches the sky to this climate now (until the game picks the area's climate again).
Function SetCurrentClimate(Form akClimate) Global Native

; ---- Weather --------------------------------------------------------------------------------
; Cloud layer textures, layers 0-31.
String Function GetWeatherTexture(Weather akWeather, Int aiLayer) Global Native
Function SetWeatherTexture(Weather akWeather, Int aiLayer, String asPath) Global Native
; Colours as RRRGGGBBB (e.g. 255128000). FO4 types: 0 sky upper, 1 fog near, 2 unused,
; 3 ambient, 4 sunlight, 5 sun, 6 stars, 7 sky lower, 8 horizon, 9 effect lighting,
; 10 cloud LOD diffuse, 11 cloud LOD ambient, 12 fog far, 13 sky statics, 14 water multiplier,
; 15 sun glare, 16 moon glare, 17 fog near high, 18 fog far high.
; Times: 0 sunrise, 1 day, 2 sunset, 3 night, 4 early sunrise, 5 late sunrise,
; 6 early sunset, 7 late sunset.
Int Function GetWeatherRGBColor(Weather akWeather, Int aiType, Int aiTime) Global Native
Function SetWeatherRGBColor(Weather akWeather, Int aiType, Int aiTime, Int aiRGB) Global Native
; FO4 weathers use an image space per time of day (0-7, as above); returned as Form.
Form Function GetWeatherImageSpaceMod(Weather akWeather, Int aiTime) Global Native
Function SetWeatherImageSpaceMod(Weather akWeather, Int aiTime, Form akImageSpace) Global Native

; ---- Water forms (passed as Form) -----------------------------------------------------------
; JIP's drink effect = FO4's consume spell.
Spell Function GetWaterFormEffect(Form akWater) Global Native
Function SetWaterFormEffect(Form akWater, Spell akSpell) Global Native
; PMM addition: spell applied on contact.
Spell Function GetWaterContactEffect(Form akWater) Global Native
Sound Function GetWaterSound(Form akWater) Global Native
Function SetWaterSound(Form akWater, Sound akSound) Global Native
; Noise layers 0-2.
String Function GetWaterNoiseTexture(Form akWater, Int aiLayer = 0) Global Native
Function SetWaterNoiseTexture(Form akWater, String asPath, Int aiLayer = 0) Global Native

; ---- Grass and land textures (passed as Form) ------------------------------------------------
String Function GetGrassModel(Form akGrass) Global Native
Function SetGrassModel(Form akGrass, String asPath) Global Native
; 0 density, 1 min slope, 2 max slope, 3 units from water, 4 water condition type,
; 5 position range, 6 height range, 7 colour range, 8 wave period, 9 flags.
Float Function GetGrassTraitNumeric(Form akGrass, Int aiTrait) Global Native
Function SetGrassTraitNumeric(Form akGrass, Int aiTrait, Float afValue) Global Native
TextureSet Function GetLandTextureTextureSet(Form akLandTexture) Global Native
Function SetLandTextureTextureSet(Form akLandTexture, TextureSet akSet) Global Native
Int Function GetLandTextureNumGrasses(Form akLandTexture) Global Native
Form Function GetLandTextureNthGrass(Form akLandTexture, Int aiIndex) Global Native
Bool Function LandTextureAddGrass(Form akLandTexture, Form akGrass) Global Native
Bool Function LandTextureRemoveGrass(Form akLandTexture, Form akGrass) Global Native
; 1 friction, 2 restitution, 3 specular exponent (0-255). JIP's 0 (material) isn't available.
Int Function GetLandTextureTraitNumeric(Form akLandTexture, Int aiTrait) Global Native
Function SetLandTextureTraitNumeric(Form akLandTexture, Int aiTrait, Int aiValue) Global Native

; ---- Activators -----------------------------------------------------------------------------
Sound Function GetActivatorSoundLooping(Activator akActivator) Global Native
Function SetActivatorSoundLooping(Activator akActivator, Sound akSound) Global Native
Sound Function GetActivatorSoundActivate(Activator akActivator) Global Native
Function SetActivatorSoundActivate(Activator akActivator, Sound akSound) Global Native
Form Function GetActivatorWaterType(Activator akActivator) Global Native
Function SetActivatorWaterType(Activator akActivator, Form akWater) Global Native

; ---- Cells ----------------------------------------------------------------------------------
; The exterior cell at grid x, y, if the game has created it; None otherwise.
Cell Function GetExteriorCell(WorldSpace akWorld, Int aiX, Int aiY) Global Native

; ---- Texture set decal data -----------------------------------------------------------------
; 0 min width, 1 max width, 2 min height, 3 max height, 4 depth, 5 shininess,
; 6 parallax scale, 7 parallax passes, 8 colour (RRRGGGBBB). 0 without decal data.
Float Function GetTextureSetTraitNumeric(TextureSet akSet, Int aiTrait) Global Native
Function SetTextureSetTraitNumeric(TextureSet akSet, Int aiTrait, Float afValue) Global Native

; ---- Nif blocks in a reference's loaded 3D ---------------------------------------------------
; asNode: node name ("" = the model root). abFirstPerson: the player's first-person model.
; Setters are queued and run on the game's main thread within a frame. Changes last until
; the reference's 3D reloads.
Bool Function ModelHasBlock(ObjectReference akRef, String asNode) Global Native
; [x, y, z], relative to the parent node unless abWorld.
Float[] Function GetNifBlockTranslation(ObjectReference akRef, String asNode, Bool abWorld = False, Bool abFirstPerson = False) Global Native
; aiMode 0 = set, 1 = add.
Function SetNifBlockTranslation(ObjectReference akRef, String asNode, Float afX, Float afY, Float afZ, Int aiMode = 0, Bool abFirstPerson = False) Global Native
; Degrees, XYZ Euler order (JIP used FNV's pitch-roll-yaw order).
Float[] Function GetNifBlockRotation(ObjectReference akRef, String asNode, Bool abWorld = False, Bool abFirstPerson = False) Global Native
; aiMode 0 = set, 1 = rotate further.
Function SetNifBlockRotation(ObjectReference akRef, String asNode, Float afX, Float afY, Float afZ, Int aiMode = 0, Bool abFirstPerson = False) Global Native
Float Function GetNifBlockScale(ObjectReference akRef, String asNode, Bool abFirstPerson = False) Global Native
Function SetNifBlockScale(ObjectReference akRef, String asNode, Float afScale, Bool abFirstPerson = False) Global Native
; Node flag bits 0-31 (bit 0 = hidden).
Bool Function GetNifBlockFlag(ObjectReference akRef, String asNode, Int aiFlag, Bool abFirstPerson = False) Global Native
Function SetNifBlockFlag(ObjectReference akRef, String asNode, Int aiFlag, Bool abValue, Bool abFirstPerson = False) Global Native
; Parent node names, nearest first.
String[] Function GetNifBlockParentNodes(ObjectReference akRef, String asNode, Bool abFirstPerson = False) Global Native
Function RenameNifBlock(ObjectReference akRef, String asNode, String asNewName, Bool abFirstPerson = False) Global Native
; Detaches the node and its children. Not the root.
Function RemoveNifBlock(ObjectReference akRef, String asNode, Bool abFirstPerson = False) Global Native

; =========================================================================================
; 0.4.0
; =========================================================================================

; ---- Image spaces (passed as Form) ----------------------------------------------------------
; FO4 ids: 0 eye adapt speed, 1 bloom blur radius, 2 bloom threshold, 3 bloom scale,
; 4 receive bloom threshold, 5 white, 6 sunlight scale, 7 sky scale, 8 eye adapt strength,
; 9 saturation, 10 brightness, 11 contrast, 12 tint amount, 13-15 tint R/G/B (0-255),
; 16 DoF strength, 17 distance, 18 range, 19 vignette radius, 20 vignette strength,
; 21 DoF mode (raw, read-only).
Float Function GetImageSpaceTrait(Form akImageSpace, Int aiTrait) Global Native
Function SetImageSpaceTrait(Form akImageSpace, Int aiTrait, Float afValue) Global Native
; JIP ids: 0 duration, 1/2 radial blur centre X/Y, 64 animatable, 65 radial blur uses target,
; 66 DoF uses target, 67 DoF mode. Animated curves (3-63) aren't supported.
Float Function GetImageSpaceModTrait(ImageSpaceModifier akIMOD, Int aiTrait) Global Native
Function SetImageSpaceModTrait(ImageSpaceModifier akIMOD, Int aiTrait, Float afValue) Global Native

; ---- Water traits ----------------------------------------------------------------------------
; FO4 ids 0-49 follow the water form's visual data in order (0 max depth, 3 shallow fog range,
; 5 shallow alpha, 10 underwater fog amount, 11/12 underwater fog near/far, 16 reflection,
; 17 fresnel, 25 sun specular power, 31 shininess, 32-34 wind directions, 35-37 wind speeds,
; 38-40 amplitudes, 41-43 UV scales, 44-46 noise falloff, 47 silt...), 50 = screen-space
; reflections on. Full list: RE/W/WaterShaderData.h in CommonLibF4.
Float Function GetWaterTrait(WaterType akWater, Int aiTrait) Global Native
Function SetWaterTrait(WaterType akWater, Int aiTrait, Float afValue) Global Native
; Colours as RRRGGGBBB. Ids: 1 shallow, 2 deep, 9 underwater fog, 24 reflection,
; 48 light silt, 49 dark silt.
Int Function GetWaterColor(WaterType akWater, Int aiTrait) Global Native
Function SetWaterColor(WaterType akWater, Int aiTrait, Int aiColor) Global Native

; ---- Weather traits and climate weather lists --------------------------------------------------
; Raw 0-255. FO4 ids: 0 wind speed, 1/2 cloud speed Y/X, 3 transition delta, 4 sun glare,
; 5 sun damage, 6/7 precipitation begin/end, 8/9 thunder begin/end, 10 thunder frequency,
; 11 flags, 12-14 lightning R/G/B, 15/16 effect begin/end, 17 wind direction,
; 18 wind direction range, 19 wind turbulence.
Int Function GetWeatherTraitNumeric(Weather akWeather, Int aiTrait) Global Native
Function SetWeatherTraitNumeric(Weather akWeather, Int aiTrait, Int aiValue) Global Native
; Adds the weather or updates its entry. Queued to the main thread; True = queued.
Bool Function ClimateAddWeatherType(Form akClimate, Weather akWeather, Int aiChance, GlobalVariable akGlobal = None) Global Native
Bool Function ClimateRemoveWeatherType(Form akClimate, Weather akWeather) Global Native

; ---- Cell image space, north, player regions --------------------------------------------------
Form Function GetCellImageSpace(Cell akCell) Global Native
; Degrees; interiors only.
Float Function GetCellNorthRotation(Cell akCell) Global Native
Form[] Function GetPlayerRegions() Global Native

; ---- Player perks, spell flags, movement -------------------------------------------------------
Perk[] Function GetPlayerPerks() Global Native
; akItem: spell, enchantment or potion. Bit index 0-31 (FO4 bits).
Bool Function GetEffectFlag(Form akItem, Int aiFlag) Global Native
Function SetEffectFlag(Form akItem, Int aiFlag, Bool abValue) Global Native
; Raw FO4 movement mode bits.
Int Function GetActorMovementFlags(Actor akActor) Global Native

; ---- Quest lists and objective targets -----------------------------------------------------------
; Quests with a displayed objective, open ones or (abCompleted) completed ones.
Quest[] Function GetQuests(Bool abCompleted = False) Global Native
; All filled targets (target conditions aren't tested, unlike JIP).
ObjectReference[] Function GetObjectiveTargets(Quest akQuest, Int aiObjective) Global Native
Bool Function GetObjectiveHasTarget(Quest akQuest, Int aiObjective, ObjectReference akRef) Global Native

; ---- Impact data and sound state -----------------------------------------------------------------
String Function GetImpactDataModel(Form akImpact) Global Native
Function SetImpactDataModel(Form akImpact, String asPath) Global Native
; 0-100; None = master volume. To change a category use SoundCategory.SetVolume.
Float Function GetGameVolume(SoundCategory akCategory = None) Global Native
; aiInstance: the value returned by Sound.Play().
Bool Function IsSoundPlaying(Int aiInstance) Global Native

; =========================================================================================
; 0.5.0
; =========================================================================================

; ---- Perk entries ---------------------------------------------------------------------------
; aiIndex: 0 to GetPerkEntryCount() - 1. Edits change the perk record until the game restarts;
; the game may not apply them to a perk someone already has until it is re-added.
; 0 other, 1 one value, 2 two values, 3 leveled list, 4 activate choice, 5 ability, 6 quest,
; 7 spell (FO4).
Int Function GetNthPerkEntryType(Perk akPerk, Int aiIndex) Global Native
; Entry point id (FO4 numbering), -1 if the entry isn't an entry point.
Int Function GetNthPerkEntryFunction(Perk akPerk, Int aiIndex) Global Native
; The quest, ability, leveled list or spell of the entry.
Form Function GetNthPerkEntryForm(Perk akPerk, Int aiIndex) Global Native
; Quest and ability entries only. False if the entry or form doesn't fit.
Bool Function SetNthPerkEntryForm(Perk akPerk, Int aiIndex, Form akForm) Global Native
; First value, or a quest entry's stage. -1 if the entry has none.
Float Function GetNthPerkEntryValue1(Perk akPerk, Int aiIndex) Global Native
Bool Function SetNthPerkEntryValue1(Perk akPerk, Int aiIndex, Float afValue) Global Native
Float Function GetNthPerkEntryValue2(Perk akPerk, Int aiIndex) Global Native
Bool Function SetNthPerkEntryValue2(Perk akPerk, Int aiIndex, Float afValue) Global Native
; Button label of an activate-choice entry.
String Function GetNthPerkEntryString(Perk akPerk, Int aiIndex) Global Native
