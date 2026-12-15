#pragma once
#include <tks/Framework/Framework.hpp>
#include <tks/Extensions/TimeLiner/TimeMixin.hpp>

class TimeMarkerManager final : public tks::Module<TimeMarkerManager>, public TimeMixin<TimeMarkerManager> {
    std::vector<float> markers{};

    void TimeRend(const TimeLiner* timeline, ImDrawList* dl) override;
    bool Init() override;
};
