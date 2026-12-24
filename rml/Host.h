#pragma once
#include <cstddef>
#include <cstdint>
#include <string>

namespace imc_ui
{
struct Tag
{
    bool visible{};
    bool enabled{true};
    float x{.5f}, y{.35f};
    std::string title, key;
    bool operator==(const Tag &) const = default;
};
struct Status
{
    bool visible{}, enabled{};
    bool right{true}, hold{};
    float x{}, y{}, scale{1};
    std::string key;
    bool operator==(const Status &) const = default;
};
struct Settings
{
    std::string version, toggleKey, interactKey;
    std::string settlement;
    bool inWorkshop{}, holograms{};
    std::size_t markers{}, markersEnabled{};
    float holdSeconds{1};
    bool settingsAnywhere{}, showOnStart{}, rememberState{}, showStatusHud{};
    float x{}, y{};
    bool right{};
    bool showDisabled{};
    float focusRadius{};
    unsigned uiScalePercent{100}, labelScalePercent{100};
    bool operator==(const Settings &) const = default;
};
struct Notice
{
    std::string target, level, text;
};
enum class Event
{
    kClose,
    kSet,
    kKey,
    kAction,
    kCapture
};
enum class Health
{
    kIdle,
    kStarting,
    kReady,
    kFailed
};

class Host
{
  public:
    using Patch = bool (*)(std::uintptr_t slot, std::uintptr_t replacement);
    using Log = void (*)(const char *);
    using Handler = void (*)(Event event, const std::string &argument);

    static Host *Install(void *chain, Patch patch, Handler handler, Log log);

    void Prepare();
    [[nodiscard]] Health State() const;

    void Set(const Tag &tag);
    void Set(const Status &status);

    void OpenPanel(const Settings &settings);
    void ClosePanel();
    [[nodiscard]] bool PanelOpen() const;
    void Set(const Settings &settings);
    void Show(const Notice &notice);

    void HoldPointer();
};
}
