#include <iostream>
#include <fstream>

#include <benchmark/state.h>
#include <benchmark/registration.h>

#include <cjbp/cjbp.h>

static void BM_ReadBytecodeTest(benchmark::State& state) {
    std::ifstream file("BytecodeTest.class", std::ios::binary);
    if (!file) {
        std::cerr << "Failed to open file" << std::endl;
        return;
    }

    for (auto _ : state) {
        file.seekg(0, std::ios::beg);
        std::unique_ptr<cjbp::ClassFile> class_file;
        cjbp::Result result = cjbp::ClassFile::Read(file, class_file);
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

    std::unique_ptr<cjbp::ClassFile> class_file;
    cjbp::Result read_result = cjbp::ClassFile::Read(file, class_file);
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
