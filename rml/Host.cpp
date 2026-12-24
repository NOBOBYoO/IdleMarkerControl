#include "Host.h"
#include "Fonts.h"
#include "Graphics.h"
#include "Hud.h"
#include "Panel.h"
#include <RmlUi/Core/FileInterface.h>
#include <d3d11_1.h>
#include <windowsx.h>
#include <atomic>
#include <cstring>
#include <deque>
#include <memory>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <variant>

namespace imc_ui
{
namespace
{
using namespace std;
namespace fs = std::filesystem;
using Present = HRESULT(STDMETHODCALLTYPE *)(IDXGISwapChain *, UINT, UINT);
using Clip = BOOL(WINAPI *)(const RECT *);

struct Input
{
    UINT msg{};
    WPARAM wp{};
    LPARAM lp{};
    int modifiers{};
    bool placed{true};
};
struct Open
{
    Settings settings;
};
struct Close
{
};
using Message = variant<Input, Open, Close, Settings, Notice>;

class Keys
{
  public:
    void Hold(unsigned key) { bits[key / 32 & 7] |= 1u << (key & 31); }
    void Drop(unsigned key) { bits[key / 32 & 7] &= ~(1u << (key & 31)); }
    bool Has(unsigned key) const { return bits[key / 32 & 7] >> (key & 31) & 1; }
    bool Any() const
    {
        for (auto &part : bits)
            if (part)
                return true;
        return false;
    }
    void Clear()
    {
        for (auto &part : bits)
            part = 0;
    }

  private:
    atomic<unsigned> bits[8]{};
};
struct State
{
    HWND window{};
    WNDPROC previous{};
    UINT wake{};
    IDXGISwapChain *swap{};
    Present original{};
    Clip clip{};
    Host::Patch patch{};
    Host::Handler handler{};
    Host::Log log{};
    atomic<Health> health{Health::kIdle};
    atomic_bool open{};
    atomic_bool dirty{};
    Keys raw, typed;
    bool kept{};
    int cursorIncrements{};
    mutex guard;
    optional<Tag> tag;
    optional<Status> status;
    deque<Message> messages;
    void Post(Message message)
    {
        lock_guard lock(guard);
        if (auto *next = get_if<Input>(&message); next && next->msg == WM_MOUSEMOVE && !messages.empty())
            if (auto *last = get_if<Input>(&messages.back()); last && last->msg == WM_MOUSEMOVE)
                messages.pop_back();
        messages.push_back(move(message));
        dirty = true;
    }
};
State &s = *new State;

int Modifiers()
{
    using namespace Rml::Input;
    auto down = [](int key) { return (GetKeyState(key) & 0x8000) != 0; };
    return (down(VK_SHIFT) ? KM_SHIFT : 0) | (down(VK_CONTROL) ? KM_CTRL : 0) | (down(VK_MENU) ? KM_ALT : 0);
}
bool ClientArea(RECT &area)
{
    if (!GetClientRect(s.window, &area) || area.right <= 0 || area.bottom <= 0)
        return false;
    MapWindowPoints(s.window, nullptr, reinterpret_cast<POINT *>(&area), 2);
    return true;
}
void ShowPointer(bool show)
{
    if (!show)
    {
        for (; s.cursorIncrements; --s.cursorIncrements)
            ShowCursor(FALSE);
        return;
    }
    SetCursor(LoadCursorW(nullptr, MAKEINTRESOURCEW(32512)));
    CURSORINFO info{sizeof(CURSORINFO)};
    if (GetCursorInfo(&info) && !(info.flags & CURSOR_SHOWING))
        while (s.cursorIncrements < 16)
        {
            ++s.cursorIncrements;
            if (ShowCursor(TRUE) >= 0)
                break;
        }
}
bool KeepRaw(LPARAM lp)
{
    RAWINPUT data{};
    UINT size = sizeof(data);
    const bool open = s.open;
    if (GetRawInputData(reinterpret_cast<HRAWINPUT>(lp), RID_INPUT, &data, &size, sizeof(RAWINPUTHEADER)) == UINT(-1))
        return open;
    if (data.header.dwType == RIM_TYPEKEYBOARD)
    {
        const unsigned key = data.data.keyboard.VKey & 255;
        if (data.data.keyboard.Flags & RI_KEY_BREAK)
        {
            s.raw.Drop(key);
            return false;
        }
        if (open)
            s.raw.Hold(key);
        return s.raw.Has(key);
    }
    if (data.header.dwType == RIM_TYPEMOUSE)
        return open && !(data.data.mouse.usButtonFlags & (RI_MOUSE_LEFT_BUTTON_UP | RI_MOUSE_RIGHT_BUTTON_UP | RI_MOUSE_MIDDLE_BUTTON_UP |
                                                          RI_MOUSE_BUTTON_4_UP | RI_MOUSE_BUTTON_5_UP));
    return open;
}
LRESULT CALLBACK Window(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == s.wake)
    {
        ShowPointer(wp != 0 && s.open);
        return 0;
    }
    const bool open = s.open;
    if (msg == WM_ACTIVATEAPP)
    {
        s.raw.Clear();
        s.typed.Clear();
        if (open && !wp)
            s.Post(Input{.msg = WM_LBUTTONUP, .placed = false});
        else if (open)
            PostMessageW(hwnd, s.wake, 1, 0);
    }
    if (msg == WM_INPUT && (open || s.raw.Any()) && KeepRaw(lp))
        return DefWindowProcW(hwnd, msg, wp, lp);
    if (msg == WM_KEYUP || msg == WM_SYSKEYUP)
        s.typed.Drop(wp & 255);
    if (msg == WM_KEYDOWN)
    {
        if (open)
            s.typed.Hold(wp & 255);
        else if (!(lp & (1 << 30)))
            s.typed.Drop(wp & 255);
        s.kept = s.typed.Has(wp & 255);
    }
    if (open)
    {
        if (msg == WM_SETCURSOR && LOWORD(lp) == HTCLIENT)
        {
            SetCursor(LoadCursorW(nullptr, MAKEINTRESOURCEW(32512)));
            return TRUE;
        }
        if (msg >= WM_MOUSEFIRST && msg <= WM_MOUSELAST)
        {
            s.Post(Input{msg, wp, lp, Modifiers()});
            return 0;
        }
        if (msg == WM_KEYDOWN || msg == WM_KEYUP || (msg == WM_SYSKEYDOWN && (wp == VK_MENU || wp == VK_F10)))
            s.Post(Input{msg, wp, lp, Modifiers()});
        if (msg == WM_KEYDOWN || msg == WM_CHAR || msg == WM_DEADCHAR || ((msg == WM_SYSKEYDOWN || msg == WM_SYSKEYUP) && wp == VK_F10))
            return 0;
    }
    else if (s.kept && (msg == WM_KEYDOWN || msg == WM_CHAR || msg == WM_DEADCHAR))
        return 0;
    return CallWindowProcW(s.previous, hwnd, msg, wp, lp);
}
BOOL WINAPI OnClip(const RECT *area)
{
    RECT whole{};
    if (s.open && ClientArea(whole))
        area = &whole;
    return s.clip(area);
}
void TakeClip()
{
    auto *base = reinterpret_cast<unsigned char *>(GetModuleHandleW(nullptr));
    auto *dos = reinterpret_cast<IMAGE_DOS_HEADER *>(base);
    auto *nt = reinterpret_cast<IMAGE_NT_HEADERS *>(base + dos->e_lfanew);
    const auto &table = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!s.clip || !table.VirtualAddress)
        return;
    for (auto *lib = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR *>(base + table.VirtualAddress); lib->Name; ++lib)
    {
        if (_stricmp(reinterpret_cast<char *>(base + lib->Name), "user32.dll") || !lib->OriginalFirstThunk || !lib->FirstThunk)
            continue;
        auto *name = reinterpret_cast<IMAGE_THUNK_DATA *>(base + lib->OriginalFirstThunk);
        auto *slot = reinterpret_cast<IMAGE_THUNK_DATA *>(base + lib->FirstThunk);
        for (; name->u1.AddressOfData; ++name, ++slot)
        {
            if (IMAGE_SNAP_BY_ORDINAL(name->u1.Ordinal) ||
                strcmp(reinterpret_cast<IMAGE_IMPORT_BY_NAME *>(base + name->u1.AddressOfData)->Name, "ClipCursor"))
                continue;
            const auto address = reinterpret_cast<uintptr_t>(&OnClip);
            if (slot->u1.Function != address)
                s.patch(reinterpret_cast<uintptr_t>(&slot->u1.Function), address);
            return;
        }
    }
}

struct Files final : Rml::FileInterface
{
    fs::path root;
    Rml::FileHandle Open(const Rml::String &path) override
    {
        FILE *f{};
        _wfopen_s(&f, (root / RmlWin32::ConvertToUTF16(path)).c_str(), L"rb");
        return reinterpret_cast<Rml::FileHandle>(f);
    }
    void Close(Rml::FileHandle f) override { fclose(reinterpret_cast<FILE *>(f)); }
    size_t Read(void *buf, size_t len, Rml::FileHandle f) override { return fread(buf, 1, len, reinterpret_cast<FILE *>(f)); }
    bool Seek(Rml::FileHandle f, long pos, int whence) override { return !fseek(reinterpret_cast<FILE *>(f), pos, whence); }
    size_t Tell(Rml::FileHandle f) override { return size_t(ftell(reinterpret_cast<FILE *>(f))); }
};
struct Platform final : SystemInterface_Win32
{
    bool LogMessage(Rml::Log::Type type, const string &text) override
    {
        if (type != Rml::Log::LT_INFO && type != Rml::Log::LT_DEBUG)
            s.log(text.c_str());
        return true;
    }
    void SetMouseCursor(const Rml::String &) override {}
};
void Check(bool ok, const char *why)
{
    if (!ok)
        throw runtime_error(why);
}
struct Pipeline
{
    ID3D11DeviceContext1 *ctx;
    ComPtr<ID3DDeviceContextState> previous;
    Pipeline(ID3D11DeviceContext1 *c, ID3DDeviceContextState *state) : ctx(c)
    {
        ctx->SwapDeviceContextState(state, &previous);
    }
    ~Pipeline()
    {
        ctx->ClearState();
        ctx->SwapDeviceContextState(previous.Get(), nullptr);
    }
};

struct Renderer
{
    Files files;
    Platform platform;
    Fonts fonts;
    ComPtr<ID3D11Device1> device;
    ComPtr<ID3D11DeviceContext1> context;
    ComPtr<ID3DDeviceContextState> pipeline;
    unique_ptr<Graphics> graphics;
    Rml::Context *hudContext{}, *panelContext{};
    Hud hud;
    Panel panel;
    bool panelShown{}, skipped{};
    int errors{};
    double firstError{};

    void Init()
    {
        wchar_t exe[32768]{};
        Check(GetModuleFileNameW(nullptr, exe, DWORD(size(exe))) != 0, "Missing application directory.");
        files.root = fs::path(exe).parent_path() / L"Data/F4SE/Plugins/IdleMarkerControl";
        Check(SUCCEEDED(s.swap->GetDevice(IID_PPV_ARGS(&device))), "D3D11.1 required.");
        device->GetImmediateContext1(&context);
        auto level = device->GetFeatureLevel();
        Check(SUCCEEDED(device->CreateDeviceContextState(0, &level, 1, D3D11_SDK_VERSION, __uuidof(ID3D11Device),
                                                         nullptr, &pipeline)),
              "Cannot isolate the game's render state.");
        Pipeline scoped(context.Get(), pipeline.Get());
        graphics = make_unique<Graphics>(device.Get());
        graphics->root = files.root;
        platform.SetWindow(s.window);
        Rml::SetSystemInterface(&platform);
        Rml::SetRenderInterface(graphics.get());
        Rml::SetFileInterface(&files);
        Check(Rml::Initialise(), "Cannot start RmlUi.");
        wchar_t windows[MAX_PATH]{};
        GetWindowsDirectoryW(windows, MAX_PATH);
        fonts.folder = fs::path(windows) / L"Fonts";
        fonts.log = [](const string &text) { s.log(text.c_str()); };
        Check(fonts.Load(), "No usable font in the Windows Fonts folder.");
        hudContext = Rml::CreateContext("IdleMarkerControl.Hud", {1280, 720});
        panelContext = Rml::CreateContext("IdleMarkerControl.Panel", {1280, 720});
        Check(hudContext && panelContext, "Cannot create the RmlUi contexts.");
        Check(hud.Load(*hudContext), "Missing or damaged ui/Hud.rml.");
        Check(panel.Load(*panelContext), "Missing or damaged ui/Settings.rml.");
        panel.send = [](Event event, const string &argument) { s.handler(event, argument); };
        s.health = Health::kReady;
        s.log("Interface ready.");
    }
    void Take(const Input &m, int w, int h)
    {
        const bool moves = m.msg != WM_MOUSEWHEEL && m.msg != WM_MOUSEHWHEEL;
        if (m.msg >= WM_MOUSEFIRST && m.msg <= WM_MOUSELAST && m.placed)
        {
            POINT at{GET_X_LPARAM(m.lp), GET_Y_LPARAM(m.lp)};
            RECT area{};
            if ((moves || ScreenToClient(s.window, &at)) && GetClientRect(s.window, &area) && area.right && area.bottom)
                panel.MouseMove(MulDiv(at.x, w, area.right), MulDiv(at.y, h, area.bottom), m.modifiers);
        }
        switch (m.msg)
        {
        case WM_LBUTTONDOWN:
        case WM_LBUTTONDBLCLK:
            return panel.MouseButton(0, true, m.modifiers);
        case WM_LBUTTONUP:
            return panel.MouseButton(0, false, m.modifiers);
        case WM_MOUSEWHEEL:
            return panel.MouseWheel(-float(GET_WHEEL_DELTA_WPARAM(m.wp)) / WHEEL_DELTA, m.modifiers);
        case WM_KEYDOWN:
        case WM_SYSKEYDOWN:
            return panel.KeyDown(int(m.wp), (m.lp & (1 << 24)) != 0, (m.lp & (1 << 30)) != 0, m.modifiers);
        case WM_KEYUP:
            return panel.KeyUp(int(m.wp), m.modifiers);
        }
    }
    void Skip(const char *why)
    {
        if (!exchange(skipped, true))
            s.log(why);
    }
    void Recover()
    {
        const double now = platform.GetElapsedTime();
        if (now - firstError > 60)
            errors = 0;
        if (!errors++)
            firstError = now;
        if (errors >= 3)
        {
            s.health = Health::kFailed;
            s.log("The interface failed three times in a minute. It stays off until the game restarts.");
        }
        s.handler(Event::kClose, "");
    }
    void Frame()
    {
        if (s.health == Health::kStarting)
            Init();
        if (!s.dirty && !panelShown && !hud.Visible())
            return;
        ComPtr<ID3D11Texture2D> back;
        if (FAILED(s.swap->GetBuffer(0, IID_PPV_ARGS(&back))))
            return Skip("Back buffer unavailable. Waiting for the next picture.");
        D3D11_TEXTURE2D_DESC desc{};
        back->GetDesc(&desc);
        if (!desc.Width || !desc.Height)
            return;
        Pipeline scoped(context.Get(), pipeline.Get());
        const Rml::Vector2i area{int(desc.Width), int(desc.Height)};
        for (auto *each : {hudContext, panelContext})
            if (each->GetDimensions() != area)
                each->SetDimensions(area);
        optional<Tag> tag;
        optional<Status> status;
        deque<Message> messages;
        {
            lock_guard lock(s.guard);
            tag.swap(s.tag);
            status.swap(s.status);
            messages.swap(s.messages);
            s.dirty = false;
        }
        if (tag)
        {
            fonts.Cover(tag->title);
            hud.Set(*tag);
        }
        if (status)
            hud.Set(*status);
        for (auto &message : messages)
        {
            if (auto *open = get_if<Open>(&message))
            {
                panel.Open(open->settings);
                panelShown = true;
            }
            else if (!panelShown)
                continue;
            else if (get_if<Close>(&message))
            {
                panel.Close();
                panelShown = false;
            }
            else if (auto *input = get_if<Input>(&message))
                Take(*input, area.x, area.y);
            else if (auto *settings = get_if<Settings>(&message))
                panel.Set(*settings);
            else if (auto *notice = get_if<Notice>(&message))
                panel.Show(*notice);
        }
        if (hud.Visible())
            hud.Update();
        if (panelShown)
            panel.Update();
        if (!hud.Visible() && !panelShown)
            return;
        ComPtr<ID3D11RenderTargetView> target;
        if (FAILED(device->CreateRenderTargetView(back.Get(), nullptr, &target)))
            return Skip("Cannot draw to the swap chain. Waiting for the next picture.");
        skipped = false;
        graphics->SetViewport(area.x, area.y);
        graphics->BeginFrame();
        if (hud.Visible())
            hudContext->Render();
        if (panelShown)
            panelContext->Render();
        graphics->EndFrame(target.Get());
    }
};
HRESULT STDMETHODCALLTYPE OnPresent(IDXGISwapChain *swap, UINT interval, UINT flags)
{
    const auto health = s.health.load();
    if (swap == s.swap && !(flags & DXGI_PRESENT_TEST) && (health == Health::kStarting || health == Health::kReady))
    {
        static auto *renderer = new Renderer;
        try
        {
            renderer->Frame();
        }
        catch (const exception &e)
        {
            s.log(e.what());
            if (health == Health::kStarting)
                s.health = Health::kFailed;
            else
                renderer->Recover();
        }
        catch (...)
        {
            s.log("The interface failed.");
            s.health = Health::kFailed;
        }
    }
    return s.original(swap, interval, flags);
}
}

Host *Host::Install(void *chain, Patch patch, Handler handler, Log log)
{
    static Host host;
    if (s.swap)
        return chain == s.swap ? &host : nullptr;
    auto *swap = static_cast<IDXGISwapChain *>(chain);
    DXGI_SWAP_CHAIN_DESC desc{};
    DWORD pid{};
    if (!swap || FAILED(swap->GetDesc(&desc)) || !desc.OutputWindow ||
        !GetWindowThreadProcessId(desc.OutputWindow, &pid) || pid != GetCurrentProcessId())
        return nullptr;
    s.log = log;
    s.patch = patch;
    s.handler = handler;
    s.window = desc.OutputWindow;
    s.wake = RegisterWindowMessageW(L"IdleMarkerControl.RmlUi.Pointer");
    if (!s.wake)
        return nullptr;
    if (auto *user = GetModuleHandleW(L"user32.dll"))
        s.clip = reinterpret_cast<Clip>(GetProcAddress(user, "ClipCursor"));
    s.previous = reinterpret_cast<WNDPROC>(GetWindowLongPtrW(s.window, GWLP_WNDPROC));
    if (!s.previous || !SetWindowLongPtrW(s.window, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(Window)))
        return nullptr;
    auto *slot = *reinterpret_cast<uintptr_t **>(swap) + 8;
    s.original = reinterpret_cast<Present>(*slot);
    s.swap = swap;
    if (!patch(reinterpret_cast<uintptr_t>(slot), reinterpret_cast<uintptr_t>(OnPresent)))
    {
        SetWindowLongPtrW(s.window, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(s.previous));
        s.swap = nullptr;
        return nullptr;
    }
    return &host;
}
void Host::Prepare()
{
    auto expected = Health::kIdle;
    s.health.compare_exchange_strong(expected, Health::kStarting);
}
Health Host::State() const
{
    return s.health;
}
void Host::Set(const Tag &tag)
{
    lock_guard lock(s.guard);
    s.tag = tag;
    s.dirty = true;
}
void Host::Set(const Status &status)
{
    lock_guard lock(s.guard);
    s.status = status;
    s.dirty = true;
}
void Host::OpenPanel(const Settings &settings)
{
    if (s.open.exchange(true))
        return;
    TakeClip();
    s.Post(Open{settings});
    PostMessageW(s.window, s.wake, 1, 0);
    HoldPointer();
}
void Host::ClosePanel()
{
    if (!s.open)
        return;
    for (int key = VK_BACK; key < 255; ++key)
        if ((key < VK_LSHIFT || key > VK_RMENU) && GetAsyncKeyState(key) & 0x8000)
        {
            s.raw.Hold(unsigned(key));
            s.typed.Hold(unsigned(key));
        }
    s.open = false;
    s.Post(Close{});
    PostMessageW(s.window, s.wake, 0, 0);
    if (s.clip && GetForegroundWindow() == s.window)
        s.clip(nullptr);
}
bool Host::PanelOpen() const
{
    return s.open;
}
void Host::Set(const Settings &settings)
{
    s.Post(settings);
}
void Host::Show(const Notice &notice)
{
    s.Post(notice);
}
void Host::HoldPointer()
{
    RECT whole{}, now{};
    if (s.open && s.clip && GetForegroundWindow() == s.window && ClientArea(whole) &&
        (!GetClipCursor(&now) || !EqualRect(&now, &whole)))
        s.clip(&whole);
}
}
