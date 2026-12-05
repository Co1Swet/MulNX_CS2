#include "GFuncBind.hpp"
#include <Game/CSUtils/CBufferString.hpp>
#include <Game/Consoles.hpp>

bool GFuncBind::Init() {
    this->SubscribeSync("Hook/LoadLibraryExW/tier0.dll", [this](MulNX::Message& msg) {
        this->pTier0 = &this->CS2->tier0;
        this->HandleOnTier0Load();
        });

    this->SubscribeSync("Hook/LoadLibraryExW/engine2.dll", [this](auto&&...) {
        CS2::CUtlString::pAssign = (CS2::CUtlString::Assign_t)this->CS2->engine2.GetTextRegion()
            .FindRegion(CS2::Signatures::Utils::CUtlString_Assign).Data();
        CS2::Memory::pFree = (CS2::Memory::Free_t)this->CS2->engine2.GetTextRegion()
            .FindRegion(CS2::Signatures::Memory::engine2_Free).Data();
        });

    return true;
}

template<typename F>
F GFuncBind::FindTier0Func(std::string procName) {
    auto pFunc = this->pTier0->GetProcAddressT<std::remove_pointer_t<F>>(procName);
    if (!pFunc)MulNX::ErrorTerminate(std::format("导出函数：{} 查找失败！", procName));
    this->LogSucc(std::format("导出函数：{} 查找成功！", procName));
    return pFunc;
}

void GFuncBind::HandleOnTier0Load() {
    CS2::CBufferString::pFuncInsert = this->FindTier0Func
        <CS2::CBufferString::Insert_t>("?Insert@CBufferString@@QEAAPEBDHPEBDH_N@Z");
    CS2::CBufferString::pFuncPurge = this->FindTier0Func
        <CS2::CBufferString::Purge_t>("?Purge@CBufferString@@QEAAXH@Z");
    CS2::CBufferString::pFuncFixupPathName = this->FindTier0Func
        <CS2::CBufferString::FixupPathName_t>("?FixupPathName@CBufferString@@QEAAPEBDD@Z");
    CS2::CBufferString::pFuncToLowerFast = this->FindTier0Func
        <CS2::CBufferString::ToLowerFast_t>("?ToLowerFast@CBufferString@@QEAAXH@Z");
    CS2::CBufferString::pFuncFixSlashes = this->FindTier0Func
        <CS2::CBufferString::FixSlashes_t>("?FixSlashes@CBufferString@@QEAAPEBDD@Z");
    CS2::CBufferString::pFuncExtractFileExtension = this->FindTier0Func
        <CS2::CBufferString::ExtractFileExtension_t>("?ExtractFileExtension@CBufferString@@QEAAPEBDPEBD@Z");

    CS2::CKeyValues_Data::pInternal_GetString = this->FindTier0Func
        <CS2::CKeyValues_Data::Internal_GetString_t>("?Internal_GetString@CKeyValues_Data@@IEAAPEBDPEBDPEAD_K@Z");
    CS2::KeyValues::pFuncFindKey = this->FindTier0Func
        <CS2::KeyValues::FindKey_t>("?FindKey@KeyValues@@QEBAPEBV1@PEBD@Z");
    CS2::KeyValues::pFuncFindKey2 = this->FindTier0Func
        <CS2::KeyValues::FindKey2_t>("?FindKey@KeyValues@@QEAAPEAV1@PEBD_N@Z");
    CS2::KeyValues::pFuncSetString = this->FindTier0Func
        <CS2::KeyValues::SetString_t>("?SetString@KeyValues@@QEAAXPEBD0@Z");

    CS2::Console::CCommand::pInit = (CS2::Console::CCommand::Init_t)this->pTier0->GetTextRegion()
        .FindRegion(CS2::Signatures::Console::CCommand::Func_Init).Data();
    CS2::Console::CCommand::pTokenize = (CS2::Console::CCommand::Tokenize_t)this->pTier0->GetTextRegion()
        .FindRegion(CS2::Signatures::Console::CCommand::Func_Tokenize).Data();
}