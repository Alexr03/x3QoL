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

- **A feature that ran without a fault but whose effect nothing confirmed** ("No fault only") is in
  the menu, switched off by default. One that was never run in the game is hidden.
- **One commit can hold two features** when they were tested in the same start of the game; the
  message says what was seen of each.

## 1. No vignette

The title blends named exposure profiles ("spotmeter") per game state in one function, RVA
`0x496970`. For each state it looks the profile up by the joaat hash of its name
(`0x494D20(manager at 0xAF468C0, hash)`), loads a weight and applies it (`0x52A9890(profile,
weight, -1)`). Two of them darken the corners:

| Profile | Hash | Applied behind | Bytes | Patched |
| --- | --- | --- | --- | --- |
| `spotmeter_aiming` | `0x1791BD90` | `jne` at RVA `0x496AB6` (byte at `0x7B97AAC` is 1 while aiming) | `75 27` | `EB 27` |
| `spotmeter_fast` | `0xF2B6FE6C` | `jne` at RVA `0x496B51` (bit `0x40` of the flags at `0x7B97AA8`) | `75 43` | `EB 43` |

x3QoL makes each jump unconditional, so the profile is never applied, and writes the `75` back when
the switch goes off. Each site is checked by the hash of the jump and the bytes behind it (14 and 9
bytes, unique in the executable). The weights are floats at `0x7B97A84` (aiming) and `0x7B97AA0`
(fast). This is not the general vignette (a tint in a shader), and the stealth, phone, first-person
and cutscene profiles are left alone.

The facts are from [SomeBuddy23/vi-vignette](https://github.com/SomeBuddy23/vi-vignette) (GPL-3.0,
commit `d7aa696`; no code taken), which has them from ProjectLeonida/mandy's `docs/vi_patch.md`
(that repository is no longer readable). Both sites were checked against our executable.

**Seen, 2026-12-09:** the patch goes in and comes out (`jumps 75 75` -> `eb eb` -> `75 75` in
`x3qol-test.log`) and the game ran on with it, at speed too (the game's own `fast` flag was 1 with
weight 0.04 in a car). **Not seen: the picture.** The player had no gun to aim (the weapon x3Vice's
test gives is thrown), the car never got fast under the bridge it spawned at, and writing the
game's aiming and speed state by hand (`0x7B97AAC` = 1, weights 1.0, on every tick) changed nothing
visible with or without the patch, so that state is written by the game after our tick. To see it:
aim a gun with the switch off and on. vi-vignette's author reports the same two bytes working.

## 3. Nap anywhere

`CLOCK::ADVANCE_CLOCK_TIME_TO(hour, minute, second)` moves the clock forward to a time of day, into
the next day when that time has passed (seen: day 5 17:00 -> day 6 14:00). `CLOCK::SET_CLOCK_TIME`
sets the time and leaves the date. Nap uses the first, so days go by as they would.

**Only the clock moves.** The game's own rest (health, the workout recovery) is a script function
that was not looked for; nap does not call it.

The fade is `CAMERA::_INITIATE_SCREEN_FADE_OUT(id, ms, r, g, b, spinner, hash, easing)` and
`_REVOKE_SCREEN_FADE_OUT(id, ms, easing)`: read from the executable by an agent, they keep a
request under the pair (calling script thread, id), the screen goes black on the first request and
comes back when the last is taken away. x3QoL passes its own id `0x78335130`, 600 ms, black, no
spinner, joaat("default") `0xE4DF46D5` and easing 0 (the easing is an index into a table of
functions with no bounds check: only 0 is passed). Because the tick rides on whichever script
called a native, the revoke is repeated on every tick until `IS_SCREEN_FADED_IN`: from another
thread than the one that asked, it does nothing. A script thread that ends takes its requests with
it, so the screen cannot stay black for good.

**Seen, 2026-12-09** (`x3qol-test.log`, step `nap`): `clock before: day 7, 16:58` -> `nap: the
screen was black after 594 ms` -> `clock black: day 8, 07:00; screen faded out 1` -> `clock after:
day 8, 07:00; faded out 0, in 1`.
