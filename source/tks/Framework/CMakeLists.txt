add_library(MulNX
    Base/CharUtility/CharUtility.cpp

    Base/UI/UI.cpp

    Config/Config.cpp

    Core/Core.cpp
    Core/Module/ModuleBase.cpp
    Core/Driver/Driver.cpp
    Core/ModuleManager/ModuleManager.cpp

    Systems/Debugger/Debugger.cpp
    Systems/InputSystem/Key/Key.cpp
    Systems/InputSystem/InputSystem.cpp
    Systems/MessageManager/MessageChannel/MessageChannel.cpp
    Systems/MessageManager/MessageManager.cpp
    Systems/GlobalVars/GlobalVars.cpp
    Systems/PathManager/PathManager.cpp
    Systems/PathManager/FilePathNode/FilePathNode.cpp
    Systems/TaskSystem/TaskSystem.cpp
    Systems/I18nManager/I18nManager.cpp
    Systems/Logger/Logger.cpp
    Systems/ShortcutManager/ShortcutManager.cpp
    Systems/VarReflSystem/VarReflSystem.cpp
    Systems/WebSocketManager/WebSocketManager.cpp
    Systems/SysController/SysController.cpp

    Systems/UISystem/UISystem.cpp
    Systems/UISystem/UINode/UINode.cpp
    Systems/UISystem/UICoordinator/UICoordinator.cpp
    Systems/UISystem/UICoordinator/UIPack/UIPack.cpp
)
target_link_libraries(MulNX PUBLIC
    MulNXThirdParty
)
target_precompile_headers(MulNX PUBLIC
    <tks/Framework/Framework.hpp>
)
