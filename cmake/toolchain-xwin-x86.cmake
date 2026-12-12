set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR X86)

if(NOT DEFINED XWIN_DIR OR XWIN_DIR STREQUAL "")
    if(DEFINED ENV{XWIN_DIR} AND NOT "$ENV{XWIN_DIR}" STREQUAL "")
        set(XWIN_DIR "$ENV{XWIN_DIR}")
    else()
        set(XWIN_DIR "$ENV{HOME}/.local/share/xwin")
    endif()
endif()
set(XWIN_DIR "${XWIN_DIR}" CACHE PATH "xwin CRT and Windows SDK root")

set(XWIN_CRT_INCLUDE "${XWIN_DIR}/crt/include")
set(XWIN_SDK_INCLUDE "${XWIN_DIR}/sdk/include")
set(XWIN_CRT_LIB "${XWIN_DIR}/crt/lib/x86")
set(XWIN_SDK_LIB "${XWIN_DIR}/sdk/lib")

if(NOT EXISTS "${XWIN_SDK_INCLUDE}/um/windows.h")
    message(FATAL_ERROR
        "xwin Windows SDK not found at ${XWIN_DIR}. "
        "Run: xwin --accept-license --arch x86 splat --output <dir>")
endif()

set(CMAKE_C_COMPILER clang-cl)
set(CMAKE_CXX_COMPILER clang-cl)
set(CMAKE_C_COMPILER_TARGET i686-pc-windows-msvc)
set(CMAKE_CXX_COMPILER_TARGET i686-pc-windows-msvc)
set(CMAKE_LINKER lld-link)
set(CMAKE_RC_COMPILER llvm-rc)
set(CMAKE_RC_FLAGS_INIT
    "-I${XWIN_SDK_INCLUDE}/um -I${XWIN_SDK_INCLUDE}/shared -I${XWIN_SDK_INCLUDE}/ucrt")
set(CMAKE_MSVC_RUNTIME_LIBRARY MultiThreaded)
find_program(XWIN_LLVM_MT llvm-mt)
if(XWIN_LLVM_MT)
    set(CMAKE_MT "${XWIN_LLVM_MT}")
endif()

set(XWIN_INCLUDE_FLAGS
    "SHELL:/imsvc \"${XWIN_CRT_INCLUDE}\""
    "SHELL:/imsvc \"${XWIN_SDK_INCLUDE}/ucrt\""
    "SHELL:/imsvc \"${XWIN_SDK_INCLUDE}/um\""
    "SHELL:/imsvc \"${XWIN_SDK_INCLUDE}/shared\""
)
set(XWIN_LINK_FLAGS
    "/libpath:${XWIN_CRT_LIB}"
    "/libpath:${XWIN_SDK_LIB}/ucrt/x86"
    "/libpath:${XWIN_SDK_LIB}/um/x86"
)
string(JOIN " " XWIN_LINK_FLAGS_STRING ${XWIN_LINK_FLAGS})
set(CMAKE_EXE_LINKER_FLAGS_INIT "${XWIN_LINK_FLAGS_STRING}")
set(CMAKE_SHARED_LINKER_FLAGS_INIT "${XWIN_LINK_FLAGS_STRING}")
set(CMAKE_MODULE_LINKER_FLAGS_INIT "${XWIN_LINK_FLAGS_STRING}")
