cmake_minimum_required(VERSION 3.30)
project(cjbp_benchmark1)

add_executable(cjbp_benchmark1 main.cc)

set_target_properties(cjbp_benchmark1 PROPERTIES CXX_STANDARD 17)
set_target_properties(cjbp_benchmark1 PROPERTIES CXX_EXTENSIONS OFF)
target_compile_features(cjbp_benchmark1 PRIVATE cxx_std_17)

# Google Benchmark library
find_package(benchmark REQUIRED)

target_link_libraries(cjbp_benchmark1 PRIVATE benchmark::benchmark cjbp)
