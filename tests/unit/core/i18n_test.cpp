// core/i18n (gpu-host-g11): i18n.rs's own tests that apply to the English catalogue (templates; the catalogue sorted
// and unique, the places of its texts), lookup/text/format of known and unknown keys, language; the selection and the
// other ten catalogues.
#include <array>
#include <optional>
#include <string>
#include <string_view>

#include "check.h"
#include "larp/core/i18n.h"

using namespace larp;

TEST(core_i18n_templates) {
  const std::array<std::string, 2> two{"two", "1"};
  CHECK(i18n::format_template("{1} of {0} ({0} again)", two) == "1 of two (two again)");
  const std::array<std::string, 1> a{"a"};
  CHECK(i18n::format_template("missing {2}, named {name}, trailing {", a) == "missing {2}, named {name}, trailing {");
  // usize::from_str: a leading '+' and leading zeros are read, '-', spaces and overflow are not.
  CHECK(i18n::format_template("{+0}{00}{-0}{ 0}{18446744073709551616}{}", a) ==
        "aa{-0}{ 0}{18446744073709551616}{}");
  CHECK(i18n::format_template("{{0}}", a) == "{a}");
  CHECK(i18n::format_template("", a).empty());
}

TEST(core_i18n_catalogue_sorted_unique) {
  REQUIRE(i18n::english_messages() == 488);
  for (usize i = 1; i < i18n::english_messages(); ++i) CHECK(i18n::english_key(i - 1) < i18n::english_key(i));
  CHECK(i18n::english_key(i18n::english_messages()).empty());
}

TEST(core_i18n_lookup_text_format) {
  CHECK(i18n::language() == "en");
  REQUIRE(i18n::lookup("status.sharpen_off").has_value());
  CHECK(!i18n::lookup("status.sharpen_off")->empty());
  CHECK(!i18n::lookup("status.no_such_key").has_value());
  CHECK(!i18n::lookup("").has_value());
  CHECK(i18n::text("status.no_such_key") == "status.no_such_key");
  CHECK(i18n::text("look.color.navy") == "Navy");
  const std::array<std::string, 2> v{"7", "x"};
  CHECK(i18n::format("no.such {0}", v) == "no.such 7");
  for (usize i = 0; i < i18n::english_messages(); ++i) {
    const std::string_view k = i18n::english_key(i);
    REQUIRE(i18n::lookup(k).has_value());
    CHECK(i18n::text(k) == *i18n::lookup(k));
    // No English text is empty: the hooks that read an empty answer as none lose nothing.
    CHECK(!i18n::text(k).empty());
  }
}

// The selection and the other ten catalogues (LXlarp++; i18n.rs's own tests of them).
TEST(i18n_tags_normalise_separators_encodings_aliases_and_subtags) {
  CHECK(i18n::language_tag("en") == "en");
  CHECK(i18n::language_tag("en-GB") == "en");
  CHECK(i18n::language_tag("en_US.UTF-8") == "en");
  CHECK(i18n::language_tag("de-AT") == "de");
  CHECK(i18n::language_tag("fr-CA") == "fr");
  CHECK(i18n::language_tag("es-ES") == "es");
  CHECK(i18n::language_tag("es_MX.UTF-8") == "es");
  CHECK(i18n::language_tag("pl-PL") == "pl");
  CHECK(i18n::language_tag("pt") == "pt-BR");
  CHECK(i18n::language_tag("pt-BR") == "pt-BR");
  CHECK(i18n::language_tag("pt_BR.UTF-8") == "pt-BR");
  CHECK(i18n::language_tag("ru") == "ru");
  CHECK(i18n::language_tag("ru-RU") == "ru");
  CHECK(i18n::language_tag("ru_RU.UTF-8") == "ru");
  CHECK(i18n::language_tag("tr-TR") == "tr");
  CHECK(i18n::language_tag("ZH_cn.UTF-8@Hans") == "zh-CN");
  CHECK(i18n::language_tag("zh-Hant-TW") == "zh-TW");
  CHECK(i18n::language_tag("zh-HK") == "zh-TW");
  CHECK(i18n::language_tag("  zh-CN  ") == "zh-CN");
  CHECK(!i18n::language_tag("").has_value());
  CHECK(!i18n::language_tag("xx-YY").has_value());
}

TEST(i18n_explicit_overrides_env_and_system_while_auto_uses_system) {
  const std::array<std::string_view, 1> zh = {"zh-CN"};
  const std::array<std::string_view, 1> en = {"en"};
  const std::array<std::string_view, 2> mixed = {"xx_YY.UTF-8", "zh_CN.UTF-8"};
  const std::array<std::string_view, 1> de = {"de-DE"};

  CHECK(i18n::detail::select_tag("en", "zh-CN", zh) == "en");
  CHECK(i18n::detail::select_tag("   ", "zh-CN", en) == "zh-CN");
  CHECK(i18n::detail::select_tag("auto", "en", mixed) == "zh-CN");
  CHECK(i18n::detail::select_tag(std::nullopt, "SYSTEM", de) == "de");
  CHECK(i18n::detail::select_tag("xx-YY", "zh-CN", zh) == "en");
  // `str::trim` is Unicode's white space: a tag of only that is no tag, and the
  // environment's is used; one around a tag is trimmed off.
  CHECK(i18n::detail::select_tag("\xE3\x80\x80\xC2\xA0", "zh-CN", en) == "zh-CN");
  CHECK(i18n::detail::select_tag("\xE2\x80\x83" "de" "\xE3\x80\x80", "zh-CN", en) == "de");
  CHECK(i18n::language_tag("\xC2\xA0pt_BR.UTF-8") == std::optional<std::string_view>("pt-BR"));
}

TEST(i18n_set_language_and_lookup) {
  CHECK(i18n::languages().size() == 11);
  i18n::set_language("de");
  CHECK(i18n::language() == "de");
  const auto de_text = i18n::lookup("look.color.black");
  CHECK(de_text == std::optional<std::string_view>("Schwarz"));
  CHECK(i18n::text("no.such.key") == "no.such.key");

  i18n::set_language("en");
  CHECK(i18n::language() == "en");
  CHECK(i18n::text("look.color.black") == "Black");
}
