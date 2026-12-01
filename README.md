# PMM JIP F4SE

An F4SE plugin that brings JIP LN NVSE functions to Fallout 4 Papyrus. It is the companion to
[Big Iron Script Extender](https://github.com/becibis2/big-iron-script-extender): the two split the JIP LN catalogue by
area so no function is implemented twice, and PMM JIP uses Big Iron's services when both are
installed.

| Plugin | Owns |
|---|---|
| Big Iron (`BigIron.psc`) | All JohnnyGuitar functions; JIP math, strings, files/INI, forms, refs & physics, weapons, items, UI, aux variables |
| PMM JIP (`PMMJIP.psc`) | JIP actors & AI, cells/world/weather, quests & messages, sound & music, models/nodes/textures, events |

The split is defined once, in Big Iron's `tools/triage.py` (`PMM_AREAS`). This repo's
`tools/triage.py` reads it and refuses to build the map if a function is implemented in both.
See [docs/FUNCTION_MAP.md](docs/FUNCTION_MAP.md) for the status of every function PMM JIP owns.

```papyrus
Int[] xy = PMMJIP.GetCellCoords()
Form climate = PMMJIP.GetCurrentClimate()
Weather w = PMMJIP.GetClimateNthWeatherType(climate, 0)
Float buffs = PMMJIP.GetActorValueModifier(Game.GetPlayer(), Game.GetHealthAV())
```

## Working with Big Iron

Big Iron publishes a C-ABI interface, `BigIronAPI::Interface001` (`src/BigIronAPI.h`, a copy of
Big Iron's `include/BigIronAPI.h`). PMM JIP listens for it at load, and on F4SE's
`kPostPostLoad` writes and reads back a temporary aux variable through it. If that round trip
passes, `PMMJIP.IsBigIronLinked()` is true and the plugins share one aux-variable store.
Without Big Iron, PMM JIP runs standalone and the link reports false.

## Requirements

- Fallout 4 1.11.240 (Anniversary / next-gen) and F4SE 0.7.x
- [Address Library for F4SE](https://www.nexusmods.com/fallout4/mods/47327)
- Big Iron Script Extender: optional, but recommended

## Building

Visual Studio 2022+ with the C++ workload, and xmake 3.0+ (a portable copy can sit in
`tools\xmake\`, which is gitignored).

```bat
git clone --recurse-submodules https://github.com/becibis2/pmm-jip-f4se
cd pmm-jip-f4se
xmake f -p windows -a x64 -m releasedbg
xmake build PMMJIP
```

Run xmake from cmd/PowerShell, not Git Bash, or it picks the mingw platform and fails to
build packages. The DLL lands in `build\windows\x64\releasedbg\PMMJIP.dll`.

The scripts compile with the Creation Kit's PapyrusCompiler and `Institute_Papyrus_Flags.flg`.
Import order: `scripts\Source\User`, Big Iron's `scripts\Source\User` (the test script calls
Big Iron), `Data\Scripts\Source`, then the vanilla sources extracted from
`Data\Scripts\Source\Base\Base.zip`.

## Install layout

```
Data\F4SE\Plugins\PMMJIP.dll
Data\Scripts\PMMJIP.pex
Data\Scripts\PMMJIPTest.pex        (optional self-test: cgf "PMMJIPTest.Run")
Data\Scripts\Source\User\PMMJIP.psc
```

## License

GPL-3.0-or-later with the CommonLibF4 modding exception (see `EXCEPTIONS`), because the plugin
links CommonLibF4. Behaviour follows JIP LN NVSE (GPL-3.0); no NVSE code is used.
