#include "frv_mapper/aho_corasick.hpp"

#include <algorithm>
#include <cassert>
#include <tuple>
#include <vector>

namespace {

using Observed = std::tuple<uint32_t, uint64_t, uint64_t, bool>;

std::vector<Observed> search(frv_mapper::AhoCorasick& automaton,
                             const std::string& sequence) {
    std::vector<Observed> matches;
    automaton.search(sequence, [&matches](const frv_mapper::Match& match) {
        matches.emplace_back(match.patternId, match.start, match.end, match.reverse);
    });
    std::sort(matches.begin(), matches.end());
    return matches;
}

}  // namespace

int main() {
    frv_mapper::AhoCorasick automaton;
    automaton.addPattern("ACG", 0, false);
    automaton.addPattern("CG", 1, false);
    automaton.addPattern("CGT", 0, true);
    automaton.build();

    std::vector<Observed> overlapping{
        {0, 1, 4, false}, {1, 2, 4, false},
        {0, 4, 7, false}, {1, 5, 7, false}
    };
    std::sort(overlapping.begin(), overlapping.end());
    assert(search(automaton, "AACGACG") == overlapping);

    std::vector<Observed> reverseMatch{{0, 3, 6, true}, {1, 3, 5, false}};
    std::sort(reverseMatch.begin(), reverseMatch.end());
    assert(search(automaton, "TTTCGT") == reverseMatch);
    assert(search(automaton, "AC?G").empty());
    return 0;
}
