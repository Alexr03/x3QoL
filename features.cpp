// x3QoL's features. Each is a row of g_features: a setting, a menu row and a test step.
// docs/notes.md says how each one works and how its addresses were found.
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <atomic>
#include <intrin.h>
#include <iterator>

#include "x3qol.hpp"

namespace {

inline Native n_get_entity_coords{"ENTITY::GET_ENTITY_COORDS", 0x03C09D00, 0x6C660BB25792A0F9ULL};
inline Native n_get_vehicle_ped_is_using{"PED::GET_VEHICLE_PED_IS_USING", 0x04BF5050, 0xE5D157829F6B52FEULL};
inline Native n_get_entity_radio_station{"AUDIO::_GET_ENTITY_RADIO_STATION", 0x04BF40D0, 0x383462BD52AD0E50ULL};
inline Native n_get_entity_radio_is_on{"AUDIO::_GET_ENTITY_RADIO_IS_ON", 0x04BF3FF0, 0x2D6C7D8A73506B74ULL};
inline Native n_push_player_radio_override{"AUDIO::_PUSH_PLAYER_RADIO_OVERRIDE", 0x04BF7570, 0x9D27516D9F8BE4F7ULL};
inline Native n_get_player_radio_station_index{"AUDIO::GET_PLAYER_RADIO_STATION_INDEX", 0x04BF4920, 0x3F95236C1750883BULL};
inline Native n_get_player_radio_station_hash{"AUDIO::_GET_PLAYER_RADIO_STATION_HASH", 0x04BF48C0, 0x0329D4DB2FC4C2D5ULL};
inline Native n_get_num_unlocked_radio_stations{"AUDIO::GET_NUM_UNLOCKED_RADIO_STATIONS", 0x04BF4630, 0xAF1FE2180E9DF134ULL};
inline Native n_get_radio_station_name{"AUDIO::GET_RADIO_STATION_NAME", 0x04BF4A40, 0xFB9357464D7135EAULL};
inline Native n_set_clock_time{"CLOCK::SET_CLOCK_TIME", 0x03CD69A0, 0x04D21127C5AD3A60ULL};
inline Native n_advance_clock_time_to{"CLOCK::ADVANCE_CLOCK_TIME_TO", 0x03CCD7E0, 0x1772F4E2FE7B8AF5ULL};
inline Native n_get_clock_hours{"CLOCK::GET_CLOCK_HOURS", 0x03CD0E10, 0x3D4E6E6637D30DF7ULL};
inline Native n_get_clock_minutes{"CLOCK::GET_CLOCK_MINUTES", 0x03CD0E60, 0x47DC2440B1E9DDCEULL};
inline Native n_get_clock_day_of_month{"CLOCK::GET_CLOCK_DAY_OF_MONTH", 0x03CD0D70, 0x3ABB7F5A20D02869ULL};
inline Native n_get_clock_month{"CLOCK::GET_CLOCK_MONTH", 0x03CD0EB0, 0x86154E53D2BB1703ULL};
inline Native n_is_screen_faded_in{"CAMERA::IS_SCREEN_FADED_IN", 0x03CD48C0, 0x0430B50DC8065BD9ULL};
inline Native n_is_screen_faded_out{"CAMERA::IS_SCREEN_FADED_OUT", 0x03CD4910, 0x20D007B80AB8D37FULL};
inline Native n_initiate_screen_fade_out{"CAMERA::_INITIATE_SCREEN_FADE_OUT", 0x03CD38F0, 0xF9D89F596FC8A650ULL};
inline Native n_revoke_screen_fade_out{"CAMERA::_REVOKE_SCREEN_FADE_OUT", 0x03CD6350, 0x4CEEDCC24AA10604ULL};
inline Native n_is_player_teleport_active{"PLAYER::IS_PLAYER_TELEPORT_ACTIVE", 0x04503460, 0x787C014AF7A11514ULL};
inline Native n_start_player_teleport{"PLAYER::START_PLAYER_TELEPORT", 0x04509330, 0xA12259A42077DD3AULL};
inline Native n_get_player_index{"PLAYER::GET_PLAYER_INDEX", 0x04501320, 0x26A8372BB81C7A4FULL};
inline Native n_get_entity_heading{"ENTITY::GET_ENTITY_HEADING", 0x03C09ED0, 0x91D0AAF83DCF226AULL};
inline Native n_is_waypoint_active{"MAP::IS_WAYPOINT_ACTIVE", 0x044C0DE0, 0x3954A11BDFD4E440ULL};
inline Native n_get_waypoint_coords{"MAP::_GET_WAYPOINT_COORDS", 0x044BE440, 0x3C0878C4D64CF2F8ULL};
inline Native n_get_partner_ped{"PLAYER::_GET_PARTNER_PED", 0x04500980, 0xDA47D31E9BE29968ULL};
inline Native n_stop_ped_speaking{"AUDIO::STOP_PED_SPEAKING", 0x04BF8B40, 0xAADF1C2C629B28BFULL};
inline Native n_is_ambient_speech_disabled{"AUDIO::IS_AMBIENT_SPEECH_DISABLED", 0x04BF42C0, 0x95D3C0006CD3D2F6ULL};
inline Native n_is_vehicle_being_brought_to_halt{"VEHICLE::IS_VEHICLE_BEING_BROUGHT_TO_HALT", 0x04A89E60, 0xFC25F193BFBAD843ULL};
inline Native n_stop_bringing_vehicle_to_halt{"VEHICLE::STOP_BRINGING_VEHICLE_TO_HALT", 0x04A958C0, 0x0225E7D183F9CCF4ULL};
inline Native n_save_get_player_respawn_coords{"PLAYER::_SAVE_GET_PLAYER_RESPAWN_COORDS", 0x04461C00, 0x96B4308CDB2AFE46ULL};
inline Native n_savegame_is_load_pending{"SCRIPT::_SAVEGAME_IS_LOAD_PENDING", 0x04461D70, 0x91C7DC428878E14FULL};
inline Native n_savegame_is_restore_pending{"SCRIPT::_SAVEGAME_IS_RESTORE_PENDING", 0x04461DC0, 0x32F9620FEFF5CD24ULL};
inline Native n_has_ped_got_weapon{"WEAPON::HAS_PED_GOT_WEAPON", 0x04A881D0, 0x770BD74372134FD0ULL};
inline Native n_get_current_ped_weapon{"WEAPON::GET_CURRENT_PED_WEAPON", 0x04A82950, 0x465FE2ABC5781BB4ULL};
inline Native n_get_weapontype_group{"WEAPON::GET_WEAPONTYPE_GROUP", 0x04A87C60, 0xAE6600DA1235EB35ULL};
inline Native n_give_item_to_ped_async{"WEAPON::VI_GIVE_ITEM_TO_PED_ASYNC", 0x04A87F20, 0xF6B90B9A3B4F8493ULL};
inline Native n_is_shocking_event_in_sphere{"EVENT::IS_SHOCKING_EVENT_IN_SPHERE", 0x03C0EF50, 0xF9F29CAB624B81E9ULL};
inline Native n_is_any_speech_or_conversation_playing{"AUDIO::_IS_ANY_SPEECH_OR_CONVERSATION_PLAYING", 0x04BF5520, 0x0FE6A1905D353621ULL};
inline Native n_set_new_waypoint_at_coord{"HUD::_SET_NEW_WAYPOINT_AT_COORD", 0x044C3730, 0x43D5F41AED047FF0ULL};
inline Native n_set_waypoint_off{"MAP::SET_WAYPOINT_OFF", 0x044C4050, 0xFDF2CBC60573BE17ULL};
inline Native n_skip_to_next_scripted_conversation_line{"AUDIO::SKIP_TO_NEXT_SCRIPTED_CONVERSATION_LINE", 0x04BF98B0, 0x859E14FF699C0194ULL};
inline Native n_set_current_ped_weapon{"WEAPON::SET_CURRENT_PED_WEAPON", 0x04A8ECA0, 0xAB6883F352096D4DULL};
inline Native n_remove_all_shocking_events_of_type{"EVENT::REMOVE_ALL_SHOCKING_EVENTS_OF_TYPE", 0x03C109F0, 0xAC7B6F4BEE778C22ULL};
inline Native n_restore_ped_stamina{"PED::_RESTORE_PED_STAMINA", 0x04BD54C0, 0x76405DE098A97F2FULL};
inline Native n_set_clock_date{"CLOCK::SET_CLOCK_DATE", 0x03CD68F0, 0xA9D6BE1DFD52CF6DULL};

int number(Native& native)
{
    Call c;
    return c.run(native) ? c.integer() : -1;
}

// "hold" waits for a file named x3qol-go.txt beside the DLL and removes it: the test's driver gets
// the player into a car, say, and then lets the steps go on.
bool test_hold(Feature&, int)
{
    wchar_t path[MAX_PATH];
    std::swprintf(path, MAX_PATH, L"%ls", x3qol_ini());
    std::wcscpy(std::wcsrchr(path, L'\\') + 1, L"x3qol-go.txt");
    return DeleteFileW(path) != 0;
}

// --- the skeleton's test step: the tick runs and natives answer ---
bool test_tick(Feature&, int)
{
    std::uint64_t me[2];
    if (!player(me))
        return false;
    Call at;
    at.entity(me).u64(1).u64(0);
    if (at.run(n_get_entity_coords)) {
        const Point p = at.vector();
        test_log("tick: player %llx:%llx at %.1f %.1f %.1f", me[0], me[1], p.x, p.y, p.z);
    }
    return true;
}

// --- no vignette ---
//
// The title blends named exposure profiles per game state in one function (RVA 0x496970). Two of
// them darken the corners: "spotmeter_aiming" while aiming and "spotmeter_fast" at speed. Each is
// applied behind a conditional jump; making that jump unconditional (75 -> EB) skips the profile.
// The facts are from SomeBuddy23/vi-vignette (GPL-3.0, no code taken) and, through it, from
// ProjectLeonida/mandy's notes.
struct Jump {
    Site site; // starts at the jump's opcode
    std::uint8_t was[16];
    bool on;
};
Jump g_vignette[] = {
    {Site {"vignette: skip spotmeter_aiming", 0x00496AB6, 14, 0xfcb9b2e67dad0bf3ULL}},
    {Site {"vignette: skip spotmeter_fast", 0x00496B51, 9, 0xc8bf9074d2b3f6c2ULL}},
};

bool set_jump(Jump& jump, bool on)
{
    if (jump.on == on)
        return true;
    if (!on) {
        jump.on = false;
        return unpatch(jump.site, jump.was);
    }
    std::uint8_t always[16];
    if (!peek(title() + jump.site.rva, jump.was, jump.site.count))
        return false;
    std::memcpy(always, jump.was, jump.site.count);
    always[0] = 0xEB; // jmp short, same distance
    return jump.on = patch(jump.site, always);
}

void vignette(Feature& f, int value)
{
    for (Jump& jump : g_vignette)
        if (!set_jump(jump, value != 0)) {
            f.dead = true;
            log("%s: not the expected code, \"%ls\" is off", jump.site.name, f.label);
        }
    if (f.dead) // half done is put back
        for (Jump& jump : g_vignette)
            set_jump(jump, false);
}

// The step makes the game believe the player is aiming and at speed (its own state for the two
// profiles, written on every tick), first with the game's own code for 12 s, then with the patch
// for 12 s, saying which in the log: pictures taken meanwhile are the proof.
constexpr std::uint32_t kSpotFlags = 0x7B97AA8, kSpotAiming = 0x7B97AAC, kSpotAimWeight = 0x7B97A84, kSpotFastWeight = 0x7B97AA0;
bool test_vignette(Feature& f, int call)
{
    static std::uint64_t began = 0, said = 0;
    const std::uint64_t now = GetTickCount64();
    if (call == 0)
        began = now;
    const bool on = now - began >= 12000;
    vignette(f, on);
    std::uint32_t flags = 0;
    const std::uint8_t aiming = 1;
    const float full = 1.0f;
    if (peek(title() + kSpotFlags, &flags, 4)) {
        flags |= 0x40;
        poke(title() + kSpotFlags, &flags, 4);
    }
    poke(title() + kSpotAiming, &aiming, 1);
    poke(title() + kSpotAimWeight, &full, 4);
    poke(title() + kSpotFastWeight, &full, 4);
    if (now - said >= 2000) {
        said = now;
        std::uint8_t code[2] = {};
        peek(title() + g_vignette[0].site.rva, &code[0], 1);
        peek(title() + g_vignette[1].site.rva, &code[1], 1);
        test_log("vignette: aiming and speed forced, patch %s (jumps %02x %02x)", on ? "on" : "off", code[0], code[1]);
    }
    if (now - began < 24000)
        return false;
    vignette(f, f.value); // back to the setting; the game writes its own state again by itself
    return true;
}

// --- radio keys ---
bool vehicle(std::uint64_t handle[2])
{
    std::uint64_t me[2];
    Call c;
    if (!player(me) || !c.entity(me).u64(0).run(n_get_vehicle_ped_is_using) || !(c.returns[0] | c.returns[1]))
        return false;
    handle[0] = c.returns[0];
    handle[1] = c.returns[1];
    return true;
}

// GET_RADIO_STATION_NAME gives the hash of station `index`'s name, which is what a station is
// changed by; 0 when there is none.
std::uint32_t station(int index)
{
    Call c;
    return c.i32(index).run(n_get_radio_station_name) ? static_cast<std::uint32_t>(c.returns[0]) : 0;
}

// The radio one station on or back, by the native the game's scripts use to put the player's radio
// on a station: a request block with the station's name hash. False when the player is in no
// vehicle or the call did not run. (_CHANGE_ENTITY_RADIO_STATION does not take a station: its
// argument names a weighted list of stations, a different kind of object.)
bool retune(int by, int* from = nullptr, int* to = nullptr)
{
    std::uint64_t car[2];
    const int count = number(n_get_num_unlocked_radio_stations);
    if (!vehicle(car) || count < 1)
        return false;
    int now = number(n_get_player_radio_station_index);
    if (now < 0 || now >= count) // 255: the radio is off
        now = by > 0 ? count - 1 : 0;
    int next = now;
    std::uint32_t name = 0;
    for (int i = 0; i < count && !name; ++i) { // a station with no name is passed over
        next = (next + by + count) % count;
        name = station(next);
    }
    if (from)
        *from = now;
    if (to)
        *to = next;
    alignas(16) std::uint8_t request[0x40] = {};
    const std::int32_t priority = 4, none = -1; // 4: what the player's own retune uses
    const std::uint8_t flags[6] = {1, 0, 0, 1, 1, 1}; // the game's defaults; the last: not owned by a script
    std::memcpy(request + 0x08, &priority, 4);
    std::memcpy(request + 0x0C, &name, 4);
    std::memcpy(request + 0x24, &none, 4);
    std::memcpy(request + 0x28, &none, 4);
    std::memcpy(request + 0x2C, flags, 6);
    Call c;
    return name && c.pointer(request).run(n_push_player_radio_override);
}

Hotkey* g_radio_keys = nullptr; // next, previous: set below, where g_hotkeys is
void radio(Feature&, int value)
{
    for (int i = 0; i < 2; ++i)
        if (take(g_radio_keys[i]) && value) {
            int from = 0, to = 0;
            const bool done = retune(i ? -1 : 1, &from, &to);
            log(done ? "radio: station %d -> %d" : "radio: not changed (no vehicle with a radio?)", from, to);
        }
}

void radio_state(const char* when)
{
    std::uint64_t car[2] = {};
    const bool in = vehicle(car);
    unsigned entity = 0;
    int on = -1;
    if (in) {
        Call a, c;
        if (a.entity(car).run(n_get_entity_radio_station))
            entity = static_cast<unsigned>(a.integer());
        if (c.entity(car).u64(0).run(n_get_entity_radio_is_on))
            on = c.flag();
    }
    const int index = number(n_get_player_radio_station_index);
    test_log("radio %s: player station %d (%08x); in a vehicle %d, its station %08x, on %d", when, index,
             static_cast<unsigned>(number(n_get_player_radio_station_hash)), in, entity, on);
}

// Next twice, then previous once, reading the station back 3 s after each.
bool test_radio(Feature&, int call)
{
    static std::uint64_t at = 0;
    static int stage = 0;
    const std::uint64_t now = GetTickCount64();
    if (call == 0) {
        stage = 0;
        at = now;
        const int count = number(n_get_num_unlocked_radio_stations);
        test_log("radio: %d stations unlocked; 0 is %08x, 1 is %08x, last is %08x", count, station(0), station(1), station(count - 1));
    }
    if (now < at)
        return false;
    at = now + 3000;
    radio_state(stage ? "after" : "before");
    if (stage == 3)
        return true;
    int from = 0, to = 0;
    const bool done = retune(stage == 2 ? -1 : 1, &from, &to);
    test_log("radio: %s, station %d -> %d: %s", stage == 2 ? "previous" : "next", from, to, done ? "taken" : "not taken");
    ++stage;
    return false;
}

// --- nap anywhere ---
//
// The clock is moved on with ADVANCE_CLOCK_TIME_TO, which goes forward to the time (the next day
// when it is earlier), inside a fade. The game's own rest is not called: nothing but the clock moves.
//
// The fade natives keep a request under (the calling script's thread, an id of ours) and the screen
// comes back when the request is taken away by the same thread. The tick rides on whichever script
// called a native, so the revoke is repeated on every tick until the screen is back: from another
// thread it does nothing.
constexpr std::uint32_t kFadeId = 0x78335130;    // ours: any number the game's scripts do not use
constexpr std::uint32_t kDefaultHash = 0xE4DF46D5; // joaat("default"), what the game's own fade passes
constexpr int kFadeMs = 600;
constexpr int kNapHours[] = {7, 12, 19, 23};
const wchar_t* const kNapNames[] = {L"Morning 07:00", L"Noon 12:00", L"Evening 19:00", L"Night 23:00"};

void nap_text(int value, wchar_t* out, std::size_t size) { std::swprintf(out, size, L"%ls", kNapNames[value & 3]); }

bool flag(Native& native)
{
    Call c;
    return c.run(native) && c.flag();
}

// A blackout: the screen fades out, `middle` runs once it is black, and it fades in again when
// `busy` (if any) says the work is over. One at a time; nap and fast travel share it.
enum class Black { Idle, Out, Busy, In };
Black g_black = Black::Idle;
std::uint64_t g_black_at = 0;
void (*g_black_middle)() = nullptr;
bool (*g_black_busy)() = nullptr;

bool blackout(void (*middle)(), bool (*busy)() = nullptr)
{
    if (g_black != Black::Idle)
        return false;
    Call c; // id, ms, colour (three, black), no loading spinner, "default", linear
    if (!c.u32(kFadeId).i32(kFadeMs).i32(0).i32(0).i32(0).u64(0).u32(kDefaultHash).i32(0).run(n_initiate_screen_fade_out))
        return false;
    g_black = Black::Out;
    g_black_at = GetTickCount64();
    g_black_middle = middle;
    g_black_busy = busy;
    return true;
}

void blackout_tick(Feature&, int)
{
    const std::uint64_t now = GetTickCount64();
    if (g_black == Black::Out && (flag(n_is_screen_faded_out) || now - g_black_at > 2500)) {
        log("the screen was %s after %d ms", flag(n_is_screen_faded_out) ? "black" : "not black", static_cast<int>(now - g_black_at));
        g_black_middle();
        g_black = Black::Busy;
        g_black_at = now;
    } else if (g_black == Black::Busy && now - g_black_at > 400 && (!g_black_busy || !g_black_busy() || now - g_black_at > 30000)) {
        g_black = Black::In;
        g_black_at = now;
    } else if (g_black == Black::In) {
        Call c;
        c.u32(kFadeId).i32(kFadeMs).i32(0).run(n_revoke_screen_fade_out);
        if (now - g_black_at > 800 && flag(n_is_screen_faded_in))
            g_black = Black::Idle;
        else if (now - g_black_at > 20000) {
            log("the screen did not come back within 20 s");
            g_black = Black::Idle;
        }
    }
}

Hotkey* g_nap_key = nullptr;
int g_nap_to = 0;

void nap_middle()
{
    const int before = number(n_get_clock_hours) * 100 + number(n_get_clock_minutes);
    Call c;
    c.i32(kNapHours[g_nap_to & 3]).i32(0).i32(0).run(n_advance_clock_time_to);
    std::uint64_t me[2]; // the game's own time skip restores stamina after the clock (traced 2026-12-09)
    bool rested = false;
    if (player(me)) {
        Call rest;
        rested = rest.entity(me).f32(1.0f).run(n_restore_ped_stamina);
    }
    log("nap: %02d:%02d -> %02d:%02d (day %d), stamina %s", before / 100, before % 100, number(n_get_clock_hours),
        number(n_get_clock_minutes), number(n_get_clock_day_of_month), rested ? "restored" : "not restored");
}

void nap_now(Feature& f)
{
    g_nap_to = f.value;
    blackout(&nap_middle);
}

void nap(Feature& f, int)
{
    if (take(*g_nap_key))
        nap_now(f);
}

void clock_state(const char* when)
{
    test_log("clock %s: day %d month %d, %02d:%02d; screen faded out %d, in %d", when, number(n_get_clock_day_of_month), number(n_get_clock_month),
             number(n_get_clock_hours), number(n_get_clock_minutes), flag(n_is_screen_faded_out), flag(n_is_screen_faded_in));
}

// Naps as the menu row does, says what the screen and the clock did, then puts the time of day back
// (the day stays one on when the nap passed midnight).
bool test_nap(Feature& f, int call)
{
    static std::uint64_t began = 0;
    static int hour = 0, minute = 0;
    static bool seen_out = false;
    const std::uint64_t now = GetTickCount64();
    if (call == 0) {
        began = now;
        seen_out = false;
        hour = number(n_get_clock_hours);
        minute = number(n_get_clock_minutes);
        clock_state("before");
        nap_now(f);
        return false;
    }
    if (!seen_out && flag(n_is_screen_faded_out)) {
        seen_out = true;
        clock_state("black");
    }
    if (g_black != Black::Idle && now - began < 30000)
        return false;
    clock_state("after");
    Call c;
    c.i32(hour).i32(minute).i32(0).u64(0).run(n_set_clock_time);
    clock_state("put back");
    return true;
}

// --- fast travel ---
//
// The engine's own player teleport, which loads the area and puts the player on the ground:
// START_PLAYER_TELEPORT(player, x y z, heading, 1, 1, 1, 0, 0, 1), the flags most of the game's
// scripts pass (ScriptHook VI's notes: with all six 0 the player fell under the map). Inside a
// blackout, which lasts until IS_PLAYER_TELEPORT_ACTIVE is over.
Point g_travel_to;
bool position(Point& out)
{
    std::uint64_t me[2];
    Call at;
    if (!player(me) || !at.entity(me).u64(1).u64(0).run(n_get_entity_coords))
        return false;
    out = at.vector();
    return true;
}

void travel_middle()
{
    std::uint64_t me[2];
    if (!player(me))
        return;
    Call heading, go;
    heading.entity(me).run(n_get_entity_heading);
    go.i32(number(n_get_player_index)).point(g_travel_to).f32(heading.real()).u64(1).u64(1).u64(1).u64(0).u64(0).u64(1).run(n_start_player_teleport);
    log("travel: to %.1f %.1f %.1f", g_travel_to.x, g_travel_to.y, g_travel_to.z);
}

bool travel_busy() { return flag(n_is_player_teleport_active); }

void travel_waypoint(Feature&)
{
    Call at;
    if (!flag(n_is_waypoint_active) || !at.run(n_get_waypoint_coords)) {
        log("travel: no waypoint on the map");
        return;
    }
    g_travel_to = at.vector();
    blackout(&travel_middle, &travel_busy);
}

// 150 m east and back again, by the same route as the menu row; says where the waypoint is, if any.
bool test_travel(Feature&, int call)
{
    static std::uint64_t at = 0;
    static int stage = 0;
    static Point home;
    const std::uint64_t now = GetTickCount64();
    if (call == 0) {
        stage = 0;
        at = now;
        Call w;
        const bool set = flag(n_is_waypoint_active) && w.run(n_get_waypoint_coords);
        const Point p = w.vector();
        test_log("travel: waypoint %s %.1f %.1f %.1f", set ? "at" : "not set", p.x, p.y, p.z);
    }
    if (now < at || g_black != Black::Idle)
        return false;
    Point here;
    if (!position(here))
        return true;
    test_log("travel: at %.1f %.1f %.1f; screen faded in %d", here.x, here.y, here.z, flag(n_is_screen_faded_in));
    if (stage == 0)
        home = here;
    if (stage == 2)
        return true;
    g_travel_to = stage == 0 ? Point{home.x + 150.0f, home.y, home.z} : home;
    test_log("travel: going to %.1f %.1f %.1f: %s", g_travel_to.x, g_travel_to.y, g_travel_to.z,
             blackout(&travel_middle, &travel_busy) ? "started" : "not started");
    ++stage;
    at = now + 3000;
    return false;
}

// Sets a real waypoint 120 m east, uses the menu row's own function to go to it, and comes back.
bool test_waypoint(Feature& f, int call)
{
    static std::uint64_t at = 0;
    static int stage = 0;
    static Point home;
    const std::uint64_t now = GetTickCount64();
    if (call == 0) {
        stage = 0;
        if (!position(home))
            return true;
        Call set;
        set.f32(home.x + 120.0f).f32(home.y).f32(home.z).i32(0).run(n_set_new_waypoint_at_coord);
        at = now + 1500;
        return false;
    }
    if (now < at || g_black != Black::Idle)
        return false;
    Point here;
    position(here);
    Call w;
    const bool set = flag(n_is_waypoint_active) && w.run(n_get_waypoint_coords);
    const Point p = w.vector();
    test_log("waypoint: %s %.1f %.1f %.1f; the player at %.1f %.1f %.1f", set ? "at" : "not set", p.x, p.y, p.z, here.x, here.y, here.z);
    if (stage == 0 && set)
        travel_waypoint(f);
    else if (stage == 1) {
        Call off;
        off.run(n_set_waypoint_off);
        g_travel_to = home;
        blackout(&travel_middle, &travel_busy);
    }
    if (stage == 2 || (stage == 0 && !set))
        return true;
    ++stage;
    at = now + 3000;
    return false;
}

// "drive" takes commands from x3qol-cmd.txt beside the DLL, for a test driven from outside:
// "go X Y" travels there (by a waypoint, so the game finds the ground), "who" logs where the
// player is and what is in hand, "end" ends the step.
bool test_drive(Feature& f, int)
{
    static std::uint64_t at = 0, go_at = 0;
    const std::uint64_t now = GetTickCount64();
    if (go_at && now >= go_at && g_black == Black::Idle) {
        go_at = 0;
        travel_waypoint(f);
    }
    if (now - at < 500 || go_at || g_black != Black::Idle)
        return false;
    at = now;
    wchar_t path[MAX_PATH];
    std::swprintf(path, MAX_PATH, L"%ls", x3qol_ini());
    std::wcscpy(std::wcsrchr(path, L'\\') + 1, L"x3qol-cmd.txt");
    char text[64] = "";
    FILE* file = _wfopen(path, L"r");
    if (!file)
        return false;
    std::fgets(text, sizeof text, file);
    std::fclose(file);
    DeleteFileW(path);
    float x = 0, y = 0;
    std::uint64_t me[2];
    Point here;
    if (std::sscanf(text, "go %f %f", &x, &y) == 2) {
        Call set;
        set.f32(x).f32(y).f32(0.0f).i32(0).run(n_set_new_waypoint_at_coord);
        go_at = now + 1500;
        test_log("drive: going to %.1f %.1f", x, y);
    } else if (float z = 0; std::sscanf(text, "at %f %f %f", &x, &y, &z) == 3) {
        g_travel_to = {x, y, z};
        blackout(&travel_middle, &travel_busy);
        test_log("drive: to the point %.1f %.1f %.1f", x, y, z);
    } else if (std::strncmp(text, "who", 3) == 0 && player(me) && position(here)) {
        std::uint32_t held = 0;
        Call current;
        current.entity(me).pointer(&held).u64(0).u64(0).run(n_get_current_ped_weapon);
        test_log("drive: player %llx:%llx at %.1f %.1f %.1f, in hand %08X", me[0], me[1], here.x, here.y, here.z, held);
    }
    return std::strncmp(text, "end", 3) == 0;
}

// --- quiet partner ---
//
// STOP_PED_SPEAKING(ped, on) switches a ped's ambient speech (the lines a ped says by itself) off
// and on; IS_AMBIENT_SPEECH_DISABLED reads it back. Scripted speech (missions, cutscenes) is a
// different switch and is left alone. Applied to the other protagonist's ped once a second, since
// the game makes that ped anew at times.
bool partner(std::uint64_t handle[2])
{
    Call c;
    if (!c.run(n_get_partner_ped) || !(c.returns[0] | c.returns[1]))
        return false;
    handle[0] = c.returns[0];
    handle[1] = c.returns[1];
    return true;
}

int partner_quiet(const std::uint64_t ped[2])
{
    Call c;
    return c.entity(ped).run(n_is_ambient_speech_disabled) ? c.flag() : -1;
}

void quiet_partner(Feature&, int value)
{
    static std::uint64_t at = 0;
    static bool applied = false;
    const std::uint64_t now = GetTickCount64();
    if (now - at < 1000 || (!value && !applied))
        return;
    at = now;
    std::uint64_t ped[2];
    if (!partner(ped))
        return;
    if (partner_quiet(ped) != (value != 0)) {
        Call c;
        c.entity(ped).u64(value != 0).run(n_stop_ped_speaking);
        log("quiet partner: ambient speech %s", value ? "off" : "on again");
    }
    applied = value != 0;
}

bool test_quiet(Feature&, int call)
{
    static std::uint64_t at = 0;
    static int was = 0, quiet = 0, stage = 0;
    std::uint64_t ped[2];
    if (!partner(ped)) {
        test_log("quiet partner: the other protagonist has no ped here");
        return true;
    }
    if (call == 0) {
        was = partner_quiet(ped);
        stage = 0;
    } else if (GetTickCount64() < at)
        return false;
    if (stage == 2) {
        test_log("quiet partner: ped %llx:%llx, ambient speech disabled %d -> %d, put back to %d", ped[0], ped[1], was, quiet, partner_quiet(ped));
        return true;
    }
    if (stage == 1)
        quiet = partner_quiet(ped);
    Call c;
    c.entity(ped).u64(stage == 0 ? 1 : was == 1).run(n_stop_ped_speaking);
    ++stage;
    at = GetTickCount64() + 1500;
    return false;
}

// --- no forced braking ---
//
// The one lead: the game's "bring vehicle to halt" object, which scripts hang on a vehicle and
// which then holds the brake. While the switch is on, a halt on the car the player drives is ended
// as soon as it is seen. Whether that is what brakes for people in the road is not known, and
// missions use the same thing to stop the car at a marker: off unless switched on.
int halted()
{
    std::uint64_t car[2];
    Call c;
    return vehicle(car) && c.entity(car).run(n_is_vehicle_being_brought_to_halt) ? c.flag() : -1;
}

void no_braking(Feature&, int value)
{
    static int ended = 0;
    std::uint64_t car[2];
    if (!value || halted() != 1 || !vehicle(car))
        return;
    Call c;
    c.entity(car).run(n_stop_bringing_vehicle_to_halt);
    if (++ended <= 20)
        log("no forced braking: ended a halt on the player's car (%d)", ended);
}

// Reads the halt state of the player's car for five seconds: no fault, and what it is at rest.
bool test_braking(Feature&, int call)
{
    static std::uint64_t began = 0;
    static int seen[3];
    if (call == 0) {
        began = GetTickCount64();
        seen[0] = seen[1] = seen[2] = 0;
    }
    ++seen[halted() + 1];
    if (GetTickCount64() - began < 5000)
        return false;
    test_log("braking: in 5 s the player's car was: no car %d ticks, not halted %d, being halted %d", seen[0], seen[1], seen[2]);
    return true;
}

// --- load where you saved ---
//
// The save holds where the player stood (_SAVE_GET_PLAYER_RESPAWN_COORDS reads the record the load
// leaves on the player; zero when there is none). The game's scripts then move the player to a fixed
// place. Once the world is up and the screen is in, x3QoL goes to the saved place with the engine
// teleport, once per record, if it is more than 30 m away.
Point saved_place()
{
    Call c;
    return c.run(n_save_get_player_respawn_coords) ? c.vector() : Point{};
}

// The record is gone once the world is up, so the place is taken the first time it reads non-zero
// (during the load) and kept until it has been used.
Point g_saved;
bool g_saved_used = false;

void load_where_saved(Feature&, int value)
{
    static std::uint64_t at = 0, steady = 0;
    static bool said = false;
    const std::uint64_t now = GetTickCount64();
    if (!value || now - at < 250)
        return;
    at = now;
    const Point read = saved_place();
    if ((read.x != 0.0f || read.y != 0.0f) && (read.x != g_saved.x || read.y != g_saved.y)) {
        g_saved = read;
        g_saved_used = false;
        steady = 0;
        log("load where you saved: the save's place is %.1f %.1f %.1f (load pending %d)", read.x, read.y, read.z, flag(n_savegame_is_load_pending));
    } else if (!said && now > 0 && flag(n_is_screen_faded_in) && g_saved.x == 0.0f && g_saved.y == 0.0f) {
        said = true;
        log("load where you saved: the screen is in and no saved place was ever read");
    }
    Point here;
    if (g_saved_used || (g_saved.x == 0.0f && g_saved.y == 0.0f) || !position(here))
        return;
    if (g_black != Black::Idle || !flag(n_is_screen_faded_in) || flag(n_is_player_teleport_active) || flag(n_savegame_is_load_pending)) {
        steady = 0;
        return;
    }
    if (!steady)
        steady = now;
    if (now - steady < 3000)
        return;
    g_saved_used = true;
    const float dx = g_saved.x - here.x, dy = g_saved.y - here.y;
    log("load where you saved: saved at %.1f %.1f %.1f, now at %.1f %.1f %.1f", g_saved.x, g_saved.y, g_saved.z, here.x, here.y, here.z);
    if (dx * dx + dy * dy < 30.0f * 30.0f)
        return;
    g_travel_to = g_saved;
    blackout(&travel_middle, &travel_busy);
}

// Reads only: is there a saved place after the start's load, and how far from it is the player.
bool test_saved(Feature&, int)
{
    int kind = 0, id = 0;
    Call pending;
    pending.pointer(&kind).pointer(&id).run(n_savegame_is_restore_pending);
    const Point to = saved_place();
    Point here;
    position(here);
    test_log("saved: read during the load %.1f %.1f %.1f (used %d); now the save's place %.1f %.1f %.1f, the player %.1f %.1f %.1f; load pending %d, "
             "restore pending %d (kind %d, id %d)",
             g_saved.x, g_saved.y, g_saved.z, g_saved_used, to.x, to.y, to.z, here.x, here.y, here.z, flag(n_savegame_is_load_pending), pending.flag(), kind, id);
    return true;
}

// The feature's own move, with a stand-in for the save's place: 150 m east is handed to it as if
// read during a load, the feature goes there by itself, and the test comes back.
bool test_saved_move(Feature& f, int call)
{
    static std::uint64_t began = 0;
    static Point home;
    static int stage = 0;
    const std::uint64_t now = GetTickCount64();
    if (call == 0) {
        if (!position(home))
            return true;
        began = now;
        stage = 0;
        g_saved = {home.x + 150.0f, home.y, home.z};
        g_saved_used = false;
    }
    load_where_saved(f, 1);
    Point here;
    if (g_black != Black::Idle || !position(here))
        return false;
    if (stage == 0 && g_saved_used && now - began > 4000) {
        test_log("saved move: place %.1f %.1f %.1f handed over; the feature took the player from %.1f to %.1f %.1f %.1f", g_saved.x, g_saved.y, g_saved.z,
                 home.x, here.x, here.y, here.z);
        g_travel_to = home;
        blackout(&travel_middle, &travel_busy);
        stage = 1;
        began = now;
    } else if (stage == 0 && now - began > 40000) {
        test_log("saved move: the feature did not move the player in 40 s");
        return true;
    } else if (stage == 1 && now - began > 3000) {
        test_log("saved move: back at %.1f %.1f %.1f", here.x, here.y, here.z);
        g_saved = {};
        load_where_saved(f, f.value);
        return true;
    }
    return false;
}

// --- weapons for both ---
//
// Giving an item is the game's asynchronous native, called the way Kerosene calls it (MIT,
// github.com/ACDevkit/Kerosene, src/spawn.cpp at ceb9154, itself after ViceHook's sequence): the
// script program running on this thread is found through the game's thread block, a task type of
// that program gives the token the native wants for its report, and the task it returns is held
// (pinned) until it reports done. Our tick runs inside a game script's native call, so there is a
// program; one without the type is skipped and the next tick tries again.
//
// x3QoL keeps a list of the guns the player has had in hand (either protagonist), in x3qol.ini, and
// gives the ones the current protagonist lacks, each once per ped, only where there is room. A gun
// bought for one is so had by both, and a gun picked up comes back after a load or a switch.
constexpr Site kPin = Site {"weapons: hold a task", 0x0381A110, 16, 0xc305379c6f822b8cULL};
constexpr Site kUnpin = Site {"weapons: let a task go", 0x0205D410, 16, 0x15a4331aa054c760ULL};
constexpr std::uint64_t kReportType = 0xB160382E3F59FF92ULL;
constexpr std::uint32_t kImageSize = 0xB06D000, kUnarmed = 0x5595784F;
constexpr std::uint32_t kThrown = 0x5C4C5883 /* group_thrown */, kMelee = 0xD49321D4 /* group_melee */;

std::uint64_t rd(std::uintptr_t at)
{
    std::uint64_t v = 0;
    return at > 0x10000 && peek(at, &v, 8) ? v : 0;
}
std::uint32_t rd4(std::uintptr_t at)
{
    std::uint32_t v = 0;
    return at > 0x10000 && peek(at, &v, 4) ? v : 0;
}
bool in_title(std::uint64_t p) { return p >= title() && p < title() + kImageSize; }

std::uint64_t guarded(std::uint64_t function, std::uint64_t a, std::uint64_t b)
{
    __try {
        return reinterpret_cast<std::uint64_t (*)(std::uint64_t, std::uint64_t)>(function)(a, b);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}

int g_slot = -1;
std::uint64_t block() { return g_slot < 0 ? 0 : rd(__readgsqword(0x58) + g_slot * 8ull); }

std::uint64_t program_via(int slot)
{
    const std::uint64_t ctx = rd(rd(__readgsqword(0x58) + slot * 8ull) + 0x1478), table = rd(ctx), get = in_title(table) ? rd(table + 0x20) : 0;
    if (!in_title(get))
        return 0;
    const std::uint64_t program = guarded(get, ctx, 0);
    const std::uint32_t count = rd4(program + 0x144);
    return count > 0 && count <= 64 && rd(rd(program + 0x148)) ? program : 0;
}

std::uint64_t program()
{
    if (g_slot >= 0)
        return program_via(g_slot);
    for (int slot = 0; slot < 128; ++slot)
        if (const std::uint64_t found = program_via(slot)) {
            g_slot = slot;
            log("weapons: the game's thread slot is %d", slot);
            return found;
        }
    return 0;
}

// The number of the task type `type` in `program`; 0 when it has none.
std::uint32_t token(std::uint64_t program, std::uint64_t type)
{
    static std::uint64_t last = 0;
    static std::uint32_t found = 0;
    if (program == last)
        return found;
    last = program;
    found = 0;
    static std::uint8_t records[256 * 136];
    const std::uint64_t table = rd(program + 0x148);
    const std::uint32_t count = rd4(program + 0x144);
    for (std::uint32_t i = 0; i < count && i < 64 && !found; ++i) {
        const std::uint64_t entry = table + i * 24ull, list = rd(rd(entry) + 0x30);
        const std::uint32_t base = rd4(entry + 0x10), end = rd4(entry + 0x14);
        if (!list || end <= base || end - base > 200000)
            continue;
        for (std::uint32_t first = base; first < end && !found; first += 256) {
            const std::uint32_t n = end - first < 256 ? end - first : 256;
            if (!peek(list + (first - base) * 136ull, records, n * 136ull))
                break;
            for (std::uint32_t t = 0; t < n; ++t)
                if (std::memcmp(records + t * 136 + 0x10, &type, 8) == 0) {
                    found = first + t;
                    break;
                }
        }
    }
    return found;
}

// A held task's status: where the object is now comes from the thread block's heap (it moves).
int task_status(std::uint32_t handle)
{
    const std::uint64_t heap = rd(block() + 0x1470), slots = rd(heap + 0x1610);
    const std::uint32_t stride = rd4(heap + 0x161C);
    if (!slots || !stride)
        return -1;
    const std::uint64_t task = rd(slots + ((handle >> 4) & 0xFFFFFF) * static_cast<std::uint64_t>(stride)) & 0x00FFFFFFFFFFFFFFULL;
    return task ? static_cast<int>((rd(task + 0x10) >> 16) & 0xFF) : -1;
}

struct Give {
    std::uint64_t holder[4] = {};
    std::uint64_t began = 0;
    std::uint32_t item = 0;
    int result = 0; // 0 none running, 1 running, 2 done, 3 refused or lost
} g_give;

// Asks for one of `item`, to be carried only if there is room. False: nothing was asked.
bool give(const std::uint64_t ped[2], std::uint32_t item)
{
    if (g_give.result == 1 || !matches(kPin) || !matches(kUnpin))
        return false;
    const std::uint64_t running = program();
    const std::uint32_t type = running ? token(running, kReportType) : 0;
    if (!type)
        return false;
    Call c; // ped; the 48-byte item block (item +0x10, one of it +0x18, reason "default" +0x24, carry if room +0x28); no cancel; the type
    c.entity(ped).u64(0).u64(0).u64(item).u64(1ull | 0xFFFFFFFFull << 32).u64(0xE4DF46D5ull << 32).u64(0).u64(0).u64(type);
    if (!c.run(n_give_item_to_ped_async) || !rd(c.returns[0]))
        return false;
    g_give = Give{};
    g_give.item = item;
    g_give.began = GetTickCount64();
    guarded(title() + kPin.rva, reinterpret_cast<std::uint64_t>(g_give.holder), c.returns[0]);
    g_give.result = static_cast<std::uint32_t>(g_give.holder[0]) ? 1 : 3;
    return true;
}

void give_tick()
{
    if (g_give.result != 1)
        return;
    const int status = task_status(static_cast<std::uint32_t>(g_give.holder[0]));
    if (status >= 5) {
        guarded(title() + kUnpin.rva, reinterpret_cast<std::uint64_t>(g_give.holder), 0); // only a finished task is let go
        g_give.result = status == 5 ? 2 : 3;
        log("weapons: item %08X %s after %d ms", g_give.item, status == 5 ? "given" : "refused", static_cast<int>(GetTickCount64() - g_give.began));
    } else if (GetTickCount64() - g_give.began > 5000) {
        g_give.result = 3; // still running: left held, as letting a running task go breaks the game's heap
        log("weapons: item %08X was not done after 5 s", g_give.item);
    }
}

int has(const std::uint64_t ped[2], std::uint32_t item)
{
    Call c;
    return c.entity(ped).u32(item).u64(0).u64(0).run(n_has_ped_got_weapon) ? c.flag() : -1;
}

std::uint32_t g_guns[64];
int g_gun_count = -1;

void guns_load()
{
    wchar_t text[64 * 9 + 2] = L"";
    GetPrivateProfileStringW(L"x3qol", L"shared_weapon_list", L"", text, static_cast<DWORD>(std::size(text)), x3qol_ini());
    g_gun_count = 0;
    for (wchar_t* at = text; *at && g_gun_count < 64;) {
        wchar_t* end = at;
        const std::uint32_t item = std::wcstoul(at, &end, 16);
        if (end == at)
            break;
        if (item)
            g_guns[g_gun_count++] = item;
        at = *end ? end + 1 : end;
    }
}

void guns_add(std::uint32_t item)
{
    for (int i = 0; i < g_gun_count; ++i)
        if (g_guns[i] == item)
            return;
    if (g_gun_count >= 64)
        return;
    g_guns[g_gun_count++] = item;
    wchar_t text[64 * 9 + 2] = L"";
    for (int i = 0, used = 0; i < g_gun_count; ++i)
        used += std::swprintf(text + used, std::size(text) - used, i ? L",%08X" : L"%08X", g_guns[i]);
    WritePrivateProfileStringW(L"x3qol", L"shared_weapon_list", text, x3qol_ini());
    log("weapons: %08X joins the shared list (%d)", item, g_gun_count);
}

void shared_weapons(Feature&, int value)
{
    static std::uint64_t at = 0, who[2] = {};
    static int next = 0;
    give_tick();
    const std::uint64_t now = GetTickCount64();
    std::uint64_t me[2];
    if (!value || now - at < 2000 || !player(me))
        return;
    at = now;
    if (g_gun_count < 0)
        guns_load();
    if (me[0] != who[0] || me[1] != who[1]) { // another ped: after a switch or a load, go through the list again
        who[0] = me[0];
        who[1] = me[1];
        next = 0;
    }
    std::uint32_t held = 0;
    Call current, group;
    if (current.entity(me).pointer(&held).u64(0).u64(0).run(n_get_current_ped_weapon) && held && held != kUnarmed &&
        group.u32(held).run(n_get_weapontype_group) && static_cast<std::uint32_t>(group.returns[0]) != kThrown &&
        static_cast<std::uint32_t>(group.returns[0]) != kMelee && group.returns[0])
        guns_add(held);
    while (next < g_gun_count && has(me, g_guns[next]) != 0)
        ++next;
    if (next < g_gun_count && g_give.result != 1 && flag(n_is_screen_faded_in) && give(me, g_guns[next]))
        ++next;
}

// Gives one pistol by the same route and reads back that the player has it. It stays with the
// player for this session (nothing here saves the game).
bool test_weapons(Feature&, int call)
{
    constexpr std::uint32_t kPistol = 0x9B877501; // the weapon x3Vice's give test uses
    static std::uint64_t began = 0;
    static int before = 0, tried = 0;
    static bool asked = false;
    std::uint64_t me[2];
    if (!player(me))
        return true;
    if (call == 0) {
        began = GetTickCount64();
        before = has(me, kPistol);
        asked = false;
        tried = 0;
        std::uint32_t held = 0;
        Call current, group;
        current.entity(me).pointer(&held).u64(0).u64(0).run(n_get_current_ped_weapon);
        group.u32(held).run(n_get_weapontype_group);
        test_log("weapons: in hand %08X (group %08X); has the pistol: %d", held, static_cast<std::uint32_t>(group.returns[0]), before);
    }
    give_tick();
    if (!asked) {
        ++tried;
        asked = give(me, kPistol);
        if (asked)
            test_log("weapons: asked on tick %d (thread slot %d)", tried, g_slot);
        else if (GetTickCount64() - began > 8000) {
            test_log("weapons: no script program with the task type in %d ticks (slot %d)", tried, g_slot);
            return true;
        }
        return false;
    }
    if (g_give.result == 1)
        return false;
    test_log("weapons: the give %s; has the pistol: %d -> %d", g_give.result == 2 ? "was done" : "did not finish", before, has(me, kPistol));
    return true;
}

// Watches who the player is and whether that ped has the pistol, every 4 s for 4 minutes: for a
// switch of protagonist made by something else while Weapons for both is on.
bool test_watch(Feature&, int call)
{
    static std::uint64_t began = 0, at = 0, who[2] = {};
    static int had = -2;
    const std::uint64_t now = GetTickCount64();
    if (call == 0) {
        began = now;
        who[0] = who[1] = 0;
        had = -2;
    }
    std::uint64_t me[2];
    if (now - at >= 4000 && player(me)) {
        at = now;
        const int has_it = has(me, 0x9B877501);
        if (me[0] != who[0] || me[1] != who[1] || has_it != had)
            test_log("watch: %3llu s, player %llx:%llx, has the pistol: %d", (now - began) / 1000, me[0], me[1], has_it);
        who[0] = me[0];
        who[1] = me[1];
        had = has_it;
    }
    return now - began > 240000;
}

// --- fair registration fees ---
//
// The fee is not worked out: it is an amount in the game's item catalog (global at kCatalog), one
// per vehicle item variant, under the cost key kRegistration, and about a quarter of the buy price.
// What the game shows as a car's "Sell Value" was not found (GET_VEHICLE_MODEL_VALUE gave 0), so
// there is no cap by sale price: x3QoL sets every fee to a share of the game's own and keeps the
// game's amounts to put back. Vehicles the game calls predefined take their fee from the buy price
// of a parent item and are not covered.
constexpr std::uint32_t kCatalog = 0xABB9AA8, kRegistration = 0xF84593A4;
struct Fee {
    std::uintptr_t at;
    std::uint32_t game, item;
};
Fee g_fees[400];
int g_fee_count = -1;

void fees_find()
{
    g_fee_count = 0;
    const std::uint64_t catalog = rd(title() + kCatalog), items = rd(catalog + 0x30);
    std::uint16_t count = 0;
    if (!items || !peek(catalog + 0x38, &count, 2))
        return;
    for (std::uint32_t i = 0; i < count && g_fee_count < 400; ++i) {
        std::uint8_t item[40];
        if (!peek(items + i * 40ull, item, 40))
            return;
        std::uint64_t costs;
        std::uint16_t cost_count;
        std::memcpy(&costs, item + 0x18, 8);
        std::memcpy(&cost_count, item + 0x20, 2);
        for (std::uint32_t c = 0; c < cost_count && c < 16 && costs; ++c) {
            const std::uint64_t cost = costs + c * 48ull, amounts = rd(cost + 0x10);
            std::uint16_t n = 0;
            if (rd4(cost) != kRegistration || !amounts || !peek(cost + 0x18, &n, 2) || n != 1)
                continue;
            std::uint32_t key;
            std::memcpy(&key, item, 4);
            g_fees[g_fee_count++] = {static_cast<std::uintptr_t>(amounts + 4), rd4(amounts + 4), key};
        }
    }
    log("fees: %d registration fees found in the catalog", g_fee_count);
}

// Writes every fee as `percent` of the game's own. Returns how many differ from the game's.
int fees_set(int percent)
{
    int lowered = 0;
    for (int i = 0; i < g_fee_count; ++i) {
        const Fee& f = g_fees[i];
        const std::uint32_t want = percent >= 100 || percent < 1 || f.game > 10000000 ? f.game : static_cast<std::uint32_t>(std::uint64_t{f.game} * percent / 100);
        if (rd4(f.at) != want)
            poke(f.at, &want, 4);
        lowered += want != f.game;
    }
    return lowered;
}

void fees(Feature&, int value)
{
    static std::uint64_t at = 0;
    static int applied = 100;
    const std::uint64_t now = GetTickCount64();
    if (now - at < 2000 || value == applied)
        return;
    at = now;
    if (g_fee_count <= 0)
        fees_find();
    if (g_fee_count <= 0)
        return;
    log("fees: %d%% of the game's own: %d of %d lowered", value, fees_set(value), g_fee_count);
    applied = value;
}

void fees_text(int value, wchar_t* out, std::size_t size)
{
    if (value < 100)
        std::swprintf(out, size, L"%d%% of the game's", value);
    else
        std::swprintf(out, size, L"the game's own");
}

// Half price and back, read from the catalog each time.
bool test_fees(Feature& f, int)
{
    if (g_fee_count <= 0)
        fees_find();
    if (g_fee_count <= 0) {
        test_log("fees: none found in the catalog");
        return true;
    }
    const Fee& last = g_fees[g_fee_count - 1];
    const int half = fees_set(50);
    const std::uint32_t first_half = rd4(g_fees[0].at), last_half = rd4(last.at);
    const int back = fees_set(100);
    test_log("fees: %d in the catalog; at 50%% %d lowered (%u -> %u, %u -> %u); the game's own again: %u, %u (%d differ)", g_fee_count, half,
             g_fees[0].game, first_half, last.game, last_half, rd4(g_fees[0].at), rd4(last.at), back);
    fees_set(f.value);
    return true;
}

// --- money in steps ---
//
// The amount chooser (ATM, stash) is game script. It steps by 1, and after half a second of
// holding takes its step from a table by seconds held: 1 1 1 10 100 1000 10000. Four same-length
// edits per copy of that code (two programs have one) make it step by N at once and by 10 N after
// six seconds: the half second becomes 0 so the table is always used, the table's lowest index
// becomes 5, and entries 5 and 6 become N and 10 N. Every edit is made only where the game's own
// bytes are found, and they are written back when the setting is 0. These are writes into the
// script program's code in memory, at offsets for build 1.0.2.1. Which copy serves which screen is
// not known.
constexpr std::uint8_t kOperandKey[4] = {0x85, 0x94, 0xA7, 0xB6};
struct Chooser {
    std::uint32_t program;                     // name hash, at +0x10 of the program
    std::uint32_t wait, low, entry5, entry6;   // code offsets of: the 500's operand, push 0, the operands of 1000 and 10000
    std::uintptr_t code = 0;
    bool changed = false;
};
Chooser g_choosers[] = {
    {0x17CA1D94, 0x1E9B3E, 0x88648, 0x88626, 0x88638},
    {0x08D17348, 0x88AE02, 0x131D28, 0x131D06, 0x131D18},
};
constexpr int kMoneySteps[] = {0, 10, 100, 1000};

void operand(std::uint32_t value, std::uint8_t out[4])
{
    for (int i = 0; i < 4; ++i)
        out[i] = static_cast<std::uint8_t>(static_cast<std::uint8_t>(value >> (8 * i)) * 0x65) ^ kOperandKey[i];
}

// The code of the loaded script program called `name`: its allocation starts with a header that
// holds the name at +0x10 and the code pointer (the allocation + 0x180) at +0xE8.
std::uintptr_t script_code(std::uint32_t name)
{
    MEMORY_BASIC_INFORMATION mi;
    for (std::uintptr_t at = 0x10000; at < 0x7FFFFFFF0000 && VirtualQuery(reinterpret_cast<void*>(at), &mi, sizeof mi); at = reinterpret_cast<std::uintptr_t>(mi.BaseAddress) + mi.RegionSize) {
        const std::uintptr_t base = reinterpret_cast<std::uintptr_t>(mi.BaseAddress);
        if (mi.State == MEM_COMMIT && mi.Protect == PAGE_READWRITE && rd4(base + 0x10) == name && rd(base + 0xE8) == base + 0x180)
            return base + 0x180;
    }
    return 0;
}

// One edit: `count` bytes at `at` become `to` if they are `from` (or are `to` already).
bool edit(std::uintptr_t at, const std::uint8_t* from, const std::uint8_t* to, int count)
{
    std::uint8_t now[4];
    if (!peek(at, now, count))
        return false;
    if (std::memcmp(now, to, count) == 0)
        return true;
    return std::memcmp(now, from, count) == 0 && poke(at, to, count);
}

// Sets one chooser to step by `step` (0: the game's own). False: its code was not as expected.
bool chooser_set(Chooser& c, int step)
{
    static const std::uint8_t push0[2] = {0xDD, 0x0B}, push5[2] = {0x0E, 0xA1};
    std::uint8_t wait500[4], wait0[4], game5[4], game6[4], ours5[4], ours6[4], now[4];
    operand(500, wait500);
    operand(0, wait0);
    operand(1000, game5);
    operand(10000, game6);
    operand(step, ours5);
    operand(step * 10, ours6);
    std::uint8_t at_wait[4], at_low[2];
    if (!peek(c.code + c.wait, at_wait, 4) || !peek(c.code + c.low, at_low, 2))
        return false;
    const bool ours = std::memcmp(at_wait, wait0, 4) == 0 && std::memcmp(at_low, push5, 2) == 0;
    const bool game = std::memcmp(at_wait, wait500, 4) == 0 && std::memcmp(at_low, push0, 2) == 0 && peek(c.code + c.entry5, now, 4) &&
                      std::memcmp(now, game5, 4) == 0 && peek(c.code + c.entry6, now, 4) && std::memcmp(now, game6, 4) == 0;
    if (!ours && !game)
        return false; // neither the game's bytes nor ours: left alone
    if (!step) {
        if (ours) {
            poke(c.code + c.wait, wait500, 4);
            poke(c.code + c.low, push0, 2);
            poke(c.code + c.entry5, game5, 4);
            poke(c.code + c.entry6, game6, 4);
        }
        c.changed = false;
        return true;
    }
    poke(c.code + c.entry5, ours5, 4);
    poke(c.code + c.entry6, ours6, 4);
    edit(c.code + c.low, push0, push5, 2);
    edit(c.code + c.wait, wait500, wait0, 4);
    c.changed = true;
    return true;
}

int money_set(int step, bool say)
{
    int done = 0;
    for (Chooser& c : g_choosers) {
        if (!c.code || rd4(c.code - 0x180 + 0x10) != c.program)
            c.code = step || c.changed ? script_code(c.program) : 0;
        const bool ok = c.code && chooser_set(c, step);
        done += ok;
        if (say)
            log("money: program %08X %s, step %d %s", c.program, c.code ? "found" : "not loaded", step, ok ? "set" : "not set");
    }
    return done;
}

void money(Feature&, int value)
{
    static std::uint64_t at = 0;
    static int applied = 0;
    const std::uint64_t now = GetTickCount64();
    if (now - at < 5000 || (!value && !applied))
        return;
    at = now;
    const int step = kMoneySteps[value & 3];
    money_set(step, step != applied); // again every 5 s: the game may load the program anew
    applied = step;
}

void money_text(int value, wchar_t* out, std::size_t size)
{
    if (value)
        std::swprintf(out, size, L"$%d", kMoneySteps[value & 3]);
    else
        std::swprintf(out, size, L"$1 (the game's own)");
}

bool test_money(Feature& f, int)
{
    const int on = money_set(100, true);
    std::uint8_t a[4] = {}, b[4] = {};
    if (g_choosers[0].code) {
        peek(g_choosers[0].code + g_choosers[0].entry5, a, 4);
        peek(g_choosers[0].code + g_choosers[0].wait, b, 4);
    }
    const int off = money_set(0, true);
    test_log("money: step 100 set in %d of 2 programs (entry %02x %02x %02x %02x, wait %02x %02x %02x %02x), the game's own put back in %d", on, a[0], a[1],
             a[2], a[3], b[0], b[1], b[2], b[3], off);
    money_set(kMoneySteps[f.value & 3], false);
    return true;
}

// --- research steps for the two features that were not built (read only) ---

// Guns on your back: which shocking event types are within 30 m of the player now. Run it with and
// without a long gun on the back, near people: a type seen only with the gun is the one to remove.
bool test_guns(Feature&, int)
{
    Point here;
    if (!position(here))
        return true;
    char line[600];
    int used = 0, found = 0, asked = 0;
    for (int type = 0x51; type <= 0x260 && used < 580; ++type) {
        if (type == 0x1C5)
            type = 0x1F8; // the game's own check has no types between
        Call c;
        if (!c.i32(type).point(here).f32(30.0f).run(n_is_shocking_event_in_sphere))
            break;
        ++asked;
        if (c.flag()) {
            ++found;
            used += std::snprintf(line + used, sizeof line - used, " %x", type);
        }
    }
    test_log("guns: %d shocking event types asked for within 30 m, %d present:%s", asked, found, found ? line : " none");
    return true;
}

// Skip the walk and talk: whether any speech or conversation is playing, for three seconds. Nothing is skipped.
bool test_talk(Feature&, int call)
{
    static std::uint64_t began = 0;
    static int ticks = 0, talking = 0;
    if (call == 0) {
        began = GetTickCount64();
        ticks = talking = 0;
    }
    Call c;
    if (c.u64(0).run(n_is_any_speech_or_conversation_playing)) {
        ++ticks;
        talking += c.flag();
    }
    if (GetTickCount64() - began < 3000)
        return false;
    test_log("talk: speech or a conversation was playing on %d of %d ticks in 3 s", talking, ticks);
    return true;
}

// The shocking event types within 30 m of the player, as a bit set.
struct Events {
    std::uint64_t bits[10] = {};
    void add(const Events& o)
    {
        for (int i = 0; i < 10; ++i)
            bits[i] |= o.bits[i];
    }
    int text(const Events& without, char* out, int size) const // the types here that `without` lacks
    {
        int used = 0, count = 0;
        out[0] = 0;
        for (int type = 0; type < 640; ++type)
            if ((bits[type / 64] >> (type % 64) & 1) && !(without.bits[type / 64] >> (type % 64) & 1) && used < size - 8) {
                used += std::snprintf(out + used, size - used, " %x", type);
                ++count;
            }
        return count;
    }
};

Events events_near()
{
    Events found;
    Point here;
    if (!position(here))
        return found;
    for (int type = 0x51; type <= 0x260; ++type) {
        if (type == 0x1C5)
            type = 0x1F8;
        Call c;
        if (!c.i32(type).point(here).f32(30.0f).run(n_is_shocking_event_in_sphere))
            break;
        if (c.flag())
            found.bits[type / 64] |= 1ull << (type % 64);
    }
    return found;
}

// Guns on your back, the experiment: the event types near the player for 8 s, then a carbine is
// given (it goes on the back) and the types for 20 s more. A type seen only with the gun is the
// reaction. The carbine stays for the session; nothing here saves the game.
bool test_slung(Feature&, int call)
{
    static constexpr std::uint32_t kLong[] = {0xB4CEB6BD, 0xA13BCF8E, 0xB935906B, 0xE9203A47, 0x0A1A9ED3, 0x433E022D, 0x886950EC, 0xF83634D3};
    static std::uint64_t began = 0, last = 0;
    static Events before, after, slung;
    static int stage = 0, which = 0;
    const std::uint64_t now = GetTickCount64();
    std::uint64_t me[2];
    if (!player(me))
        return true;
    if (call == 0) {
        began = now;
        before = after = slung = Events{};
        stage = which = 0;
    }
    give_tick();
    if (now - last < 500)
        return false;
    last = now;
    (stage == 0 ? before : stage == 2 ? after : stage == 3 ? slung : Events{}).add(events_near());
    char line[400];
    if (stage == 0 && now - began > 8000) {
        const int count = before.text(Events{}, line, sizeof line);
        test_log("slung: before, %d event types within 30 m:%s", count, line);
        stage = 1;
        began = now;
    } else if (stage == 1 && g_give.result != 1) { // one long gun after another until the player has one
        if (which > 0 && has(me, kLong[which - 1]) == 1) {
            test_log("slung: the player now has %08X", kLong[which - 1]);
            stage = 2;
            began = now;
        } else if (which == static_cast<int>(std::size(kLong)) || now - began > 40000) {
            test_log("slung: none of %d long guns tried came to the player", which);
            return true;
        } else if (give(me, kLong[which]))
            ++which;
    } else if (stage == 2 && now - began > 12000) {
        std::uint32_t held = 0;
        Call current, holster;
        current.entity(me).pointer(&held).u64(0).u64(0).run(n_get_current_ped_weapon);
        const int all = after.text(before, line, sizeof line);
        test_log("slung: gun in hand (%08X), %d event types not seen before:%s", held, all, line);
        holster.entity(me).u32(kUnarmed).u64(1).u64(0).u64(0).u64(0).u64(0).run(n_set_current_ped_weapon); // hands empty: the gun goes on the back
        stage = 3;
        began = now + 4000; // the holstering itself is not counted
        return false;
    } else if (stage == 3 && now < began) {
        slung = Events{};
    } else if (stage == 3 && now - began > 20000) {
        std::uint32_t held = 0;
        Call current;
        current.entity(me).pointer(&held).u64(0).u64(0).run(n_get_current_ped_weapon);
        const int fresh = slung.text(before, line, sizeof line);
        test_log("slung: gun on the back (in hand %08X, has it %d), 20 s: %d event types not seen before:%s", held, has(me, kLong[which - 1]), fresh,
                 fresh ? line : " none");
        return true;
    }
    return false;
}

// --- skip the talk ---
//
// A key that asks the game to go to the next line of the scripted conversation that is playing.
// It hurries the talk, not the walk. Whether a mission's script follows is not known.
Hotkey* g_skip_key = nullptr;
void skip_talk(Feature&, int value)
{
    if (!take(*g_skip_key) || !value)
        return;
    Call c;
    log("skip the talk: asked for the next line: %s", c.u64(0).run(n_skip_to_next_scripted_conversation_line) ? "done" : "fault");
}

bool test_skip(Feature&, int)
{
    Call playing, c;
    playing.u64(0).run(n_is_any_speech_or_conversation_playing);
    const bool ran = c.u64(0).run(n_skip_to_next_scripted_conversation_line);
    test_log("skip the talk: speech playing %d; asked for the next line: %s", playing.flag(), ran ? "no fault" : "fault");
    return true;
}

// --- first person ---
//
// The game has a first-person view it does not offer. Its on-foot camera component keeps the view
// mode at +0x98 (0 third person, 2 first person) and a requested mode at +0xA8 (-1: none), and its
// per-frame update calls a "switch view" function (RVA 0xAA00F0) with the component in rcx, which
// acts when the request differs from the mode. x3QoL detours that function and sets the request to
// 2 while the switch is on; to go back it asks for 0, waits for the mode to leave 2, then puts the
// game's own request back. The fields and the function are from Kerosene (ACDevkit, MIT,
// src/firstperson.cpp), which credits ChuangHoward902/first-person-native (MIT); no code taken.
constexpr Site kViewSwitch = Site {"first person: the view switch", 0x00AA00F0, 7, 0xe38b79e43fe6f432ULL};
constexpr Site kViewSwitchBody = Site {"first person: its fields", 0x00AA00FA, 12, 0xd5ded68f82a8ba0cULL}; // mov ecx,[rcx+0A4h]; mov ebx,[rsi+0A8h]
constexpr std::size_t kViewMode = 0x98, kViewRequest = 0xA8;
void (*g_view_switch)(std::uint8_t*) = nullptr;
std::atomic<bool> g_view_want{false}, g_view_hooked{false}, g_view_fault{false};
std::atomic<int> g_view_mode{-1}; // as the hook last saw it
int g_view_saved = -1;            // the game's own request
bool g_view_applied = false;

void view_guarded(std::uint8_t* component)
{
    __try {
        auto& request = *reinterpret_cast<std::int32_t*>(component + kViewRequest);
        const std::int32_t mode = *reinterpret_cast<std::int32_t*>(component + kViewMode);
        if (g_view_want) {
            if (request != 2) {
                if (!g_view_applied)
                    g_view_saved = request;
                request = 2;
            }
            g_view_applied = true;
        } else if (g_view_applied) {
            if (request == 2)
                request = 0; // -1 would leave the view where it is
            if (mode != 2) {
                if (request == 0)
                    request = g_view_saved;
                g_view_applied = false;
            }
        }
        g_view_mode = mode;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_view_fault = true;
        g_view_want = false;
    }
}

void view_hook(std::uint8_t* component) // on the game's camera thread
{
    while (!g_view_switch) // called between the patch and the store of what it returned
        _mm_pause();
    if (!g_view_fault)
        view_guarded(component);
    g_view_switch(component);
}

Hotkey* g_view_key = nullptr;
void first_person(Feature& f, int value)
{
    if (take(*g_view_key)) {
        value = !value;
        WritePrivateProfileStringW(L"x3qol", f.key, value ? L"1" : L"0", x3qol_ini());
        f.value = value;
        log("first person: %s by its key", value ? "on" : "off");
    }
    if (g_view_fault) {
        f.dead = true;
        log("first person: the camera's fields were not there: off");
        return;
    }
    if (value && !g_view_hooked) { // nothing of the game is touched until it is first switched on
        if (!matches(kViewSwitchBody) || !(g_view_switch = static_cast<void (*)(std::uint8_t*)>(detour(kViewSwitch, &view_hook)))) {
            f.dead = true;
            log("first person: the view switch is not the expected code (another first-person mod?): off");
            return;
        }
        g_view_hooked = true;
    }
    g_view_want = value != 0;
}

// On for 8 s, off again: the mode the game reports is the proof, and a picture taken meanwhile.
bool test_first_person(Feature& f, int call)
{
    static std::uint64_t began = 0;
    static int said = -1;
    const std::uint64_t now = GetTickCount64();
    if (call == 0) {
        began = now;
        said = -1;
    }
    const int phase = now - began < 2000 ? 0 : now - began < 10000 ? 1 : 2;
    first_person(f, phase == 1);
    if (phase != said && now - began > static_cast<std::uint64_t>(phase == 0 ? 1500 : phase == 1 ? 6000 : 14000)) {
        said = phase;
        test_log("first person: asked %s, the game's view mode is %d (2 is first person)", phase == 1 ? "on" : "off", g_view_mode.load());
    }
    if (now - began < 15000)
        return false;
    first_person(f, f.value);
    return true;
}

// --- fitness lasts longer ---
//
// How long a workout lasts before the level starts to fall is data the fitness script reads each
// time it starts a timer: hours. The global at kFitnessTuning points at the settings object (loaded
// from the game's data): ten u32, of which +0x0C is Cardio's window, then a table of the two
// protagonists, each with arrays of 24-byte level items whose +0x0C is that level's window in hours
// (category 0 Cardio, category 1 Strength). x3QoL multiplies those hours and keeps the game's own
// to put back. A window already running keeps its end: the new length counts from the next workout.
constexpr std::uint32_t kFitnessTuning = 0x9E24FD8;
constexpr std::uint32_t kJason = 0x072B3FF4, kLucia = 0xD058819F;
constexpr int kNever = 11, kNeverHours = 20000; // "never": 833 days; the hours go into 32-bit seconds
struct Hours {
    std::uintptr_t at;
    std::uint32_t game, put;
};
Hours g_hours[40];
int g_hour_count = 0;

// The addresses of the hours that count, read anew each time: the game may load the object again.
int fitness_hours(std::uintptr_t out[], int most)
{
    std::uintptr_t tuning = 0, groups = 0;
    int n = 0;
    if (!peek(title() + kFitnessTuning, &tuning, 8) || !tuning || !peek(tuning + 0x30, &groups, 8) || !groups)
        return 0;
    out[n++] = tuning + 0x0C;
    std::uint32_t group_count = 0;
    peek(tuning + 0x28, &group_count, 4);
    for (std::uint32_t slot = 0; slot < 16 * group_count && slot < 64; ++slot) { // groups of 0x710: 16 control bytes, then 16 entries of 0x70
        std::uint8_t control = 0xFF;
        std::uint32_t who = 0;
        const std::uintptr_t group = groups + slot / 16 * 0x710, entry = group + 16 + slot % 16 * 0x70;
        if (!peek(group + slot % 16, &control, 1) || control >= 0x80 || !peek(entry, &who, 4) || (who != kJason && who != kLucia))
            continue;
        for (std::size_t list : {std::size_t{0x0C}, std::size_t{0x2C}}) { // Cardio, Strength
            std::uint32_t count = 0;
            std::uintptr_t items = 0;
            if (!peek(entry + list, &count, 4) || !peek(entry + list + 4, &items, 8) || !items || count > 8)
                continue;
            for (std::uint32_t i = 0; i < count && n < most; ++i)
                out[n++] = items + i * 24 + 0x0C;
        }
    }
    return n;
}

void fitness(Feature& f, int value)
{
    static std::uint64_t at = 0;
    const std::uint64_t now = GetTickCount64();
    if (now - at < 1000 || (value <= 1 && !g_hour_count))
        return;
    at = now;
    std::uintptr_t where[40];
    const int count = fitness_hours(where, 40);
    Hours next[40];
    int kept = 0, changed = 0;
    for (int i = 0; i < count; ++i) {
        std::uint32_t now_there = 0;
        if (!peek(where[i], &now_there, 4))
            continue;
        Hours h{where[i], now_there, now_there};
        for (int j = 0; j < g_hour_count; ++j)
            if (g_hours[j].at == where[i] && g_hours[j].put == now_there) // still what we wrote: the game's own is known
                h.game = g_hours[j].game;
        if (h.game < 1 || h.game > 1000) // not hours: left alone
            continue;
        const std::uint32_t want = value <= 1 ? h.game : value >= kNever ? kNeverHours : h.game * static_cast<std::uint32_t>(value);
        if (want != now_there) {
            if (!poke(where[i], &want, 4))
                continue;
            ++changed;
        }
        h.put = want;
        if (value > 1)
            next[kept++] = h;
    }
    std::memcpy(g_hours, next, sizeof(Hours) * kept);
    g_hour_count = kept;
    if (changed)
        log("fitness: %d workout windows now %dx the game's own", changed, value >= kNever ? 0 : value);
    (void)f;
}

void fitness_text(int value, wchar_t* out, std::size_t size)
{
    if (value <= 1)
        std::swprintf(out, size, L"1x (the game's own)");
    else if (value >= kNever)
        std::swprintf(out, size, L"never");
    else
        std::swprintf(out, size, L"%dx slower", value);
}

void fitness_state(const char* when)
{
    std::uintptr_t where[40];
    const int count = fitness_hours(where, 40);
    char line[400];
    int used = 0;
    for (int i = 0; i < count && used < 380; ++i) {
        std::uint32_t hours = 0;
        peek(where[i], &hours, 4);
        used += std::snprintf(line + used, sizeof line - used, " %u", hours);
    }
    test_log("fitness %s: %d windows, hours:%s", when, count, count ? line : " none");
}

// 3x for two seconds, then the game's own again, reading the hours each time.
bool test_fitness(Feature& f, int call)
{
    static std::uint64_t began = 0;
    static int stage = 0;
    const std::uint64_t now = GetTickCount64();
    if (call == 0) {
        began = now;
        stage = 0;
        fitness_state("before");
    }
    fitness(f, now - began < 2500 ? 3 : 1);
    if (stage == 0 && now - began > 2000) {
        stage = 1;
        fitness_state("at 3x");
    }
    if (now - began < 5000)
        return false;
    fitness_state("back at 1x");
    fitness(f, f.value);
    return true;
}

} // namespace

Feature g_features[] = {
    {L"no_vignette", L"No vignette (aiming, speed)", Kind::Toggle, 0, 0, 1, 1, true, &vignette, nullptr, nullptr, "vignette", &test_vignette},
    {nullptr, L"", Kind::Action, 0, 0, 0, 0, false, nullptr, nullptr, nullptr, "tick", &test_tick},
    {nullptr, L"", Kind::Action, 0, 0, 0, 0, false, nullptr, nullptr, nullptr, "hold", &test_hold},
    {nullptr, L"", Kind::Action, 0, 0, 0, 0, false, nullptr, nullptr, nullptr, "guns", &test_guns},
    {nullptr, L"", Kind::Action, 0, 0, 0, 0, false, nullptr, nullptr, nullptr, "watch", &test_watch},
    {nullptr, L"", Kind::Action, 0, 0, 0, 0, false, nullptr, nullptr, nullptr, "drive", &test_drive},
    {nullptr, L"", Kind::Action, 0, 0, 0, 0, false, nullptr, nullptr, nullptr, "savedmove", &test_saved_move},
    {nullptr, L"", Kind::Action, 0, 0, 0, 0, false, nullptr, nullptr, nullptr, "slung", &test_slung},
    {L"skip_talk", L"Skip the talk key", Kind::Toggle, 0, 0, 1, 1, false, &skip_talk, nullptr, nullptr, "skip", &test_skip},
    {nullptr, L"", Kind::Action, 0, 0, 0, 0, false, nullptr, nullptr, nullptr, "waypoint", &test_waypoint},
    {nullptr, L"", Kind::Action, 0, 0, 0, 0, false, nullptr, nullptr, nullptr, "talk", &test_talk},
    {L"radio_keys", L"Radio station keys", Kind::Toggle, 1, 0, 1, 1, true, &radio, nullptr, nullptr, "radio", &test_radio},
    {L"fitness_slower", L"Fitness lasts longer", Kind::Value, 1, 1, 11, 1, true, &fitness, nullptr, &fitness_text, "fitness", &test_fitness},
    {nullptr, L"the fade", Kind::Action, 0, 0, 0, 0, false, &blackout_tick, nullptr, nullptr, "", nullptr},
    {L"go_to_waypoint", L"Go to the waypoint (Enter)", Kind::Action, 0, 0, 0, 0, true, nullptr, &travel_waypoint, nullptr, "travel", &test_travel},
    {L"quiet_partner", L"Quiet partner", Kind::Toggle, 0, 0, 1, 1, true, &quiet_partner, nullptr, nullptr, "quiet", &test_quiet},
    {L"no_forced_braking", L"No forced braking", Kind::Toggle, 0, 0, 1, 1, true, &no_braking, nullptr, nullptr, "braking", &test_braking},
    {L"load_where_saved", L"Load where you saved", Kind::Toggle, 1, 0, 1, 1, false, &load_where_saved, nullptr, nullptr, "saved", &test_saved},
    {L"shared_weapons", L"Weapons for both", Kind::Toggle, 0, 0, 1, 1, true, &shared_weapons, nullptr, nullptr, "weapons", &test_weapons},
    {L"registration_fee_percent", L"Registration fees", Kind::Value, 100, 10, 100, 10, true, &fees, nullptr, &fees_text, "fees", &test_fees},
    {L"money_step", L"Money chooser step", Kind::Value, 2, 0, 3, 1, true, &money, nullptr, &money_text, "money", &test_money},
    {L"first_person", L"First person", Kind::Toggle, 0, 0, 1, 1, true, &first_person, nullptr, nullptr, "firstperson", &test_first_person},
    {L"nap_until", L"Nap until (Enter)", Kind::Value, 0, 0, 3, 1, true, &nap, &nap_now, &nap_text, "nap", &test_nap},
};
const int g_feature_count = static_cast<int>(std::size(g_features));

Hotkey g_hotkeys[] = {
    {L"radio_next_key", VK_OEM_PERIOD, L"radio_keys"},
    {L"radio_previous_key", VK_OEM_COMMA, L"radio_keys"},
    {L"nap_key", 0, L"nap_until"},
    {L"first_person_key", VK_F5, L"first_person", true},
    {L"skip_talk_key", VK_OEM_6, L"skip_talk"},
};
const int g_hotkey_count = static_cast<int>(std::size(g_hotkeys));
namespace {
struct Wire {
    Wire()
    {
        g_radio_keys = &g_hotkeys[0];
        g_nap_key = &g_hotkeys[2];
        g_view_key = &g_hotkeys[3];
        g_skip_key = &g_hotkeys[4];
    }
} g_wire;
} // namespace
