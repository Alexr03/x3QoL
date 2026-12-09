# x3QoL: the plan

x3QoL is one mod holding many small quality-of-life improvements for the game's story mode. Each is
a switch of its own, so a player takes the ones they want.

This file says what to build, in what order, and when a feature counts as done. The status table at
the end is kept up to date as the work goes: it is the record of what is real.

## What it is

- **A standalone DLL**, `x3QoL.dll`, for larp's mods folder (`%LOCALAPPDATA%\larp\mods`), with
  `x3qol.ini` and `x3qol.log` beside it. No script extender. Game build 1.0.2.1 only: every address
  it uses is checked by a hash of the bytes there, and a feature whose check fails is off and says
  so in the log.
- **Its own menu**, in the x3 look, opened with **End** (`open_key = 35` in the ini). Up and Down
  move, Left, Right and Enter change, Backspace or Escape close. One row per feature; a feature
  with a strength (a multiplier, a step) shows its value.
- **Built like x3GPS** (`..\x3gps`): read `x3gps.cpp`, `menu.cpp`, `native_hook.hpp` and
  `docs\gps-notes.md` first and reuse their shape. That means the worker thread that waits for the
  title, natives called at their handlers' addresses under a fault guard, a tick taken from
  detours on natives the game's scripts call, the always-on-top menu window, the ini read twice a
  second, and one log line per thing done.
- **MIT**, version `0.1.0`, with x3GPS's release workflow and packaging script under its own name.

## Features, in the order to build them

The order is "most wanted and most likely to work" first. Work down the list. A feature that is
not working after its time box is written up and left: the next one matters more than a sixth
attempt at this one.

| # | Feature | What the player gets | Where to start looking |
| --- | --- | --- | --- |
| 0 | Skeleton | The DLL loads, logs its version, ticks, and shows the menu with no features | x3GPS, copied and renamed |
| 1 | No vignette | The dark corners when aiming and driving fast are gone | `SomeBuddy23/vi-vignette` and `ProjectLeonida/mandy` `docs/vi_patch.md` say which code darkens the corners on this build. vi-vignette is GPL: read it for the facts, copy no code, and credit both in the commit and the README |
| 2 | Radio keys | A key for the next station and one for the previous, with no radio menu | `AUDIO::` natives: `GET_PLAYER_RADIO_STATION_INDEX`, `GET_NUM_UNLOCKED_RADIO_STATIONS`, `GET_RADIO_STATION_NAME`, `_CHANGE_ENTITY_RADIO_STATION`, `_PUSH_PLAYER_RADIO_OVERRIDE` |
| 3 | Nap anywhere | A menu row (and a key) that skips the clock to morning, noon, evening or night, wherever the player is: on a bench, in a car, standing | `CLOCK::` natives. `PAUSE_CLOCK` faults (x3Vice's notes); setting the time is a different call. Fade out and in round it. If the game's own "rest" gives health and workout recovery through a script function, calling that is better than only moving the clock: say which was done |
| 4 | Fitness lasts longer | Strength and Cardio fall more slowly: a multiplier, 1x (the game's own) to 10x slower, and "never" | Find where the workout window counts down or where the level drops. The Fitness app's script and the stats it reads are the way in. x3Vice found no native route for stats: expect an address |
| 5 | Weapons for both | A weapon, upgrade or attachment bought at a gun shop is given to the other protagonist too | x3Vice's `script_calls.rs` gives weapons through the game's own script function and switches character. Either hook the purchase, or compare the two inventories when the shop closes and give what is missing |
| 6 | Money in steps | The stash and ATM amount moves by $100 (settable), and holding goes faster | The slider's script: find the step of 1 |
| 7 | Fair registration fees | A registration fee no higher than a share of the car's sale price (settable, default 25 %) | The script that prices registration |
| 8 | Keep found weapons | Weapons picked up in the world stay after missions, reloads and switching character | Follows from 5: the same give route, applied to what the player picked up |
| 9 | Fast travel | Menu rows to go to each unlocked safehouse and to the waypoint, with a fade | x3Vice's teleport. `SET_ENTITY_COORDS` can wait for ever on entity jobs and must keep the ped's tasks (ScriptHook VI's notes) |
| 10 | First person | A key that switches the game's own first-person view on and off, on foot and in vehicles | Kerosene uses "the game's own built-in first-person view" (its `docs/FEATURES.md`, 0.9.0, MIT): start there. x3Vice has a camera of its own on a toggle (`ToggleFirstPerson`, `step_first_person_and_detached_cam` in `src/hook.rs`): the fallback |
| 11 | Quiet partner | The other protagonist's repeated free-roam lines are muted; cutscenes and missions are not | `AUDIO::STOP_PED_SPEAKING`, `IS_AMBIENT_SPEECH_DISABLED`, `DISABLE_PED_PAIN_AUDIO` and the ambient speech natives |
| 12 | No forced braking | The car is not stopped for the player when driving at protected people | Find what applies the brake |
| 13 | Guns on your back | People do not react to a long gun carried on the back | Find the check that makes them react |
| 14 | Load where you saved | Loading a save puts the player where they saved | Research first: say whether it can be done |
| 15 | Skip the walk and talk | The walking conversations at mission starts can be skipped after a restart | Research first: say whether it can be done |

Left out on purpose: buying houses and businesses, vehicle jobs, dialling any number, missions
locked by the relationship level. They are features of their own, not quality of life.

## The time box

Each feature gets **at most six starts of the game or about ninety minutes of work**, whichever
comes first. Then one of two things happens:

- it works: finish it (below) and go on;
- it does not: write what was found and why it stopped in `docs/notes.md` under the feature's name,
  leave its code out of the build (or in but switched off and hidden from the menu, if it is nearly
  there), set its row in the status table, commit, and go on.

Features 12 to 15 get half the box. A dead end found fast is a good result: it goes in the notes.

## When a feature is done

1. **It is a switch.** A key in `x3qol.ini` and a row in the menu. Off means the game's own
   behaviour, exactly: whatever it changed is put back when it is switched off.
2. **It is guarded.** Addresses are checked by hash before they are written; memory of the game is
   read and written under a fault guard; a fault turns that one feature off, with a log line, and
   leaves the rest running.
3. **It was seen in the game**, by the test below, and the status table says how it was seen.
4. **It has a test step** (below), so the next run can see it again.
5. **`docs/notes.md` says how it works**: the addresses, natives and offsets, and how they were
   found, so it can be redone on another build.
6. **The README lists it**, in the player's words.
7. **It is committed and pushed** on its own.

Defaults: a feature seen working ships on if it only removes an annoyance (no vignette, money
steps, quiet partner), and off if it changes the game's balance or does something only on request
(fitness, fees, fast travel, first person). A feature not seen working never ships switched on.

## Tests

**Without the game**, run at every build:

- the DLL loads in a throwaway process, creates its menu window and writes its log (as was done for
  x3GPS);
- every address the build uses is checked against `I:\VI\GTA6\game_scarlett_master.exe` on disk by
  a script (`scripts/check-addresses.py`): the bytes at each address hash to what the code expects.
  A feature cannot be committed with a failing check.

**In the game.** `X3QOL_TEST=<ids>` in the environment makes the mod run a list of steps on its
tick once the world has been up for a while, each step named in `x3qol-test.log` **before** it
runs, so a crash names the step. Each step does the feature's action and logs what it read back,
for example `radio: station 3 "..." -> 4 "..."`, `clock: 14:02 -> 18:00`, `vignette: strength 0.6
-> 0`. This is how features are tested unattended: no menu has to be driven by keys. A step proves
"did it, and the game's own state changed"; where a picture is the only proof (vignette, first
person), a screenshot is taken before and after and looked at.

A feature's status is one of:

| Status | Means |
| --- | --- |
| Seen working | Its test step read back the change, or a before and after picture shows it |
| No fault only | It ran without a fault, but nothing confirms the effect |
| Built, not seen | It compiles and its addresses check, but it was not run in the game |
| Not possible | Researched; the notes say why |
| Not started | |

## Branding and the repository

Use the `x3-brand` skill. The repository (`https://github.com/Alexr03/x3QoL`, empty at the start)
gets:

- `README.md` in that skill's layout: title banner, badges, what it does, install, the menu, the
  settings file, good to know (with every limit), build, releases, licence;
- `docs/x3qol-title.png` (banner), `docs/x3qol-menu.png` (the menu, drawn from the same sizes and
  colours as the code, by `scripts/make-images.py`), `docs/x3qol-cover.png` (16:9, the menu as its
  picture, padded);
- no screenshots of the game: pictures are drawn. If a feature can only be shown by a screenshot,
  the README says in words what it does;
- `docs/notes.md` (how each feature works) and this plan;
- `.github/workflows/release.yml` and `scripts/package-release.ps1`, as in x3GPS. **No release is
  published by this work**: no `release/` branch is pushed. The first release is the user's call.

Tagline for the banner and cover: "The small things, fixed", unless a better plain line comes up.

## Status

Updated after every feature. The last column is the proof: the log line, the picture's path under
`%TEMP%`, or the reason it stopped.

| # | Feature | Status | Default | Proof or reason |
| --- | --- | --- | --- | --- |
| 0 | Skeleton | Seen working | | Last build, 2026-12-09: all eighteen test steps in one start with the shipped `x3qol.ini`, no fault. 2026-12-09: `ticks come from PLAYER::PLAYER_ID`, step `tick: player ... at -911.2 -1232.3 3.3` in `x3qol-test.log`; the menu opened with End (full-screen picture, `%TEMP%\x3qol\menu0.png`) |
| 1 | No vignette | No fault only | off | 2026-12-09: the two jumps read back patched (`75 75` -> `eb eb`) and restored, and the game ran on, at speed too. The picture was not seen: no gun to aim, and forcing the game's aiming state showed nothing either way (notes) |
| 2 | Radio keys | Seen working | on | 2026-12-09, in a car: step `radio` read the station back after each change (2 -> 3 -> 4 -> 3, the name hash changing with it); then the real keys `.` `.` `,` logged `radio: station 2 -> 3`, `3 -> 4`, `4 -> 3`. Through `_PUSH_PLAYER_RADIO_OVERRIDE`. Not heard: the test has no sound |
| 3 | Nap anywhere | Seen working | a row to press | 2026-12-09, step `nap`: `16:58` day 7 -> `07:00` day 8, `the screen was black after 594 ms`, then faded in again. Later that day the game's own time skip was traced (a respawn in the penthouse): fade out, `ADVANCE_CLOCK_TIME_TO`, `_RESTORE_PED_STAMINA(ped, 1.0)`, fade in, script save. Nap now makes the same calls but the save: `nap: 00:01 -> 07:00 (day 14), stamina restored`, no fault. The bed's sleep was not found (the one bed reached has no prompt), so whatever else it does (health, workout recovery) is not done |
| 4 | Fitness lasts longer | No fault only | 1x | 2026-12-09, step `fitness`: the 18 workout windows read `72 120 120 96 96 ...` hours, `216 360 ...` at 3x, and the game's own again at 1x. That the level then falls more slowly was not watched (it takes game days), and what the script does when a window ends was not decoded |
| 5 | Weapons for both | Seen working | off | 2026-12-09: step `weapons` gave a pistol (`has the pistol: 0 -> 1`, done in 94 ms); with the switch on and the pistol in `shared_weapon_list`, a fresh start logged `item 9B877501 given after 62 ms`, and a gun in hand joined the list. Not seen: a switch of protagonist, a real purchase. Guns only: upgrades and attachments are not read or given Later that day, with the switch on: x3Vice switched protagonist and x3QoL logged the give of the listed gun to the new ped (`watch`: the player changed, `has it: 1`). A revolver was then bought at Phil's Ammu-Nation ($3,780); drawn, it joined the list (`63900E61 joins the shared list (2)`). After the next switch the other protagonist's weapon wheel already held that revolver and x3QoL logged no give for it: the game seems to share a bought gun by itself |
| 6 | Money in steps | Seen working | $100 | 2026-12-09, step `money`: the four edits were made in both script programs (read back: entry `f1 94 a7 b6`, wait `85 94 a7 b6`) and the game's bytes put back. No ATM or stash was opened, so the chooser itself was not seen stepping Later that day at a real ATM (Withdraw): one tap moved `$100 -> $101 -> $102` at the game's step; with `$10` set from the menu one tap moved `$122 -> $132`; set back, `$132 -> $133`. Both programs were found. Nothing was withdrawn. Then, on the final build at $100: one tap `$100 -> $200`; held, `$3,x00` after 3 s, `$9,x00` after 5 s, `$13,800` at 6.4 s, then `$4x,800`, `$9x,800`, `$13x,800` at 8, 9.5 and 11 s: hundreds first, thousands after about six seconds. The stash was not tried. Default now $100, as the plan says for a step seen working |
| 7 | Fair registration fees | Seen working | 100 % | 2026-12-09, step `fees`: 255 fees found in the item catalog, all halved (`2700 -> 1350`, `9400 -> 4700`) and put back, read from the catalog. A share of the game's own fee, not a cap by sale price: where the game's "Sell Value" comes from was not found. The registration screen was not opened |
| 8 | Keep found weapons | No fault only | off | The same switch as 5: a gun held in hand joins the list and is given again to a new ped (after a load or a switch) where there is room. Seen only as in 5; no mission end or reload was played. Not kept: thrown and melee weapons, anything beyond the carry limit |
| 9 | Fast travel | Seen working | a row to press | 2026-12-09, step `travel`: 150 m east and back by the engine teleport inside a fade (`at -1068.5 -1380.0 3.4`, then `-1218.4 -1380.0 2.7`), in a car. Step `waypoint` then set a real waypoint 120 m east (`HUD::_SET_NEW_WAYPOINT_AT_COORD`) and the menu row's own function took the player to it on foot (`-1213.6` -> `-1093.6 -1381.5 3.7`) and back. To the waypoint only. Safehouses: not possible with what was found (no list of them, no native to list blips) Later that day, by hand: a destination set on the game's own map (an ATM 0.22 mi away), then End, the menu's row and Enter took the player there (`travel: to -317.5 -1026.3 7.7`); it put the player on top of the ATM, 2 m above the ground |
| 10 | First person | Seen working | off, F5 | 2026-12-09, step `firstperson`: the game's view mode read 2 while on and 0 after, and the picture showed the car's interior (`%TEMP%\x3qol\r4_fp2.png`); the F5 key logged on and off. On foot too: mode 2 again, and the picture had no character in it (`r7_fp.png`) |
| 11 | Quiet partner | No fault only | off | 2026-12-09, step `quiet`: `STOP_PED_SPEAKING` on the other protagonist's ped, `IS_AMBIENT_SPEECH_DISABLED` read `0 -> 1`. Putting it back read 0 once and 1 twice, so the game seems to set it too. Nothing was heard: the test has no sound |
| 12 | No forced braking | No fault only | off | 2026-12-09, step `braking`: the halt state of the player's car read for 5 s (never halted at rest), no fault. The switch ends a "bring vehicle to halt" on the player's car; that this is what brakes for people was not shown, and no one was driven at (notes) |
| 13 | Guns on your back | Not possible | | Three starts on 2026-12-09, its half box. The check was not found in the executable, so step `slung` ran the experiment in the game: it lists the shocking event types within 30 m, gives a long gun, lists them with the gun in hand, holsters it onto the back and lists them again. With the rifle in hand near people two types appeared that were not there before (`7e`, `f4`); in the run that holstered it nobody was within 30 m and no type showed in any state. So what a slung gun raises is still unknown and no switch was built Later, by eye only: with an SMG on the back the player walked past people at a gun shop's door and inside it and nobody visibly reacted; a gun shop is a poor place to judge it |
| 14 | Load where you saved | No fault only | hidden | The save's place reads zero once the world is up, so it is now taken the first time it reads non-zero. 2026-12-09: `the save's place is -1218.6 -1380.4 2.7`, read during the start's load; the player stood 5 m from it (the autosave already loads there), so no trip was needed. Step `savedmove` then handed the feature a place 150 m away as if read from a save, and the feature itself took the player there (`-1213.6` -> `-1063.7 -1381.6 3.8`) and the test came back. So both halves were seen, but not together on a real save. Not tried: a save the game moves you away from. Hidden; `show_unfinished = 1` shows it |
| 15 | Skip the walk and talk | No fault only | hidden | The walk cannot be skipped in general: it is each mission's own script. Built instead: a key (`skip_talk_key`, `]`) that asks for the next line of the scripted conversation (`SKIP_TO_NEXT_SCRIPTED_CONVERSATION_LINE`). 2026-12-09, step `skip`: called in free roam with no conversation playing, no fault. Not tried in a mission, so hidden (`show_unfinished = 1` shows it) |
