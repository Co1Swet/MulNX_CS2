#include "CampathManager.hpp"
#include <Support/TimeController/TimeController.hpp>
#include <CameraSystem/CamDrawer/CamDrawer.hpp>

void CampathManager::Menu()const {
    std::shared_lock lock(this->smutex);
    ImGui::SeparatorText("运镜创建");
    static std::string newCampathName = "";
    ImGui::InputText("新轨道名", &newCampathName);
    if (ImGui::Button("创建")) {
        if (newCampathName.empty()) {
            this->LogError("运镜名不能为空！");
        }
        else {
            auto [msg, rp] = MulNX::Message::Create<MulNX::NetExt>("Campath/Create"_hash);
            rp->str1 = newCampathName;
            this->PublishAsync(std::move(msg));
        }
        newCampathName.clear();
    }
    ImGui::SeparatorText("运镜列表");
    for (const auto& [name, pCampath] : this->campaths) {
        this->CampathShowOneLine(pCampath.get());
    }
}

void CampathManager::CampathShowOneLine(const FreeCameraPath* pCampath)const {
    if (pCampath->GetName().empty())return;

    if (ImGui::Selectable(pCampath->GetName().c_str(), false, ImGuiSelectableFlags_AllowDoubleClick)) {
        if (ImGui::IsMouseDoubleClicked(0)) {
            auto [msg, rp] = MulNX::Message::Create<MulNX::NetExt>("Campath/OpenDebug"_hash);
            rp->str1 = pCampath->GetName();
            this->PublishAsync(std::move(msg));
        }
    }

    if (ImGui::BeginPopupContextItem(pCampath->GetName().c_str())) {
        if (ImGui::MenuItem("复制运镜名称")) {
            ImGui::SetClipboardText(pCampath->GetName().c_str());
        }
        if (ImGui::MenuItem("删除运镜")) {
            auto [msg, rp] = MulNX::Message::Create<MulNX::NetExt>("Campath/Delete"_hash);
            rp->str1 = pCampath->GetName();
            this->PublishAsync(std::move(msg));
        }
        ImGui::EndPopup();
    }

    ImGui::SameLine();
    ImGui::TextUnformatted(std::format("运镜轨道持续时长：{}", pCampath->GetDurationTime()).c_str());
}

void CampathManager::DebugUI(const FreeCameraPath* campath)const {
    ImGui::TextUnformatted(std::format("轨道名称：{} ，持续时长：{}",
        campath->GetName(), campath->GetDurationTime()).c_str());
    ImGui::SeparatorText("关键帧列表（提示：按住Alt跳转可以跳转时间）");

    static int indexForReset = -1;
    static int preIndex = -2;

    auto drawTable = [&](const FreeCameraPath* campath)->void {
        auto t = MulNX::UI::RAIITable("关键帧表", { "索引","时间","X","Y","Z","FOV","俯仰","偏航","滚转","近模糊","近清晰","远清晰","远模糊" });
        if (!t)return;
        for (size_t i = 0; i < campath->GetKeyframes().size(); ++i) {
            const MulNX::Math::CameraKeyframe& keyframe = campath->GetKeyframes().at(i);
            const auto& pos = keyframe.GetPosition();
            const auto& fov = keyframe.GetFOV();
            const auto& rot = keyframe.GetRotationEuler();
            const auto& dof = keyframe.GetDOF();

            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            if (ImGui::Button(std::format("{}", i).c_str())) {
                indexForReset = i;
            }
            ImGui::SameLine();
            if (ImGui::Button(std::format("跳转##{}", i).c_str())) {
                this->CS2View->spec_goto_ex(pos, rot);
                this->CS2View->SetDOF(dof);
                this->CS2View->SetFOV(fov);

                if (this->pInputSystem->IsKeyPressed(VK_MENU)) {
                    this->CS2Time->SetTime(keyframe.time);
                }
            }

            ImGui::TableSetColumnIndex(1);
            ImGui::Text("%f", keyframe.time);

            ImGui::TableSetColumnIndex(2);
            ImGui::Text("%f", pos.x);

            ImGui::TableSetColumnIndex(3);
            ImGui::Text("%f", pos.y);

            ImGui::TableSetColumnIndex(4);
            ImGui::Text("%f", pos.z);

            ImGui::TableSetColumnIndex(5);
            ImGui::Text("%f", fov);

            ImGui::TableSetColumnIndex(6);
            ImGui::Text("%f", rot.x);

            ImGui::TableSetColumnIndex(7);
            ImGui::Text("%f", rot.y);

            ImGui::TableSetColumnIndex(8);
            ImGui::Text("%f", rot.z);

            ImGui::TableSetColumnIndex(9);
            ImGui::Text("%f", dof.NearBlurry);

            ImGui::TableSetColumnIndex(10);
            ImGui::Text("%f", dof.NearCrisp);

            ImGui::TableSetColumnIndex(11);
            ImGui::Text("%f", dof.FarCrisp);

            ImGui::TableSetColumnIndex(12);
            ImGui::Text("%f", dof.FarBlurry);
        }
        };
    drawTable(campath);

    ImGui::SeparatorText("关键帧调整（提示：对滑块点击Tab可以精确输入）");
    if (indexForReset < 0 || indexForReset >= campath->GetKeyframes().size()) {
        ImGui::Text("未选中有效关键帧");
    }
    else {
        const auto& keyframe = campath->GetKeyFrame(indexForReset);

        static float temptime{};
        static DirectX::XMFLOAT4 tempPositionAndFOV{};
        static DirectX::XMFLOAT3 tempRotationEuler{};

        if (indexForReset != preIndex) {
            preIndex = indexForReset;
            temptime = keyframe.time;
            tempPositionAndFOV = keyframe.GetPositionAndFOV();
            tempRotationEuler = keyframe.GetRotationEuler();
        }

        MulNX::UI::Checkbox("绘制目标摄像机", this->drawTargetCam);
        if (this->drawTargetCam.load(std::memory_order_acquire))
            this->pCamDrawer->DrawCamera(DirectX::XMFLOAT3{ tempPositionAndFOV.x,tempPositionAndFOV.y ,tempPositionAndFOV.z }, tempRotationEuler, "目标摄像机关键帧");

        ImGui::SliderFloat("新时间", &temptime, 0, 20000);
        ImGui::SliderFloat("新X", &tempPositionAndFOV.x, -2000.0, 2000, 0);
        ImGui::SliderFloat("新Y", &tempPositionAndFOV.y, -2000.0, 2000, 0);
        ImGui::SliderFloat("新Z", &tempPositionAndFOV.z, -2000.0, 2000, 0);
        ImGui::SliderFloat("新俯仰角", &tempRotationEuler.x, -89.0, 89.0);
        ImGui::SliderFloat("新偏航角", &tempRotationEuler.y, -179.0, 179.0);
        ImGui::SliderFloat("新滚转角", &tempRotationEuler.z, -179.0, 179.0);
        ImGui::SliderFloat("新FOV", &tempPositionAndFOV.w, 10, 170);

        if (ImGui::Button("修改选中的关键帧")) {
            const auto dof = keyframe.GetDOF();
            auto [del, r] = MulNX::Message::Create<MulNX::NetExt>("Campath/DeleteKeyframe"_hash);
            r->str1 = campath->GetName();
            auto&& [index] = del.Access<size_t>();
            index = indexForReset;
            this->PublishAsync(std::move(del));

            auto [addKeyframe, rAddKeyframe] = MulNX::Message::Create<MulNX::NetExt>("Campath/AddKeyframe"_hash);
            auto&& [t, x, y, z, fov, rx, ry, rz, d1, d2, d3, d4] =
                addKeyframe.Access<float, float, float, float, float, float, float, float, float, float, float, float>();
            t = temptime;
            x = tempPositionAndFOV.x;
            y = tempPositionAndFOV.y;
            z = tempPositionAndFOV.z;
            fov = tempPositionAndFOV.w;
            rx = tempRotationEuler.x;
            ry = tempRotationEuler.y;
            rz = tempRotationEuler.z;
            d1 = dof.NearBlurry;
            d2 = dof.NearCrisp;
            d3 = dof.FarCrisp;
            d4 = dof.FarBlurry;
            rAddKeyframe->str1 = campath->GetName();
            this->PublishAsync(std::move(addKeyframe));
        }
        ImGui::SameLine();
        if (ImGui::Button("删除选中的关键帧")) {
            auto [del, r] = MulNX::Message::Create<MulNX::NetExt>("Campath/DeleteKeyframe"_hash);
            r->str1 = campath->GetName();
            auto&& [index] = del.Access<size_t>();
            index = indexForReset;
            this->PublishAsync(std::move(del));
        }
        ImGui::SameLine();
        if (ImGui::Button("复制选中的关键帧")) {
            auto [msg, rp] = MulNX::Message::Create<MulNX::NetExt>("Campath/CopyKeyframe"_hash);
            rp->str1 = campath->GetName();
            auto&& [index] = msg.Access<size_t>();
            index = indexForReset;
            this->PublishAsync(std::move(msg));
        }
    }
    ImGui::SeparatorText("轨道控制");
    ImGui::TextUnformatted(std::format("当前轨道是否绘制：{}", campath->draw.load(std::memory_order_acquire) ? "绘制" : "不绘制").c_str());
    if (ImGui::Button("为该轨道开启绘制")) {
        auto [msg, rp] = MulNX::Message::Create<MulNX::NetExt>("Campath/DrawOne"_hash);
        rp->str1 = campath->GetName();
        this->PublishAsync(std::move(msg));
    }
    ImGui::SameLine();
    if (ImGui::Button("为该轨道关闭绘制")) {
        auto [msg, rp] = MulNX::Message::Create<MulNX::NetExt>("Campath/UnDrawOne"_hash);
        rp->str1 = campath->GetName();
        this->PublishAsync(std::move(msg));
    }
    static auto kAdd = this->Shortcut()->GetButton("place camera").value();
    if (ImGui::Button("捕获当前位置以添加关键帧（或按下 大写锁定 键）") || this->pInputSystem->CheckWithPack(kAdd)) {        
        auto [msg, rp] = MulNX::Message::Create<MulNX::NetExt>("Campath/AddKeyframe"_hash);
        auto&& [t, x, y, z, fov, rx, ry, rz, d1, d2, d3, d4] =
            msg.Access<float, float, float, float, float, float, float, float, float, float, float, float>();
        t = this->pTimeline->GetTime();
        auto view = this->CS2View->GetView();
        x = view.position.x;
        y = view.position.y;
        z = view.position.z;
        fov = view.FOV;
        rx = view.rotation.x;
        ry = view.rotation.y;
        rz = view.rotation.z;
        d1 = view.dof.NearBlurry;
        d2 = view.dof.NearCrisp;
        d3 = view.dof.FarCrisp;
        d4 = view.dof.FarBlurry;
        rp->str1 = campath->GetName();
        this->PublishAsync(std::move(msg));
    }
    ImGui::SameLine();
    if (ImGui::Button("清空关键帧（或双击delete键）") || this->pInputSystem->CheckComboClick(VK_DELETE, 2)) {
        auto [msg, rp] = MulNX::Message::Create<MulNX::NetExt>("Campath/ClearOne"_hash);
        rp->str1 = campath->GetName();
        this->PublishAsync(std::move(msg));
    }
    ImGui::SameLine();
    if (ImGui::Button("根据首尾关键帧生成轨迹")) {
        auto [msg, rp] = MulNX::Message::Create<MulNX::NetExt>("Campath/GeneratePath"_hash);
        rp->str1 = campath->GetName();
        this->PublishAsync(std::move(msg));
    }
    static auto kPreview = this->Shortcut()->GetButton("preview").value();
    if (ImGui::Button("预览运镜（或双击R）") || this->pInputSystem->CheckWithPack(kPreview)) {
        auto [msg, rp] = MulNX::Message::Create<MulNX::NetExt>("Campath/Preview"_hash);
        auto&& [previewOffset] = msg.Access<double>();
        previewOffset = 0.0f;
        rp->str1 = campath->GetName();
        this->PublishAsync(std::move(msg));
    }
    ImGui::SameLine();
    if (ImGui::Button("激活运镜")) {
        auto [msg, rp] = MulNX::Message::Create<MulNX::NetExt>("Campath/Active"_hash);
        rp->str1 = campath->GetName();
        this->PublishAsync(std::move(msg));
    }
    ImGui::SameLine();
    if (ImGui::Button("复制运镜名称")) {
        ImGui::SetClipboardText(campath->GetName().c_str());
    }
    if (ImGui::Button("!----- 删除运镜 -----!")) {
        auto [msg, rp] = MulNX::Message::Create<MulNX::NetExt>("Campath/Delete"_hash);
        rp->str1 = campath->GetName();
        this->PublishAsync(std::move(msg));
    }
}
void CampathManager::UI()const {
    std::shared_lock lock(this->smutex);
    for (auto& [name, pCampath] : this->campaths) {
        pCampath->Draw(this->pCamDrawer, this->CS2View->GetViewMatrix(),
            this->CS2View->GetWinWidth(), this->CS2View->GetWinHeight());
    }
    auto w = MulNX::UI::RAIIWindow("运镜轨道调试", this->showWindow);
    if (!w || !w.ShouldDraw())return;
    auto current = this->pOperatingCampath.load(std::memory_order_acquire);
    if (current) {
        this->DebugUI(current.get());
    }
    else {
        ImGui::Text("当前没有选择任何运镜");
    }
}