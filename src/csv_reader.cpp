//
// Created by rohit on 8/19/26.
//
#include "slipstream/csv_reader.h"

#include <stdexcept>

CSVReader::CSVReader(const std::string& filename): ifs_{filename} {
    if (!ifs_.is_open()) {
        throw std::runtime_error{"Could not open file"};
    }
}

bool CSVReader::next(std::string &line) {
    while (std::getline(ifs_, line)) {
        if (!foundHeader_) {
            if (line.starts_with("Timestamp")) {
                foundHeader_ = true;
            }
            continue;
        }
        return true;
    }
    return false;
}
