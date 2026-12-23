#pragma once
#include "common.hpp"

namespace nvs30 {
class Osd {
public:
    void before_present(IDXGISwapChain* chain);
    enum class Route { Pending, Native, Fallback, Bridged };
    void motion(std::optional<bool> sent) {
        if (sent_ != sent) dirty_ = true;
        sent_ = sent;
    }
    void status(bool detected, Route route) {
        if (active_ != detected || route_ != route) dirty_ = true;
        active_ = detected;
        route_ = route;
    }
private:
    static constexpr UINT width = 384, height = 72;
    std::optional<bool> sent_;
    std::array<UINT, width * height> pixels_{};
    Route route_{Route::Pending};
    bool visible_{true}, key_down_{}, active_{}, dirty_{true}, last_bgra_{};
    unsigned frames_{};
    float fps_{};
    std::chrono::steady_clock::time_point start_{};
    void paint(bool bgra);
};
}
