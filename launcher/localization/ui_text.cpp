#include "localization/ui_text.h"

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <unordered_map>

#include "game_profile.h"

namespace dcp {
namespace localization {

extern const char kPtBrUiTextTsv[];
extern const char kZhUiTextTsv[];

namespace {

// 0: English (the strings the launcher draws), 1: Portuguese (Brazil), 2: Simplified Chinese.
std::atomic<int> g_language{0};

bool DecodeUi(std::string_view escaped, std::string& out) {
    out.clear();
    out.reserve(escaped.size());
    for (size_t i = 0; i < escaped.size(); ++i) {
        if (escaped[i] != '\\') {
            out.push_back(escaped[i]);
            continue;
        }
        if (++i >= escaped.size()) {
            return false;
        }
        switch (escaped[i]) {
        case 'n': out.push_back('\n'); break;
        case 's': out.push_back(' '); break;
        case 't': out.push_back('\t'); break;
        case '\\': out.push_back('\\'); break;
        default: return false;
        }
    }
    return true;
}

} // namespace

void SetActiveLanguage(std::string_view key) {
    // The launcher ships in Simplified Chinese: only the game's own Portuguese (Brazil) choice keeps its table.
    g_language = key == kPortugueseBrazilKey ? 1 : 2;
}

bool PortugueseBrazilSelected() { return g_language == 1; }
bool SimplifiedChineseSelected() { return g_language == 2; }

UiTextTable ParseUiTextTable(std::string_view tsv) {
    UiTextTable table;
    size_t start = 0;
    uint32_t number = 0;
    while (start < tsv.size()) {
        size_t end = tsv.find('\n', start);
        if (end == std::string_view::npos) {
            end = tsv.size();
        }
        const std::string_view line = tsv.substr(start, end - start);
        start = end + 1;
        ++number;
        if (line.empty()) {
            continue;
        }
        const size_t tab = line.find('\t');
        UiTextRow row;
        if (tab == std::string_view::npos || line.find('\t', tab + 1) != std::string_view::npos ||
            !DecodeUi(line.substr(0, tab), row.english) || !DecodeUi(line.substr(tab + 1), row.text)) {
            table.errors.push_back("row " + std::to_string(number) + ": expected english and text columns");
            continue;
        }
        if (row.english.empty() || row.text.empty()) {
            table.errors.push_back("row " + std::to_string(number) + ": empty english or text");
            continue;
        }
        table.rows.push_back(std::move(row));
    }
    return table;
}

const UiTextTable& PortugueseBrazilUiText() {
    static const UiTextTable table = ParseUiTextTable(kPtBrUiTextTsv);
    return table;
}

const UiTextTable& SimplifiedChineseUiText() {
    static const UiTextTable table = ParseUiTextTable(kZhUiTextTsv);
    return table;
}

} // namespace localization

namespace {

struct ValueRow {
    std::string_view before, after;
    std::string_view text_before, text_after;
};

constexpr std::string_view kValueMark = "%s";

struct LanguageData {
    std::unordered_map<std::string_view, const std::string*> index;
    std::vector<ValueRow> values;
};

LanguageData BuildLanguageData(const localization::UiTextTable& table) {
    LanguageData data;
    for (const localization::UiTextRow& row : table.rows) {
        data.index.emplace(row.english, &row.text);
    }
    for (const localization::UiTextRow& row : table.rows) {
        const std::string_view english = row.english, text = row.text;
        const size_t at = english.find(kValueMark), text_at = text.find(kValueMark);
        if (at != std::string_view::npos && at == english.rfind(kValueMark) && text_at != std::string_view::npos &&
            text_at == text.rfind(kValueMark)) {
            data.values.push_back({english.substr(0, at), english.substr(at + kValueMark.size()),
                                   text.substr(0, text_at), text.substr(text_at + kValueMark.size())});
        }
    }
    // "Cannot write the update file %s." before "Cannot write %s.".
    std::stable_sort(data.values.begin(), data.values.end(), [](const ValueRow& a, const ValueRow& b) {
        return a.before.size() + a.after.size() > b.before.size() + b.after.size();
    });
    return data;
}

const LanguageData& PortugueseData() {
    static const LanguageData data = BuildLanguageData(localization::PortugueseBrazilUiText());
    return data;
}

const LanguageData& ChineseData() {
    static const LanguageData data = BuildLanguageData(localization::SimplifiedChineseUiText());
    return data;
}

// The tables of the active language; null in English.
const LanguageData* ActiveData() {
    if (localization::PortugueseBrazilSelected()) {
        return &PortugueseData();
    }
    if (localization::SimplifiedChineseSelected()) {
        return &ChineseData();
    }
    return nullptr;
}

} // namespace

const char* Tr(const char* english) {
    const LanguageData* data = english == nullptr ? nullptr : ActiveData();
    if (data == nullptr) {
        return english;
    }
    const auto found = data->index.find(english);
    return found == data->index.end() ? english : found->second->c_str();
}

std::string Tr(const std::string& english) {
    const LanguageData* data = ActiveData();
    if (data == nullptr) {
        return english;
    }
    const auto found = data->index.find(english);
    return found == data->index.end() ? english : *found->second;
}

std::string TrValue(const std::string& english) {
    const LanguageData* data = ActiveData();
    if (data == nullptr) {
        return english;
    }
    if (const auto found = data->index.find(english); found != data->index.end()) {
        return *found->second;
    }
    const std::string_view text = english;
    for (const ValueRow& row : data->values) {
        if (text.size() > row.before.size() + row.after.size() && text.starts_with(row.before) &&
            text.ends_with(row.after)) {
            const std::string_view value = text.substr(row.before.size(), text.size() - row.before.size() - row.after.size());
            return std::string(row.text_before).append(value).append(row.text_after);
        }
    }
    return english;
}

} // namespace dcp
