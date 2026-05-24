cmake_minimum_required(VERSION 3.25)

add_executable(counter counter.cpp)
target_link_libraries(counter PRIVATE viu::viu)
target_compile_options(counter PRIVATE -Wall -Wextra)
