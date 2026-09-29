//
// Created by rohit on 8/19/26.
//used to read the csv file

#pragma once
#include <string>
#include <fstream>

class CSVReader {
    public:
        explicit CSVReader(const std::string& filename);
        bool next(std::string &line);
    private:
        std::ifstream ifs_;
        bool foundHeader_{false};
};
