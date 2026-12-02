"""Builds docs/FUNCTION_MAP.md for PMM JIP F4SE: every JIP LN function in the areas PMM JIP
owns, and whether it is ported yet.

Area rules, the vanilla/FNV-only tables and the list of owned areas (PMM_AREAS) come from Big
Iron's tools/triage.py so the two plugins can never disagree about who owns a function.

Usage: python tools/triage.py [path/to/big-iron-script-extender]
(default: the sibling folder ../big-iron-script-extender)
"""
import importlib.util
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

# JIP name -> PMMJIP name (implemented).
PORTED = {
    # Cells, world & weather
    "GetCellCoords": "GetCellCoords ([x, y])", "GetCellFlag": "GetCellFlag", "SetCellFlag": "SetCellFlag",
    "GetCellWaterHeight": "GetCellWaterHeight", "SetCellWaterHeight": "SetCellWaterHeight",
    "GetCellLightingTemplate": "GetCellLightingTemplate", "SetCellLightingTemplate": "SetCellLightingTemplate",
    "GetCurrentClimate": "GetCurrentClimate", "GetClimateNumWeatherTypes": "GetClimateNumWeatherTypes",
    "GetClimateNthWeatherType": "GetClimateNthWeatherType", "GetClimateNthWeatherChance": "GetClimateNthWeatherChance",
    "GetClimateNthWeatherGlobal": "GetClimateNthWeatherGlobal", "GetWorldspaceClimate": "GetWorldspaceClimate",
    "SetWorldspaceClimate": "SetWorldspaceClimate", "GetWorldspaceParentWorldspace": "GetWorldspaceParentWorldspace",
    "GetZone": "GetZone", "GetZoneFlag": "GetZoneFlag", "SetZoneFlag": "SetZoneFlag",
    # Actors & AI
    "GetActorValueModifier": "GetActorValueModifier", "GetFactions": "GetFactions (base record)",
    "GetBaseFactionRank": "GetBaseFactionRank", "GetActorVoiceType": "GetActorVoiceType",
    "SetActorVoiceType": "SetActorVoiceType", "GetCombatStyle": "GetCombatStyle",
    "GetDeathItem": "GetDeathItem", "GetActorTemplate": "GetActorTemplate",
    # Quests & messages
    "GetQuestFlag": "GetQuestFlag", "SetQuestFlag": "SetQuestFlag", "GetQuestObjectives": "GetQuestObjectives",
    "GetObjectiveText": "GetObjectiveText", "GetMessageFlags": "GetMessageFlags",
    "SetMessageFlags": "SetMessageFlags", "SetMessageDisplayTime": "SetMessageDisplayTime",
    # --- 0.2.0 ---
    "GetCellWaterForm": "GetCellWaterForm", "SetCellWaterForm": "SetCellWaterForm (existing entry only)",
    "GetWorldspaceWaterType": "GetWorldspaceWaterType", "SetWorldspaceWaterType": "SetWorldspaceWaterType",
    "GetWorldspaceFlag": "GetWorldspaceFlag", "SetWorldspaceFlag": "SetWorldspaceFlag",
    "GetLightFlag": "GetLightFlag", "SetLightFlag": "SetLightFlag",
    "GetLightTraitNumeric": "GetLightTraitNumeric", "SetLightTraitNumeric": "SetLightTraitNumeric",
    "IsMapMarker": "IsMapMarker", "GetMapMarkerName": "GetMapMarkerName", "SetMapMarkerName": "SetMapMarkerName",
    "SetMapMarkerVisible": "SetMapMarkerVisible", "GetMapMarkerTravel": "GetMapMarkerTravel",
    "SetMapMarkerTravel": "SetMapMarkerTravel", "GetMapMarkerHidden": "GetMapMarkerHidden",
    "SetMapMarkerHidden": "SetMapMarkerHidden", "GetMapMarkerType": "GetMapMarkerType",
    "SetMapMarkerType": "SetMapMarkerType",
    "GetRaceVoice": "GetRaceVoice", "GetPerkFlag": "GetPerkFlag", "GetPerkLevel": "GetPerkLevel",
    "GetIdleAnimPath": "GetIdleAnimPath", "GetActorLeveledList": "GetActorLeveledList",
    "GetBaseEffectFlag": "GetBaseEffectFlag", "SetBaseEffectFlag": "SetBaseEffectFlag",
    "SetObjectiveText": "SetObjectiveText (plain text)",
    "GetTextureSetTexture": "GetTextureSetTexture", "GetTextureSetFlag": "GetTextureSetFlag (FO4 bits)",
    "SetTextureSetFlag": "SetTextureSetFlag (FO4 bits)",
    # --- 0.3.0 ---
    "ActorHasEffect": "ActorHasEffect",
    "AddBaseEffectListEffect": "AddBaseEffectListEffect",
    "GetActivatorSoundActivate": "GetActivatorSoundActivate",
    "GetActivatorSoundLooping": "GetActivatorSoundLooping",
    "GetActivatorWaterType": "GetActivatorWaterType",
    "GetActiveEffects": "GetActiveEffects",
    "GetActorLevelingData": "GetActorLevelingData",
    "GetActorProcessingLevel": "GetActorProcessingLevel",
    "GetActorTemplateFlag": "GetActorTemplateFlag",
    "GetActorVelocity": "GetActorVelocity",
    "GetActorsByProcessingLevel": "GetActorsByProcessingLevel",
    "GetAddictionEffect": "GetAddictionEffect",
    "GetAllPerks": "GetAllPerks (base record)",
    "GetBaseActorValueAlt": "GetBaseActorValueAlt",
    "GetClimateNightSkyModel": "GetClimateNightSkyModel",
    "GetClimateSunGlareTexture": "GetClimateSunGlareTexture",
    "GetClimateSunTexture": "GetClimateSunTexture",
    "GetClimateTraitNumeric": "GetClimateTraitNumeric",
    "GetCombatStyleFlag": "GetCombatStyleFlag",
    "GetCombatStyleTraitNumeric": "GetCombatStyleTraitNumeric (FO4 ids)",
    "GetExteriorCell": "GetExteriorCell",
    "GetGrassModel": "GetGrassModel",
    "GetGrassTraitNumeric": "GetGrassTraitNumeric",
    "GetIdleLoopTimes": "GetIdleLoopTimes",
    "GetInFactionList": "GetInFactionList",
    "GetKiller": "GetKiller",
    "GetLandTextureNthGrass": "GetLandTextureNthGrass",
    "GetLandTextureNumGrasses": "GetLandTextureNumGrasses",
    "GetLandTextureTextureSet": "GetLandTextureTextureSet",
    "GetNifBlockFlag": "GetNifBlockFlag",
    "GetNifBlockParentNodes": "GetNifBlockParentNodes",
    "GetNifBlockRotation": "GetNifBlockRotation (XYZ Euler)",
    "GetNifBlockScale": "GetNifBlockScale",
    "GetNifBlockTranslation": "GetNifBlockTranslation",
    "GetNthActorEffect": "GetNthActorEffect",
    "GetNthEffectBase": "GetNthEffectBase",
    "GetNthEffectTraitNumeric": "GetNthEffectTraitNumeric",
    "GetNumActorEffects": "GetNumActorEffects",
    "GetPackageFlag": "GetPackageFlag",
    "GetPerkEntryCount": "GetPerkEntryCount",
    "GetSkeletonModel": "GetSkeletonModel",
    "GetTextureSetTraitNumeric": "GetTextureSetTraitNumeric",
    "GetWaterFormEffect": "GetWaterFormEffect",
    "GetWaterNoiseTexture": "GetWaterNoiseTexture",
    "GetWaterSound": "GetWaterSound",
    "GetWeatherImageSpaceMod": "GetWeatherImageSpaceMod (FO4 image space)",
    "GetWeatherRGBColor": "GetWeatherRGBColor (FO4 types/times)",
    "GetWeatherTexture": "GetWeatherTexture",
    "ModelHasBlock": "ModelHasBlock",
    "RemoveBaseEffectListEffect": "RemoveBaseEffectListEffect",
    "SetActivatorSoundActivate": "SetActivatorSoundActivate",
    "SetActivatorSoundLooping": "SetActivatorSoundLooping",
    "SetActivatorWaterType": "SetActivatorWaterType",
    "SetActorLevelingData": "SetActorLevelingData",
    "SetActorTemplateFlag": "SetActorTemplateFlag",
    "SetAddictionEffect": "SetAddictionEffect",
    "SetBaseFactionRank": "SetBaseFactionRank",
    "SetClimateNightSkyModel": "SetClimateNightSkyModel",
    "SetClimateSunGlareTexture": "SetClimateSunGlareTexture",
    "SetClimateSunTexture": "SetClimateSunTexture",
    "SetClimateTraitNumeric": "SetClimateTraitNumeric",
    "SetCombatStyleFlag": "SetCombatStyleFlag",
    "SetCombatStyleTraitNumeric": "SetCombatStyleTraitNumeric (FO4 ids)",
    "SetCurrentClimate": "SetCurrentClimate",
    "SetDeathItem": "SetDeathItem",
    "SetGrassModel": "SetGrassModel",
    "SetGrassTraitNumeric": "SetGrassTraitNumeric",
    "SetIdleAnimPath": "SetIdleAnimPath",
    "SetIdleLoopTimes": "SetIdleLoopTimes",
    "SetLandTextureTextureSet": "SetLandTextureTextureSet",
    "SetNifBlockFlag": "SetNifBlockFlag",
    "SetNifBlockRotation": "SetNifBlockRotation (XYZ Euler)",
    "SetNifBlockScale": "SetNifBlockScale",
    "SetNifBlockTranslation": "SetNifBlockTranslation",
    "SetNthEffectBase": "SetNthEffectBase",
    "SetNthEffectTraitNumeric": "SetNthEffectTraitNumeric",
    "SetObjectEffect": "SetObjectEffect",
    "SetPackageFlag": "SetPackageFlag",
    "SetPerkFlag": "SetPerkFlag",
    "SetPerkLevel": "SetPerkLevel",
    "SetRaceVoice": "SetRaceVoice",
    "SetTextureSetTraitNumeric": "SetTextureSetTraitNumeric",
    "SetWaterFormEffect": "SetWaterFormEffect",
    "SetWaterNoiseTexture": "SetWaterNoiseTexture",
    "SetWaterSound": "SetWaterSound",
    "SetWeatherImageSpaceMod": "SetWeatherImageSpaceMod (FO4 image space)",
    "SetWeatherRGBColor": "SetWeatherRGBColor (FO4 types/times)",
    "SetWeatherTexture": "SetWeatherTexture",
    "StringToActorValue": "StringToActorValue (returns ActorValue form)",
    "LNSetActorTemplate": "SetActorTemplate",
    "ModBaseActorValue": "ModBaseActorValue",
    "IsSpellTargetAlt": "IsSpellTargetAlt",
    "IsSpellTargetList": "IsSpellTargetList",
    "GetLandTextureTraitNumeric": "GetLandTextureTraitNumeric",
    "SetLandTextureTraitNumeric": "SetLandTextureTraitNumeric",
    "LandTextureAddGrass": "LandTextureAddGrass",
    "LandTextureRemoveGrass": "LandTextureRemoveGrass",
    "RenameNifBlock": "RenameNifBlock",
    "RemoveNifBlock": "RemoveNifBlock",
    # --- 0.4.0 ---
    "GetImageSpaceTrait": "GetImageSpaceTrait (FO4 ids)",
    "SetImageSpaceTrait": "SetImageSpaceTrait (FO4 ids)",
    "GetImageSpaceModTrait": "GetImageSpaceModTrait (no animated curves)",
    "SetImageSpaceModTrait": "SetImageSpaceModTrait (no animated curves)",
    "GetWaterTrait": "GetWaterTrait / GetWaterColor (FO4 ids)",
    "SetWaterTrait": "SetWaterTrait / SetWaterColor (FO4 ids)",
    "GetWeatherTraitNumeric": "GetWeatherTraitNumeric (FO4 ids)",
    "SetWeatherTraitNumeric": "SetWeatherTraitNumeric (FO4 ids)",
    "ClimateAddWeatherType": "ClimateAddWeatherType",
    "ClimateRemoveWeatherType": "ClimateRemoveWeatherType",
    "GetCellImageSpace": "GetCellImageSpace",
    "GetCellNorthRotation": "GetCellNorthRotation",
    "GetPlayerRegions": "GetPlayerRegions",
    "GetPlayerPerks": "GetPlayerPerks",
    "GetEffectFlag": "GetEffectFlag (FO4 bits)",
    "SetEffectFlag": "SetEffectFlag (FO4 bits)",
    "GetActorMovementFlags": "GetActorMovementFlags (FO4 bits)",
    "GetQuests": "GetQuests",
    "GetObjectiveTargets": "GetObjectiveTargets (conditions not tested)",
    "GetObjectiveHasTarget": "GetObjectiveHasTarget",
    "GetImpactDataModel": "GetImpactDataModel",
    "SetImpactDataModel": "SetImpactDataModel",
    "GetGameVolume": "GetGameVolume (by sound category)",
    "IsSoundPlaying": "IsSoundPlaying",
    # --- 0.5.0 ---
    "GetNthPerkEntryType": "GetNthPerkEntryType",
    "GetNthPerkEntryFunction": "GetNthPerkEntryFunction (FO4 ids)",
    "GetNthPerkEntryForm": "GetNthPerkEntryForm",
    "SetNthPerkEntryForm": "SetNthPerkEntryForm",
    "GetNthPerkEntryValue1": "GetNthPerkEntryValue1",
    "SetNthPerkEntryValue1": "SetNthPerkEntryValue1",
    "GetNthPerkEntryValue2": "GetNthPerkEntryValue2",
    "SetNthPerkEntryValue2": "SetNthPerkEntryValue2",
    "GetNthPerkEntryString": "GetNthPerkEntryString",
}


# JIP functions in PMM's areas for New Vegas systems FO4 doesn't have (on top of Big Iron's
# FNV_ONLY patterns).
PMM_FNV_ONLY = {
    "GetRaceAgeRace": "FNV age races", "SetRaceAgeRace": "FNV age races",
    "GetMapMarkerRep": "FNV reputation", "SetMapMarkerRep": "FNV reputation",
    "GetLoadScreenType": "FNV load-screen types", "SetLoadScreenType": "FNV load-screen types",
    "GetLoadScreenTypeTextRGB": "FNV load-screen types", "SetLoadScreenTypeTextRGB": "FNV load-screen types",
    "GetLoadScreenTexture": "FO4 load screens are 3D models", "SetLoadScreenTexture": "FO4 load screens are 3D models",
    "GetActorDiveBreath": "FNV underwater breath", "SetActorDiveBreath": "FNV underwater breath",
    "GetArmorEffectiveDT": "FNV damage threshold", "ToggleDetectionFix": "patch for an FNV bug",
    "GetActorUnarmedEffect": "FNV unarmed effect", "SetActorUnarmedEffect": "FNV unarmed effect",
}

# Need an event-dispatch system (JIP's SetOn*EventHandler); FO4 Papyrus already has native
# events for several of these (OnHit, OnCripple, menu events...).
NEEDS_EVENTS = "SetOn"


def load_big_iron(path: Path):
    spec = importlib.util.spec_from_file_location("big_iron_triage", path / "tools" / "triage.py")
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def main() -> None:
    bi_root = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT.parent / "big-iron-script-extender"
    bi = load_big_iron(bi_root)
    jip = [l.strip() for l in (ROOT / "tools" / "data" / "jip_functions.txt").read_text().splitlines() if l.strip()]

    clash = sorted(set(PORTED) & set(bi.PORTED))
    if clash:
        sys.exit(f"Implemented in both plugins: {clash}")

    rows = []
    for n in jip:
        area = bi.area_of(n)
        if area not in bi.PMM_AREAS or n in bi.PORTED:
            continue
        if n in PORTED:
            rows.append((n, "Ported", PORTED[n], area))
        elif n in bi.VANILLA:
            rows.append((n, "Vanilla/F4SE", bi.VANILLA[n], area))
        elif any(__import__("re").search(p, n) for p in bi.FNV_ONLY):
            rows.append((n, "FNV-only", "", area))
        elif n in PMM_FNV_ONLY:
            rows.append((n, "FNV-only", PMM_FNV_ONLY[n], area))
        elif n.startswith(NEEDS_EVENTS):
            rows.append((n, "Needs events", "event-handler system not built yet", area))
        else:
            rows.append((n, "Planned", "", area))

    wrong_area = sorted(n for n in PORTED if bi.area_of(n) not in bi.PMM_AREAS)
    if wrong_area:
        sys.exit(f"Ported here but in a Big Iron area: {wrong_area}")

    counts = defaultdict(int)
    for r in rows:
        counts[r[1]] += 1

    out = [
        "# PMM JIP function map",
        "",
        "JIP LN NVSE functions (57.30) in the areas PMM JIP F4SE owns: "
        + ", ".join(sorted(bi.PMM_AREAS)) + ".",
        "Everything else (and all JohnnyGuitar functions) belongs to Big Iron; see its",
        "docs/FUNCTION_MAP.md. Generated by `tools/triage.py`; edit that script, not this file.",
        "",
        "Planned = has an FO4 counterpart but needs engine internals CommonLibF4 doesn't map yet",
        "(reverse engineering), or game-thread work beyond plain data edits.",
        "",
        "| Status | Count |",
        "|---|---|",
    ]
    for s in ["Ported", "Planned", "Needs events", "Vanilla/F4SE", "FNV-only"]:
        out.append(f"| {s} | {counts[s]} |")
    out.append("")
    for status in ["Ported", "Planned", "Needs events", "Vanilla/F4SE", "FNV-only"]:
        group = [r for r in rows if r[1] == status]
        if not group:
            continue
        out += [f"## {status} ({len(group)})", ""]
        by_area = defaultdict(list)
        for r in group:
            by_area[r[3]].append(r)
        for area in sorted(by_area):
            out += [f"### {area}", "", "| JIP function | PMMJIP / equivalent |", "|---|---|"]
            for n, _, eq, _ in sorted(by_area[area], key=lambda r: r[0].lower()):
                out.append(f"| {n} | {eq} |")
            out.append("")

    dest = ROOT / "docs" / "FUNCTION_MAP.md"
    dest.write_text("\n".join(out), encoding="utf-8")
    print(dict(counts), "->", dest)


if __name__ == "__main__":
    main()
