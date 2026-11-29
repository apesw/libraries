#ifndef CSVPARSE_HPP
#define CSVPARSE_HPP

#include <vector>
#include <string>
#include <iostream>
#include <sstream>
#include <fstream>

namespace csvparse {
    class csv {
        public:
            std::vector<std::string> headers;
            std::vector<std::vector<std::string>> data;
            char delimeter = ',';
            int parseFile(const std::string& path);
            int printData();
            char detectDelimeter(const std::string& line);
            size_t columns = 0;
        private:
            std::string line;
    }; // end of class

} // namespace csvparse

#endif // CSVPARSE_HPP
