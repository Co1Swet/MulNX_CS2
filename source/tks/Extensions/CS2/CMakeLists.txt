add_library(MulNXCS2Ext STATIC
    CS2s.cpp
)

add_subdirectory("CS2Math")
add_subdirectory("Game")
add_subdirectory("Intro")
add_subdirectory("Mirror")
add_subdirectory("Support")
add_subdirectory("Feature")
add_subdirectory("Outro")

target_link_libraries(MulNXCS2Ext
    CS2Outro
)