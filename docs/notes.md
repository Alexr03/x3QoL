# x3QoL: how it works

Notes for people changing x3QoL, and the record of what was tried. Everything here is for build
1.0.2.1 (`game_scarlett_master.exe`, 120,181,760 bytes). RVAs are in the title's image; add
`0x140000000` for the address a disassembler shows.

## Choices the plan left open

- **Tick natives.** x3GPS rides on `PLAYER_PED_ID`, `GET_GAME_TIMER`, `GET_FRAME_TIME` and
  `_CAN_PED_ENTER_MOBILE_PHONE_STATE`. A handler can be detoured once, and both mods are installed
  together, so x3QoL rides on six others: `PLAYER_ID`, `DOES_ENTITY_EXIST`, `IS_ENTITY_DEAD`,
  `IS_PLAYER_PLAYING`, `GET_FRAME_COUNT`, `GET_ENTITY_COORDS`.
- **How a native's address is checked.** Not by the bytes at its start (another mod may have
  detoured it) but by the native's hash, which every handler carries in its own code (`movabs rcx,
  <hash>` on its "tell me who you are" path). `Call::run` looks for it in the handler's first
  `0x400` bytes before the first call; `scripts/check-addresses.py` does the same on disk.
- **`show_unfinished = 1`** in `x3qol.ini` shows the rows of features that were built but not seen
  working. They are hidden and off without it.

## The core (feature 0)

As x3GPS: a worker thread waits for the title's image (by its `SizeOfImage`), detours the tick
natives, and from then on a call of one of them from the title's own code runs `on_tick`, at most
60 times a second. The settings are read from `x3qol.ini` twice a second. A feature is one row of
`g_features` in `features.cpp`: its ini key, menu row, tick, action and test step.

Native calls go through `Call` (argument cells, result cells; an entity handle is two cells, a
vector comes back as three floats packed in two cells). Each runs under a fault guard that gives
the natives' lock back; a fault turns the calling feature off (`FAULT` in its menu row) and the
rest keep running. The game's memory is read with `peek` and written with `poke` (data) or `patch`
(code, only where the bytes hash to what is expected).

`X3QOL_TEST=<id>,<id>` runs test steps on the tick once the player's ped has existed for
`X3QOL_TEST_AFTER` seconds (60). Each step is named in `x3qol-test.log` before it runs.
