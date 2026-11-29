#include "csvparse.hpp"

namespace csvparse {
int csv::parseFile(const std::string& path) {
        headers.clear();
        data.clear();
        columns = 0;

        std::ifstream file(path);

        if (!file.is_open()) {
            return 1;
        }

        bool firstLine = true;

        while (std::getline(file, line)) {

            if (firstLine) {
                delimeter= detectDelimeter(line);
                firstLine = false;
            }

            std::stringstream ss(line);
            std::string cell;
            std::vector<std::string> row;

            while (std::getline(ss, cell, delimeter)) {
                row.push_back(cell);
            }

            if (headers.empty()) {
                headers = row;
                columns = row.size();
            }
            else {
                data.push_back(row);
            }
        }

        return 0;
    }
    int csv::printData() {

        if(data.size() == 0) {
            return 1;
        }

        for (const auto& row : data) {
            for (const auto& cell : row) {
                std::cout << cell << " ";
            }
        }

        return 0;
    }
    char csv::detectDelimeter(const std::string& line) {

        if(line.find(';') != std::string::npos) {
            return ';';
        }

        return ',';
    }
} // namespace csvparse