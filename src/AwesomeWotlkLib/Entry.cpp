#include <Windows.h>

#include <string>

#include "BugFixes.h"
#include "Camera.h"
#include "CommandLine.h"
#include "D3D.h"
#include "EvasionLogger.h"
#include "Extensions.h"
#include "Inventory.h"
#include "Item.h"
#include "LuaSwap.h"
#include "MSDF.h"
#include "Misc.h"
#include "NamePlates.h"
#include "Spell.h"
#include "StanceDance.h"
#include "UnitAPI.h"
#include "WorldCull.h"

#include "include/Lib/Lua.h"

namespace {
constexpr DWORD kStartupRetryBudgetMs = 5000;

#ifdef _DEBUG
int luaDebugBreak(LuaState*) {
    if (IsDebuggerPresent()) { DebugBreak(); }
    return 0;
}
#endif

int luaOpenAwesomeWotlk(LuaState* l) {
    lua::pushNumber(l, 40);
    lua::setGlobal(l, "AwesomeWotlk");

#ifdef _DEBUG
    lua::pushCFunction(l, luaDebugBreak);
    lua::setGlobal(l, "debugbreak", true);
#endif
    return 0;
}

void onAttach() {
    // The Epoch 12342 client validates native callbacks against this [min, max) range.
    // DLL-backed Lua callbacks are outside the WoW image, so retain the existing 32-bit
    // user-mode range needed for their registration.
    *reinterpret_cast<DWORD*>(0x00D415B8) = 1;
    *reinterpret_cast<DWORD*>(0x00D415BC) = 0x7FFFFFFF;

    *reinterpret_cast<DWORD*>(0x00B6AF54) = 1;  // TOSAccepted
    *reinterpret_cast<DWORD*>(0x00B6AF5C) = 1;  // EULAAccepted

    EVASION_LOG_SUCCESS("ATTACH", "Initializing upstream runtime modules");
    hookkit::HookTransaction tx{hookkit::RetryBudget{kStartupRetryBudgetMs}};

    extensions::initialize(tx);
    d3d::initialize(tx);
    camera::initialize(tx);
    bug_fixes::initialize(tx);
    command_line::initialize(tx);
    lua_swap::initialize(tx);
    inventory::initialize(tx);
    item::initialize(tx);
    msdf::initialize(tx);
    name_plates::initialize(tx);
    misc::initialize(tx);
    unit_api::initialize(tx);
    spell::initialize(tx);
    stance_dance::initialize(tx);
    world_cull::initialize(tx);

    extensions::console::kLuaLibRegistry->add(luaOpenAwesomeWotlk);

    const LONG status = tx.commit();
    if (status != NO_ERROR) {
        EVASION_LOG_ERROR("ATTACH", "Hook transaction failed with status " + std::to_string(status));
        return;
    }

    EVASION_LOG_SUCCESS("ATTACH", "Upstream runtime modules initialized");
}

DWORD WINAPI attachThread(LPVOID) {
    EvasionLogger::Logger::Initialize(false, true);
    EVASION_LOG_SUCCESS("INIT", "Asynchronous initialization started");
    onAttach();
    return 0;
}
}  // namespace

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(module);
        HANDLE thread = CreateThread(nullptr, 0, attachThread, nullptr, 0, nullptr);
        if (thread == nullptr) {
            OutputDebugStringW(L"[AwesomeEpoch] failed to start initialization thread.\n");
            return TRUE;
        }
        CloseHandle(thread);
    }
    return TRUE;
}
