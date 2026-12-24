#pragma once

#include <string>
#include <vector>

namespace speechmatch {

// Lowercase words, with punctuation removed.
std::string Normalize(const std::string& text);
// Articles, spelled letters, and simple plurals folded together.
std::string Relax(const std::string& text);
bool Equivalent(const std::string& heard, const std::string& target);
// Pick one catalog name for the heard text. Returns empty if nothing is unique.
std::string Snap(const std::string& heard, const std::vector<std::string>& lexicon);
// True when the heard text matches the target after relaxing and catalog snap.
bool Accept(const std::string& heard, const std::string& target,
            const std::vector<std::string>& lexicon);

}  // namespace speechmatch
