#include "frv_mapper/aho_corasick.hpp"

#include <cctype>
#include <queue>
#include <stdexcept>

namespace frv_mapper {

AhoCorasick::Node::Node() {
    next.fill(kNoIndex);
}

AhoCorasick::AhoCorasick() {
    nodes_.emplace_back();
}

int AhoCorasick::symbolIndex(char base) {
    switch (static_cast<char>(std::toupper(static_cast<unsigned char>(base)))) {
        case 'A': return 0;
        case 'C': return 1;
        case 'G': return 2;
        case 'T': return 3;
        case 'U': return 4;
        case 'R': return 5;
        case 'Y': return 6;
        case 'S': return 7;
        case 'W': return 8;
        case 'K': return 9;
        case 'M': return 10;
        case 'B': return 11;
        case 'D': return 12;
        case 'H': return 13;
        case 'V': return 14;
        case 'N': return 15;
        default: return -1;
    }
}

void AhoCorasick::addPattern(std::string_view pattern, uint32_t patternId, bool reverse) {
    if (built_) {
        throw std::logic_error("Cannot add patterns after building the automaton");
    }
    if (pattern.empty() || pattern.size() > UINT32_MAX) {
        throw std::invalid_argument("Pattern must have a nonzero length less than 2^32");
    }

    uint32_t state = 0;
    for (char base : pattern) {
        const int symbol = symbolIndex(base);
        if (symbol < 0) {
            throw std::invalid_argument("Unsupported nucleotide in pattern");
        }
        uint32_t child = nodes_[state].next[static_cast<size_t>(symbol)];
        if (child == kNoIndex) {
            if (nodes_.size() >= kNoIndex) {
                throw std::length_error("Automaton exceeds the 32-bit state limit");
            }
            child = static_cast<uint32_t>(nodes_.size());
            nodes_[state].next[static_cast<size_t>(symbol)] = child;
            nodes_.emplace_back();
        }
        state = child;
    }

    if (outputs_.size() >= kNoIndex) {
        throw std::length_error("Automaton exceeds the 32-bit output limit");
    }
    const uint32_t outputIndex = static_cast<uint32_t>(outputs_.size());
    outputs_.push_back({patternId, static_cast<uint32_t>(pattern.size()),
                        nodes_[state].firstOutput, reverse});
    nodes_[state].firstOutput = outputIndex;
}

void AhoCorasick::build() {
    if (built_) {
        throw std::logic_error("Automaton has already been built");
    }
    std::queue<uint32_t> pending;
    for (size_t symbol = 0; symbol < kAlphabetSize; ++symbol) {
        uint32_t child = nodes_[0].next[symbol];
        if (child == kNoIndex) {
            nodes_[0].next[symbol] = 0;
        } else {
            nodes_[child].failure = 0;
            pending.push(child);
        }
    }

    while (!pending.empty()) {
        const uint32_t state = pending.front();
        pending.pop();
        const uint32_t failure = nodes_[state].failure;
        for (size_t symbol = 0; symbol < kAlphabetSize; ++symbol) {
            uint32_t child = nodes_[state].next[symbol];
            if (child == kNoIndex) {
                nodes_[state].next[symbol] = nodes_[failure].next[symbol];
                continue;
            }

            nodes_[child].failure = nodes_[failure].next[symbol];
            const uint32_t failureState = nodes_[child].failure;
            nodes_[child].outputLink =
                nodes_[failureState].firstOutput != kNoIndex
                    ? failureState
                    : nodes_[failureState].outputLink;
            pending.push(child);
        }
    }
    built_ = true;
}

void AhoCorasick::search(std::string_view sequence,
                         const std::function<void(const Match&)>& onMatch) const {
    if (!built_) {
        throw std::logic_error("Build the automaton before searching");
    }
    uint32_t state = 0;
    for (size_t position = 0; position < sequence.size(); ++position) {
        const int symbol = symbolIndex(sequence[position]);
        if (symbol < 0) {
            state = 0;
            continue;
        }
        state = nodes_[state].next[static_cast<size_t>(symbol)];
        uint32_t outputState = nodes_[state].firstOutput != kNoIndex
                                   ? state
                                   : nodes_[state].outputLink;
        while (outputState != kNoIndex) {
            for (uint32_t output = nodes_[outputState].firstOutput;
                 output != kNoIndex; output = outputs_[output].next) {
                const Output& match = outputs_[output];
                const uint64_t end = static_cast<uint64_t>(position) + 1;
                onMatch({match.patternId, end - match.length, end, match.reverse});
            }
            outputState = nodes_[outputState].outputLink;
        }
    }
}

}  // namespace frv_mapper
