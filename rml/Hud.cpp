#include "Hud.h"
#include <algorithm>
#include <cmath>
#include <format>

namespace imc_ui
{
namespace
{
void Text(Rml::ElementDocument *doc, const char *id, const std::string &text)
{
    doc->GetElementById(id)->SetInnerRML(Rml::StringUtilities::EncodeRml(text));
}
Rml::Property Length(float value, Rml::Unit unit = Rml::Unit::PX)
{
    return {value, unit};
}
}

bool Hud::Load(Rml::Context &owner)
{
    context = &owner;
    document = owner.LoadDocument("ui/Hud.rml");
    if (!document)
        return false;
    for (auto *id : {"name", "meta", "status-state", "status-hint", "status-key", "status-verb", "status-hold"})
        if (!document->GetElementById(id))
            return false;
    tagBox = document->GetElementById("tag");
    statusBox = document->GetElementById("status");
    if (!tagBox || !statusBox)
        return false;
    document->Show(Rml::ModalFlag::None, Rml::FocusFlag::None);
    return true;
}
void Hud::Set(const Tag &next)
{
    if (next == tag)
        return;
    if (next.visible)
    {
        if (next.title != tag.title)
            Text(document, "name", next.title.empty() ? "Idle" : next.title);
        if (next.enabled != tag.enabled || next.key != tag.key || !tag.visible)
            Text(document, "meta", std::format("{}  ·  {} toggle", next.enabled ? "ON" : "OFF", next.key.empty() ? "E" : next.key));
        tagBox->SetClass("off", !next.enabled);
    }
    if (next.visible != tag.visible)
        tagBox->SetProperty(Rml::PropertyId::Display, next.visible ? Rml::Style::Display::Block : Rml::Style::Display::None);
    const auto title = next.visible ? next.title : tag.title;
    tag = next;
    tag.title = title;
}
void Hud::Set(const Status &next)
{
    if (next == status)
        return;
    status = next;
    statusBox->SetProperty(Rml::PropertyId::Display, next.visible ? Rml::Style::Display::Block : Rml::Style::Display::None);
    if (!next.visible)
        return;
    const bool hold = next.hold && !next.key.empty();
    statusBox->SetClass("off", !next.enabled);
    statusBox->SetClass("right", next.right);
    Text(document, "status-state", next.enabled ? "Holograms shown" : "Holograms hidden");
    Text(document, "status-verb", next.enabled ? "Hide" : "Show");
    Text(document, "status-key", next.key);
    document->GetElementById("status-hint")
        ->SetProperty(Rml::PropertyId::Display, next.key.empty() ? Rml::Style::Display::None : Rml::Style::Display::Inline);
    Text(document, "status-hold", hold ? "Hold [" + next.key + "] for settings" : "");
    document->GetElementById("status-hold")
        ->SetProperty(Rml::PropertyId::Display, hold ? Rml::Style::Display::Block : Rml::Style::Display::None);
    const float scale = next.scale > 0 ? next.scale : 1;
    context->SetDensityIndependentPixelRatio(scale);
    statusBox->SetProperty(Rml::PropertyId::LetterSpacing, Length(std::round(.6f * scale)));
    document->GetElementById("status-hold")->SetProperty(Rml::PropertyId::LetterSpacing, Length(std::round(.475f * scale)));
    if (next.right)
    {
        statusBox->SetProperty(Rml::PropertyId::Left, Rml::Style::Left::Auto);
        statusBox->SetProperty(Rml::PropertyId::Right, Length((1 - next.x) * 100, Rml::Unit::PERCENT));
    }
    else
    {
        statusBox->SetProperty(Rml::PropertyId::Right, Rml::Style::Right::Auto);
        statusBox->SetProperty(Rml::PropertyId::Left, Length(next.x * 100, Rml::Unit::PERCENT));
    }
    statusBox->SetProperty(Rml::PropertyId::Top, Length(next.y * 100, Rml::Unit::PERCENT));
}
void Hud::Place()
{
    const auto size = tagBox->GetBox().GetSize(Rml::BoxArea::Border);
    const auto area = Rml::Vector2f(context->GetDimensions());
    auto inside = [](float at, float length, float room) { return std::round(std::clamp(at, 16.f, std::max(16.f, room - length - 16))); };
    const float left = inside(tag.x * area.x - size.x * .5f, size.x, area.x);
    const float top = inside((1 - tag.y) * area.y - size.y * 1.2f, size.y, area.y);
    tagBox->SetProperty(Rml::PropertyId::Left, Length(left));
    tagBox->SetProperty(Rml::PropertyId::Top, Length(top));
}
void Hud::Update()
{
    context->Update();
    if (!tag.visible)
        return;
    Place();
    context->Update();
}
}
