#pragma once

#include <fstream>
#include <string>

namespace frv_mapper {

struct FastaRecord {
    std::string name;
    std::string sequence;
};

class FastaReader {
public:
    explicit FastaReader(const std::string& path);
    bool next(FastaRecord& record);

private:
    std::string parseName(const std::string& line) const;

    std::ifstream input_;
    std::string path_;
    std::string pendingName_;
    size_t lineNumber_ = 0;
    bool hasPendingName_ = false;
};

}  // namespace frv_mapper
