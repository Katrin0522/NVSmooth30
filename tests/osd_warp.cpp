#include "nvs30/osd.hpp"
#include "nvs30/config.hpp"
#include <cassert>
#include <cstdio>
namespace nvs30 {
const Config& config() { static Config c{true}; return c; }
void logf(const char*, ...) {}
}
using namespace nvs30;
int main() {
    DXGI_SWAP_CHAIN_DESC sc{};
    sc.OutputWindow = CreateWindowW(L"STATIC", L"Test", WS_POPUP,0,0,640,480,nullptr,nullptr,nullptr,nullptr);
    sc.BufferCount=2; sc.BufferDesc.Width=640; sc.BufferDesc.Height=480;
    sc.BufferDesc.Format=DXGI_FORMAT_R8G8B8A8_UNORM; sc.SampleDesc.Count=1;
    sc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT; sc.Windowed=TRUE; sc.SwapEffect=DXGI_SWAP_EFFECT_FLIP_DISCARD;
    ComPtr<ID3D11Device> dev; ComPtr<ID3D11DeviceContext> ctx; ComPtr<IDXGISwapChain> chain;
    if(FAILED(D3D11CreateDeviceAndSwapChain(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&sc,&chain,&dev,nullptr,&ctx))) return 1;
    ComPtr<ID3D11Texture2D> buf, read;
    if(FAILED(chain->GetBuffer(0,IID_PPV_ARGS(&buf)))) return 2;
    D3D11_TEXTURE2D_DESC d{}; buf->GetDesc(&d); d.Usage=D3D11_USAGE_STAGING; d.BindFlags=d.MiscFlags=0; d.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
    if(FAILED(dev->CreateTexture2D(&d,nullptr,&read))) return 3;
    Osd osd;
    int native_count = 0;
    for(auto route : {Osd::Route::Native, Osd::Route::Fallback, Osd::Route::Bridged}) {
        bool active = route == Osd::Route::Bridged;
        if(route != Osd::Route::Native) osd.motion(active);
        osd.status(active,route); osd.before_present(chain.Get()); ctx->CopyResource(read.Get(),buf.Get());
        D3D11_MAPPED_SUBRESOURCE m{};
        if(FAILED(ctx->Map(read.Get(),0,D3D11_MAP_READ,0,&m))) return 4;
        int count=0;
        for(int y=45;y<59;y++) for(int x=16;x<400;x++)
            count += ((UINT*)m.pData)[y*m.RowPitch/4+x]==(active?0xff70ff70u:0xff50c0ffu);
        int motion=0;
        for(int y=67;y<81;y++) for(int x=16;x<400;x++)
            motion += ((UINT*)m.pData)[y*m.RowPitch/4+x]==0xffeeeeeeu;
        ctx->Unmap(read.Get(),0); printf("active=%d colored pixels=%d motion=%d\n",active,count,motion);
        if(motion<100) return 7;
        if(count<100) return 5;
        if(route == Osd::Route::Native) native_count = count;
        if(route == Osd::Route::Fallback && count == native_count) return 6;
    }
}
