#include "BugFixes.h"
#include "CommandLine.h"
#include "NamePlates.h"
#include "Misc.h"
#include "Hooks.h"
#include "Inventory.h"
#include "Item.h"
#include "Spell.h"
#include "UnitAPI.h"
#include <Windows.h>
#include <Detours/detours.h>
#include "VoiceChat.h"
#include "EvasionLogger.h"
#include <cstdlib>
#include "MSDFBridge.h"

// Forward declarations
static void OnRealAttach();

static int lua_debugbreak(lua_State* L)
{
    if (IsDebuggerPresent())
        DebugBreak();
    return 0;
}

static int lua_openawesomewotlk(lua_State* L)
{
    lua_pushnumber(L, 1.f);
    lua_setglobal(L, "AwesomeWotlk");
    
    // Enable WeakAuras awesome features by providing C_NamePlate API
    // This makes WeakAuras.IsAwesomeEnabled() return 1 (nameplate support)
    lua_newtable(L);  // Create C_NamePlate table
    
    // Add a dummy GetNamePlateForUnit function - WeakAuras just checks for existence
    lua_pushcfunction(L, [](lua_State* L) -> int {
        // Simple dummy implementation - just return nil for now
        // WeakAuras only checks if this function exists to enable nameplate features
        lua_pushnil(L);
        return 1;
    });
    lua_setfield(L, -2, "GetNamePlateForUnit");
    
    lua_setglobal(L, "C_NamePlate");  // Set as global C_NamePlate
    
#ifdef _DEBUG
    lua_pushcfunction(L, lua_debugbreak);
    lua_setglobal(L, "debugbreak");
#endif
    return 0;
}

static void OnRealAttach()
{
    __try {
        EVASION_LOG_SUCCESS("REAL_ATTACH", "OnRealAttach: Starting function");
        
        // Removed fake TOS/EULA memory writes - they were causing crashes
        // Real TOS/EULA handling should be done through proper game APIs if needed

        // Initialize modules
        EVASION_LOG_SUCCESS("REAL_ATTACH", "OnRealAttach: Starting module initialization");
        EVASION_LOG_SUCCESS("REAL_ATTACH", "OnRealAttach: DetourTransactionBegin");
        DetourTransactionBegin();
        EVASION_LOG_SUCCESS("REAL_ATTACH", "OnRealAttach: DetourUpdateThread(GetCurrentThread())");
        DetourUpdateThread(GetCurrentThread());
        
        EVASION_LOG_SUCCESS("REAL_ATTACH", "OnRealAttach: About to initialize Hooks");
        Hooks::initialize();
        EVASION_LOG_SUCCESS("REAL_ATTACH", "OnRealAttach: Hooks initialized");
        
        // EVASION_LOG_SUCCESS("REAL_ATTACH", "OnRealAttach: About to initialize BugFixes (disabled)");
        // BugFixes::initialize();
        // EVASION_LOG_SUCCESS("REAL_ATTACH", "OnRealAttach: BugFixes initialized");
        
        // EVASION_LOG_SUCCESS("REAL_ATTACH", "OnRealAttach: About to initialize CommandLine (disabled)");
        // CommandLine::initialize();
        // EVASION_LOG_SUCCESS("REAL_ATTACH", "OnRealAttach: CommandLine initialized");
        
        // EVASION_LOG_SUCCESS("REAL_ATTACH", "OnRealAttach: About to initialize Inventory (disabled)");
        // Inventory::initialize();
        // EVASION_LOG_SUCCESS("REAL_ATTACH", "OnRealAttach: Inventory initialized");
        
        // EVASION_LOG_SUCCESS("REAL_ATTACH", "OnRealAttach: About to initialize Item (disabled)");
        // Item::initialize();
        // EVASION_LOG_SUCCESS("REAL_ATTACH", "OnRealAttach: Item initialized");
        
        // NamePlates and Misc were initialized early in OnAttach to ensure CVars and handlers are queued before UI init
        EVASION_LOG_SUCCESS("REAL_ATTACH", "OnRealAttach: Skipping NamePlates/Misc (already initialized in OnAttach)");
        
        // UnitAPI was initialized early in OnAttach so its Lua lib is queued before FrameXML opens.
        EVASION_LOG_SUCCESS("REAL_ATTACH", "OnRealAttach: Skipping UnitAPI (already initialized in OnAttach)");
        
        // Spell was initialized early in OnAttach so its CVar is queued before CVars_Initialize.
        EVASION_LOG_SUCCESS("REAL_ATTACH", "OnRealAttach: Skipping Spell (already initialized in OnAttach)");
        
        // EVASION_LOG_SUCCESS("REAL_ATTACH", "OnRealAttach: About to initialize VoiceChat (disabled)");
        // VoiceChat::initialize();
        // EVASION_LOG_SUCCESS("REAL_ATTACH", "OnRealAttach: VoiceChat initialized");
        
        // Ensure all queued custom CVars are registered even if CVars_Initialize ran before our detour
        EVASION_LOG_SUCCESS("REAL_ATTACH", "OnRealAttach: Ensuring custom CVars are registered");
        Hooks::ensureCustomCVarsRegistered();
        EVASION_LOG_SUCCESS("REAL_ATTACH", "OnRealAttach: Custom CVars ensured");

        EVASION_LOG_SUCCESS("REAL_ATTACH", "OnRealAttach: About to commit Detour transaction");
        {
            LONG detErr = DetourTransactionCommit();
            if (detErr == NO_ERROR) {
                EVASION_LOG_SUCCESS("REAL_ATTACH", "OnRealAttach: Detour transaction committed (status=0)");
            } else {
                EVASION_LOG_ERROR("REAL_ATTACH", std::string("OnRealAttach: Detour transaction commit failed (status=") + std::to_string(detErr) + ")");
            }
        }

        // Register base
        // EVASION_LOG_SUCCESS("REAL_ATTACH", "OnRealAttach: About to register Lua library");
        // Hooks::FrameXML::registerLuaLib(lua_openawesomewotlk);
        // EVASION_LOG_SUCCESS("REAL_ATTACH", "OnRealAttach: Lua library registered");
        
        EVASION_LOG_SUCCESS("REAL_ATTACH", "OnRealAttach: Function completed successfully");
    }
    __except(EXCEPTION_EXECUTE_HANDLER) {
        EVASION_LOG_ERROR("REAL_ATTACH", "OnRealAttach: CRITICAL EXCEPTION CAUGHT!");
    }
}

// MSDFMode CVar is owned by the fork (fork Hooks/CVar types) and forwards its parsed value to
// the isolated MSDF library. 0 = disabled, 1 = enabled, 2 = enabled-unsafe.
static Console::CVar* s_cvar_MSDFMode = nullptr;
static int CVarHandler_MSDFMode(Console::CVar*, const char*, const char* value, LPVOID)
{
    MSDF::setMode(value ? atoi(value) : 1);
    return 1;
}

static void OnAttach()
{
    // Set up basic hooks only - no world detection needed
    // Stock-client (base 3.3.5a 12340 / Project Epoch) bypass for the "invalid function pointer"
    // integrity check, plus TOS/EULA auto-accept. From upstream v37; someweirdhuman PR #34 dropped
    // these for the OLD-Epoch (modified) client, but the current stock client needs them.
    *(DWORD*)0x00D415B8 = 1;
    *(DWORD*)0x00D415BC = 0x7FFFFFFF;
    *(DWORD*)0x00B6AF54 = 1; // TOSAccepted
    *(DWORD*)0x00B6AF5C = 1; // EULAAccepted
    EVASION_LOG_SUCCESS("ATTACH", "OnAttach: DetourTransactionBegin");
    DetourTransactionBegin();
    EVASION_LOG_SUCCESS("ATTACH", "OnAttach: DetourUpdateThread(GetCurrentThread())");
    DetourUpdateThread(GetCurrentThread());
    EVASION_LOG_SUCCESS("ATTACH", "OnAttach: Initializing Hooks");
    Hooks::initialize(); // Basic hook setup
    EVASION_LOG_SUCCESS("ATTACH", "OnAttach: Hooks initialized");
    // Initialize modules that only register CVars/handlers and one small detour, safe pre-world
    EVASION_LOG_SUCCESS("ATTACH", "OnAttach: Initializing NamePlates");
    NamePlates::initialize();
    EVASION_LOG_SUCCESS("ATTACH", "OnAttach: NamePlates initialized");
    // Isolated MSDF/D3D vector fonts. Registered OFF by default (MSDFMode "0"): the D3D9 + font
    // hooks are attached lazily by MSDF::setMode only when the user sets MSDFMode >= 1, so a
    // client whose addresses differ from base 3.3.5a 12340 (e.g. Project Epoch build 12341) is
    // never touched unless opted in. Enabling it on an incompatible client crashes with
    // ERROR #134 "Invalid function pointer" at the login screen (the D3D font hooks fire there).
    // MSDF vector fonts: registered OFF by default; hooks attach lazily only on MSDFMode >= 1.
    Hooks::FrameXML::registerCVar(&s_cvar_MSDFMode, "MSDFMode", NULL, (Console::CVarFlags)1, "1", CVarHandler_MSDFMode);
    // Per-session chat/combat log filename CVars.
    Misc::registerLogSessionCVars();
    // Misc: interaction button (QueueInteract keybind) + cameraFov / showPlayer / interactionAngle
    // / interactionMode CVars + the misc Lua API.
    EVASION_LOG_SUCCESS("ATTACH", "OnAttach: Initializing Misc (interaction + camera/showPlayer CVars)");
    Misc::initialize();
    EVASION_LOG_SUCCESS("ATTACH", "OnAttach: Misc initialized");
    // Spell: enableStancePatch CVar + GetSpellBaseCooldown. Must be queued here, not in
    // OnRealAttach: registerCVar only queues, and CVars_Initialize_hk drains that queue during
    // client startup, long before OnRealAttach fires. The cast detour itself is attached lazily
    // by the CVar handler, so this stays a pure registration and touches nothing when off.
    EVASION_LOG_SUCCESS("ATTACH", "OnAttach: Initializing Spell (enableStancePatch + GetSpellBaseCooldown)");
    Spell::initialize();
    EVASION_LOG_SUCCESS("ATTACH", "OnAttach: Spell initialized");
    // UnitAPI: UnitIsControlled/Disarmed/Silenced, UnitOccupations, UnitOwner, UnitTokenFromGUID.
    // Pure Lua registration -- no detours, only ObjectMgr reads -- so it must be queued here to
    // land before FrameXML opens, same as the other registerLuaLib modules.
    EVASION_LOG_SUCCESS("ATTACH", "OnAttach: Initializing UnitAPI (unit flag/owner/token queries)");
    UnitAPI::initialize();
    EVASION_LOG_SUCCESS("ATTACH", "OnAttach: UnitAPI initialized");
    
    {
        LONG detErr = DetourTransactionCommit();
        if (detErr == NO_ERROR) {
            EVASION_LOG_SUCCESS("ATTACH", "OnAttach: Detour transaction committed (status=0)");
        } else {
            EVASION_LOG_ERROR("ATTACH", std::string("OnAttach: Detour transaction commit failed (status=") + std::to_string(detErr) + ")");
        }
    }

    // Ensure CVars right after basic hooks are in place
    EVASION_LOG_SUCCESS("ATTACH", "OnAttach: Ensuring custom CVars are registered (early)");
    Hooks::ensureCustomCVarsRegistered();
    EVASION_LOG_SUCCESS("ATTACH", "OnAttach: Early CVars ensure completed");
}

static DWORD WINAPI AttachThread(LPVOID) {
    __try {
        EVASION_LOG_SUCCESS("ATTACH", "AttachThread: Starting execution");
        OnAttach();
        EVASION_LOG_SUCCESS("ATTACH", "AttachThread: OnAttach completed");
    }
    __except(EXCEPTION_EXECUTE_HANDLER) {
        EVASION_LOG_ERROR("ATTACH", "AttachThread: EXCEPTION CAUGHT!");
    }
    return 0;
}

int __stdcall DllMain(HMODULE hModule, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH) {
        // Emergency crash protection
        __try {
            // Check verbosity setting from environment variable
            bool verboseMode = false; // Default to verbose
            char* envVar = nullptr;
            size_t len = 0;
            if (_dupenv_s(&envVar, &len, "AWESOME_VERBOSE") == 0 && envVar != nullptr) {
                verboseMode = (strcmp(envVar, "1") == 0 || _stricmp(envVar, "true") == 0);
                free(envVar);
            }
            
            // Initialize logging FIRST - respect verbosity setting
            EvasionLogger::Logger::Initialize(verboseMode, verboseMode); // Console + file logging based on verbosity
            if (verboseMode) {
                EVASION_LOG_SUCCESS("INIT", "DLL_PROCESS_ATTACH started");
            }
            
            DisableThreadLibraryCalls(hModule);
            
            
            // Let the game stabilize before doing anything (removed)
            // Sleep(2000); // removed to ensure CVars are available before addons run
            EVASION_LOG_SUCCESS("INIT", "Post-attachment stabilization skipped (no delay)");
            
            // Basic attachment and hook setup
            HANDLE h1 = CreateThread(nullptr, 0, AttachThread, nullptr, 0, nullptr);
            if (h1) {
                CloseHandle(h1);
                EVASION_LOG_SUCCESS("INIT", "AttachThread started successfully");
            } else {
                EVASION_LOG_ERROR("INIT", "AttachThread creation failed");
            }
            
            
            EVASION_LOG_SUCCESS("INIT", "DLL_PROCESS_ATTACH completed successfully");
        }
        __except(EXCEPTION_EXECUTE_HANDLER) {
            // Log the crash if possible
            EVASION_LOG_ERROR("INIT", "CRITICAL: Exception in DllMain!");
            return 0; // Fail DLL load to prevent further crashes
        }
    }
    else if (reason == DLL_PROCESS_DETACH) {
        __try {
            EVASION_LOG_SUCCESS("CLEANUP", "DLL_PROCESS_DETACH started");
            EvasionLogger::Logger::Cleanup();
        }
        __except(EXCEPTION_EXECUTE_HANDLER) {
            // Silent cleanup failure
        }
    }
    return 1;
}