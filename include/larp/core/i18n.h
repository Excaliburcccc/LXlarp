// larp-core i18n.rs (06c7b857; the release patches leave it as it was): lookup, text, format, format_template and
// language, as the GPU layer uses them (SWITCH-ON gap G11; gpu-host-g11), and the selection.
//
// Test 7 ported the GPU layer's half over the English catalogue alone (locales/en.json of the release, 488 messages,
// i18n_english.inc). LXlarp++ adds the selection the Rust does in larp.exe's main (initialize) and larp-hle's settings
// (set_language), and the other ten catalogues (locales.inc, tools/i18n-locales.py); English stays Test 7's table.
// Until initialize or set_language runs, the language is English, as before. char_width and display_width are
// overlay.h's (gpu::overlay::detail).
//
// gpu/i18n_wiring.h's fill_i18n_hooks() gives these to the GPU modules' i18n entries.
#pragma once

#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "larp/core/base.h"

namespace larp::i18n {

// The variable that names the language in the Rust (LANGUAGE): initialize reads it when no tag is given.
inline constexpr std::string_view kLanguageVariable = "LARP_LANGUAGE";

// Every bundled catalogue as (tag, native name), in the Rust's order (CATALOGS).
[[nodiscard]] std::vector<std::pair<std::string_view, std::string_view>> languages();

// The bundled tag, or native name, `tag` selects (find_index: `_` as `-`, an encoding or `@variant` dropped, aliases,
// then shorter subtags); none if no catalogue matches.
[[nodiscard]] std::optional<std::string_view> language_tag(std::string_view tag);
[[nodiscard]] std::optional<std::string_view> language_name(std::string_view tag);

// Selects the language once at start: `explicit_tag` (--lang), else LARP_LANGUAGE, else the system's languages
// ("auto" or "system" also ask the system's); English where none matches.
void initialize(std::optional<std::string_view> explicit_tag);

// Selects the language while running: `tag`, or the system's for none, "auto" or "system"; English where none matches.
void set_language(std::optional<std::string_view> tag);

// The selected language's tag ("en" until initialize or set_language selects another).
[[nodiscard]] std::string_view language() noexcept;

// The text of `key` (the selected catalogue, then English); none for a key English does not have.
[[nodiscard]] std::optional<std::string_view> lookup(std::string_view key) noexcept;

// The text of `key`, or `key` itself.
[[nodiscard]] std::string_view text(std::string_view key) noexcept;

// `message` with each `{n}` (n as Rust's usize::from_str reads it: digits, a leading '+' allowed) that names one of
// `args` replaced by it; any other brace stays as it is.
[[nodiscard]] std::string format_template(std::string_view message, std::span<const std::string> args);

// format_template(text(key), args).
[[nodiscard]] std::string format(std::string_view key, std::span<const std::string> args);

// The English catalogue's size and its i-th key in order (for the tests and refdiff; i < english_messages()).
[[nodiscard]] usize english_messages() noexcept;
[[nodiscard]] std::string_view english_key(usize i) noexcept;

namespace detail {
// select_index as a tag, with the variable's and the system's languages given (the tests).
[[nodiscard]] std::string_view select_tag(std::optional<std::string_view> explicit_tag,
                                          std::optional<std::string_view> env_tag,
                                          std::span<const std::string_view> system_tags);
}  // namespace detail

}  // namespace larp::i18n
