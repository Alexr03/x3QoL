<p align="center"><img src="docs/x3qol-title.png" alt="x3QoL" width="860"></p>

<p align="center">
  <img src="https://img.shields.io/badge/release-not%20yet-008cff" alt="No release yet">
  <img src="https://img.shields.io/badge/game%20build-1.0.2.1-008cff" alt="Game build 1.0.2.1">
  <img src="https://img.shields.io/badge/license-MIT-008cff" alt="MIT licence">
</p>

x3QoL is a set of small fixes for everyday play: radio keys, a nap anywhere, first person, a trip to
your waypoint and more. It is one DLL with its own in-game menu: no script extender, nothing else to
install.

<p align="center"><img src="docs/x3qol-menu.png" alt="The x3QoL menu" width="460"></p>

## What it does

Each row is a switch of its own, and everything the game does by itself stays as it is until you
change a row. What was seen working in the game, and what was only seen not to break it, is said
for each.

**Seen working**

- **Radio station keys.** `.` is the next station and `,` the previous one, in a vehicle, with no
  radio wheel.
- **Nap until.** Skips the clock to morning, noon, evening or night, wherever you are, with a fade.
  It makes the calls the game's own time skip makes (fade, clock forward, stamina back) but does not
  save. It is not a sleep in a bed: what that adds, if anything, is not known.
- **First person.** F5 switches the game's own first-person view on and off, on foot and in a car.
- **Go to the waypoint.** Takes you to the map's waypoint with a fade, on the ground, car and all.
- **Weapons for both.** A gun one protagonist has had in hand is given to the other as well, and
  again after a load or a switch, where there is room to carry it. Seen through a real switch of
  protagonist. A gun bought at a gun shop was already had by both without x3QoL (seen once), so
  this is for guns you find. Guns only: no upgrades or attachments.
- **Money chooser step.** The amount at an ATM or stash moves by $10, $100 (the default) or $1000
  instead of $1, and by ten times that after six seconds of holding. Both seen at an ATM; a stash was not tried.
- **Registration fees.** Sets vehicle registration fees to a share of the game's own, 10 % to 100 %.
  The fees were seen changing in the game's price list; the registration screen was not opened.

**Built, effect not seen** (off until you switch them on)

- **No vignette.** No dark corners while aiming and at speed.
- **Fitness lasts longer.** A workout lasts 2 to 10 times longer before the level starts to fall,
  or never ends. It counts from your next workout.
- **Quiet partner.** The other protagonist stops talking by themselves; missions and cutscenes are
  not touched.
- **No forced braking.** Ends the game's own braking of the car you drive.

## Install

There is no release yet: build it (below), then

1. Drag `x3QoL.dll` and `x3qol.ini` into larp's mods folder, `%LOCALAPPDATA%\larp\mods` (make the
   folder if it is not there).
2. Start the game and press **End**.

To update, drag the new `x3QoL.dll` over the old one; keep your `x3qol.ini`. To remove x3QoL, delete
the two files.

x3QoL is for game build 1.0.2.1. On any other build it does nothing and says so in `x3qol.log`.

## The menu

| Key | Does |
| --- | --- |
| End | opens and closes the menu |
| Up, Down | move |
| Left, Right | change a row |
| Enter | does a row marked (Enter) |
| `.` and `,` | next and previous radio station |
| F5 | first person on and off |

The menu is a window over the game's, keyboard only. A row that shows `FAULT` has switched itself
off until the game is restarted.

## Settings file

`x3qol.ini`, beside the DLL. The menu writes it; a change by hand takes effect within half a second.
Keys are Windows virtual-key numbers, 0 for none.

| Key | Default | Meaning |
| --- | --- | --- |
| `open_key` | 35 (End) | opens the menu |
| `no_vignette` | 0 | 1: no dark corners while aiming and at speed |
| `radio_keys` | 1 | 1: the two radio keys work |
| `radio_next_key`, `radio_previous_key` | 190 (`.`), 188 (`,`) | the radio keys |
| `fitness_slower` | 1 | 1 the game's own, 2 to 10 times longer, 11 never |
| `nap_until` | 0 | 0 morning 07:00, 1 noon 12:00, 2 evening 19:00, 3 night 23:00 |
| `nap_key` | 0 | a key that naps without the menu |
| `quiet_partner` | 0 | 1: the other protagonist stays quiet in free roam |
| `no_forced_braking` | 0 | 1: ends the game's braking of your car |
| `shared_weapons` | 0 | 1: guns are shared between the two protagonists and kept |
| `shared_weapon_list` | empty | the guns x3QoL has seen in hand; empty it to start again |
| `registration_fee_percent` | 100 | registration fees as a share of the game's own, 10 to 100 |
| `money_step` | 2 | 0 $1 (the game's own), 1 $10, 2 $100, 3 $1000 |
| `first_person` | 0 | 1: first person |
| `first_person_key` | 116 (F5) | switches first person |
| `show_unfinished` | 0 | 1: also shows rows that are built but do not work yet |

## Good to know

- **Weapons for both changes your save.** What it gives stays once the game saves. It gives a gun
  only where there is room, and never takes one away.
- **Shared means held.** A gun reaches the other protagonist after the first has had it in hand
  with x3QoL running; a gun never drawn is not known to it.
- **No forced braking is a guess.** It ends the game's "bring vehicle to halt". Missions use that to
  stop you at a marker, so leave it off in missions.
- **Registration fees are a share, not a cap.** The plan was a cap by the car's sale price; where
  the game gets that price was not found.
- **Money chooser step and fees change the game's script and price list in memory.** Nothing is
  written to the game's files, and switching a row back restores the game's own values.
- **First person.** larp has a first person of its own on F7; this one is the game's.
- **Not built or not working.** Going to a safehouse (no list of them was found) and no reaction to a
  gun on the back. Loading where you saved and a key that skips a line of talk are built but hidden:
  the first does nothing yet, the second was never tried in a mission. `docs/notes.md` says how far
  each got.
- **Sound was not heard in tests.** Radio and the quiet partner were judged from what the game
  reports, not by ear.

## Build it yourself

You need Visual Studio's C++ tools and CMake.

```
cmake -S . -B build -A x64
cmake --build build --config Release
```

The DLL is `build\Release\x3QoL.dll`. `scripts\build.ps1` builds and then checks every address
against the game's executable. [docs/notes.md](docs/notes.md) explains how each feature works and
what is known of the game; [docs/PLAN.md](docs/PLAN.md) has what was seen working, with dates.

## Releases

Set the version in `CMakeLists.txt`, then push a branch named `release/<version>`. The workflow
builds the DLL and publishes `x3QoL-v<version>.zip` as release `v<version>`. None has been made.

## Credits

- The vignette's place in the code is from `SomeBuddy23/vi-vignette` (GPL) and
  `ProjectLeonida/mandy`'s `docs/vi_patch.md`: facts only, no code.
- First person and the weapon give follow [Kerosene](https://github.com/ACDevkit/Kerosene) (MIT),
  whose first person credits ChuangHoward902/first-person-native (MIT).
- Native names and signatures are from VISE's profile (MIT) and ScriptHook VI's NativeDB (CC BY 4.0);
  the teleport's arguments are a fact from ScriptHook VI's notes.

## Licence

MIT, see [LICENSE](LICENSE). The title above is set in Chakra Petch and Barlow, both under the SIL
Open Font License.
