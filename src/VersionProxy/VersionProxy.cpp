#include <Windows.h>
#include <winver.h>

#include <algorithm>
#include <string>
#include <vector>

namespace {

HMODULE g_proxyModule = nullptr;
HMODULE g_systemVersion = nullptr;
INIT_ONCE g_systemVersionInit = INIT_ONCE_STATIC_INIT;

BOOL CALLBACK LoadSystemVersion(PINIT_ONCE, PVOID, PVOID*)
{
    std::vector<wchar_t> directory(MAX_PATH);
    for (;;) {
        const UINT length = GetSystemDirectoryW(
            directory.data(), static_cast<UINT>(directory.size()));
        if (length == 0) {
            return TRUE;
        }
        if (length < directory.size()) {
            std::wstring path(directory.data(), length);
            path += L"\\version.dll";
            g_systemVersion = LoadLibraryW(path.c_str());
            return TRUE;
        }
        directory.resize(static_cast<size_t>(length) + 1);
    }
}

FARPROC RealProc(const char* name)
{
    InitOnceExecuteOnce(&g_systemVersionInit, LoadSystemVersion, nullptr, nullptr);
    if (!g_systemVersion) {
        return nullptr;
    }
    return GetProcAddress(g_systemVersion, name);
}

void LogLoadFailure(DWORD error)
{
    const std::wstring message =
        L"[AwesomeEpoch] failed to load AwesomeWotlkLib.dll, error " +
        std::to_wstring(error);
    OutputDebugStringW(message.c_str());
}

std::wstring AwesomeWotlkLibPath()
{
    std::vector<wchar_t> path(MAX_PATH);
    for (;;) {
        const DWORD length = GetModuleFileNameW(
            g_proxyModule, path.data(), static_cast<DWORD>(path.size()));
        if (length == 0) {
            return {};
        }
        if (length < path.size()) {
            std::wstring result(path.data(), length);
            const size_t separator = result.find_last_of(L"\\/");
            if (separator == std::wstring::npos) {
                SetLastError(ERROR_INVALID_NAME);
                return {};
            }
            result.resize(separator + 1);
            result += L"AwesomeWotlkLib.dll";
            return result;
        }
        if (path.size() >= 32768) {
            SetLastError(ERROR_INSUFFICIENT_BUFFER);
            return {};
        }
        path.resize((std::min)(path.size() * 2, size_t{32768}));
    }
}

DWORD WINAPI LoadAwesomeWotlkLib(LPVOID)
{
    const std::wstring path = AwesomeWotlkLibPath();
    if (path.empty() || !LoadLibraryW(path.c_str())) {
        LogLoadFailure(GetLastError());
    }
    return 0;
}

void SetProcNotFound()
{
    SetLastError(ERROR_PROC_NOT_FOUND);
}

} // namespace

extern "C" BOOL WINAPI Proxy_GetFileVersionInfoA(
    LPCSTR filename, DWORD handle, DWORD length, LPVOID data)
{
    const auto function = reinterpret_cast<decltype(&GetFileVersionInfoA)>(
        RealProc("GetFileVersionInfoA"));
    if (!function) {
        SetProcNotFound();
        return FALSE;
    }
    return function(filename, handle, length, data);
}

extern "C" BOOL WINAPI Proxy_GetFileVersionInfoByHandle(
    DWORD flags, HANDLE file, LPVOID* data, PDWORD length)
{
    using Function = BOOL(WINAPI*)(DWORD, HANDLE, LPVOID*, PDWORD);
    const auto function = reinterpret_cast<Function>(
        RealProc("GetFileVersionInfoByHandle"));
    if (!function) {
        SetProcNotFound();
        return FALSE;
    }
    return function(flags, file, data, length);
}

extern "C" BOOL WINAPI Proxy_GetFileVersionInfoExA(
    DWORD flags, LPCSTR filename, DWORD handle, DWORD length, LPVOID data)
{
    const auto function = reinterpret_cast<decltype(&GetFileVersionInfoExA)>(
        RealProc("GetFileVersionInfoExA"));
    if (!function) {
        SetProcNotFound();
        return FALSE;
    }
    return function(flags, filename, handle, length, data);
}

extern "C" BOOL WINAPI Proxy_GetFileVersionInfoExW(
    DWORD flags, LPCWSTR filename, DWORD handle, DWORD length, LPVOID data)
{
    const auto function = reinterpret_cast<decltype(&GetFileVersionInfoExW)>(
        RealProc("GetFileVersionInfoExW"));
    if (!function) {
        SetProcNotFound();
        return FALSE;
    }
    return function(flags, filename, handle, length, data);
}

extern "C" DWORD WINAPI Proxy_GetFileVersionInfoSizeA(
    LPCSTR filename, LPDWORD handle)
{
    const auto function = reinterpret_cast<decltype(&GetFileVersionInfoSizeA)>(
        RealProc("GetFileVersionInfoSizeA"));
    if (!function) {
        SetProcNotFound();
        return 0;
    }
    return function(filename, handle);
}

extern "C" DWORD WINAPI Proxy_GetFileVersionInfoSizeExA(
    DWORD flags, LPCSTR filename, LPDWORD handle)
{
    const auto function = reinterpret_cast<decltype(&GetFileVersionInfoSizeExA)>(
        RealProc("GetFileVersionInfoSizeExA"));
    if (!function) {
        SetProcNotFound();
        return 0;
    }
    return function(flags, filename, handle);
}

extern "C" DWORD WINAPI Proxy_GetFileVersionInfoSizeExW(
    DWORD flags, LPCWSTR filename, LPDWORD handle)
{
    const auto function = reinterpret_cast<decltype(&GetFileVersionInfoSizeExW)>(
        RealProc("GetFileVersionInfoSizeExW"));
    if (!function) {
        SetProcNotFound();
        return 0;
    }
    return function(flags, filename, handle);
}

extern "C" DWORD WINAPI Proxy_GetFileVersionInfoSizeW(
    LPCWSTR filename, LPDWORD handle)
{
    const auto function = reinterpret_cast<decltype(&GetFileVersionInfoSizeW)>(
        RealProc("GetFileVersionInfoSizeW"));
    if (!function) {
        SetProcNotFound();
        return 0;
    }
    return function(filename, handle);
}

extern "C" BOOL WINAPI Proxy_GetFileVersionInfoW(
    LPCWSTR filename, DWORD handle, DWORD length, LPVOID data)
{
    const auto function = reinterpret_cast<decltype(&GetFileVersionInfoW)>(
        RealProc("GetFileVersionInfoW"));
    if (!function) {
        SetProcNotFound();
        return FALSE;
    }
    return function(filename, handle, length, data);
}

extern "C" DWORD WINAPI Proxy_VerFindFileA(
    DWORD flags, LPCSTR filename, LPCSTR windowsDirectory, LPCSTR appDirectory,
    LPSTR currentDirectory, PUINT currentDirectoryLength,
    LPSTR destinationDirectory, PUINT destinationDirectoryLength)
{
    const auto function = reinterpret_cast<decltype(&VerFindFileA)>(
        RealProc("VerFindFileA"));
    if (!function) {
        SetProcNotFound();
        return 0;
    }
    return function(flags, filename, windowsDirectory, appDirectory,
        currentDirectory, currentDirectoryLength,
        destinationDirectory, destinationDirectoryLength);
}

extern "C" DWORD WINAPI Proxy_VerFindFileW(
    DWORD flags, LPCWSTR filename, LPCWSTR windowsDirectory, LPCWSTR appDirectory,
    LPWSTR currentDirectory, PUINT currentDirectoryLength,
    LPWSTR destinationDirectory, PUINT destinationDirectoryLength)
{
    const auto function = reinterpret_cast<decltype(&VerFindFileW)>(
        RealProc("VerFindFileW"));
    if (!function) {
        SetProcNotFound();
        return 0;
    }
    return function(flags, filename, windowsDirectory, appDirectory,
        currentDirectory, currentDirectoryLength,
        destinationDirectory, destinationDirectoryLength);
}

extern "C" DWORD WINAPI Proxy_VerInstallFileA(
    DWORD flags, LPCSTR sourceFilename, LPCSTR destinationFilename,
    LPCSTR sourceDirectory, LPCSTR destinationDirectory, LPCSTR currentDirectory,
    LPSTR temporaryFilename, PUINT temporaryFilenameLength)
{
    const auto function = reinterpret_cast<decltype(&VerInstallFileA)>(
        RealProc("VerInstallFileA"));
    if (!function) {
        SetProcNotFound();
        return 0;
    }
    return function(flags, sourceFilename, destinationFilename,
        sourceDirectory, destinationDirectory, currentDirectory,
        temporaryFilename, temporaryFilenameLength);
}

extern "C" DWORD WINAPI Proxy_VerInstallFileW(
    DWORD flags, LPCWSTR sourceFilename, LPCWSTR destinationFilename,
    LPCWSTR sourceDirectory, LPCWSTR destinationDirectory, LPCWSTR currentDirectory,
    LPWSTR temporaryFilename, PUINT temporaryFilenameLength)
{
    const auto function = reinterpret_cast<decltype(&VerInstallFileW)>(
        RealProc("VerInstallFileW"));
    if (!function) {
        SetProcNotFound();
        return 0;
    }
    return function(flags, sourceFilename, destinationFilename,
        sourceDirectory, destinationDirectory, currentDirectory,
        temporaryFilename, temporaryFilenameLength);
}

extern "C" DWORD WINAPI Proxy_VerLanguageNameA(
    DWORD language, LPSTR name, DWORD nameLength)
{
    const auto function = reinterpret_cast<decltype(&VerLanguageNameA)>(
        RealProc("VerLanguageNameA"));
    if (!function) {
        SetProcNotFound();
        return 0;
    }
    return function(language, name, nameLength);
}

extern "C" DWORD WINAPI Proxy_VerLanguageNameW(
    DWORD language, LPWSTR name, DWORD nameLength)
{
    const auto function = reinterpret_cast<decltype(&VerLanguageNameW)>(
        RealProc("VerLanguageNameW"));
    if (!function) {
        SetProcNotFound();
        return 0;
    }
    return function(language, name, nameLength);
}

extern "C" BOOL WINAPI Proxy_VerQueryValueA(
    LPCVOID block, LPCSTR subBlock, LPVOID* buffer, PUINT length)
{
    const auto function = reinterpret_cast<decltype(&VerQueryValueA)>(
        RealProc("VerQueryValueA"));
    if (!function) {
        SetProcNotFound();
        return FALSE;
    }
    return function(block, subBlock, buffer, length);
}

extern "C" BOOL WINAPI Proxy_VerQueryValueW(
    LPCVOID block, LPCWSTR subBlock, LPVOID* buffer, PUINT length)
{
    const auto function = reinterpret_cast<decltype(&VerQueryValueW)>(
        RealProc("VerQueryValueW"));
    if (!function) {
        SetProcNotFound();
        return FALSE;
    }
    return function(block, subBlock, buffer, length);
}

BOOL WINAPI DllMain(HMODULE module, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH) {
        g_proxyModule = module;
        DisableThreadLibraryCalls(module);
        const HANDLE thread = CreateThread(nullptr, 0, LoadAwesomeWotlkLib, nullptr, 0, nullptr);
        if (thread) {
            CloseHandle(thread);
        } else {
            LogLoadFailure(GetLastError());
        }
    }
    return TRUE;
}
