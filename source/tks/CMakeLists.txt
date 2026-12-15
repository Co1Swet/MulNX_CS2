# 所有自有头文件统一以 <tks/...> 路径引用，包含根为 source/
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/..)

add_subdirectory("ThirdParty")
add_subdirectory("Framework")
add_subdirectory("Extensions")
add_subdirectory("Utils")
add_subdirectory("App")
