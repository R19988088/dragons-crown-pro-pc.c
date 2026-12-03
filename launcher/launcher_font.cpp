#include "launcher_font.h"

#include <cstdlib>
#include <string>
#include <vector>

#include <imgui.h>

#include "localization/ui_text.h"

namespace dcp {
namespace {

// Every glyph the Chinese table draws, plus the common Chinese set for text the launcher shows at runtime (paths,
// player names) and the Latin range Segoe UI used to cover.
const ImWchar* LauncherGlyphRanges() {
    static ImVector<ImWchar> ranges;
    if (ranges.empty()) {
        ImFontGlyphRangesBuilder builder;
        builder.AddRanges(ImGui::GetIO().Fonts->GetGlyphRangesDefault());
        builder.AddRanges(ImGui::GetIO().Fonts->GetGlyphRangesChineseSimplifiedCommon());
        for (const localization::UiTextRow& row : localization::SimplifiedChineseUiText().rows) {
            builder.AddText(row.text.c_str());
        }
        builder.BuildRanges(&ranges);
    }
    return ranges.Data;
}

ImFont* LoadFont(const std::string& path, float size, const ImWchar* ranges) {
    ImFontConfig config;
    config.GlyphRanges = ranges;
    config.OversampleH = 1;
    config.OversampleV = 1;
    config.PixelSnapH = true;
    return ImGui::GetIO().Fonts->AddFontFromFileTTF(path.c_str(), size, &config);
}

ImFont* LoadFirstFont(const std::vector<std::string>& paths, float size, const ImWchar* ranges) {
    for (const std::string& path : paths) {
        if (ImFont* font = LoadFont(path, size, ranges)) {
            return font;
        }
    }
    return nullptr;
}

} // namespace

trg::Fonts LoadLauncherFonts(float size) {
    trg::Fonts fonts;
    fonts.size = size;
    const char* windir = std::getenv("WINDIR");
    const std::string dir = std::string(windir ? windir : "C:\\Windows") + "\\Fonts\\";
    const ImWchar* ranges = LauncherGlyphRanges();

    // Microsoft YaHei ships with every Chinese Windows; SimHei and SimSun are the fallbacks, and Segoe UI keeps the
    // launcher usable (Latin only) where no Chinese font exists.
    const std::vector<std::string> regular = {dir + "msyh.ttc", dir + "simhei.ttf", dir + "simsun.ttc",
                                              dir + "segoeui.ttf"};
    const std::vector<std::string> bold = {dir + "msyhbd.ttc", dir + "simhei.ttf", dir + "segoeuib.ttf"};
    fonts.regular = LoadFirstFont(regular, size, ranges);
    fonts.semibold = LoadFirstFont(bold, size, ranges);
    fonts.bold = LoadFirstFont(bold, size, ranges);

    if (!fonts.regular) fonts.regular = ImGui::GetIO().Fonts->AddFontDefault();
    if (!fonts.bold) fonts.bold = fonts.regular;
    if (!fonts.semibold) fonts.semibold = fonts.bold;
    ImGui::GetIO().FontDefault = fonts.regular;
    return fonts;
}

} // namespace dcp
