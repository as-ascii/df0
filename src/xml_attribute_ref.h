/**************************************************************************/
/*                                                                        */
/*  DF-0: Data processing Framework with Zero-overhead                    */
/*                                                                        */
/*  Copyright (c) DF-0 Team               https://github.com/df0-io/df0   */
/*  SPDX-License-Identifier: AGPL-3.0-only OR LicenseRef-DF0-Commercial   */
/*                                                                        */
/**************************************************************************/

#ifndef DF0_XML_ATTRIBUTE_REF_H
#define DF0_XML_ATTRIBUTE_REF_H

#include "safety_policy.h"
#include <string_view>
#include <optional>
#include "convert_base.h"

namespace df0::xml
{

namespace detail
{

inline bool is_attr_ws(char c) noexcept
{
	return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}

inline bool is_attr_name_start(char c) noexcept
{
	if (static_cast<unsigned char>(c) >= 0x80)
		return true;

	return (c >= 'a' && c <= 'z') ||
	       (c >= 'A' && c <= 'Z') ||
	       c == '_';
}

inline bool is_attr_name_char(char c) noexcept
{
	if (static_cast<unsigned char>(c) >= 0x80)
		return true;

	return is_attr_name_start(c) ||
	       (c >= '0' && c <= '9') ||
	       c == '-' || c == '.' || c == ':';
}

/**
 * @brief Parses one XML attribute from a raw attribute range.
 *
 * @note This function is a pure value parser. It does not touch any cursor
 *       state, which keeps attribute iteration independent from element
 *       traversal as required by `[API-STREAM-MODEL_CONSISTENCY]`.
 *
 * @param raw  The raw attribute slice between an element's name and `>`.
 * @param pos  In/out cursor position within `raw`.
 * @param name Receives the parsed attribute name.
 * @param value Receives the parsed attribute value.
 * @return true if one attribute was parsed, false at end of range.
 */
inline bool parse_attribute_at(
	std::string_view raw,
	std::size_t& pos,
	std::string_view& name,
	std::string_view& value) noexcept
{
	while (pos < raw.size() && is_attr_ws(raw[pos]))
		pos++;
	if (pos >= raw.size())
		return false;

	const std::size_t name_start = pos;
	if (!is_attr_name_start(raw[pos]))
		return false;
	pos++;
	while (pos < raw.size() && is_attr_name_char(raw[pos]))
		pos++;
	name = raw.substr(name_start, pos - name_start);

	while (pos < raw.size() && is_attr_ws(raw[pos]))
		pos++;
	if (pos >= raw.size() || raw[pos] != '=')
		return false;
	pos++;
	while (pos < raw.size() && is_attr_ws(raw[pos]))
		pos++;
	if (pos >= raw.size())
		return false;

	const char q = raw[pos];
	if (q != '"' && q != '\'')
		return false;
	pos++;

	const std::size_t val_start = pos;
	while (pos < raw.size() && raw[pos] != q)
		pos++;
	if (pos >= raw.size())
		return false;
	value = raw.substr(val_start, pos - val_start);
	pos++;
	return true;
}

} // namespace detail

/**
 * @brief A non-owning value reference to an XML attribute.
 *
 * @note Both `name()` and `value()` are views into the underlying source
 *       payload.
 * @tparam safety_level The safety policy.
 * @sa attributes_view
 * @sa @ref xml_parsing_example.cpp "XML parsing example"
 */
template <safety_policy safety_level = default_safety_level>
class attribute_ref
{
 public:
  attribute_ref() = default;

  /**
   * @brief Constructs a value reference from a parsed full attribute name.
   *
   * The input @p name is the qualified name as it appears in the source
   * (for example `r:id` or `xlink:href`). The constructor stores it in
   * full and derives the local name, so `name()` and `full_name()` stay
   * consistent with the element API: `name()` is the local name and
   * `full_name()` is the qualified name.
   *
   * @param name  The qualified attribute name, including any prefix.
   * @param value The attribute value.
   */
  attribute_ref(std::string_view name, std::string_view value) noexcept
      : m_full_name(name), m_name(local_name_of(name)), m_value(value) {}

  /// Returns the local (unprefixed) name of the attribute.
  std::string_view name() const noexcept { return m_name; }
  /// Returns the full qualified name of the attribute, including any prefix.
  std::string_view full_name() const noexcept { return m_full_name; }
  /// Returns the value of the attribute.
  std::string_view value() const noexcept { return m_value; }

 private:
  static std::string_view local_name_of(std::string_view full) noexcept
  {
      const auto colon = full.find(':');
      return (colon == std::string_view::npos) ? full : full.substr(colon + 1);
  }

  std::string_view m_full_name;
  std::string_view m_name;
  std::string_view m_value;
};

/**
 * @brief Conversion implementation to convert an `attribute_ref` to another type `T`.
 * This is done by attempting to convert the attribute's string value.
 * @tparam T The target type.
 * @tparam safety_level The safety policy.
 */
template<typename T, safety_policy safety_level>
requires convert::conversion_implementation_exists<T, std::string_view>
std::optional<T> convert_impl(const attribute_ref<safety_level>& attr, convert::dest_type_tag<T>) noexcept
{
    return convert::try_to<T>(attr.value());
}

}

#endif // DF0_XML_ATTRIBUTE_REF_H
