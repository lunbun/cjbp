#include <iostream>
#include <fstream>

#include <cjbp/cjbp.h>

int main() {
    std::ifstream file("Main.class", std::ios::binary);
    if (!file) {
        std::cerr << "Failed to open file" << std::endl;
        return 1;
    }

    std::unique_ptr<cjbp::ClassFile> class_file;
    cjbp::Result res = cjbp::ClassFile::Read(file, class_file);
    if (res == cjbp::Result::kOk) {
        std::cout << class_file->ToString() << std::endl;
    } else {
        std::cerr << "Failed to read class file: " << cjbp::ResultToString(res) << std::endl;
        return 1;
    }
}
