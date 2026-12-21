#include "frv_mapper/aho_corasick.hpp"
#include "frv_mapper/fasta_reader.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace {

char complement(char base) {
    switch (base) {
        case 'A': return 'T';
        case 'C': return 'G';
        case 'G': return 'C';
        case 'T': return 'A';
        case 'U': return 'A';
        case 'R': return 'Y';
        case 'Y': return 'R';
        case 'S': return 'S';
        case 'W': return 'W';
        case 'K': return 'M';
        case 'M': return 'K';
        case 'B': return 'V';
        case 'D': return 'H';
        case 'H': return 'D';
        case 'V': return 'B';
        case 'N': return 'N';
        default:
            throw std::invalid_argument("Unsupported nucleotide in pattern");
    }
}

std::string reverseComplement(const std::string& sequence) {
    std::string result;
    result.reserve(sequence.size());
    for (auto it = sequence.rbegin(); it != sequence.rend(); ++it) {
        result.push_back(complement(*it));
    }
    return result;
}

std::string bedIdentifier(std::string_view fastaName) {
    constexpr std::string_view prefix = "FR";
    constexpr std::string_view separator = "_var";
    if (fastaName.substr(0, prefix.size()) != prefix) {
        throw std::runtime_error("Unexpected FRV FASTA identifier: " +
                                 std::string(fastaName));
    }

    fastaName.remove_prefix(prefix.size());
    const size_t separatorPosition = fastaName.find(separator);
    if (separatorPosition == std::string_view::npos || separatorPosition == 0 ||
        separatorPosition + separator.size() == fastaName.size()) {
        throw std::runtime_error("Unexpected FRV FASTA identifier: " +
                                 std::string(fastaName));
    }

    const std::string_view frId = fastaName.substr(0, separatorPosition);
    const std::string_view variantId =
        fastaName.substr(separatorPosition + separator.size());
    const auto isDigits = [](std::string_view value) {
        return std::all_of(value.begin(), value.end(), [](unsigned char ch) {
            return std::isdigit(ch) != 0;
        });
    };
    if (!isDigits(frId) || !isDigits(variantId)) {
        throw std::runtime_error("Unexpected FRV FASTA identifier: FR" +
                                 std::string(fastaName));
    }
    return std::string(frId) + ":" + std::string(variantId);
}

}  // namespace

int main(int argc, char* argv[]) {
    try {
        if (argc != 4) {
            std::cerr << "Usage: frv-mapper <frv.fasta> <reference.fasta> <output.bed>\n";
            return 1;
        }

        frv_mapper::AhoCorasick automaton;
        frv_mapper::FastaReader patternReader(argv[1]);
        std::vector<std::string> patternNames;
        frv_mapper::FastaRecord pattern;
        while (patternReader.next(pattern)) {
            if (pattern.sequence.empty()) {
                throw std::runtime_error("Empty FRV sequence: " + pattern.name);
            }
            if (patternNames.size() >= std::numeric_limits<uint32_t>::max()) {
                throw std::length_error("Too many FRV records for 32-bit pattern IDs");
            }
            const uint32_t patternId = static_cast<uint32_t>(patternNames.size());
            patternNames.push_back(bedIdentifier(pattern.name));
            automaton.addPattern(pattern.sequence, patternId, false);
            const std::string reverse = reverseComplement(pattern.sequence);
            if (reverse != pattern.sequence) {
                automaton.addPattern(reverse, patternId, true);
            }
        }
        if (patternNames.empty()) {
            throw std::runtime_error("FRV FASTA contains no sequences");
        }
        automaton.build();

        frv_mapper::FastaReader referenceReader(argv[2]);
        std::ofstream output(argv[3]);
        if (!output.is_open()) {
            throw std::runtime_error("Unable to open BED output: " + std::string(argv[3]));
        }

        frv_mapper::FastaRecord reference;
        uint64_t recordCount = 0;
        while (referenceReader.next(reference)) {
            if (reference.sequence.empty()) {
                continue;
            }
            automaton.search(reference.sequence, [&](const frv_mapper::Match& match) {
                output << reference.name << '\t' << match.start << '\t' << match.end << '\t'
                       << patternNames.at(match.patternId) << '\n';
            });
            ++recordCount;
            if (!output) {
                throw std::runtime_error("Error while writing BED output");
            }
        }
        if (recordCount == 0) {
            throw std::runtime_error("Reference FASTA contains no nonempty sequences");
        }
        output.flush();
        if (!output) {
            throw std::runtime_error("Error while writing BED output");
        }
        output.close();
        if (output.fail()) {
            throw std::runtime_error("Error while closing BED output");
        }
        std::cerr << "Mapped " << patternNames.size() << " FRVs across " << recordCount
                  << " reference records\n";
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
