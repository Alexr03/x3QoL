// x3QoL's features. Each is a row of g_features: a setting, a menu row and a test step.
// docs/notes.md says how each one works and how its addresses were found.
#include <cstdio>
#include <cstring>
#include <cwchar>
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

enum class Nap { Idle, Out, In };
Nap g_nap = Nap::Idle;
std::uint64_t g_nap_at = 0;
Hotkey* g_nap_key = nullptr;

void nap(Feature& f, int value)
{
    const std::uint64_t now = GetTickCount64();
    if (g_nap == Nap::Out && (flag(n_is_screen_faded_out) || now - g_nap_at > 2500)) {
        const int before = number(n_get_clock_hours) * 100 + number(n_get_clock_minutes);
        Call c;
        c.i32(kNapHours[value & 3]).i32(0).i32(0).run(n_advance_clock_time_to);
        log("nap: %02d:%02d -> %02d:%02d (day %d)", before / 100, before % 100, number(n_get_clock_hours), number(n_get_clock_minutes),
            number(n_get_clock_day_of_month));
        log("nap: the screen was %s after %d ms", flag(n_is_screen_faded_out) ? "black" : "not black", static_cast<int>(now - g_nap_at));
        g_nap = Nap::In;
        g_nap_at = now;
    } else if (g_nap == Nap::In && now - g_nap_at > 400) {
        Call c;
        c.u32(kFadeId).i32(kFadeMs).i32(0).run(n_revoke_screen_fade_out);
        if (now - g_nap_at > 1200 && flag(n_is_screen_faded_in))
            g_nap = Nap::Idle;
        else if (now - g_nap_at > 20000) {
            log("nap: the screen did not come back within 20 s");
            g_nap = Nap::Idle;
        }
    }
    if (take(*g_nap_key) && g_nap == Nap::Idle && f.act)
        f.act(f);
}

void nap_now(Feature&)
{
    if (g_nap != Nap::Idle)
        return;
    Call c; // id, ms, colour (three, black), no loading spinner, "default", linear
    if (c.u32(kFadeId).i32(kFadeMs).i32(0).i32(0).i32(0).u64(0).u32(kDefaultHash).i32(0).run(n_initiate_screen_fade_out)) {
        g_nap = Nap::Out;
        g_nap_at = GetTickCount64();
    }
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
    if (g_nap != Nap::Idle && now - began < 30000)
        return false;
    clock_state("after");
    Call c;
    c.i32(hour).i32(minute).i32(0).u64(0).run(n_set_clock_time);
    clock_state("put back");
    return true;
}

// --- fitness lasts longer ---
constexpr std::uint32_t kFitnessTuning = 0x9E24FD8; // a pointer to the fitness settings, loaded from the game's data
bool test_fitness(Feature&, int)
{
    std::uintptr_t tuning = 0;
    std::uint32_t v[14] = {};
    if (!peek(title() + kFitnessTuning, &tuning, 8) || !tuning || !peek(tuning, v, sizeof v)) {
        test_log("fitness: no settings object");
        return true;
    }
    test_log("fitness: settings at %llx: %u %u %u %u %u %u %u %u %u %u, map capacity %u", static_cast<unsigned long long>(tuning), v[0], v[1], v[2],
             v[3], v[4], v[5], v[6], v[7], v[8], v[9], v[10]);
    return true;
}

} // namespace

Feature g_features[] = {
    {L"no_vignette", L"No vignette (aiming, speed)", Kind::Toggle, 0, 0, 1, 1, true, &vignette, nullptr, nullptr, "vignette", &test_vignette},
    {nullptr, L"", Kind::Action, 0, 0, 0, 0, false, nullptr, nullptr, nullptr, "tick", &test_tick},
    {nullptr, L"", Kind::Action, 0, 0, 0, 0, false, nullptr, nullptr, nullptr, "hold", &test_hold},
    {L"radio_keys", L"Radio station keys", Kind::Toggle, 1, 0, 1, 1, false, &radio, nullptr, nullptr, "radio", &test_radio},
    {L"fitness_slower", L"Fitness lasts longer", Kind::Value, 1, 1, 11, 1, false, nullptr, nullptr, nullptr, "fitness", &test_fitness},
    {L"nap_until", L"Nap until (Enter)", Kind::Value, 0, 0, 3, 1, true, &nap, &nap_now, &nap_text, "nap", &test_nap},
};
const int g_feature_count = static_cast<int>(std::size(g_features));

Hotkey g_hotkeys[] = {
    {L"radio_next_key", VK_OEM_PERIOD, L"radio_keys"},
    {L"radio_previous_key", VK_OEM_COMMA, L"radio_keys"},
    {L"nap_key", 0, L"nap_until"},
};
const int g_hotkey_count = static_cast<int>(std::size(g_hotkeys));
namespace {
struct Wire {
    Wire()
    {
        g_radio_keys = &g_hotkeys[0];
        g_nap_key = &g_hotkeys[2];
    }
} g_wire;
} // namespace
