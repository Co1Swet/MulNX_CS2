#include "CamPlayScheduler.hpp"
#include <CameraSystem/CampathManager/CampathManager.hpp>

bool CamPlayScheduler::Init() {
    this->pCampathManager = this->FindModule<CampathManager>();
    this->pCamDrawer = this->FindModule<CamDrawer>();

    (*this)
        .SubscribeAsyncEx<double, int>("CamPlay/Request")
        .SubscribeAsync<void>("CamPlay/Clear")
        .SubscribeAsync<void>("CamPlay/ClearForce")

        .SubscribeAsync<void>("CamPlay/Draw/Enable")
        .SubscribeAsync<void>("CamPlay/Draw/Disable")
        .SubscribeAsync<void>("CamPlay/Override/Enable")
        .SubscribeAsync<void>("CamPlay/Override/Disable")
        ;

    this->SubscribeSync("System/Init/End", [this](auto&&...) {
        this->UIRegisterBackground("DrawPlayCamera", [this](auto&&...) {
            this->DrawPlayCamera();
            });
        });

    return true;
}

void CamPlayScheduler::ProcessMsg(MulNX::Message& msg) {
    switch (msg.type) {
    case "CamPlay/Request"_hash:return this->OnCamPlayRequest(msg);
    case "CamPlay/Clear"_hash: {
        for (auto it = this->playslots.begin();it != this->playslots.end();) {
            if (it->isActiveMode) {
                ++it;
                continue;
            }
            this->LogInfo(std::format("因清理请求移除运镜：{}", it->pCampath->GetName()));
            it = this->playslots.erase(it);
        }
        break;
    }
    case "CamPlay/ClearForce"_hash: {
        for (auto& slot : this->playslots) {
            this->LogInfo(std::format("因强制清理请求移除运镜：{}", slot.pCampath->GetName()));
        }
        this->playslots.clear();
        break;
    }
    case "CamPlay/Draw/Enable"_hash: {
        this->drawCam.store(true, std::memory_order_release);
        break;
    }
    case "CamPlay/Draw/Disable"_hash: {
        this->drawCam.store(false, std::memory_order_release);
        break;
    }
    case "CamPlay/Override/Enable"_hash: {
        this->camOverride.store(true, std::memory_order_release);
        break;
    }
    case "CamPlay/Override/Disable"_hash: {
        this->camOverride.store(false, std::memory_order_release);
        break;
    }
    }
}

bool CamPlayScheduler::HandleUpdate(CameraSystemIO* IO) {
    this->Update();

    if (this->playslots.empty()) {
        this->needDrawCamera = false;
        return false;
    }

    bool ret = false;
    for (auto slot = this->playslots.begin();slot != this->playslots.end();) {
        IO->time = this->pTimeline->GetTime();
        IO->time += slot->offsetTime;
        if (slot->preRoll)IO->time = std::max(IO->time, slot->pCampath->GetStartTime());
        auto calResult = slot->pCampath->CalculateFrame(IO);
        if (calResult == FreeCameraPath::CalResult::Back && slot->isActiveMode == false) {
            this->LogInfo(std::format("移除播放结束的运镜：{}", slot->pCampath->GetName()));
            slot = this->playslots.erase(slot);
            continue;
        }
        if (calResult == FreeCameraPath::CalResult::In) {
            ret = true;
        }
        ++slot;
    }

    if (ret) {
        auto view = this->drawCamera.Write();
        *view = IO->view;
        this->needDrawCamera.store(true, std::memory_order_release);
    }
    else {
        this->needDrawCamera.store(false, std::memory_order_release);
    }
    ret = ret && this->camOverride.load(std::memory_order_acquire);
    return ret;
}

void CamPlayScheduler::OnCamPlayRequest(MulNX::Message& msg) {
    auto pExt = msg.asp.get<MulNX::NetExt>();
    if (!pExt)return this->LogError("播放请求无有效载荷");

    auto& name = pExt->str1;
    auto fail = [&]()->void {
        auto [error, rError] = MulNX::Message::Create<MulNX::NetExt>("CamPlay/Request/Notify"_hash);
        rError->str1 = name;
        auto&& [succ] = error.Access<bool>();
        succ = false;
        this->PublishAsync(std::move(error));
        };
    try {
        auto&& [offsetTime, isActiveMode, preRoll] = msg.Access<double, bool, bool>();
        std::shared_ptr<const FreeCameraPath> pCampath = this->pCampathManager->FindCampath(name);
        if (!pCampath) {
            this->LogError(std::format("请求播放运镜 \"{}\" 而未查找到！", name));
            return fail();
        }
        PlaySlot slot{};
        slot.pCampath = std::move(pCampath);
        slot.offsetTime = offsetTime;
        slot.isActiveMode = isActiveMode;
        slot.preRoll = preRoll;
        this->playslots.push_back(std::move(slot));
        this->LogSucc(std::format("已添加运镜到播放阵列：{} ，时间偏移为：{}",
            name, offsetTime));
        auto [ok, rOK] = MulNX::Message::Create<MulNX::NetExt>("CamPlay/Request/Notify"_hash);
        rOK->str1 = name;
        auto&& [succ] = ok.Access<bool>();
        succ = true;
        return this->PublishAsync(succ);
    }
    catch (const std::exception& e) {
        this->LogError(e.what());
    }
    return fail();
}