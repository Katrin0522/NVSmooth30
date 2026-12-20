#pragma once
#include "common.hpp"

namespace nvs30 {
class Osd {
public:
    void before_present(IDXGISwapChain* chain);
    void status(bool active, bool bridged) { active_ = active; bridged_ = bridged; }
private:
    static constexpr UINT width = 384, height = 50;
    std::array<UINT, width * height> pixels_{};
    bool visible_{true}, key_down_{}, active_{}, bridged_{}, dirty_{true};
    bool last_active_{}, last_bridged_{}, last_bgra_{};
    unsigned frames_{};
    float fps_{};
    std::chrono::steady_clock::time_point start_{};
    void paint(bool bgra);
};
}
