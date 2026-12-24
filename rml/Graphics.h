#pragma once
#include <RmlUi/Core.h>
#include <RmlUi_Platform_Win32.h>
#include <RmlUi_Renderer_DX11.h>
#include <wrl/client.h>
#include <wincodec.h>
#include <filesystem>
#include <vector>

namespace imc_ui
{
using Microsoft::WRL::ComPtr;

class Graphics : public RenderInterface_DX11
{
  public:
    explicit Graphics(ID3D11Device *gpu) : RenderInterface_DX11(gpu) {}
    std::filesystem::path root;

    Rml::TextureHandle LoadTexture(Rml::Vector2i &size, const Rml::String &path) override
    {
        if (!path.ends_with(".png"))
            return RenderInterface_DX11::LoadTexture(size, path);
        struct Com
        {
            HRESULT started = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
            ~Com()
            {
                if (SUCCEEDED(started))
                    CoUninitialize();
            }
        } com;
        ComPtr<IWICImagingFactory> factory;
        ComPtr<IWICBitmapDecoder> decoder;
        ComPtr<IWICBitmapFrameDecode> frame;
        ComPtr<IWICFormatConverter> convert;
        UINT w{}, h{};
        if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory))) ||
            FAILED(factory->CreateDecoderFromFilename((root / RmlWin32::ConvertToUTF16(path)).c_str(), nullptr,
                                                      GENERIC_READ, WICDecodeMetadataCacheOnDemand, &decoder)) ||
            FAILED(decoder->GetFrame(0, &frame)) || FAILED(frame->GetSize(&w, &h)) || !w || !h || w > 4096 ||
            h > 4096 || FAILED(factory->CreateFormatConverter(&convert)) ||
            FAILED(convert->Initialize(frame.Get(), GUID_WICPixelFormat32bppPRGBA, WICBitmapDitherTypeNone, nullptr, 0,
                                       WICBitmapPaletteTypeCustom)))
        {
            Rml::Log::Message(Rml::Log::LT_WARNING, "Image load failed: %s", path.c_str());
            return {};
        }
        std::vector<Rml::byte> pixels(std::size_t(w) * h * 4);
        if (FAILED(convert->CopyPixels(nullptr, w * 4, UINT(pixels.size()), pixels.data())))
            return {};
        size = {int(w), int(h)};
        return GenerateTexture({pixels.data(), pixels.size()}, size);
    }
};
}
