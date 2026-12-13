#include "StanceDance.h"

#include <Windows.h>

#include <array>
#include <cstdint>
#include <optional>
#include <utility>

#include "Extensions.h"
#include "include/ObjectManager/CGUnit_C.h"
#include "include/ObjectManager/DescriptorsEnums.h"
#include "include/ObjectManager/ObjectManager.h"

namespace {
struct FormSpell {
    uint32_t spell_id;
    uint8_t form;
};

constexpr std::array<FormSpell, 9> kFormSpells{{
    {768, 0x01},
    {783, 0x03},
    {1066, 0x04},
    {5487, 0x05},
    {9634, 0x08},
    {33891, 0x02},
    {2457, 0x11},
    {71, 0x12},
    {2458, 0x13},
}};

constexpr DWORD kPredictionTimeoutMs = 1500;
auto* const kShapeshiftBarCount = reinterpret_cast<uint32_t*>(0x00BE8E28);
auto* const kShapeshiftBarArray = reinterpret_cast<uintptr_t*>(0x00BE8E2C);

bool stance_patch_enabled = true;
int predicted_form_index = 0;
DWORD predicted_at_ms = 0;

using SpellCastFn = int(__cdecl*)(int, int, int, int, int);
using GetShapeshiftFormFn = int(__cdecl*)(int);

SpellCastFn spell_cast_original = reinterpret_cast<SpellCastFn>(0x0080DA40);
GetShapeshiftFormFn get_shapeshift_form_original =
    reinterpret_cast<GetShapeshiftFormFn>(0x0053D4B0);

std::optional<uint8_t> formForSpell(uint32_t spell_id) {
    for (const FormSpell& form : kFormSpells) {
        if (form.spell_id == spell_id) {
            return form.form;
        }
    }
    return std::nullopt;
}

int shapeshiftBarIndexForSpell(uint32_t spell_id) {
    const uint32_t count = *kShapeshiftBarCount;
    const uintptr_t base = *kShapeshiftBarArray;
    if (base == 0 || count == 0 || count > 64) {
        return 0;
    }

    for (uint32_t index = 1; index <= count; ++index) {
        if (*reinterpret_cast<const uint32_t*>(base + (index - 1) * 8) == spell_id) {
            return static_cast<int>(index);
        }
    }
    return 0;
}

int __cdecl getShapeshiftFormHook(int argument) {
    const int current = get_shapeshift_form_original(argument);
    if (!stance_patch_enabled || predicted_form_index == 0) {
        return current;
    }

    if (current == predicted_form_index ||
        GetTickCount() - predicted_at_ms > kPredictionTimeoutMs) {
        predicted_form_index = 0;
        return current;
    }
    return predicted_form_index;
}

int __cdecl spellCastHook(int spell_id, int argument2, int argument3, int argument4, int argument5) {
    const int succeeded =
        spell_cast_original(spell_id, argument2, argument3, argument4, argument5);
    const std::optional<uint8_t> form = formForSpell(static_cast<uint32_t>(spell_id));
    if (succeeded == 0 || !stance_patch_enabled || !form.has_value()) {
        return succeeded;
    }

    auto* player = object_mgr::get<CGUnit_C>(object_mgr::getPlayerGuid(), eTypemaskPlayer);
    if (player == nullptr) {
        return succeeded;
    }

    player->setValueBytes(eUnitFieldBytes2, 3, *form);
    predicted_form_index = shapeshiftBarIndexForSpell(static_cast<uint32_t>(spell_id));
    predicted_at_ms = GetTickCount();
    return succeeded;
}
}  // namespace

void stance_dance::initialize(hookkit::HookTransaction& tx) {
    extensions::console::kCvarRegistry->add<int>({
        .name = "enableStancePatch",
        .desc = "Enable stance and form dancing.",
        .init = 1,
        .min{0},
        .max{1},
        .on_change = [](int enabled) {
            stance_patch_enabled = enabled != 0;
            if (!stance_patch_enabled) {
                predicted_form_index = 0;
            }
        },
    });
    extensions::console::kOnCvarsLoaded->add([] {
        stance_patch_enabled = extensions::console::kCvarRegistry->get<"enableStancePatch", int>() != 0;
        if (!stance_patch_enabled) {
            predicted_form_index = 0;
        }
    });

    tx.attachRaw(&spell_cast_original, &spellCastHook);
    tx.attachRaw(&get_shapeshift_form_original, &getShapeshiftFormHook);
}
