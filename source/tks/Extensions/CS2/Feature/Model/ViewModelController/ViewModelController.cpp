#include "ViewModelController.hpp"

using GetViewModelInfo_t = void(*)(void* rcx, float* pViewmodelOffsets, float* pFov);
using GetHandSide_t = bool(*)(void* rcx);

void ViewModelController::Menu() {
    if (!ImGui::CollapsingHeader("持枪模型"))return;
    if (ImGui::Button("启用所有")) {
        this->PublishAsync("ViewModel/EnableAll"_hash);
    }
    ImGui::SameLine();
    if (ImGui::Button("禁用所有")) {
        this->PublishAsync("ViewModel/DisableAll"_hash);
    }
    MulNX::UI::Checkbox("X覆盖", this->enableX);
    MulNX::UI::SliderFloat("X值", this->offsetX, -10.0f, 10.0f);
    MulNX::UI::Checkbox("Y覆盖", this->enableY);
    MulNX::UI::SliderFloat("Y值", this->offsetY, -10.0f, 10.0f);
    MulNX::UI::Checkbox("Z覆盖", this->enableZ);
    MulNX::UI::SliderFloat("Z值", this->offsetZ, -10.0f, 10.0f);

    MulNX::UI::Checkbox("Fov覆盖", this->enableFov);
    MulNX::UI::SliderFloat("模型FOV", this->myFov, 30.0f, 150.0f);

    MulNX::UI::Checkbox("左右持枪覆盖", this->enableHandSide);
    MulNX::UI::Checkbox("左手持枪", this->isLeftHandSide);

    ImGui::Separator();
}

void ViewModelController::MenuPlayer(MulNX::Message* umsg) {
    auto&& [uid] = umsg->Access<Steam64UID>();
    auto pCon = this->CS2Entitys->FindControllerBySteam64UID(uid);
    if (!pCon)return;
    auto pPawn = this->CS2Entitys->GetBaseEntityFromHandle(MulNX::MRead(pCon->m_hPlayerPawn()))->As<CS2::C_CSPlayerPawn>();
    if (!pPawn)return;

    auto offsetX = MulNX::MRead(pPawn->m_flViewmodelOffsetX());
    auto offsetY = MulNX::MRead(pPawn->m_flViewmodelOffsetY());
    auto offsetZ = MulNX::MRead(pPawn->m_flViewmodelOffsetZ());

    auto ViewmodelFOV = MulNX::MRead(pPawn->m_flViewmodelFOV());

    std::string info = std::format("viewmodel_offset_x {};viewmodel_offset_y {};viewmodel_offset_z {};viewmodel_fov {}",
        offsetX, offsetY, offsetZ, ViewmodelFOV);

    ImGui::InputText("原始持枪视角", info.data(), info.size() + 1,
        ImGuiInputTextFlags_ReadOnly);
    ImGui::SameLine();
    if (ImGui::Button("复制持枪视角到剪贴板")) {
        ImGui::SetClipboardText(info.c_str());
    }
}

bool ViewModelController::Init() {
    this->SubscribeSync("Hook/LoadLibraryExW/client.dll", [](auto&&...) {

        auto tGetViewModelInfo = ins->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::ViewModel::Func_GetViewModelInfo).Data();
        ins->hkGetViewModelInfo = MulNX::Hook::Create(tGetViewModelInfo, [](MulNX::Hook* hk, RegContext* ctx) {
            float* pOffsets = std::bit_cast<float*>(ctx->rdx);
            float* pFov = std::bit_cast<float*>(ctx->r8);
            hk->CallMaybeAs<GetViewModelInfo_t>((void*)ctx->rcx, pOffsets, pFov);
            if (ins->enableX.load(std::memory_order_acquire))
                pOffsets[0] = ins->offsetX.load(std::memory_order_acquire);
            if (ins->enableY.load(std::memory_order_acquire))
                pOffsets[1] = ins->offsetY.load(std::memory_order_acquire);
            if (ins->enableZ.load(std::memory_order_acquire))
                pOffsets[2] = ins->offsetZ.load(std::memory_order_acquire);

            if (ins->enableFov.load(std::memory_order_acquire))
                *pFov = ins->myFov.load(std::memory_order_acquire);

            return MulNX::Hook::Then::Return;
            }) | value_or_throw;
        ins->RegisterAttachHook(ins->hkGetViewModelInfo, "GetViewModelInfo");

        auto tGetIfHandLeftSide = ins->CS2->client.GetTextRegion().FindRegion(CS2::Signatures::ViewModel::Func_GetIfHandLeftSide).Data();
        ins->hkGetIfHandLeftSide = MulNX::Hook::Create(tGetIfHandLeftSide, [](MulNX::Hook* hk, RegContext* ctx) {
            ctx->rax = hk->CallMaybeAs<GetHandSide_t>((void*)ctx->rcx);
            if (ins->enableHandSide.load(std::memory_order_acquire))
                ctx->rax = ins->isLeftHandSide.load(std::memory_order_acquire);
            return MulNX::Hook::Then::Return;
            }) | value_or_throw;
        ins->RegisterAttachHook(ins->hkGetIfHandLeftSide, "GetIfHandLeftSide");

        });

    (*this)
        .SubscribeAsync<void>("ViewModel/EnableAll")
        .SubscribeAsync<void>("ViewModel/DisableAll")
        ;

    this->UIRegisterCallback("UI.Vision", [](auto&&...) {ins->Menu();});
    this->UIRegisterCallback("UI.Player.Info", [](auto uico, auto umsg) {
        try {
            ins->MenuPlayer(umsg);
        }
        catch (const MulNX::Exception& e) {
            ins->LogError(e);
        }
        });

    this->SendTask("Update", "CSControl", []() {
        ins->Update();
        return true;
        });

    return true;
}

void ViewModelController::ProcessMsg(MulNX::Message& msg) {
    switch (msg.type) {
    case "ViewModel/EnableAll"_hash: {
        this->enableX = true;
        this->enableY = true;
        this->enableZ = true;
        this->enableFov = true;
        this->enableHandSide = true;
        break;
    }
    case "ViewModel/DisableAll"_hash: {
        this->enableX = false;
        this->enableY = false;
        this->enableZ = false;
        this->enableFov = false;
        this->enableHandSide = false;
        break;
    }
    default:break;
    }
}