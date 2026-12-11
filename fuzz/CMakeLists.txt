cmake_minimum_required(VERSION 3.1...3.22)

# libFuzzer is part of LLVM, so this needs clang (not the one that comes with Xcode)
set(FUZZ_FLAGS -fsanitize=address,undefined -fno-sanitize-recover=undefined)

add_executable(tag_fuzzer "${CMAKE_CURRENT_LIST_DIR}/tag_fuzzer.c")

set_target_properties(tag_fuzzer PROPERTIES C_STANDARD 99)

target_compile_options(tag_fuzzer PRIVATE -g -fsanitize=fuzzer ${FUZZ_FLAGS})
target_compile_options(id3v2lib PRIVATE -fsanitize=fuzzer-no-link ${FUZZ_FLAGS})

target_link_libraries(tag_fuzzer PRIVATE id3v2lib -fsanitize=fuzzer ${FUZZ_FLAGS})
