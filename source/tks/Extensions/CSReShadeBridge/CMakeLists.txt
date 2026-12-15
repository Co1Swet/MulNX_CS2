add_library(CSReShadeBridge SHARED
    CSReShadeBridge.cpp
    DllMain.cpp
)

target_link_libraries(CSReShadeBridge PUBLIC
    TakeSense
)

set_target_properties(CSReShadeBridge PROPERTIES
    PREFIX ""
    SUFFIX ".addon"
    OUTPUT_NAME "CSReShadeBridge"
)
