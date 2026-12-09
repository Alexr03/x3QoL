// x3QoL: small quality-of-life changes for the game's story mode, each a switch of its own. A
// standalone DLL for larp's mods folder, build 1.0.2.1: it needs no script extender. This file is
// the core (the log, the settings, native calls, the tick, the test steps); features.cpp holds the
// features and menu.cpp the menu. docs/notes.md says how each feature works.
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <atomic>
#include <intrin.h>
#include <iterator>
#include <string>

#include "native_hook.hpp"
#include "x3qol.hpp"

namespace {

std::uintptr_t g_base = 0;
std::FILE* g_log = nullptr;
std::FILE* g_test_log = nullptr;
std::wstring g_ini;
Feature* g_current = nullptr; // the feature whose code is running on the tick

void write(std::FILE* file, const char* format, va_list args)
{
    if (!file)
        return;
    std::vfprintf(file, format, args);
    std::fputc('\n', file);
    std::fflush(file);
}

// What a handler gets in rcx: where its argument cells are, where its result goes, how many cells.
struct Frame {
    std::uint64_t* args;
    std::uint64_t* returns;
    std::int32_t count;
    std::int32_t reserved;
};

// False when the handler faulted. It may then still hold the natives' lock, which would stop every
// script: the lock's first qword has its owner's thread id in the high half and the depth is at +16.
bool guarded(std::uintptr_t handler, Frame* frame)
{
    auto* lock = reinterpret_cast<std::uint32_t*>(g_base + native_hook::kNativeLockRva);
    const bool held = lock[1] == GetCurrentThreadId();
    const std::uint32_t depth = held ? lock[4] : 0;
    __try {
        reinterpret_cast<void (*)(Frame*)>(handler)(frame);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        for (int i = 0; i < 16 && lock[1] == GetCurrentThreadId() && lock[4] > depth; ++i)
            reinterpret_cast<void (*)(void*)>(g_base + native_hook::kLockLeaveRva)(lock);
        return false;
    }
}

// A handler carries its native's hash (it writes it to its caller when called with a negative
// count): look for it in the handler's code.
constexpr std::size_t kHandlerWindow = 0x400; // check-addresses.py looks in the same window
bool carries(std::uintptr_t handler, std::uint64_t hash)
{
    __try {
        const auto* at = reinterpret_cast<const std::uint8_t*>(handler);
        for (std::size_t i = 0; i + 8 <= kHandlerWindow; ++i)
            if (std::memcmp(at + i, &hash, 8) == 0)
                return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    return false;
}

void fault(const char* what)
{
    if (g_current) {
        g_current->dead = true;
        log("%s: \"%ls\" is off until the game restarts", what, g_current->label);
    } else {
        log("%s", what);
    }
}

} // namespace

std::uintptr_t title() { return g_base; }
const wchar_t* x3qol_ini() { return g_ini.c_str(); }

void log(const char* format, ...)
{
    va_list args;
    va_start(args, format);
    write(g_log, format, args);
    va_end(args);
}

void test_log(const char* format, ...)
{
    va_list args;
    va_start(args, format);
    write(g_test_log, format, args);
    va_end(args);
    va_start(args, format);
    write(g_log, format, args);
    va_end(args);
}

int setting(const wchar_t* key, int otherwise) { return static_cast<int>(GetPrivateProfileIntW(L"x3qol", key, otherwise, g_ini.c_str())); }

bool Call::run(Native& native)
{
    if (native.state == 0) {
        native.state = carries(g_base + native.rva, native.hash) ? 1 : -1;
        if (native.state < 0)
            log("%s is not the expected code: not called", native.name);
    }
    if (native.state < 0)
        return false;
    Frame frame{args, returns, count, 0};
    if (guarded(g_base + native.rva, &frame))
        return true;
    native.state = -1;
    char what[96];
    std::snprintf(what, sizeof what, "%s faulted", native.name);
    fault(what);
    return false;
}

bool peek(std::uintptr_t address, void* out, std::size_t count)
{
    __try {
        std::memcpy(out, reinterpret_cast<const void*>(address), count);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

bool poke(std::uintptr_t address, const void* from, std::size_t count)
{
    __try {
        std::memcpy(reinterpret_cast<void*>(address), from, count);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

bool matches(const Site& site)
{
    std::uint8_t bytes[32];
    return site.count <= sizeof bytes && peek(g_base + site.rva, bytes, site.count) && native_hook::detail::matches(bytes, site.count, site.fnv);
}

bool patch(const Site& site, const void* bytes)
{
    return matches(site) && native_hook::detail::write_code(reinterpret_cast<std::uint8_t*>(g_base + site.rva), static_cast<const std::uint8_t*>(bytes), site.count);
}

bool unpatch(const Site& site, const void* original)
{
    return native_hook::detail::write_code(reinterpret_cast<std::uint8_t*>(g_base + site.rva), static_cast<const std::uint8_t*>(original), site.count);
}

void* detour(const Site& site, void* hook) { return native_hook::detour(g_base + site.rva, site.count, site.fnv, hook); }

inline Native n_player_ped_id{"PLAYER::PLAYER_PED_ID", 0x04504480, 0x6471F11FF69D8A77ULL};

bool player(std::uint64_t handle[2])
{
    Call me;
    if (!me.run(n_player_ped_id) || !(me.returns[0] | me.returns[1]))
        return false;
    handle[0] = me.returns[0];
    handle[1] = me.returns[1];
    return true;
}

bool take(Hotkey& key)
{
    if (key.pressed <= 0)
        return false;
    InterlockedDecrement(&key.pressed);
    return true;
}

std::atomic<std::uint64_t> g_acts{0};
void x3qol_act(int feature) { g_acts |= 1ULL << feature; } // the menu's thread

bool x3qol_key(unsigned vk)
{
    bool taken = false;
    for (int i = 0; i < g_hotkey_count; ++i)
        if (g_hotkeys[i].vk && g_hotkeys[i].vk == vk) {
            InterlockedIncrement(&g_hotkeys[i].pressed);
            taken = true;
        }
    return taken;
}

namespace {

// --- the test steps ---
//
// X3QOL_TEST=<id>,<id>... runs those features' test steps in turn once the player has existed for
// X3QOL_TEST_AFTER seconds (60 unless set). Each is named in x3qol-test.log before it runs, so a
// crash names the step.
char g_test_ids[256] = {};
const char* g_test_next = nullptr;
Feature* g_test = nullptr;
int g_test_calls = 0;
std::uint64_t g_player_since = 0, g_test_at = 0, g_test_after = 60000;

void run_tests(std::uint64_t now)
{
    if (!g_test_next)
        return;
    std::uint64_t me[2];
    if (!player(me)) {
        g_player_since = 0;
        return;
    }
    if (!g_player_since)
        g_player_since = now;
    if (now - g_player_since < g_test_after || now < g_test_at)
        return;
    if (!g_test) {
        if (!*g_test_next) {
            test_log("done");
            g_test_next = nullptr;
            return;
        }
        char id[32] = {};
        std::size_t n = std::strcspn(g_test_next, ",");
        std::memcpy(id, g_test_next, n < sizeof id - 1 ? n : sizeof id - 1);
        g_test_next += n + (g_test_next[n] == ',');
        for (int i = 0; i < g_feature_count; ++i)
            if (g_features[i].test && std::strcmp(g_features[i].test_id, id) == 0)
                g_test = &g_features[i];
        test_log(g_test ? "step %s" : "step %s: no such step", id);
        g_test_calls = 0;
        g_test_at = now + 500; // the line is on disk before the step runs
        return;
    }
    g_current = g_test;
    const bool done = g_test->test(*g_test, g_test_calls++);
    g_current = nullptr;
    if (done || g_test->dead || g_test_calls > 60 * 60 * 20) {
        if (!done)
            test_log(g_test->dead ? "step %s: faulted" : "step %s: gave up", g_test->test_id);
        g_test = nullptr;
        g_test_at = now + 3000;
    }
}

// --- the tick ---

std::uint64_t g_settings_read = 0;

void on_tick()
{
    const std::uint64_t now = GetTickCount64();
    if (now - g_settings_read >= 500) { // twice a second: the settings are a file
        g_settings_read = now;
        for (int i = 0; i < g_feature_count; ++i) {
            Feature& f = g_features[i];
            if (f.kind == Kind::Action || !f.key)
                continue;
            int value = f.shown || setting(L"show_unfinished", 0) ? setting(f.key, f.otherwise) : f.kind == Kind::Toggle ? 0 : f.otherwise;
            if (f.kind == Kind::Toggle)
                value = value != 0;
            else
                value = value < f.least ? f.least : value > f.most ? f.most : value;
            if (value != f.value)
                log("%ls = %d", f.key, value);
            f.value = value;
        }
        const bool all = setting(L"show_unfinished", 0) != 0;
        for (int i = 0; i < g_hotkey_count; ++i) {
            Hotkey& k = g_hotkeys[i];
            bool live = false;
            for (int j = 0; j < g_feature_count; ++j) {
                const Feature& f = g_features[j];
                if (f.key && std::wcscmp(f.key, k.feature) == 0)
                    live = !f.dead && (f.shown || all) && (f.kind != Kind::Toggle || f.value || k.even_off);
            }
            k.vk = live ? static_cast<unsigned>(setting(k.key, k.otherwise)) : 0;
        }
    }
    const std::uint64_t acts = g_acts.exchange(0);
    for (int i = 0; i < g_feature_count; ++i) {
        Feature& f = g_features[i];
        if (f.dead)
            continue;
        g_current = &f;
        if (f.tick)
            f.tick(f, f.value);
        if (f.act && (acts >> i & 1) && !f.dead)
            f.act(f);
    }
    g_current = nullptr;
    run_tests(now);
}

// There is no script extender to give a tick, so it rides on natives the game's own scripts call
// all the time: their handlers are detoured, and a call that comes from the title's code (the script
// VM, so a script is current) runs the tick first, at most 60 times a second and on one thread at a
// time. Calls from other mods come from outside the title and pass straight through. These are not
// the four x3GPS rides on: a handler can be detoured once.
constexpr Site kTickNatives[] = {
    Site {"PLAYER::PLAYER_ID", 0x022D3120, 6, 0x8f010f00e3b4ee83ULL},
    Site {"ENTITY::DOES_ENTITY_EXIST", 0x03C07510, 6, 0x8f00ff00e3b4d353ULL},
    Site {"ENTITY::IS_ENTITY_DEAD", 0x03C0DDB0, 6, 0x8f00ff00e3b4d353ULL},
    Site {"PLAYER::IS_PLAYER_PLAYING", 0x04503310, 6, 0x8f010f00e3b4ee83ULL},
    Site {"MISC::GET_FRAME_COUNT", 0x03E85700, 5, 0xfd28db757896511cULL},
    Site {"ENTITY::GET_ENTITY_COORDS", 0x03C09D00, 7, 0xe38bd9e43fe79752ULL},
};
using Handler = void (*)(Frame*);
Handler g_tick_original[std::size(kTickNatives)] = {};
std::atomic<bool> g_tick_seen[std::size(kTickNatives)] = {};
std::atomic_flag g_ticking = ATOMIC_FLAG_INIT;
std::atomic<std::uint64_t> g_ticked{0};

void tick_from(void* caller, int which)
{
    static thread_local bool inside = false; // the tick calls natives itself
    if (inside || reinterpret_cast<std::uintptr_t>(caller) - g_base >= native_hook::kImageSize)
        return;
    const std::uint64_t at = GetTickCount64();
    if (at - g_ticked < 16 || g_ticking.test_and_set())
        return;
    g_ticked = at;
    inside = true;
    if (!g_tick_seen[which].exchange(true))
        log("ticks come from %s", kTickNatives[which].name);
    on_tick();
    inside = false;
    g_ticking.clear();
}

template <int N> void tick_hook(Frame* frame)
{
    while (!g_tick_original[N]) // called between the patch and the store of what it returned
        _mm_pause();
    tick_from(_ReturnAddress(), N);
    g_tick_original[N](frame);
}
constexpr Handler kTickHooks[std::size(kTickNatives)] = {&tick_hook<0>, &tick_hook<1>, &tick_hook<2>, &tick_hook<3>, &tick_hook<4>, &tick_hook<5>};

HMODULE g_self = nullptr;
std::wstring beside(const wchar_t* file)
{
    wchar_t path[MAX_PATH];
    GetModuleFileNameW(g_self, path, MAX_PATH);
    std::wstring dir(path);
    return dir.substr(0, dir.find_last_of(L'\\') + 1) + file;
}

// larp loads its mods before the title is mapped: wait for the title, then for its code.
DWORD WINAPI start(void*)
{
    g_ini = beside(L"x3qol.ini");
    g_log = _wfopen(beside(L"x3qol.log").c_str(), L"w");
    log("x3QoL " X3QOL_VERSION);
    if (GetEnvironmentVariableA("X3QOL_TEST", g_test_ids, sizeof g_test_ids) && g_test_ids[0]) {
        g_test_log = _wfopen(beside(L"x3qol-test.log").c_str(), L"w");
        g_test_next = g_test_ids;
        char after[16];
        if (GetEnvironmentVariableA("X3QOL_TEST_AFTER", after, sizeof after))
            g_test_after = std::strtoull(after, nullptr, 10) * 1000;
        test_log("test steps: %s", g_test_ids);
    }
    x3qol_menu(g_self);
    for (int i = 0; i < 12000 && !(g_base = native_hook::title_base()); ++i) // ten minutes
        Sleep(50);
    if (!g_base) {
        log("no 1.0.2.1 title was mapped: x3QoL does nothing");
        return 0;
    }
    int ticks = 0;
    for (int tries = 0; tries < 1200 && !ticks; ++tries) { // a minute: the code is not there at once
        for (std::size_t i = 0; i < std::size(kTickNatives); ++i)
            if (!g_tick_original[i] && (g_tick_original[i] = static_cast<Handler>(detour(kTickNatives[i], kTickHooks[i]))) != nullptr)
                ++ticks;
        if (!ticks)
            Sleep(50);
    }
    for (std::size_t i = 0; i < std::size(kTickNatives); ++i)
        if (!g_tick_original[i])
            log("%s is not the expected code: no tick from it", kTickNatives[i].name);
    log(ticks ? "running: %d natives to tick from" : "nothing to tick from (another build?): x3QoL does nothing", ticks);
    return 0;
}

} // namespace

BOOL WINAPI DllMain(HINSTANCE self, DWORD reason, void*)
{
    if (reason == DLL_PROCESS_ATTACH) {
        g_self = self;
        DisableThreadLibraryCalls(self);
        if (HANDLE thread = CreateThread(nullptr, 0, &start, nullptr, 0, nullptr))
            CloseHandle(thread);
    }
    return TRUE;
}
