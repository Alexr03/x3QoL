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
`g_features` in `src/features.cpp`: its ini key, menu row, tick, action and test step.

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

## 4. Fitness lasts longer

The decay is in a compiled game script, not in native code. Its numbers are data: the global at RVA
`0x9E24FD8` points at a `0x38`-byte settings object loaded from the game's data (ten u32 at `+0`,
seen `72 72 72 72 24 12 72 72 24 0`; a table of characters at `+0x28` capacity, `+0x30` groups).
The table is groups of `0x710` bytes: 16 control bytes (a slot is used when its byte is below
`0x80`), then 16 entries of `0x70` bytes. An entry is one protagonist (`+0` hash: Jason
`0x072B3FF4`, Lucia `0xD058819F`) with four arrays of 24-byte level items (count, pointer):
category 0 Cardio at `+0x0C/+0x10`, category 1 Strength at `+0x2C/+0x30`, 2 at `+0x1C/+0x20`, 3 at
`+0x3C/+0x40`. A level item is `{u64 name hash, u32 points threshold, u32 window hours at +0x0C,
u32, u32 flag}`. Seen: Cardio hours 120 120 96 96, Strength 72 72 72 48 (Lucia has a fifth, 48).

An agent decoded the script in the running game (its code calls native `0xA55825FFCF7E16EF`, RVA
`0x4500D40`, which returns the settings pointer; nothing is cached). The script keeps timers as
`{deadline in clock seconds, kind}` and arms them with `CLOCK::_ADD_TO_SECONDS_SINCE_BASE_YEAR`
(RVA `0x3CCD720`), hours taken from: the level item's `+0x0C` for Strength (timer kind 1); the
settings' `+0x0C` at some sites and the level item's `+0x0C` at another for Cardio (kind 0). The
settings' `+0x14` (12) is another timer, not touched. Fallbacks in the bytecode (72/48 and
120/96/72) are used only when an item is missing.

x3QoL multiplies exactly those hours (the settings' `+0x0C` and every Cardio and Strength level
item of both characters), once a second, remembers the game's own values and writes them back at
1x. "Never" is 20,000 hours: the hours are added to 32-bit seconds. Limits: a window that is
already running keeps its end (deadlines are absolute), and what the script does when a window
ends, and with which hours it arms the next, was not decoded.

## 12. No forced braking (research)

Not pinned down from the executable. The candidate is the "bring vehicle to halt" system: three
natives, `VEHICLE::BRING_VEHICLE_TO_HALT` (`0x61CD95DFD9F4170F`, RVA `0x4A7F340`),
`_BRING_VEHICLE_TO_HALT_MS` (`0xCC88631CFFBC6758`, `0x4A7F2D0`) and `_BRING_VEHICLE_TO_HALT_FOR_PED`
(`0x12F6388599A76A09`, `0x4A7F240`), all ending in one setter (`0x3D55610`) that hangs a halt
object on the vehicle (`+0x4F` active, `+0x50` stop asked); its update writes throttle 0 and the
brake into the vehicle's inputs. `STOP_BRINGING_VEHICLE_TO_HALT` (`0x0225E7D183F9CCF4`, RVA
`0x4A958C0`) ends it, `IS_VEHICLE_BEING_BROUGHT_TO_HALT` (`0xFC25F193BFBAD843`, RVA `0x4A89E60`)
reads it. Scripts also use these to stop the car at mission destinations. Thirty-four functions
write the brake input (key `0x0E83633C` through `0x5299A50`); only the halt ones were read.

## 13. Guns on your back (research: not found)

The code that makes people react to a long gun on the back was not found by reading the executable
(about 40 minutes, nothing run). Names are hashed and crimes are data: an object with a joaat name
at `+0xC0` going through generic code, and no "carrying a weapon" crime is built from a constant.
What was established, for the next try:

- `LAW::SUPPRESS_CRIME_THIS_FRAME` (`0x2A828C7687AE881B`, RVA `0x03E926E0`; ped, crime hash, p2 < 9,
  p3 <= p2) adds to the ped's tracker at law component `+0xF70`; "is this crime suppressed" is
  `0x30180A0(tracker, hash)` and `0x14A70B0(tracker, crime)`.
- Shocking events have small integer types (`0x51`..`0x1C4`, `0x1F8`..), read with
  `EVENT::IS_SHOCKING_EVENT_IN_SPHERE` (`0xF9F29CAB624B81E9`, RVA `0x03C0EF50`) and removed with
  `REMOVE_ALL_SHOCKING_EVENTS_OF_TYPE` (`0xAC7B6F4BEE778C22`, RVA `0x03C109F0`).
- The sling points are `human_sling_back_right` `0x6378D9B9` and `human_sling_back` `0x3A38606A`;
  `0x108BDE0(hash)` tests for a back point, `0x255E6C0` for a slot in use on one.
- Everything that would switch it off for certain is too broad (peds ignore the player, no
  witnesses, no shocking events at all).

Next lead: stand near people with and without a slung long gun and compare (a) the hashes passing
through the two "is suppressed" functions, (b) which shocking event types are in a 30 m sphere.
The one seen only with the gun is the thing to suppress each tick.

## 14. Load where you saved (research)

The save holds the position. At save time `0x2882100` writes a `0xB0` record (position at `+0x10`,
probably heading at `+0x24`) kept on the player's info at `+0x2E40`; after a load `0x28822C0`
applies it (so the engine itself first puts the player where they saved; a script then moves them
to the fixed place: inferred). Natives, read in the bytes:
`PLAYER::_SAVE_GET_PLAYER_RESPAWN_COORDS` (`0x96B4308CDB2AFE46`, RVA `0x4461C00`) returns the
record's position, zero with no record; `SCRIPT::_SAVEGAME_IS_LOAD_PENDING` (`0x91C7DC428878E14F`,
RVA `0x4461D70`); `SCRIPT::_SAVEGAME_IS_RESTORE_PENDING(int*, int*)` (`0x32F9620FEFF5CD24`, RVA
`0x4461DC0`); `MISC::_IS_SAVE_IN_PROGRESS` (`0xF5B05E48C919637E`, RVA `0x44600C0`). The record is
freed at the next save. Design: read the coordinates once the world is up after a load, wait until
the game has placed the player (screen in, no teleport), then go there with the engine teleport if
it is more than 30 m away, once per load. A save made in a mission is the risk.

## 2. Radio keys

`_CHANGE_ENTITY_RADIO_STATION` is not the way (it takes another kind of object and returned 0).
What works: `AUDIO::_PUSH_PLAYER_RADIO_OVERRIDE(request*)` (`0x9D27516D9F8BE4F7`, RVA `0x04BF7570`)
with a `0x40`-byte request: priority 4 at `+0x08`, the station's name hash at `+0x0C`
(`GET_RADIO_STATION_NAME(index)` returns that hash, not text), -1 at `+0x24` and `+0x28`, bytes
`1 0 0 1 1 1` from `+0x2C`. Read back with `GET_PLAYER_RADIO_STATION_INDEX`. 23 stations were
unlocked in the test save. The title's own "next station" function is at RVA `0x36A7860` (unused).

## 5 and 8. Weapons for both, keep found weapons

One switch. The give is Kerosene's direct call of `WEAPON::VI_GIVE_ITEM_TO_PED_ASYNC` (MIT,
`src/spawn.cpp` at `ceb9154`): no script function is written anywhere. The game's thread block for
the script context was slot 23 here. The task type whose token the give needs
(`0xB160382E3F59FF92`) was in the first program tried. Pin `0x381A110`, unpin `0x205D410`; a task
still running after 5 s is left pinned. The last cell of the item block is 0: carried only if there
is room, else refused, nothing dropped.

No weapon table is shipped (Kerosene's is made from the game's text data). x3QoL learns guns as the
player holds them (`GET_CURRENT_PED_WEAPON`, not `group_thrown` `0x5C4C5883` or `group_melee`
`0xD49321D4`), keeps them in `shared_weapon_list`, and gives each missing one once per ped. So a gun
bought for one protagonist reaches the other only after the first has had it in hand, and a found
gun cannot be told from a bought one. Upgrades and attachments: no reference reads or gives them;
`INVENTORY::_INVENTORY_ADD_ITEM_BY_GUID` (`0x89A26B655BE4EE2C`) is the untried lead. Why found
weapons vanish was not traced (`_INVENTORY_USE_MISSION_INVENTORY`, `_GIVE_WEAPON_COLLECTION_TO_PED`
are the suspects). The test pistol (`0x9B877501`) stayed with the player for those sessions; the
game was not saved.

## 6. Money in steps

See the comment in `src/features.cpp`. Programs `0x17CA1D94` (the one beside the `atm` constants) and
`0x08D17348` each hold a copy of the chooser; their code is at the allocation's region start
`+0x180`, name hash at `+0x10`, found by walking read-write regions. Code offsets: the 500 ms
operand `0x1E9B3E` / `0x88AE02`, the table's `push 0` `0x88648` / `0x131D28`, entry 5 `0x88626` /
`0x131D06`, entry 6 `0x88638` / `0x131D18`. An operand byte is `(value byte * 0x65) ^ key[i]`, key
`85 94 A7 B6`. With the wait at 0 the repeat delay starts shrinking at the press, so a long tap may
step twice: untested.

## 7. Fair registration fees

The fee function is in program `0x08D17348` at code offset `0x77CBE8`; it reads the catalog amount
under cost key `0xF84593A4` for the vehicle's item variant (1000 when there is none). Catalog:
global at RVA `0xABB9AA8`, items at `+0x30` (40 bytes each, u16 count at `+0x38`): key `+0`, costs
`+0x18` (48 bytes each, count `+0x20`): cost key `+0`, amounts `+0x10` as `{currency, amount}`. 255
fees, 250 to 100,000, a quarter of the buy price (`0xC96FEC6B`) at the median. The menu's "Sell
Value" comes from script function `0x191847` through engine methods and was not traced;
`GET_VEHICLE_MODEL_VALUE` gave 0 for the test car's model. Hence a percentage, not a cap.

## 9. Fast travel

`PLAYER::START_PLAYER_TELEPORT(player index, x y z, heading, 1, 1, 1, 0, 0, 1)` inside the fade,
which waits for `IS_PLAYER_TELEPORT_ACTIVE` to end. It moved the player in a car and put them on
the ground. Safehouses: Kerosene's location data has none and no native lists blips, so there is
only the waypoint (`MAP::IS_WAYPOINT_ACTIVE`, `_GET_WAYPOINT_COORDS`).

## 10. First person

After Kerosene (`src/firstperson.cpp`, MIT; it credits ChuangHoward902/first-person-native, MIT):
a detour on the view-switch function at RVA `0xAA00F0` writes the requested mode (2) at the camera
component's `+0xA8`; the mode is read at `+0x98`. larp has a first person of its own on F7.

## 11. Quiet partner

`PLAYER::_GET_PARTNER_PED` gives the other protagonist's ped (it had one in free roam).
`STOP_PED_SPEAKING(ped, 1)` set what `IS_AMBIENT_SPEECH_DISABLED` reads. Applied once a second.

## Choices made at the end (2026-12-09)

- Weapons for both is off by default though it was seen working: it changes the save.
- Registration fees became a percentage of the game's fee (default 100), since no sale price was found.
- Money chooser step defaults to the game's $1, not the plan's $100: its effect was not seen.
- Fast travel has the waypoint only. Load where you saved stays hidden.
- 15 (skip the walk and talk) had a native lookup only, no agent: nothing general exists to switch.
- Game starts used: 1 skeleton, 3 for vignette/nap/radio/fitness probe, 5 for everything else.

## 15. Skip the walk and talk (research: not possible with what was found)

Research only, by native lookup; nothing was built or run. The walking conversations are part of
each mission's own script: there is no engine switch for "the walk", and the natives with SKIP in
their name are for radio, render targets and one for speech,
`AUDIO::SKIP_TO_NEXT_SCRIPTED_CONVERSATION_LINE(int)` (`0x859E14FF699C0194`, RVA `0x04BF98B0`, 1
cell). That one could hurry the talk on a key, but the walk is paced by the script, which waits
for the conversation and for the place, so the player would still walk. Doing it properly means
reading each mission's script for its checkpoint and jumping there: a feature of its own, per
mission. Next lead: with `native-trace`, see what a mission's start calls while the two walk
(`IS_SCRIPTED_CONVERSATION_ONGOING`, RVA `0x04BF6970`, has 1321 call sites), then try the skip
native on a key during one.

In the status table, 8 and 14 are "No fault only": both ran in the game without a fault, 8 with
nothing played that would show a found gun kept, 14 reading a zero position and so doing nothing.

## Test steps for 13 and 15

`X3QOL_TEST=guns` lists the shocking event types within 30 m of the player
(`IS_SHOCKING_EVENT_IN_SPHERE` for types `0x51`..`0x1C4` and `0x1F8`..`0x260`); in a parked car in
town, no gun on the back, it found one, `0xf2`. Run it again near people with a long gun slung: a
type that appears only then is the reaction. `X3QOL_TEST=talk` counts the ticks on which
`_IS_ANY_SPEECH_OR_CONVERSATION_PLAYING(0)` is true over three seconds (0 of 81 in free roam).
Both only read.

## The last run (2026-12-09)

The installed build ran all seventeen test steps in one start, in a car, with the shipped
`x3qol.ini`: no fault. One difference from earlier runs: the money step was set in one of the two
script programs, not both (the log names which); the other was not loaded or not as expected at
that moment, which is the case the code leaves alone. The setting is applied again every five
seconds, so a program loaded later is caught then.

## 13 and 15, tried in the game (2026-12-09)

**13.** Step `slung` (`X3QOL_TEST=slung`, on foot): event types within 30 m for 8 s; then long guns
are given one after another until `HAS_PED_GOT_WEAPON` says the player has one (the first hash
tried, `0xB4CEB6BD`, reported done but never arrived; `0xA13BCF8E` did, and went into the hands);
types for 12 s with it in hand; `SET_CURRENT_PED_WEAPON(ped, unarmed, 1, 0, 0, 0, 0)` puts it on the
back (in hand read `0x5595784F`, still owned); types for 20 s more. First run, people near: `7e` and
`f4` appeared with the rifle in hand (`b0`, `f7` came and went by themselves). Second run, the same
spot but nobody within 30 m: no type in any state. Not answered: what appears with the gun slung
near people. The step is the tool for it: stand in a crowd and run it. If a type shows only when
slung, `EVENT::REMOVE_ALL_SHOCKING_EVENTS_OF_TYPE(type, 0)` each tick is the switch to try (its
native is already in the table). The rifle stayed with the player for those sessions; not saved.

**15.** `skip_talk` (hidden) with `skip_talk_key` (221, `]`): calls
`SKIP_TO_NEXT_SCRIPTED_CONVERSATION_LINE(0)`. The argument 0 is a guess. No fault with nothing
playing. To finish it: press it during a mission's walk and watch whether the line and the script
move on.

## 14, second try, and the autosave (2026-12-09)

`_SAVE_GET_PLAYER_RESPAWN_COORDS` answers during the load and reads zero later, so the feature now
polls it four times a second from its first tick and keeps the first non-zero place. Seen:
`-1218.6 -1380.4 2.7`, with the player loaded 5 m away. For this autosave the game already loads
where it saved; the case the feature is for (a save the scripts move you away from, such as one
made in a mission or far from a safehouse) was not found to test.

**The game autosaved during the tests.** That place is where the previous test run left the
player, and the autosave container (`SARC0015`) carries the night's times. So what the tests did
in free roam may be in the autosave: the clock moved on some days, a pistol (`0x9B877501`) and a
rifle (`0xA13BCF8E`) were given, and `0x362C337E` and others may have been touched. The five
manual saves (`SARC0000` to `SARC0004`) were not written (last changed 2026-12-07). `Launch.ps1`
copied the saves to `D:\larp-save-backups\7952987A-<date>-<time>` before every start; the first
folder of 2026-12-09 there is the state before this work.

`X3QOL_TEST=savedmove` gives the feature a stand-in place 150 m east, as if read during a load: the
feature waited its three steady seconds and went there by itself (2026-12-09). What is left to
see is the two halves together, on a save the game moves the player away from.

## Driven by hand, 2026-12-09 (the user awake)

- **Switch of protagonist**: x3Vice's extra 30 (`X3VICE_FEATURE_TEST_ONLY=30`) switches about 100 s
  after the world is up. Step `watch` logs who the player is; step `drive` takes commands from
  `x3qol-cmd.txt` (`go X Y`, `who`, `end`).
- **`0x9B877501` is the Vom Feuer VF5 SMG**, not a pistol as the test steps call it.
- **Gun shop**: Phil's Ammu-Nation, door near `-1790 -2473 4.9` (Kerosene's list has it at
  `-1812 -2462.6`). The case inside shows `F VIEW`, then Space buys and equips. The weapon wheel is
  Tab held, the right stick (I J K L) picks, releasing Tab draws.
- **A bought gun seems shared by the game itself**: after buying the revolver (`0x63900E61`) as one
  protagonist, the other's wheel had it with the same ammunition and x3QoL had given nothing. Seen
  once; the SMG on both came from x3QoL.
- **ATM**: the map's Robberies > Towable ATMs lists 168; Space sets the destination, which the
  waypoint natives see. `F` at the machine, Withdraw, left and right adjust.
- **The menu needs a key held about 0.2 s** when keys are sent by a script: 0.1 s presses of Down
  were lost at times.
- **Fast travel to a marker on an object** lands on top of it (the ATM): the ground search takes
  the object's top.
- The registration screen was not opened: where a vehicle is registered was not looked for.

## Nap as the game's own rest: where it stands (2026-12-09)

The user wants Nap to be the game's own rest, not the clock skip. No native does a rest; it is
script. The script files on disk (`script.rpf`, `story000_script.rpf`) are encrypted and no tool
for them is on this PC, so the code was read from the running game with the scanners in
`%TEMP%\x3qol\fees` (`pushscan.py`, `enc.py`, `fn.py`, `lst.py`).

- The literal `timelapse_sleep` (`0x7D62031E`, name from ScriptHook VI's script hash list) is
  pushed once in loaded code. The function round it is a method of a script object (it reads its
  state through `this`, fields near `+0x3c08`), and picks the sound set `timelapse_sleep` or
  another (`0x22507A5A`) by a flag: so the game has one "timelapse" object that the rest uses, with
  a sleeping and a non-sleeping kind. It was loaded in free roam, away from a safehouse.
- `ADVANCE_CLOCK_TIME_TO` has 6 call sites loaded, `ADD_TO_CLOCK_TIME` 9, `_REQUEST_SCRIPT_SAVE` 1,
  `_RESTORE_PED_STAMINA` 3.
- Not found yet: the timelapse's entry (which method starts it, with what hours or target time),
  its object, and which program it is in. Calling it needs a script function call from the mod,
  which x3QoL does not have (x3Vice does, in `script_calls.rs`).
- Next step, either: list the callers of that method and of the loaded `ADVANCE_CLOCK_TIME_TO`
  sites, or run `native-trace` once while sleeping in a safehouse bed and read the order of calls.
- Read later that day: the loaded function with five of the six `ADVANCE_CLOCK_TIME_TO` calls is
  not the rest. It is a small time skip: between 17:30 and 21:00 it goes to 21:00, between 05:00
  and 07:30 to 08:00, otherwise one or two hours on, then `AUDIO::SKIP_RADIO_FORWARD`. So the
  game's own skips use the same native Nap uses; the rest's extra work (the timelapse object, the
  save, health) is elsewhere and still not read.
- Traced in the game (native-trace, 63 clock, fade, save and stamina natives), in the penthouse:
  a travel to a point outside the tower's floor ended in a black screen with a loading spinner and
  the player back on the terrace (`0.2 -902.7 184.4`), hours later. Most likely a fall and the
  game's respawn; it was not a bed. The order of calls: `CLOCK::PAUSE_CLOCK(1)`,
  `MISC::SET_TIME_SCALE(0.25)`, the screen fade out, `SET_TIME_SCALE(1.0)`,
  `CLOCK::ADVANCE_CLOCK_TIME_TO(21, 10, 20)`, `PED::_RESTORE_PED_STAMINA(ped, 1.0)`, fade in,
  `PAUSE_CLOCK(0)`, `MISC::_REQUEST_SCRIPT_SAVE`. So the short time skip read above is the one
  after a respawn (hour moved on, minutes kept), and the game's own skip is a fade round
  `ADVANCE_CLOCK_TIME_TO`, which is what Nap does. The bed's sleep was not traced: no bed was
  found (the map marks none; the penthouse is large). The `drive` step now takes `at X Y Z`.
- Do not travel to a guessed point high in a building: outside the floor it is a fall.
- The penthouse, top floor (`z 184.4`), found by hopping with `drive`'s `at X Y Z` and reading the
  flat map (about 18 map pixels a metre at 3440 wide, north up; the lift is at `-13.6 -947.3`):
  a spa with a plunge pool at `5.9 -951.2` (the blue rectangle on the map), a changing room with
  the `F CHANGE` wardrobe at `2.8 -950.6`, a bedroom at `5.7 -938.3` with its bathroom at
  `8.1 -942.7`. The bed there (about `4.1 -939.6`) showed no prompt from its side or foot, so no
  sleep was traced. `30 -957` is outside the floor. Other beds (upstairs) were not looked for.
- Where registration might be: the map's Vehicles list (V, the car icon) has Wyman's Auto Salvage,
  Mod Shops, Pay 'n' Sprays, Gas Stations, Car Washes, Electric Chargers, Garages, and the
  drop-offs Randy and Moses. None is named registration; a mod shop, a Pay 'n' Spray or a garage
  with a car that is not the player's is the guess. Not tried: it needs a car taken there and
  paid for from the user's money. The money list (Robberies) names no stash.
