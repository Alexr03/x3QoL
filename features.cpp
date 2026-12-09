// x3QoL's features. Each is a row of g_features: a setting, a menu row and a test step.
// docs/notes.md says how each one works and how its addresses were found.
#include <cstdio>
#include <iterator>

#include "x3qol.hpp"

namespace {

inline Native n_get_entity_coords{"ENTITY::GET_ENTITY_COORDS", 0x03C09D00, 0x6C660BB25792A0F9ULL};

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

} // namespace

Feature g_features[] = {
    {nullptr, L"", Kind::Action, 0, 0, 0, 0, false, nullptr, nullptr, nullptr, "tick", &test_tick},
};
const int g_feature_count = static_cast<int>(std::size(g_features));

Hotkey g_hotkeys[] = {
    {L"unused_key", 0},
};
const int g_hotkey_count = static_cast<int>(std::size(g_hotkeys));
