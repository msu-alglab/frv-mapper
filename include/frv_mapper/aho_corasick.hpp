#pragma once

#include <array>
#include <cstdint>
#include <functional>
#include <string_view>
#include <vector>

namespace frv_mapper {

struct Match {
    uint32_t patternId;
    uint64_t start;
    uint64_t end;
    bool reverse;
};

class AhoCorasick {
public:
    AhoCorasick();

    void addPattern(std::string_view pattern, uint32_t patternId, bool reverse);
    void build();
    void search(std::string_view sequence,
                const std::function<void(const Match&)>& onMatch) const;

private:
    static constexpr uint32_t kNoIndex = UINT32_MAX;
    static constexpr size_t kAlphabetSize = 16;

    struct Node {
        std::array<uint32_t, kAlphabetSize> next;
        uint32_t failure = 0;
        uint32_t outputLink = kNoIndex;
        uint32_t firstOutput = kNoIndex;

        Node();
    };

    struct Output {
        uint32_t patternId;
        uint32_t length;
        uint32_t next;
        bool reverse;
    };

    static int symbolIndex(char base);

    std::vector<Node> nodes_;
    std::vector<Output> outputs_;
    bool built_ = false;
};

}  // namespace frv_mapper
