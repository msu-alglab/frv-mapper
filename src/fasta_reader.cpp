#include "frv_mapper/fasta_reader.hpp"

#include <cctype>
#include <sstream>
#include <stdexcept>

namespace frv_mapper {

FastaReader::FastaReader(const std::string& path) : input_(path), path_(path) {
    if (!input_.is_open()) {
        throw std::runtime_error("Unable to open FASTA file: " + path_);
    }
}

std::string FastaReader::parseName(const std::string& line) const {
    std::istringstream header(line.substr(1));
    std::string name;
    if (!(header >> name)) {
        throw std::runtime_error("Empty FASTA header in " + path_ + " at line " +
                                 std::to_string(lineNumber_));
    }
    return name;
}

bool FastaReader::next(FastaRecord& record) {
    record = {};
    std::string line;
    if (!hasPendingName_) {
        while (std::getline(input_, line)) {
            ++lineNumber_;
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }
            if (line.empty()) {
                continue;
            }
            if (line.front() != '>') {
                throw std::runtime_error("Sequence data before FASTA header in " + path_ +
                                         " at line " + std::to_string(lineNumber_));
            }
            pendingName_ = parseName(line);
            hasPendingName_ = true;
            break;
        }
        if (!hasPendingName_) {
            if (input_.bad()) {
                throw std::runtime_error("Error while reading FASTA file: " + path_);
            }
            return false;
        }
    }

    record.name = std::move(pendingName_);
    hasPendingName_ = false;
    while (std::getline(input_, line)) {
        ++lineNumber_;
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (!line.empty() && line.front() == '>') {
            pendingName_ = parseName(line);
            hasPendingName_ = true;
            return true;
        }
        for (unsigned char base : line) {
            if (!std::isspace(base)) {
                record.sequence.push_back(static_cast<char>(std::toupper(base)));
            }
        }
    }
    if (input_.bad()) {
        throw std::runtime_error("Error while reading FASTA file: " + path_);
    }
    return true;
}

}  // namespace frv_mapper
