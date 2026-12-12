# What a larp.exe with the C++ GPU layer alone (LARP_CPP_GPU, LARP_RUST_GPU off: no Rust library, no cargo) links in
# place of the Rust library's runtime functions (apps/larp/native_runtime.h):
# - mimalloc 3.3.2 (MIT, third_party/mimalloc): the sources the released larp-gpu-ffi links (libmimalloc-sys 0.1.49,
#   c_src/mimalloc/v3: the crate without default features), one translation unit (src/static.c) with the crate's
#   release defines;
# libopus (third_party/opus) is the top CMakeLists.txt's `opus`, which every build links (formats/opus.h).
if(TARGET larp_mimalloc)
  return()
endif()

add_library(larp_mimalloc STATIC ${PROJECT_SOURCE_DIR}/third_party/mimalloc/src/static.c)
target_include_directories(larp_mimalloc SYSTEM PUBLIC ${PROJECT_SOURCE_DIR}/third_party/mimalloc/include)
target_include_directories(larp_mimalloc PRIVATE ${PROJECT_SOURCE_DIR}/third_party/mimalloc/src)
target_compile_definitions(larp_mimalloc PRIVATE MI_DEBUG=0 MI_BUILD_RELEASE NDEBUG)
if(MSVC)
  target_compile_options(larp_mimalloc PRIVATE /w)
endif()

