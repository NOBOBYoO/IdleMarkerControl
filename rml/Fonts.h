#pragma once
#include <RmlUi/Core.h>
#include <array>
#include <filesystem>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace imc_ui
{
class Fonts
{
  public:
    std::filesystem::path folder;
    std::function<void(const std::string &)> log;

    bool Load()
    {
        using Rml::Style::FontStyle, Rml::Style::FontWeight;
        struct Family
        {
            const char *regular, *semibold, *bold;
        };
        constexpr std::array<Family, 5> families{{
            {"segoeui.ttf", "seguisb.ttf", "segoeuib.ttf"},
            {"tahoma.ttf", "tahomabd.ttf", "tahomabd.ttf"},
            {"arial.ttf", "arialbd.ttf", "arialbd.ttf"},
            {"verdana.ttf", "verdanab.ttf", "verdanab.ttf"},
            {"consola.ttf", "consolab.ttf", "consolab.ttf"},
        }};
        bool ready = false;
        for (auto &family : families)
        {
            if (!Has(family.regular))
                continue;
            auto add = [&](const char *file, int weight) {
                return Rml::LoadFontFace(Path(Has(file) ? file : family.regular), "Segoe UI", FontStyle::Normal,
                                         FontWeight(weight));
            };
            ready = add(family.regular, 400);
            if (!ready)
                continue;
            add(family.semibold, 600);
            add(family.bold, 700);
            if (&family != &families[0])
                log(std::string("Segoe UI is not installed. Using ") + family.regular + ".");
            break;
        }
        if (!Has("seguisym.ttf") || !Rml::LoadFontFace(Path("seguisym.ttf"), true))
            log("Segoe UI Symbol is not installed. Some symbols may be missing.");
        return ready;
    }
    void Cover(std::string_view text)
    {
        if (pending.empty())
            return;
        bool found[4]{};
        for (std::size_t i = 0; i + 2 < text.size(); ++i)
        {
            const auto lead = static_cast<unsigned char>(text[i]);
            if (lead < 0xe0 || lead > 0xef)
                continue;
            const unsigned c = (lead & 15) << 12 | (static_cast<unsigned char>(text[i + 1]) & 63) << 6 |
                               (static_cast<unsigned char>(text[i + 2]) & 63);
            if ((c >= 0x3040 && c <= 0x30ff) || (c >= 0x31f0 && c <= 0x31ff) || (c >= 0xff66 && c <= 0xff9f))
                found[0] = true;
            else if ((c >= 0x1100 && c <= 0x11ff) || (c >= 0x3130 && c <= 0x318f) || (c >= 0xac00 && c <= 0xd7af))
                found[1] = true;
            else if ((c >= 0x3000 && c <= 0x303f) || (c >= 0x3400 && c <= 0x9fff) || (c >= 0xf900 && c <= 0xfaff) ||
                     (c >= 0xff00 && c <= 0xffef))
                found[2] = true;
            else if (c >= 0x0e00 && c <= 0x0e7f)
                found[3] = true;
        }
        std::erase_if(pending, [&](const Script &script) {
            if (!found[script.id])
                return false;
            for (auto *file : script.files)
                if (Has(file) && Rml::LoadFontFace(Path(file), true))
                {
                    log(std::string("Loaded ") + file + " for " + script.name + " text.");
                    return true;
                }
            log(std::string("No installed font covers ") + script.name + " text.");
            return true;
        });
    }

  private:
    struct Script
    {
        int id;
        const char *name;
        std::vector<const char *> files;
    };
    std::vector<Script> pending{
        {0, "Japanese", {"YuGothM.ttc", "meiryo.ttc", "msgothic.ttc"}},
        {1, "Korean", {"malgun.ttf", "gulim.ttc"}},
        {2, "Chinese", {"msyh.ttc", "msyh.ttf", "msjh.ttc", "simsun.ttc", "msgothic.ttc"}},
        {3, "Thai", {"LeelawUI.ttf", "tahoma.ttf"}},
    };
    bool Has(const char *file) const
    {
        std::error_code ec;
        return std::filesystem::is_regular_file(folder / file, ec);
    }
    std::string Path(const char *file) const
    {
        auto text = (folder / file).generic_u8string();
        return {text.begin(), text.end()};
    }
};
}
