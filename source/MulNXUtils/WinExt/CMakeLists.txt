add_library(WinExt STATIC
    WIN32Msg/WIN32Msg.cpp
    vtable/vtable.cpp
    Remote/Remote.cpp

    Memory/Assembler/Assembler.cpp
    Memory/Assembler/Help/Help.cpp

    Memory/Assembler/do/mov.cpp
    Memory/Assembler/do/add.cpp
    Memory/Assembler/do/sub.cpp
    Memory/Assembler/do/call.cpp
    Memory/Assembler/do/pop.cpp
    Memory/Assembler/do/push.cpp
    Memory/Assembler/do/jmp.cpp
    Memory/Assembler/do/nop.cpp
    Memory/Assembler/do/ret.cpp

    Memory/DllModule/DllModule.cpp
    Memory/Pattern/Pattern.cpp
    Memory/Region/Region.cpp
    Memory/AddrTool/AddrTool.cpp
    Memory/Hook/Hook.cpp
    Memory/Memory.cpp
    Memory/Assembler/do/movups.cpp
)
target_link_libraries(WinExt PUBLIC
    MulNXThirdParty
)
target_include_directories(WinExt PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../..)
target_precompile_headers(WinExt PUBLIC
    <MulNXUtils/WinExt/WinExt.hpp>
)