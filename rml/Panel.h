#pragma once
#include "Host.h"
#include <RmlUi/Core.h>
#include <functional>
#include <map>
#include <string>

namespace imc_ui
{
class Panel final : Rml::EventListener
{
  public:
    std::function<void(Event, const std::string &)> send;

    bool Load(Rml::Context &context);
    void Open(const Settings &settings);
    void Close();
    void Set(const Settings &settings);
    void Show(const Notice &notice);

    void KeyDown(int virtualKey, bool extended, bool repeated, int modifiers);
    void KeyUp(int virtualKey, int modifiers);
    void MouseMove(int x, int y, int modifiers);
    void MouseButton(int button, bool down, int modifiers);
    void MouseWheel(float steps, int modifiers);
    void Update();

  private:
    struct Delayed
    {
        std::string value;
        double due{};
    };
    void ProcessEvent(Rml::Event &event) override;
    void Render();
    void ShowPage(const std::string &name);
    void ToggleLicense(Rml::Element &license);
    void Text(const char *id, const std::string &text);
    void Notify(const char *id, const std::string &level, const std::string &text);
    void ShowNumber(Rml::Element &slider);
    void Pick(Rml::Vector2f middle);
    void PlaceMark();
    void Setting(const std::string &key, const std::string &value, bool now);
    void Release();
    void StartCapture();
    void StopCapture();
    void Disarm();
    [[nodiscard]] double Now() const;

    Rml::Context *context{};
    Rml::ElementDocument *document{};
    std::string page;
    Settings state;
    std::map<std::string, Delayed> delayed;
    Rml::Element *held{};
    std::string heldValue;
    Rml::Vector2i shape{};
    bool picking{};
    bool rendering{};
    bool capture{}, armed{};
    double disarmAt{};
};
}
