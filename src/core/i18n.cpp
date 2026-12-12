// larp-core i18n.rs (see i18n.h): Test 7's English catalogue and GPU-layer functions, with the selection and the other
// ten catalogues (LXlarp++).
#include "larp/core/i18n.h"

#include "larp/core/switch.h"

#include <algorithm>
#include <atomic>
#include <cstdlib>
#include <iterator>
#include <limits>

#if defined(_WIN32)
#include <windows.h>
#endif

namespace larp::i18n {

namespace {

struct Message {
  std::string_view key;
  std::string_view text;
};

// Catalog::messages of English: sorted by the key's bytes (build.rs's BTreeMap), so the lookup is a binary search as
// the Rust's binary_search_by_key.
constexpr Message kEnglish[] = {
#include "i18n_english.inc"
};

// Catalog: a bundled language, its aliases and its messages (sorted as English's).
struct Catalog {
  std::string_view tag;
  std::string_view name;
  std::span<const std::string_view> aliases;
  std::span<const Message> messages;

  // Catalog::message.
  [[nodiscard]] std::optional<std::string_view> message(std::string_view key) const noexcept {
    const auto at = std::lower_bound(messages.begin(), messages.end(), key,
                                     [](const Message& m, std::string_view k) { return m.key < k; });
    if (at == messages.end() || at->key != key) return std::nullopt;
    return at->text;
  }
};

// CATALOGS and ENGLISH: the other ten from tools/i18n-locales.py, English as kEnglish.
#include "locales.inc"

constexpr usize kCatalogCount = sizeof(kCatalogs) / sizeof(kCatalogs[0]);
constexpr usize kUnset = std::numeric_limits<usize>::max();
std::atomic<usize> g_selected{kUnset};

// Rust's `str::trim`: Unicode's white space, not only ASCII's.
std::string_view trim(std::string_view s) noexcept { return switches::detail::trimmed(s); }

bool eq_ascii_ci(std::string_view a, std::string_view b) noexcept {
  if (a.size() != b.size()) return false;
  for (usize i = 0; i < a.size(); ++i) {
    const unsigned char ca = static_cast<unsigned char>(a[i]);
    const unsigned char cb = static_cast<unsigned char>(b[i]);
    const unsigned char la = (ca >= 'A' && ca <= 'Z') ? static_cast<unsigned char>(ca + ('a' - 'A')) : ca;
    const unsigned char lb = (cb >= 'A' && cb <= 'Z') ? static_cast<unsigned char>(cb + ('a' - 'A')) : cb;
    if (la != lb) return false;
  }
  return true;
}

std::optional<std::string_view> non_empty(std::optional<std::string_view> s) noexcept {
  if (!s) return std::nullopt;
  const std::string_view t = trim(*s);
  return t.empty() ? std::nullopt : std::optional<std::string_view>(t);
}

std::optional<usize> find_index(std::string_view raw) {
  std::string_view tag = trim(raw);
  if (const usize cut = tag.find_first_of(".@"); cut != std::string_view::npos) {
    tag = tag.substr(0, cut);
  }
  if (tag.empty()) return std::nullopt;
  std::string normalized(tag);
  for (char& c : normalized) {
    if (c == '_') c = '-';
  }
  std::string_view candidate = normalized;
  while (true) {
    for (usize i = 0; i < kCatalogCount; ++i) {
      if (eq_ascii_ci(kCatalogs[i].tag, candidate)) return i;
      for (const std::string_view alias : kCatalogs[i].aliases) {
        if (eq_ascii_ci(alias, candidate)) return i;
      }
    }
    const usize dash = candidate.rfind('-');
    if (dash == std::string_view::npos) return std::nullopt;
    candidate = candidate.substr(0, dash);
  }
}

usize select_index(std::optional<std::string_view> explicit_tag, std::optional<std::string_view> env_tag,
                   std::span<const std::string_view> system_tags) {
  const auto chosen = non_empty(explicit_tag).has_value() ? non_empty(explicit_tag) : non_empty(env_tag);
  std::optional<usize> idx;
  if (chosen && !eq_ascii_ci(*chosen, "auto") && !eq_ascii_ci(*chosen, "system")) {
    idx = find_index(*chosen);
  } else {
    for (const std::string_view sys : system_tags) {
      if (const auto found = find_index(sys)) {
        idx = found;
        break;
      }
    }
  }
  return idx.value_or(kEnglishIndex);
}

std::vector<std::string> system_languages() {
  std::vector<std::string> out;
#if defined(_WIN32)
  ULONG count = 0;
  ULONG size = 0;
  if (GetUserPreferredUILanguages(MUI_LANGUAGE_NAME, &count, nullptr, &size) == 0 || size == 0) {
    return out;
  }
  std::vector<wchar_t> buf(size, L'\0');
  if (GetUserPreferredUILanguages(MUI_LANGUAGE_NAME, &count, buf.data(), &size) == 0) {
    return out;
  }
  usize pos = 0;
  while (pos < buf.size() && buf[pos] != L'\0') {
    const wchar_t* const start = buf.data() + pos;
    usize len = 0;
    while (pos + len < buf.size() && buf[pos + len] != L'\0') ++len;
    const int n = WideCharToMultiByte(CP_UTF8, 0, start, static_cast<int>(len), nullptr, 0, nullptr, nullptr);
    if (n > 0) {
      std::string s(static_cast<usize>(n), '\0');
      WideCharToMultiByte(CP_UTF8, 0, start, static_cast<int>(len), s.data(), n, nullptr, nullptr);
      out.push_back(std::move(s));
    }
    pos += len + 1;
  }
#else
  for (const char* key : {"LC_ALL", "LC_MESSAGES", "LANG"}) {
    if (const char* v = std::getenv(key); v != nullptr && *v != '\0') {
      out.emplace_back(v);
      break;
    }
  }
#endif
  return out;
}

const Catalog& current_catalog() noexcept {
  const usize idx = g_selected.load(std::memory_order_acquire);
  return idx < kCatalogCount ? kCatalogs[idx] : kCatalogs[kEnglishIndex];
}

// str::parse::<usize>: an optional '+', then one or more ASCII digits, no overflow.
std::optional<usize> parse_usize(std::string_view s) noexcept {
  if (!s.empty() && s.front() == '+') s.remove_prefix(1);
  if (s.empty()) return std::nullopt;
  usize v = 0;
  for (const char c : s) {
    if (c < '0' || c > '9') return std::nullopt;
    const usize d = static_cast<usize>(c - '0');
    if (v > (std::numeric_limits<usize>::max() - d) / 10) return std::nullopt;
    v = v * 10 + d;
  }
  return v;
}

}  // namespace

std::vector<std::pair<std::string_view, std::string_view>> languages() {
  std::vector<std::pair<std::string_view, std::string_view>> out;
  out.reserve(kCatalogCount);
  for (usize i = 0; i < kCatalogCount; ++i) {
    out.emplace_back(kCatalogs[i].tag, kCatalogs[i].name);
  }
  return out;
}

std::optional<std::string_view> language_tag(std::string_view tag) {
  if (const auto idx = find_index(tag)) return kCatalogs[*idx].tag;
  return std::nullopt;
}

std::optional<std::string_view> language_name(std::string_view tag) {
  if (const auto idx = find_index(tag)) return kCatalogs[*idx].name;
  return std::nullopt;
}

void initialize(std::optional<std::string_view> explicit_tag) {
  const auto specified = non_empty(explicit_tag);
  std::optional<std::string_view> env;
  if (!specified) {
    if (const char* v = std::getenv(std::string(kLanguageVariable).c_str()); v != nullptr) env = std::string_view(v);
  }
  const std::vector<std::string> sys_owned = system_languages();
  std::vector<std::string_view> sys_views;
  sys_views.reserve(sys_owned.size());
  for (const std::string& s : sys_owned) sys_views.emplace_back(s);
  g_selected.store(select_index(specified, env, sys_views), std::memory_order_release);
}

void set_language(std::optional<std::string_view> tag) {
  const auto specified = non_empty(tag);
  if (specified && !eq_ascii_ci(*specified, "auto") && !eq_ascii_ci(*specified, "system")) {
    g_selected.store(find_index(*specified).value_or(kEnglishIndex), std::memory_order_release);
    return;
  }
  const std::vector<std::string> sys_owned = system_languages();
  usize idx = kEnglishIndex;
  for (const std::string& s : sys_owned) {
    if (const auto found = find_index(s)) {
      idx = *found;
      break;
    }
  }
  g_selected.store(idx, std::memory_order_release);
}

std::string_view language() noexcept { return current_catalog().tag; }

// lookup_in(current_catalog(), key), then English.
std::optional<std::string_view> lookup(std::string_view key) noexcept {
  if (const auto v = current_catalog().message(key)) return v;
  return kCatalogs[kEnglishIndex].message(key);
}

std::string_view text(std::string_view key) noexcept { return lookup(key).value_or(key); }

std::string format_template(std::string_view message, std::span<const std::string> args) {
  std::string out;
  out.reserve(message.size());
  for (usize open = message.find('{'); open != std::string_view::npos; open = message.find('{')) {
    out += message.substr(0, open);
    const std::string_view rest = message.substr(open + 1);
    const usize close = rest.find('}');
    std::optional<usize> index;
    if (close != std::string_view::npos) index = parse_usize(rest.substr(0, close));
    if (index && *index < args.size()) {
      out += args[*index];
      message = rest.substr(close + 1);
    } else {
      out += '{';
      message = rest;
    }
  }
  out += message;
  return out;
}

std::string format(std::string_view key, std::span<const std::string> args) {
  return format_template(text(key), args);
}

usize english_messages() noexcept { return std::size(kEnglish); }

std::string_view english_key(usize i) noexcept { return i < std::size(kEnglish) ? kEnglish[i].key : std::string_view{}; }

namespace detail {

std::string_view select_tag(std::optional<std::string_view> explicit_tag, std::optional<std::string_view> env_tag,
                            std::span<const std::string_view> system_tags) {
  return kCatalogs[select_index(explicit_tag, env_tag, system_tags)].tag;
}

}  // namespace detail

}  // namespace larp::i18n
