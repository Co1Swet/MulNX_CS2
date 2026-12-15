add_library(TakeSenseExtensions INTERFACE
)

add_subdirectory("CS2")
add_subdirectory("GraphicsManager")
add_subdirectory("MediaSystem")
add_subdirectory("Win32Starter")
add_subdirectory("WinBaseHooks")
add_subdirectory("TimeLiner")

add_subdirectory("CSReShadeBridge")

add_subdirectory("CS2Remoting")

target_link_libraries(TakeSenseExtensions INTERFACE
    TakeSense
    WinExt
    TakeSenseCS2Ext
    CameraSystem
    GraphicsManager
    MediaSystem
    Win32Starter
    WinBaseHooks
    TimeLiner

    CS2Remoting
)

add_dependencies(TakeSenseExtensions CSReShadeBridge)
