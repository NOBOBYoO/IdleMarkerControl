#pragma once
#include "Host.h"
#include <RmlUi/Core.h>

namespace imc_ui
{
class Hud
{
  public:
    bool Load(Rml::Context &context);
    void Set(const Tag &next);
    void Set(const Status &next);
    [[nodiscard]] bool Visible() const { return tag.visible || status.visible; }
    void Update();

  private:
    void Place();

    Rml::Context *context{};
    Rml::ElementDocument *document{};
    Rml::Element *tagBox{}, *statusBox{};
    Tag tag;
    Status status;
};
}
