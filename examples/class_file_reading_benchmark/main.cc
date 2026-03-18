#include <benchmark/registration.h>
#include <benchmark/state.h>
#include <cjbp/cjbp.h>
#include <fstream>
#include <iostream>

static void BM_ReadBytecodeTest(benchmark::State &state) {
    std::ifstream file("BytecodeTest.class", std::ios::binary);
    if (!file) {
        std::cerr << "Failed to open file" << std::endl;
        return;
    }

    file.seekg(0, std::ios::end);
    std::streamsize size = file.tellg();

    for (auto _ : state) {
        file.seekg(0, std::ios::beg);
        std::vector<cjbp::u1> bytes(size);
        file.read(reinterpret_cast<char *>(bytes.data()), size);

        std::unique_ptr<cjbp::ClassFile> class_file;
        cjbp::Result result = cjbp::ClassFile::Read(std::move(bytes), class_file);
        if (result != cjbp::Result::kOk) {
            std::cerr << "Failed to read class file: " << cjbp::ResultToString(result) << std::endl;
            return;
        }
    }
}
BENCHMARK(BM_ReadBytecodeTest);

static void BM_ComplexLongMethodCodeIterator(benchmark::State &state) {
    std::ifstream file("ComplexLongMethodTest.class", std::ios::binary);
    if (!file) {
        std::cerr << "Failed to open file" << std::endl;
        return;
    }

    file.seekg(0, std::ios::end);
    std::streamsize size = file.tellg();
    file.seekg(0, std::ios::beg);
    std::vector<cjbp::u1> bytes(size);
    file.read(reinterpret_cast<char *>(bytes.data()), size);

    std::unique_ptr<cjbp::ClassFile> class_file;
    cjbp::Result read_result = cjbp::ClassFile::Read(std::move(bytes), class_file);
    if (read_result != cjbp::Result::kOk) {
        std::cerr << "Failed to read class file: " << cjbp::ResultToString(read_result) << std::endl;
        return;
    }

    cjbp::MethodInfo *method = class_file->LookupMethod("extremelyLongAndComplexMethod", "(I[ILjava/lang/String;)I");
    cjbp::CodeAttributeInfo *code_attr = method->CodeAttr();

    for (auto _ : state) {
        cjbp::CodeIterator it = code_attr->CreateIterator();
        while (!it.IsEOF()) {
            uint32_t index;
            cjbp::Result result = it.Next(index);
            if (result != cjbp::Result::kOk) {
                std::cerr << "Failed to read next instruction: " << cjbp::ResultToString(result) << std::endl;
                break;
            }
        }
    }
}
BENCHMARK(BM_ComplexLongMethodCodeIterator);

BENCHMARK_MAIN();
