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
        std::unique_ptr<cjbp::ClassFile> classFile = cjbp::ClassFile::Read(file);
        // std::cout << classFile->ToString() << std::endl;
    }
}
BENCHMARK(BM_ReadBytecodeTest);

BENCHMARK_MAIN();
