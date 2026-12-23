#include "nvs30/osd.hpp"
#include "nvs30/config.hpp"
#include "nvs30/log.hpp"
#include <cstdio>

namespace nvs30 {
namespace {
// 5x7 pixel font, one byte per column. No window DC or shader state changes.
constexpr const char alphabet[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ.:-";
constexpr unsigned char glyphs[][5] = {
 {62,81,73,69,62},{0,66,127,64,0},{66,97,81,73,70},{33,65,69,75,49},
 {24,20,18,127,16},{39,69,69,69,57},{60,74,73,73,48},{1,113,9,5,3},
 {54,73,73,73,54},{6,73,73,41,30},
 {126,17,17,17,126},{127,73,73,73,54},{62,65,65,65,34},{127,65,65,34,28},
 {127,73,73,73,65},{127,9,9,9,1},{62,65,73,73,122},{127,8,8,8,127},
 {0,65,127,65,0},{32,64,65,63,1},{127,8,20,34,65},{127,64,64,64,64},
 {127,2,12,2,127},{127,4,8,16,127},{62,65,65,65,62},{127,9,9,9,6},
 {62,65,81,33,94},{127,9,25,41,70},{70,73,73,73,49},{1,1,127,1,1},
 {63,64,64,64,63},{31,32,64,32,31},{63,64,56,64,63},{99,20,8,20,99},
 {7,8,112,8,7},{97,81,73,69,67},{0,96,96,0,0},{0,54,54,0,0},{8,8,8,8,8}
};
static_assert(std::size(glyphs) + 1 == sizeof(alphabet));
}

void Osd::paint(bool bgra) {
    pixels_.fill(0xff171717);
    auto line = [&](const char* text, UINT y, UINT color) {
        for (UINT x = 10; *text && x + 10 <= width; ++text, x += 12) {
            auto p = std::strchr(alphabet, *text);
            if (!p) continue;
            for (UINT i = 0; i < 10; ++i)
                for (UINT j = 0; j < 14; ++j)
                    if (glyphs[p-alphabet][i/2] & (1u << (j/2)))
                        pixels_[(y+j)*width+x+i] = color;
        }
    };
    char text[48];
    snprintf(text, sizeof(text), "NVSMOOTH30  PRESENT %5.1f FPS", fps_);
    line(text, 7, 0xffeeeeee);
    const char* route = route_ == Route::Bridged ? "DX11-DX12" :
                        route_ == Route::Fallback ? "DX11 FALLBACK" : "DX11 NATIVE";
    if (route_ == Route::Pending) snprintf(text, sizeof(text), "DX11 CHECKING");
    else snprintf(text, sizeof(text), "NVP: %-8s  %s", active_ ? "DETECTED" : "UNSEEN", route);
    line(text, 29, active_ ? 0xff70ff70 : (bgra ? 0xffffc050 : 0xff50c0ff));
    line(!sent_ ? "MOTION: NO REQUEST SENT" :
         *sent_ ? "MOTION: ON REQUEST SENT" : "MOTION: OFF REQUEST SENT", 51, 0xffeeeeee);
    last_bgra_ = bgra;
    dirty_ = false;
}

void Osd::before_present(IDXGISwapChain* chain) {
    if (!config().enable_osd) return;
    const bool down = (GetAsyncKeyState(VK_F11) & 0x8000) != 0;
    if (down && !key_down_) {
        visible_ = !visible_;
        logf("[osd-dx11] F11 visible=%d\n", int(visible_));
    }
    key_down_ = down;
    const auto now = std::chrono::steady_clock::now();
    if (start_ == decltype(start_){}) start_ = now;
    else ++frames_;
    const float elapsed = std::chrono::duration<float>(now-start_).count();
    if (elapsed >= 0.5f) {
        fps_ = frames_/elapsed;
        frames_ = 0; start_ = now; dirty_ = true;
    }
    if (!visible_) return;
    ComPtr<ID3D11Texture2D> buffer;
    if (FAILED(chain->GetBuffer(0, IID_PPV_ARGS(&buffer)))) return;
    D3D11_TEXTURE2D_DESC desc{};
    buffer->GetDesc(&desc);
    const bool bgra = desc.Format == DXGI_FORMAT_B8G8R8A8_UNORM || desc.Format == DXGI_FORMAT_B8G8R8A8_UNORM_SRGB;
    if (!bgra && desc.Format != DXGI_FORMAT_R8G8B8A8_UNORM && desc.Format != DXGI_FORMAT_R8G8B8A8_UNORM_SRGB) return;
    if (desc.Width < width+16 || desc.Height < height+16 || desc.SampleDesc.Count != 1 || desc.Usage != D3D11_USAGE_DEFAULT) return;
    if (dirty_ || last_bgra_ != bgra) paint(bgra);
    ComPtr<ID3D11Device> device;
    buffer->GetDevice(&device);
    ComPtr<ID3D11DeviceContext> context;
    device->GetImmediateContext(&context);
    const D3D11_BOX box{16,16,0,16+width,16+height,1};
    context->UpdateSubresource(buffer.Get(), 0, &box, pixels_.data(), width*4, 0);
    static std::once_flag first;
    std::call_once(first, [] { logf("[osd-dx11] first overlay upload submitted\n"); });
}
}
