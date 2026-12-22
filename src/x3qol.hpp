// What x3qol.cpp (the core), features.cpp (the features) and menu.cpp (the menu) share.
#pragma once

#include <windows.h>

#include <bit>
#include <cstddef>
#include <cstdint>

// --- addresses: build 1.0.2.1 only, every one checked before use ---
// scripts/check-addresses.py reads the `Native` and `Site` lines of the sources and checks each
// against the executable on disk; scripts/natives.py prints them.

// A script native, called at its handler. Every handler carries its native's hash in its code,
// which is the check: so a handler another mod has detoured still passes.
struct Native {
    const char* name;
    std::uint32_t rva;
    std::uint64_t hash;
    int state = 0; // 1 checked, -1 not the expected code
};
// `count` bytes of the title's code or data whose FNV-1a 64 is `fnv`: what is detoured or patched.
struct Site {
    const char* name;
    std::uint32_t rva;
    std::uint8_t count;
    std::uint64_t fnv;
};

struct Point {
    float x = 0.0f, y = 0.0f, z = 0.0f;
};

// One native call. Only on the tick. False when the handler is not the expected code or faulted;
// a fault also turns the feature that made the call off.
struct Call {
    alignas(32) std::uint64_t args[16] = {}; // handlers store vectors with aligned AVX moves
    alignas(32) std::uint64_t returns[16] = {};
    int count = 0;
    Call& u64(std::uint64_t v) { args[count++] = v; return *this; }
    Call& i32(std::int32_t v) { return u64(static_cast<std::uint32_t>(v)); }
    Call& u32(std::uint32_t v) { return u64(v); }
    Call& f32(float v) { return u64(std::bit_cast<std::uint32_t>(v)); }
    Call& entity(const std::uint64_t* handle) { return u64(handle[0]).u64(handle[1]); } // two cells
    Call& point(Point p)
    {
        u64(std::bit_cast<std::uint32_t>(p.x) | static_cast<std::uint64_t>(std::bit_cast<std::uint32_t>(p.y)) << 32);
        return u64(std::bit_cast<std::uint32_t>(p.z));
    }
    Call& pointer(void* p) { return u64(reinterpret_cast<std::uint64_t>(p)); }
    bool run(Native& native);
    bool flag() const { return (returns[0] & 0xFF) != 0; }
    std::int32_t integer() const { return static_cast<std::int32_t>(returns[0]); }
    float real() const { return std::bit_cast<float>(static_cast<std::uint32_t>(returns[0])); }
    Point vector() const // three floats packed into the first two result cells
    {
        return {std::bit_cast<float>(static_cast<std::uint32_t>(returns[0])), std::bit_cast<float>(static_cast<std::uint32_t>(returns[0] >> 32)),
                std::bit_cast<float>(static_cast<std::uint32_t>(returns[1]))};
    }
};

// --- features ---

enum class Kind { Toggle, Value, Action };

// One feature: a key in x3qol.ini, a row in the menu, a step for X3QOL_TEST.
struct Feature {
    const wchar_t* key;   // in x3qol.ini; for an Action row it is only the row's name
    const wchar_t* label; // in the menu
    Kind kind;
    int otherwise, least, most, step; // the default; a Value's range and step
    bool shown;                       // false: built but not seen working, so not in the menu and always off
    // Every tick, with the setting. 0 is off, and must leave the game as it was found.
    void (*tick)(Feature&, int value);
    void (*act)(Feature&);                                    // an Action row was chosen; on the tick
    void (*text)(int value, wchar_t* out, std::size_t size); // a Value's text, when a number is not enough
    const char* test_id;                                      // X3QOL_TEST=<id>
    bool (*test)(Feature&, int call);                         // called each tick until it returns true
    int value = 0;     // the setting as last read
    bool dead = false; // it faulted or its addresses did not check: off until the game restarts
};
extern Feature g_features[];
extern const int g_feature_count;

// A key of a feature's own, read from x3qol.ini as a virtual-key number (0: none).
struct Hotkey {
    const wchar_t* key;
    int otherwise;
    const wchar_t* feature; // the key of the feature it belongs to: no key while that is off or hidden
    bool even_off = false;  // the key works while the feature's switch is off (it is what switches it)
    unsigned vk = 0;
    long pressed = 0; // presses not yet taken
};
extern Hotkey g_hotkeys[];
extern const int g_hotkey_count;
bool take(Hotkey& key); // on the tick: true once per press

// --- the core, for features ---

std::uintptr_t title();                                // where the title's image is mapped
void log(const char* format, ...);                     // x3qol.log
void test_log(const char* format, ...);                // x3qol-test.log, and x3qol.log
int setting(const wchar_t* key, int otherwise);        // straight from x3qol.ini
bool matches(const Site& site);                        // the bytes there are the expected ones
bool peek(std::uintptr_t address, void* out, std::size_t count);       // the game's memory, under a fault guard
bool poke(std::uintptr_t address, const void* from, std::size_t count); // data only
bool patch(const Site& site, const void* bytes);       // code: checked by hash, then written
bool unpatch(const Site& site, const void* original);  // and put back
void* detour(const Site& site, void* hook);            // null when the bytes are not the expected ones
bool player(std::uint64_t handle[2]);                  // the player's ped; false when there is none

// --- the menu ---

const wchar_t* x3qol_ini();
void x3qol_menu(HINSTANCE self);
void x3qol_act(int feature);      // from the menu's thread: run this Action on the next tick
bool x3qol_key(unsigned vk);      // from the menu's thread: a key was pressed; true when a feature owns it
