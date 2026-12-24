#include "Panel.h"
#include <RmlUi/Core/Elements/ElementFormControlInput.h>
#include <RmlUi_Platform_Win32.h>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <format>
#include <sstream>

namespace imc_ui
{
namespace
{
constexpr double kSliderDelay = .12, kResetWindow = 3;
constexpr float kLowest = .95f;

float Value(Rml::Element &slider)
{
    return std::strtof(rmlui_static_cast<Rml::ElementFormControlInput *>(&slider)->GetValue().c_str(), nullptr);
}
std::string Number(Rml::Element &slider)
{
    const auto format = slider.GetAttribute<Rml::String>("format", "");
    const float value = Value(slider);
    if (format == "percent")
        return std::to_string(std::clamp(int(std::lround(value / 5)) * 5, 75, 200));
    return std::format("{:.{}f}", value, format == "seconds" ? 1 : 0);
}
std::string Reading(Rml::Element &slider)
{
    const auto format = slider.GetAttribute<Rml::String>("format", "");
    if (format == "reach")
        return std::format("{:.1f} m / {:.0f} ft", Value(slider) * .0142875f, Value(slider) * 3 / 64);
    return Number(slider) + (format == "percent" ? "%" : " s");
}
Rml::Element *Owner(Rml::Element *element, const char *attribute)
{
    while (element && !element->HasAttribute(attribute))
        element = element->GetParentNode();
    return element;
}
bool IsSlider(const Rml::Element &element)
{
    return element.GetTagName() == "input";
}
std::string Box(const std::string &look, const std::string &rml)
{
    return "<div class=\"" + look + "\">" + rml + "</div>";
}
std::string File(const std::string &path)
{
    std::string text;
    if (!Rml::GetFileInterface()->LoadFile(path, text))
        text.clear();
    std::erase(text, '\r');
    return text;
}
std::string Inline(const std::string &text)
{
    std::string rml = Rml::StringUtilities::EncodeRml(text);
    for (auto [mark, open, close] : {std::tuple{"**", "<strong>", "</strong>"}, {"`", "<span class=\"code\">", "</span>"}})
        for (std::size_t from = 0, to; (from = rml.find(mark, from)) != rml.npos; from = to)
        {
            const auto length = std::string_view(mark).size();
            to = rml.find(mark, from + length);
            if (to == rml.npos)
                break;
            const auto styled = open + rml.substr(from + length, to - from - length) + close;
            rml.replace(from, to + length - from, styled);
            to = from + styled.size();
        }
    return rml;
}
std::string Changelog(const std::string &text)
{
    std::istringstream lines(text);
    std::string rml;
    for (std::string line; std::getline(lines, line);)
    {
        const auto indent = line.find_first_not_of(" \t");
        if (indent == line.npos || line.starts_with("# "))
            continue;
        if (line.starts_with("## "))
        {
            auto name = line.substr(3), date = std::string();
            if (const auto dash = name.find(" - "); dash != name.npos)
            {
                date = name.substr(dash + 3);
                name.erase(dash);
            }
            std::erase_if(name, [](char c) { return c == '[' || c == ']'; });
            rml += Box(rml.empty() ? "release first" : "release", "<span>" + Inline(name) + "</span><span class=\"date\">" + Inline(date) + "</span>");
        }
        else if (line.starts_with("### "))
        {
            const auto letter = std::find_if(line.begin(), line.end(), [](unsigned char c) { return c < 128 && std::isalpha(c); });
            rml += "<h3>" + Inline(std::string(letter, line.end())) + "</h3>";
        }
        else if (line.compare(indent, 2, "- ") == 0)
            rml += Box(indent ? "note nested" : "note", "<div class=\"bullet\"/>" + Inline(line.substr(indent + 2)));
        else
            rml += "<p>" + Inline(line) + "</p>";
    }
    return rml;
}
}

double Panel::Now() const
{
    return Rml::GetSystemInterface()->GetElapsedTime();
}
bool Panel::Load(Rml::Context &owner)
{
    context = &owner;
    document = owner.LoadDocument("ui/Settings.rml");
    if (!document)
        return false;
    for (auto *id : {"panel", "page", "ver", "place", "summary", "hero", "barOn", "barOff", "countOn", "countOff", "tip", "interact",
                     "holoText", "holoKey", "btnHolo", "keyToggle", "noticeToggle", "noticeMain", "labelCard", "screen", "mark",
                     "title", "aboutVersion", "about", "changelog", "btnReset"})
        if (!document->GetElementById(id))
            return false;
    document->AddEventListener(Rml::EventId::Click, this);
    document->AddEventListener(Rml::EventId::Change, this);
    document->AddEventListener(Rml::EventId::Mousedown, this, true);
    document->AddEventListener(Rml::EventId::Keydown, this, true);
    return true;
}
void Panel::Open(const Settings &settings)
{
    capture = picking = false;
    held = nullptr;
    delayed.clear();
    document->GetElementById("keyToggle")->SetClass("listening", false);
    ShowPage("settings");
    document->Show(Rml::ModalFlag::None, Rml::FocusFlag::Document);
    Set(settings);
    Notify("noticeToggle", "", "");
    Notify("noticeMain", "", "");
    Disarm();
}
void Panel::Close()
{
    capture = picking = false;
    held = nullptr;
    delayed.clear();
    context->ProcessMouseLeave();
    document->Hide();
}
void Panel::Set(const Settings &settings)
{
    const auto mine = state;
    state = settings;
    if (picking || delayed.contains("fStatusHudX"))
    {
        state.x = mine.x;
        state.y = mine.y;
        state.right = mine.right;
    }
    Render();
}
void Panel::Show(const Notice &notice)
{
    Notify(notice.target == "toggle" ? "noticeToggle" : "noticeMain", notice.level, notice.text);
}
void Panel::Text(const char *id, const std::string &text)
{
    auto *element = document->GetElementById(id);
    if (const auto rml = Rml::StringUtilities::EncodeRml(text); element->GetInnerRML() != rml)
        element->SetInnerRML(rml);
}
void Panel::ShowPage(const std::string &name)
{
    StopCapture();
    Disarm();
    page = name;
    for (auto *each : {"about", "changelog"})
        document->GetElementById("panel")->SetClass(each, page == each);
    Text("title", page == "changelog" ? "Changelog" : "Idle Marker Control");
    if (page == "changelog" && !document->GetElementById("changelog")->HasChildNodes())
    {
        const auto rml = Changelog(File("ui/Changelog.md"));
        document->GetElementById("changelog")->SetInnerRML(rml.empty() ? "<p>The changelog is missing. Reinstalling the mod brings it back.</p>" : rml);
    }
    document->GetElementById("page")->SetScrollTop(0);
}
void Panel::ToggleLicense(Rml::Element &license)
{
    const auto name = license.GetAttribute<Rml::String>("license", "");
    auto *body = license.QuerySelector(".license-text");
    if (!body->HasChildNodes())
    {
        auto text = File("licenses/" + name + ".txt");
        if (name == "freetype")
            text = File("licenses/NOTICE.txt") + "\n" + text;
        body->SetInnerRML(text.empty() ? "The license file is missing. Reinstalling the mod brings it back." : Rml::StringUtilities::EncodeRml(text));
    }
    license.SetClass("open", !license.IsClassSet("open"));
}
void Panel::Notify(const char *id, const std::string &level, const std::string &text)
{
    Text(id, text);
    auto *element = document->GetElementById(id);
    for (auto *name : {"ok", "warn", "error"})
        element->SetClass(name, level == name);
}
void Panel::Render()
{
    Text("ver", "Idle Marker Control v" + state.version);
    Text("aboutVersion", "Version " + state.version);
    Text("holoText", state.holograms ? "Hide holograms" : "Show holograms");
    Text("holoKey", state.toggleKey);
    Text("interact", state.interactKey);

    const bool here = state.inWorkshop, counted = here && state.holograms && state.markers;
    Text("place", !here ? "Not in workshop mode" : state.settlement.empty() ? "This settlement" : state.settlement);
    Text("summary", !here              ? "Open workshop mode in a settlement to see its idle markers."
                    : !state.holograms ? "The holograms are hidden. Show them to see and change the idle markers here."
                    : !state.markers   ? "No idle markers here."
                                       : std::format("{} idle marker{}", state.markers, state.markers == 1 ? "" : "s"));
    document->GetElementById("hero")->SetClass("counted", counted);
    document->GetElementById("tip")->SetProperty(Rml::PropertyId::Display, counted ? Rml::Style::Display::Block : Rml::Style::Display::None);
    const auto off = state.markers - state.markersEnabled;
    Text("countOn", std::format("{} on", state.markersEnabled));
    Text("countOff", state.showDisabled ? std::format("{} off", off) : "Markers that are off are not shown");
    for (auto [id, count] : {std::pair{"barOn", state.markersEnabled}, {"barOff", off}})
    {
        auto *bar = document->GetElementById(id);
        bar->SetProperty(Rml::PropertyId::FlexGrow, Rml::Property(float(count), Rml::Unit::NUMBER));
        bar->SetProperty(Rml::PropertyId::Display, count ? Rml::Style::Display::Block : Rml::Style::Display::None);
    }
    if (!capture)
        Text("keyToggle", state.toggleKey);

    const std::string mode = state.rememberState ? "last" : state.showOnStart ? "shown" : "hidden";
    Rml::ElementList modes;
    document->QuerySelectorAll(modes, "[mode]");
    for (auto *each : modes)
        each->SetClass("on", each->GetAttribute<Rml::String>("mode", "") == mode);
    document->GetElementById("labelCard")->SetClass("hidden", !state.showStatusHud);
    PlaceMark();

    const std::map<std::string_view, float> values{
        {"bSettingsAnywhere", state.settingsAnywhere},
        {"ShowDisabled", state.showDisabled},
        {"bShowStatusHud", state.showStatusHud},
        {"FocusRadius", state.focusRadius},
        {"fSettingsHoldSeconds", state.holdSeconds},
        {"UiScalePercent", float(state.uiScalePercent)},
        {"StatusHudScalePercent", float(state.labelScalePercent)},
    };
    Rml::ElementList controls;
    document->QuerySelectorAll(controls, "[key]");
    rendering = true;
    for (auto *control : controls)
    {
        const auto key = control->GetAttribute<Rml::String>("key", "");
        const auto value = values.find(key);
        if (value == values.end())
            continue;
        if (!IsSlider(*control))
        {
            control->SetClass("on", value->second != 0);
            continue;
        }
        if (control == held || delayed.contains(key))
            continue;
        rmlui_static_cast<Rml::ElementFormControlInput *>(control)->SetValue(std::format("{}", value->second));
        ShowNumber(*control);
        if (key == "UiScalePercent")
            context->SetDensityIndependentPixelRatio(std::clamp(state.uiScalePercent, 75u, 200u) / 100.f);
    }
    rendering = false;
}
void Panel::ShowNumber(Rml::Element &slider)
{
    Text(("num" + slider.GetAttribute<Rml::String>("key", "")).c_str(), Reading(slider));
}
void Panel::PlaceMark()
{
    auto *mark = document->GetElementById("mark");
    const auto side = state.right ? Rml::PropertyId::Right : Rml::PropertyId::Left;
    mark->SetProperty(state.right ? Rml::PropertyId::Left : Rml::PropertyId::Right, Rml::Property(Rml::Style::Left::Auto));
    mark->SetProperty(side, Rml::Property((state.right ? 1 - state.x : state.x) * 100, Rml::Unit::PERCENT));
    mark->SetProperty(Rml::PropertyId::Top, Rml::Property(state.y / kLowest * 100, Rml::Unit::PERCENT));
}
void Panel::Pick(Rml::Vector2f middle)
{
    const auto area = document->GetElementById("screen")->GetBox().GetSize();
    const auto size = document->GetElementById("mark")->GetBox().GetSize(Rml::BoxArea::Border);
    if (area.x <= size.x || area.y <= size.y)
        return;
    state.right = middle.x >= area.x / 2;
    const float width = size.x / area.x, x = middle.x / area.x;
    state.x = state.right ? std::clamp(x + width / 2, width, 1.f) : std::clamp(x - width / 2, 0.f, 1 - width);
    state.y = std::clamp((middle.y - size.y / 2) / (area.y - size.y), 0.f, 1.f) * kLowest;
    PlaceMark();
    Setting("bStatusHudRightAlign", state.right ? "1" : "0", false);
    Setting("fStatusHudX", std::format("{:.3f}", state.x), false);
    Setting("fStatusHudY", std::format("{:.3f}", state.y), false);
}
void Panel::Setting(const std::string &key, const std::string &value, bool now)
{
    if (now)
    {
        delayed.erase(key);
        send(Event::kSet, key + "=" + value);
    }
    else
        delayed[key] = {value, Now() + kSliderDelay};
}
void Panel::Release()
{
    if (std::exchange(picking, false))
    {
        document->GetElementById("screen")->SetClass("held", false);
        for (auto &[key, setting] : std::exchange(delayed, {}))
            send(Event::kSet, key + "=" + setting.value);
    }
    if (auto *slider = std::exchange(held, nullptr))
    {
        if (const auto value = Number(*slider); value != heldValue)
            Setting(slider->GetAttribute<Rml::String>("key", ""), value, true);
        slider->Blur();
    }
}
void Panel::StartCapture()
{
    StopCapture();
    capture = true;
    Text("keyToggle", "Press a key…");
    document->GetElementById("keyToggle")->SetClass("listening", true);
    Notify("noticeToggle", "", "Press the new key (Esc cancels).");
    send(Event::kCapture, "1");
}
void Panel::StopCapture()
{
    if (!capture)
        return;
    capture = false;
    document->GetElementById("keyToggle")->SetClass("listening", false);
    send(Event::kCapture, "0");
    Render();
}
void Panel::Disarm()
{
    armed = false;
    Text("btnReset", "Reset to defaults");
}
void Panel::ProcessEvent(Rml::Event &event)
{
    auto *target = event.GetTargetElement();
    switch (event.GetId())
    {
    case Rml::EventId::Mousedown:
        if (event.GetParameter("button", -1) != 0)
            break;
        if (auto *control = Owner(target, "key"); control && IsSlider(*control))
        {
            held = control;
            heldValue = Number(*control);
        }
        else if (target->GetId() == "screen")
        {
            picking = true;
            target->SetClass("held", true);
            Pick(Rml::Vector2f(event.GetParameter("mouse_x", 0.f), event.GetParameter("mouse_y", 0.f)) -
                 target->GetAbsoluteOffset(Rml::BoxArea::Content));
        }
        break;
    case Rml::EventId::Keydown:
        if (target->GetId() == "screen")
        {
            using namespace Rml::Input;
            const int key = event.GetParameter("key_identifier", 0);
            const Rml::Vector2f step(float((key == KI_RIGHT) - (key == KI_LEFT)), float((key == KI_DOWN) - (key == KI_UP)));
            if (step == Rml::Vector2f(0, 0))
                break;
            const auto area = target->GetBox().GetSize();
            const auto size = document->GetElementById("mark")->GetBox().GetSize(Rml::BoxArea::Border);
            Pick(Rml::Vector2f(state.x * area.x + (state.right ? -.5f : .5f) * size.x,
                               state.y / kLowest * (area.y - size.y) + size.y / 2) + step * 2);
            event.StopPropagation();
        }
        break;
    case Rml::EventId::Change:
        if (rendering || !target->HasAttribute("key"))
            break;
        ShowNumber(*target);
        Setting(target->GetAttribute<Rml::String>("key", ""), Number(*target), target != held);
        break;
    case Rml::EventId::Click:
        if (auto *control = Owner(target, "key"); control && !IsSlider(*control))
        {
            const bool on = !control->IsClassSet("on");
            control->SetClass("on", on);
            Setting(control->GetAttribute<Rml::String>("key", ""), on ? "1" : "0", true);
        }
        else if (auto *choice = Owner(target, "mode"))
        {
            const auto mode = choice->GetAttribute<Rml::String>("mode", "");
            state.rememberState = mode == "last";
            if (!state.rememberState)
                Setting("bShowOnStart", mode == "shown" ? "1" : "0", true);
            Setting("bRememberHologramState", state.rememberState ? "1" : "0", true);
            state.showOnStart = state.rememberState ? state.showOnStart : mode == "shown";
            Render();
        }
        else if (auto *button = Owner(target, "action"))
        {
            const auto action = button->GetAttribute<Rml::String>("action", "");
            if (action == "close")
                send(Event::kClose, "");
            else if (action == "holograms" || action == "labelspot")
                send(Event::kAction, action);
            else if (action.starts_with("page:"))
                ShowPage(action.substr(5) == page ? "settings" : action.substr(5));
            else if (action == "license")
                ToggleLicense(*Owner(button, "license"));
            else if (action == "capture")
            {
                button->Blur();
                StartCapture();
            }
            else if (action == "reset")
            {
                if (armed)
                {
                    Disarm();
                    send(Event::kAction, action);
                }
                else
                {
                    armed = true;
                    disarmAt = Now() + kResetWindow;
                    Text("btnReset", "Click again to reset");
                }
            }
        }
        break;
    default:
        break;
    }
}
void Panel::KeyDown(int key, bool extended, bool repeated, int modifiers)
{
    if (capture)
    {
        if (repeated)
            return;
        if (key == VK_ESCAPE)
        {
            StopCapture();
            Notify("noticeToggle", "", "Cancelled.");
            return;
        }
        if (key == VK_SHIFT || key == VK_CONTROL || key == VK_MENU || key == VK_LWIN || key == VK_RWIN)
        {
            Notify("noticeToggle", "error",
                   "Shift/Ctrl/Alt/Win can't be used (vanilla workshop uses them). Press another key.");
            return;
        }
        StopCapture();
        Notify("noticeToggle", "", "Checking…");
        send(Event::kKey, std::format("toggle:{}{}", key, key == VK_RETURN && extended ? ":1" : ""));
        return;
    }
    if (key == VK_ESCAPE)
    {
        if (page != "settings")
            ShowPage("settings");
        else
            send(Event::kClose, "");
        return;
    }
    context->ProcessKeyDown(RmlWin32::ConvertKey(key), modifiers);
}
void Panel::KeyUp(int key, int modifiers)
{
    if (!capture)
        context->ProcessKeyUp(RmlWin32::ConvertKey(key), modifiers);
}
void Panel::MouseMove(int x, int y, int modifiers)
{
    context->ProcessMouseMove(x, y, modifiers);
    if (picking)
        Pick(Rml::Vector2f(float(x), float(y)) - document->GetElementById("screen")->GetAbsoluteOffset(Rml::BoxArea::Content));
}
void Panel::MouseButton(int button, bool down, int modifiers)
{
    if (down)
        context->ProcessMouseButtonDown(button, modifiers);
    else
        context->ProcessMouseButtonUp(button, modifiers);
    if (!down && button == 0)
        Release();
}
void Panel::MouseWheel(float steps, int modifiers)
{
    context->ProcessMouseWheel(Rml::Vector2f(0, steps), modifiers);
}
void Panel::Update()
{
    const double now = Now();
    for (auto it = delayed.begin(); it != delayed.end();)
        if (now >= it->second.due)
        {
            const auto setting = it->first + "=" + it->second.value;
            it = delayed.erase(it);
            send(Event::kSet, setting);
        }
        else
            ++it;
    if (armed && now >= disarmAt)
        Disarm();
    if (const auto area = context->GetDimensions(); area != shape)
    {
        shape = area;
        const float ratio = std::clamp(float(area.x) / float(std::max(area.y, 1)), 1.2f, 3.6f);
        const float width = std::min(240.f, 128 * ratio);
        auto *screen = document->GetElementById("screen");
        screen->SetProperty(Rml::PropertyId::Width, Rml::Property(width, Rml::Unit::DP));
        screen->SetProperty(Rml::PropertyId::Height, Rml::Property(width / ratio, Rml::Unit::DP));
    }
    context->Update();
}
}
