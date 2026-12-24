#include "practice.hpp"

#include "dict.hpp"
#include "fav.hpp"
#include "gloss.hpp"
#include "listen.hpp"
#include "review.hpp"
#include "speechmatch.hpp"

#include <algorithm>
#include <chrono>
#include <cctype>
#include <string>
#include <utility>
#include <vector>

namespace practice {
namespace {

using Clock = std::chrono::steady_clock;
enum class Stage { Question, Starting, Listening, Finishing, Revealed, Graded };

std::wstring g_directory;
Mode g_mode = Mode::Off;
Stage g_stage = Stage::Question;
std::string g_answer;
std::string g_prompt;
std::string g_heard;
std::string g_previous;
bool g_locked = false;
bool g_lastCorrect = false;
review::Attempt g_attempt;
std::vector<std::string> g_queue;
size_t g_index = 0;
size_t g_hintTurn = 0;
size_t g_seekTurn = 0;
Clock::time_point g_lastSeen;
std::vector<std::string> g_lexicon;

std::string Lower(std::string text) {
    for (char& c : text) {
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32);
    }
    return text;
}

std::string Normalize(const std::string& text) {
    std::string out;
    bool space = false;
    for (unsigned char c : text) {
        if (std::isalnum(c) || c == '\'') {
            out.push_back(static_cast<char>(std::tolower(c)));
            space = false;
        } else if (!out.empty() && !space) {
            out.push_back(' ');
            space = true;
        }
    }
    if (!out.empty() && out.back() == ' ') out.pop_back();
    return out;
}

std::vector<std::string> Words(const std::string& title) {
    std::vector<std::string> words;
    std::string word;
    auto flush = [&]() {
        if (!word.empty()) words.push_back(word);
        word.clear();
    };
    for (unsigned char c : title) {
        if (std::isalpha(c) || c == '\'') word.push_back(static_cast<char>(c));
        else flush();
    }
    flush();
    return words;
}

void ResetQuestion() {
    speech::Cancel();
    g_stage = Stage::Question;
    g_answer.clear();
    g_prompt.clear();
    g_heard.clear();
    g_locked = false;
    g_attempt = {};
}

std::vector<Favorite> Targets() {
    std::vector<std::string> keys;
    if (g_mode == Mode::Recall) {
        const auto parts = Words(Lower(g_answer));
        std::string phrase;
        for (const auto& part : parts) {
            if (!phrase.empty()) phrase += ' ';
            phrase += part;
        }
        if (phrase.empty()) phrase = Lower(g_answer);
        keys.push_back(phrase);
    } else {
        keys.push_back(Lower(g_answer));
    }
    std::sort(keys.begin(), keys.end());
    keys.erase(std::unique(keys.begin(), keys.end()), keys.end());
    std::vector<Favorite> targets;
    for (const auto& key : keys) {
        const auto entry = dict::Lookup(key);
        targets.push_back({key, entry.level, entry.pos, entry.phonetic, entry.chinese, g_answer});
    }
    return targets;
}

std::string PromptFor(const std::string& word) {
    std::string chinese;
    std::string phonetic;
    std::string context;
    for (const Favorite& item : fav::All()) {
        if (item.word != word) continue;
        chinese = item.chinese;
        phonetic = item.phonetic;
        context = item.object;
        break;
    }
    const auto entry = dict::Lookup(word);
    if (chinese.empty()) chinese = entry.chinese;
    if (phonetic.empty()) phonetic = entry.phonetic;
    // A saved name often *is* the answer. Only use it if it leaves real context.
    const std::string key = Normalize(word);
    context = Normalize(context);
    if (context == key || key.empty()) context.clear();
    else {
        size_t pos = 0;
        while ((pos = context.find(key, pos)) != std::string::npos) {
            context.replace(pos, key.size(), "___");
            pos += 3;
        }
    }
    if (!key.empty() && Normalize(chinese).find(key) != std::string::npos) chinese.clear();
    const std::string hints[] = {chinese, context, phonetic};
    const size_t turn = g_hintTurn++;
    for (size_t i = 0; i < 3; ++i) {
        const auto& hint = hints[(turn + i) % 3];
        if (!hint.empty()) return hint;
    }
    return "拼写提示：" + std::string(word.size(), '_');
}

void ShowCard(bool speak = false, const std::string& notice = {}) {
    std::string body = g_prompt;
    if (!notice.empty()) body += "\n" + notice;
    if (g_mode == Mode::Seek) {
        if (g_stage == Stage::Graded) {
            body += g_lastCorrect ? "\n\n✓ 找对了！" : "\n\n✗ 不是这个，已收藏。";
            body += "\nE / Back / → 下一题";
        } else body += "\n\nE / Back / → 确认　Delete / ↓ 跳过";
    } else if (g_stage == Stage::Question) {
        body += "\n\n按住空格 / RB 说话\nE / Back / → 看答案";
    } else if (g_stage == Stage::Starting) {
        body += "\n\n正在准备麦克风，请保持按住…\n";
        body += speech::Engine();
    } else if (g_stage == Stage::Listening) {
        body += "\n\n正在听… 说完松开\n";
        body += speech::Engine();
    } else if (g_stage == Stage::Finishing) {
        body += "\n\n正在识别…\n";
        body += speech::Engine();
    } else {
        body += "\n\n" + g_answer;
        const auto entry = dict::Lookup(g_answer);
        if (!entry.phonetic.empty() && entry.phonetic != g_prompt) body += "\n" + entry.phonetic;
        if (!entry.chinese.empty() && entry.chinese != g_prompt) body += "\n" + entry.chinese;
        if (!g_heard.empty()) body += "\n听到：" + g_heard;
        if (g_stage == Stage::Graded) {
            body += g_lastCorrect ? "\n✓ 正确" : "\n✗ 不正确，明天再练";
            if (!g_attempt.counted) body += "（未到期或无需计分）";
            body += "\nE / Back 下一题";
        }
        body += "\nF6 / → 对　Delete / ↓ 错";
    }
    body += "\nF5 / ← 退出";
    gloss::ShowNote(g_answer, body, speak);
}

void BeginReviewWord() {
    ResetQuestion();
    if (g_index >= g_queue.size()) {
        g_mode = Mode::Off;
        gloss::Hold(false);
        gloss::ShowNote("复习", "今天到期的词已经复习完。", false);
        return;
    }
    g_answer = g_queue[g_index];
    g_prompt = PromptFor(g_answer);
    ShowCard();
}

void Grade(bool correct) {
    if (g_answer.empty()) return;
    if (!review::Grade(g_attempt, Targets(), correct)) {
        if (g_mode != Mode::Seek && g_stage != Stage::Graded) g_stage = Stage::Revealed;
        ShowCard(false, "未保存，请检查收藏和复习文件后重试。");
        return;
    }
    const bool cue = g_mode == Mode::Seek || g_mode == Mode::Recall;
    const bool speak = !cue && g_stage == Stage::Finishing;
    g_stage = Stage::Graded;
    g_lastCorrect = correct;
    ShowCard(speak);
    if (cue) gloss::Cue(correct, g_answer);
}

bool TitleHasWord(const std::string& title, const std::string& word) {
    const std::string want = Normalize(word);
    if (want.empty()) return false;
    if (Normalize(title) == want) return true;
    for (const std::string& part : Words(title)) {
        if (Normalize(part) == want) return true;
    }
    return false;
}

void NextObject() {
    g_previous = g_answer;
    ResetQuestion();
    if (Recall()) gloss::ShowNote("", "请对准下一个物品。\nE / Back / → 重练当前物品\nF5 / ← 退出", false);
}

}  // namespace

bool Load(const std::wstring& directory) {
    g_directory = directory;
    speech::Load(directory);
    return review::Load(directory);
}

bool Reload() {
    const Mode mode = g_mode;
    Stop();
    if (!review::Load(g_directory)) return false;
    if (mode != Mode::Off) Toggle(mode);
    return true;
}

void Toggle(Mode mode) {
    const bool closing = g_mode == mode;
    Stop();
    if (closing || mode == Mode::Off) return;
    gloss::Hide();
    gloss::Hold(true);
    g_mode = mode;
    if (mode == Mode::Recall || mode == Mode::Review) speech::Warmup();
    if (mode == Mode::Review) {
        g_queue = review::DueWords(review::Today());
        if (g_queue.empty()) {
            Stop();
            gloss::ShowNote("复习", "今天没有到期的词。", false);
        } else BeginReviewWord();
    } else if (Recall()) {
        gloss::ShowNote("", "对准物品，回想英文。\nF5 / ← 退出", false);
    }
    // Seek waits for the freshly filtered candidates from this frame.
}

void Handle(Action action, const std::string& focus) {
    if (!Busy()) return;
    if (Seeking()) {
        if (action == Action::Wrong || (action == Action::Confirm && g_stage == Stage::Graded)) {
            NextObject();
        } else if (action == Action::Confirm && !g_answer.empty()) {
            if (focus.empty()) ShowCard(false, "请先对准一个物品。");
            else Grade(TitleHasWord(focus, g_answer));
        }
        return;
    }
    if (Recall() && g_answer.empty() && !focus.empty() &&
        (action == Action::Confirm || action == Action::Talk)) {
        g_previous.clear();
        Focus(focus);
    }
    if (g_answer.empty()) return;
    if (action == Action::Talk && g_stage == Stage::Question) {
        g_locked = true;
        if (!speech::Begin()) {
            ShowCard(false, "无法启动语音识别。");
            return;
        }
        g_stage = Stage::Starting;
        ShowCard();
    } else if (action == Action::Release && (g_stage == Stage::Starting || g_stage == Stage::Listening)) {
        speech::Finish();
        g_stage = Stage::Finishing;
        ShowCard();
    } else if (action == Action::Confirm) {
        if (g_stage == Stage::Graded) {
            if (Recall()) {
                NextObject();
            } else {
                ++g_index;
                BeginReviewWord();
            }
        } else {
            speech::Cancel();
            g_locked = true;
            g_stage = Stage::Revealed;
            ShowCard(true);
        }
    } else if ((action == Action::Correct || action == Action::Wrong) &&
               (g_stage == Stage::Revealed || g_stage == Stage::Graded)) {
        const bool correct = action == Action::Correct;
        if (g_stage != Stage::Graded || correct != g_lastCorrect) Grade(correct);
    }
}

void Tick() {
    if (g_stage == Stage::Starting && speech::Ready()) {
        g_stage = Stage::Listening;
        ShowCard();
    }
    if (g_stage != Stage::Finishing && g_stage != Stage::Starting && g_stage != Stage::Listening) return;
    speech::Result result;
    if (!speech::Take(result)) return;
    if (Normalize(result.text).empty()) {
        g_stage = Stage::Question;
        ShowCard(false, result.error.empty() ? "没有听清，请重试。" : result.error);
        return;
    }
    g_heard = result.text;
    const std::string snapped = speechmatch::Snap(g_heard, g_lexicon);
    if (!snapped.empty() && speechmatch::Relax(snapped) != speechmatch::Relax(g_heard))
        g_heard += " → " + snapped;
    g_stage = Stage::Finishing;
    Grade(speechmatch::Accept(result.text, g_answer, g_lexicon));
}

bool Recall() { return g_mode == Mode::Recall; }

bool Seeking() { return g_mode == Mode::Seek; }

void SetLexicon(const std::vector<std::string>& titles) { g_lexicon = titles; }

void Nearby(const std::vector<std::string>& titles) {
    if (!Seeking() || g_stage == Stage::Graded) return;
    const auto now = Clock::now();
    if (!g_answer.empty()) {
        for (const auto& title : titles) {
            if (!TitleHasWord(title, g_answer)) continue;
            g_lastSeen = now;
            return;
        }
        // Allow time to pan the camera before replacing an unreachable question.
        if (now - g_lastSeen < std::chrono::seconds(5)) return;
        NextObject();
    }
    std::vector<std::string> choices;
    for (const auto& title : titles) {
        for (const auto& word : Words(title)) {
            const auto key = Lower(word);
            if (key.size() < 2 || key == "unknown" || key == "object" || key == "item" ||
                key == "the" || key == "of" || key == "and" || key == "in" || key == "with" ||
                key == "on" || key == "an" || key == "to" || key == "for") continue;
            if (std::find(choices.begin(), choices.end(), key) == choices.end()) choices.push_back(key);
        }
    }
    if (choices.empty()) {
        if (g_prompt.empty()) {
            g_prompt = "附近没有可用物品，请转动镜头或走近一些。";
            gloss::ShowNote("", g_prompt + "\nF5 / ← 退出", false);
        }
        return;
    }
    if (choices.size() > 1)
        choices.erase(std::remove(choices.begin(), choices.end(), g_previous), choices.end());
    g_answer = choices[g_seekTurn++ % choices.size()];
    g_lastSeen = now;
    g_prompt = "找到对应的物品：\n" + g_answer;
    ShowCard();
}

bool Busy() { return g_mode != Mode::Off; }

bool RightConfirms() {
    if (g_mode == Mode::Off) return false;
    if (g_mode == Mode::Seek) return true;
    return g_stage == Stage::Question || g_stage == Stage::Starting || g_stage == Stage::Listening ||
           g_stage == Stage::Finishing;
}

std::string Status() {
    if (g_mode == Mode::Recall) return "recall";
    if (g_mode == Mode::Review) return "review";
    if (g_mode == Mode::Seek) return "seek";
    return {};
}

void Stop() {
    const bool was = g_mode != Mode::Off;
    ResetQuestion();
    g_mode = Mode::Off;
    g_previous.clear();
    g_queue.clear();
    g_index = 0;
    if (was) {
        gloss::Hold(false);
        gloss::Hide();
    }
}

void Focus(const std::string& title) {
    if (!Recall() || g_locked || title == g_answer || (!g_previous.empty() && title == g_previous)) return;
    ResetQuestion();
    g_previous.clear();
    g_answer = title;
    if (title.empty()) {
        gloss::ShowNote("", "请对准一个物品。\nF5 / ← 退出", false);
        return;
    }
    g_prompt = "看这个物品，回想英文。";
    ShowCard();
}

}  // namespace practice

