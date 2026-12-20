#include "review.hpp"

#include "csv.hpp"
#include "log.hpp"

#include <algorithm>
#include <charconv>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <string>
#include <unordered_map>
#include <vector>

namespace review {
namespace {

using Items = std::unordered_map<std::string, Item>;
Items g_items;
std::filesystem::path g_path;

std::string Lower(std::string text) {
    for (char& c : text) {
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32);
    }
    return text;
}

int Pack(const std::tm& day) {
    return (day.tm_year + 1900) * 10000 + (day.tm_mon + 1) * 100 + day.tm_mday;
}

int AddDays(int packed, int days) {
    // Normalize calendar days at local noon, including DST and month boundaries.
    std::tm day{};
    day.tm_year = packed / 10000 - 1900;
    day.tm_mon = (packed / 100) % 100 - 1;
    day.tm_mday = packed % 100 + days;
    day.tm_hour = 12;
    day.tm_isdst = -1;
    std::mktime(&day);
    return Pack(day);
}

bool Number(const std::string& field, int& value) {
    const char* end = field.data() + field.size();
    const auto parsed = std::from_chars(field.data(), end, value);
    return parsed.ec == std::errc{} && parsed.ptr == end;
}

bool Save(const Items& items) {
    if (g_path.empty()) return false;
    const bool ok = csv::Replace(g_path, [&](std::ostream& out) {
        out << "word,streak,due,last,mastered\n";
        std::vector<std::string> words;
        words.reserve(items.size());
        for (const auto& entry : items) words.push_back(entry.first);
        std::sort(words.begin(), words.end());
        for (const auto& word : words) {
            const Item& item = items.at(word);
            out << csv::Quote(word) << ',' << item.streak << ',' << item.due << ',' << item.last << ','
                << (item.mastered ? 1 : 0) << '\n';
        }
    });
    if (!ok) modlog::Write("could not write ObjectLabel.review.csv");
    return ok;
}

Item Fresh(const std::string& word, int today, bool dueToday) {
    Item item;
    item.word = word;
    item.due = dueToday ? today : AddDays(today, 1);
    return item;
}

}  // namespace

int Today() {
    const auto now = std::time(nullptr);
    std::tm day{};
#ifdef _WIN32
    localtime_s(&day, &now);
#else
    localtime_r(&now, &day);
#endif
    return Pack(day);
}

bool Load(const std::wstring& directory) {
    g_path.clear();
    Items loaded;
    const auto path = std::filesystem::path(directory) / L"ObjectLabel.review.csv";
    std::error_code ec;
    const bool legacy = !std::filesystem::exists(path, ec);
    if (ec) return false;
    std::ifstream in(path);
    if (!legacy && !in) return false;
    std::string line;
    while (std::getline(in, line)) {
        if (line.rfind("\xEF\xBB\xBF", 0) == 0) line.erase(0, 3);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line == "word,streak,due,last,mastered") continue;
        const auto fields = csv::Row(line);
        Item item;
        int mastered = 0;
        if (fields.size() != 5 || fields[0].empty() || !Number(fields[1], item.streak) ||
            !Number(fields[2], item.due) || !Number(fields[3], item.last) || !Number(fields[4], mastered) ||
            item.streak < 0 || item.streak > 3 || item.due < 0 || item.last < 0 ||
            (mastered != 0 && mastered != 1)) {
            modlog::Write("invalid ObjectLabel.review.csv; keeping previous progress");
            return false;
        }
        item.word = Lower(fields[0]);
        item.mastered = mastered != 0;
        loaded[item.word] = item;
    }
    if (in.bad()) return false;
    in.close();
    g_path = path;
    const int today = Today();
    bool changed = false;
    for (const Favorite& favorite : fav::All()) {
        if (loaded.count(favorite.word)) continue;
        loaded[favorite.word] = Fresh(favorite.word, today, legacy);
        changed = true;
    }
    g_items.swap(loaded);
    return !changed || Save(g_items);
}

bool RememberNew(const std::string& word) {
    const std::string key = Lower(word);
    if (key.empty()) return false;
    g_items[key] = Fresh(key, Today(), false);
    return Save(g_items);
}

std::vector<std::string> DueWords(int today) {
    std::vector<Item> due;
    for (const Favorite& favorite : fav::All()) {
        const auto it = g_items.find(favorite.word);
        if (it == g_items.end() || it->second.mastered || it->second.due > today) continue;
        due.push_back(it->second);
    }
    std::sort(due.begin(), due.end(), [](const Item& a, const Item& b) {
        if (a.due != b.due) return a.due < b.due;
        return a.word < b.word;
    });
    std::vector<std::string> words;
    for (const Item& item : due) words.push_back(item.word);
    return words;
}

bool Grade(Attempt& attempt, const std::vector<Favorite>& targets, bool correct) {
    if (!attempt.day) {
        attempt.day = Today();
        for (auto target : targets) {
            target.word = Lower(target.word);
            if (!fav::Has(target.word)) {
                attempt.missing.push_back(std::move(target));
                continue;
            }
            const auto it = g_items.find(target.word);
            attempt.before.push_back(it == g_items.end() ? Fresh(target.word, attempt.day, false) : it->second);
        }
    }
    Items next = g_items;
    bool counted = false;
    for (Item item : attempt.before) {
        if (!correct) {
            item = Fresh(item.word, attempt.day, false);
            item.last = attempt.day;
            counted = true;
        } else if (!item.mastered && item.last < attempt.day && item.due <= attempt.day) {
            item.last = attempt.day;
            item.mastered = ++item.streak >= 3;
            if (!item.mastered) item.due = AddDays(attempt.day, item.streak == 1 ? 2 : 4);
            counted = true;
        }
        next[item.word] = item;
    }
    std::vector<Favorite> add;
    std::vector<std::string> remove;
    for (const auto& target : attempt.missing) {
        if (!correct) {
            add.push_back(target);
            next[target.word] = Fresh(target.word, attempt.day, false);
            counted = true;
        } else if (fav::Has(target.word)) {
            // Only undo words this attempt added; never remove an existing favorite.
            remove.push_back(target.word);
            next.erase(target.word);
        }
    }
    if (!attempt.before.empty() || !add.empty() || !remove.empty()) {
        if (!Save(next)) return false;
        if (!fav::Change(add, remove)) {
            Save(g_items);
            return false;
        }
        g_items.swap(next);
    }
    attempt.counted = counted;
    return true;
}

}  // namespace review
