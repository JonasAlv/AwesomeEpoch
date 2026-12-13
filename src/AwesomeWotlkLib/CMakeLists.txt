file(GLOB_RECURSE HEADERS "${CMAKE_SOURCE_DIR}/include/*.h")

add_library(AwesomeWotlkLib SHARED
    ${HEADERS}
    "Entry.cpp"
    "Camera.cpp"
    "CameraCollision.cpp"
    "CameraIndirect.cpp"
    "CameraPitch.cpp"
    "CameraSmoothing.cpp"
    "CameraTarget.cpp"
    "CameraZoom.cpp"
    "BugFixes.cpp"
    "D3D.cpp"
    "Extensions.cpp"
    "CommandLine.cpp"
    "Inventory.cpp"
    "Item.cpp"
    "LuaSwap.cpp"
    "Misc.cpp"
    "MSDF.cpp"
    "MSDFCache.cpp"
    "MSDFFaceSweep.cpp"
    "MSDFFont.cpp"
    "MSDFManager.cpp"
    "MSDFPregen.cpp"
    "NamePlates.cpp"
    "NamePlateEntry.cpp"
    "NamePlateManager.cpp"
    "UnitAPI.cpp"
    "WorldCull.cpp"
    "WorldCullViews.cpp"
    "Spell.cpp"
    "StanceDance.cpp"
    "EvasionLogger.cpp"
)

target_include_directories(AwesomeWotlkLib PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_definitions(AwesomeWotlkLib PRIVATE APP_NAME="AwesomeWotlkLib")
target_link_libraries(AwesomeWotlkLib PRIVATE
    AwesomeWotlk_Common
    luajit
    shell32
    ole32
    oleaut32
    uuid
)

add_custom_command(TARGET AwesomeWotlkLib POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/deps/skia/skia.dll"
        "$<TARGET_FILE_DIR:AwesomeWotlkLib>/skia.dll"
    COMMENT "Copying skia.dll beside AwesomeWotlkLib.dll"
)
