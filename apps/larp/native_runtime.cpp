#include "native_runtime.h"

#include <malloc.h>

#include <atomic>

#include <windows.h>

#include "mimalloc.h"

namespace larp::app::native {

namespace {

constexpr u8 kUnknown = 0;
constexpr u8 kMimalloc = 1;
constexpr u8 kSystem = 2;
std::atomic<u8> g_which{kUnknown};

u8 which() noexcept {
  u8 w = g_which.load(std::memory_order_relaxed);
  if (w != kUnknown) return w;
  wchar_t value[16] = {};
  const DWORD n = GetEnvironmentVariableW(L"LARP_SYSTEM_HEAP", value, 16);
  if (n == 0) {
    w = kMimalloc;
  } else if (n >= 16 || detail::system_asked(value, n)) {
    w = kSystem;
  } else {
    w = kMimalloc;
  }
  g_which.store(w, std::memory_order_relaxed);
  return w;
}

}  // namespace

namespace detail {

bool system_asked(const wchar_t* value, std::size_t len) noexcept {
  std::size_t from = 0;
  while (from < len && (value[from] == L' ' || value[from] == L'\t')) ++from;
  std::size_t to = len;
  while (to > from && (value[to - 1] == L' ' || value[to - 1] == L'\t')) --to;
  return to > from && !(to - from == 1 && value[from] == L'0');
}

}  // namespace detail

u8 heap() noexcept { return which(); }

void* alloc(std::size_t size, std::size_t align) noexcept {
  if (which() == kMimalloc) return mi_malloc_aligned(size, align);
  return _aligned_malloc(size, align);
}

void free(void* block, std::size_t, std::size_t) noexcept {
  if (block == nullptr) return;
  if (which() == kMimalloc) {
    mi_free(block);
  } else {
    _aligned_free(block);
  }
}

}  // namespace larp::app::native
