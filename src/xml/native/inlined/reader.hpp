/**************************************************************************/
/*                                                                        */
/*  DF-0: Data processing Framework with Zero-overhead                    */
/*                                                                        */
/*  Copyright (c) DF-0 Team               https://github.com/df0-io/df0   */
/*  SPDX-License-Identifier: AGPL-3.0-only OR LicenseRef-DF0-Commercial   */
/*                                                                        */
/**************************************************************************/

#ifndef DF0_XML_NATIVE_INLINED_READER_HPP
#define DF0_XML_NATIVE_INLINED_READER_HPP

#include "../../../safety_policy.h"
#include "../../../error_tags.h"
#include "../../../make_error.h"
#include "../../../non_negative.h"
#include "../../../ranged.h"
#include "../../../xml_iterator_state.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace df0::xml
{

/**
 * @brief Blank-node handling policy for the XML reader.
 */
enum class reader_blanks { keep, ignore };

/**
 * @brief Represents the type of an XML node.
 */
enum class node_type
{
	none = 0,
	element = 1,
	attribute = 2,
	text = 3,
	cdata = 4,
	entity_reference = 5,
	entity = 6,
	processing_instruction = 7,
	comment = 8,
	document = 9,
	document_type = 10,
	document_fragment = 11,
	notation = 12,
	whitespace = 13,
	significant_whitespace = 14,
	end_element = 15,
	end_entity = 16,
	xml_declaration = 17
};

namespace native::inlined
{

/**
 * @brief Parser behaviour selector for the native XML reader.
 *
 * @note `strict` rejects malformed XML with `errors::uninterpretable_data{}`.
 * @note `lenient` performs best-effort recovery: closes unclosed elements at
 *       EOF, ignores text after the root, and skips mismatched closing tags.
 */
enum class reader_policy
{
	strict,
	lenient
};

/**
 * @brief Compile-time maximum nesting depth tracked by the native reader.
 *
 * @note This limit exists to keep the reader's state within the deterministic
 *       stack budget. Input deeper than this is rejected with
 *       `errors::uninterpretable_data{}` in `strict` mode.
 */
inline constexpr std::size_t xml_max_depth = 64;

namespace detail
{

inline bool is_xml_name_start(char c) noexcept
{
	return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

inline bool is_xml_name_char(char c) noexcept
{
	return is_xml_name_start(c) || (c >= '0' && c <= '9') || c == '-' || c == '.' || c == ':';
}

inline bool is_xml_ws(char c) noexcept
{
	return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}

inline bool is_blank_text(std::string_view s) noexcept
{
	for (char c: s)
		if (!is_xml_ws(c))
			return false;
	return true;
}

} // namespace detail

/**
 * @brief Deterministic native forward-only XML reader.
 *
 * Single-pass, header-only, no hidden allocation. The lifetime of any
 * `std::string_view` returned by this reader is bound to the input payload
 * passed to the constructor.
 *
 * @tparam safety_level Safety policy used by returned strong types.
 * @tparam policy Strict or lenient malformed-input behaviour.
 */
template<
	safety_policy safety_level = default_safety_level,
	reader_policy policy = reader_policy::strict>
class reader
{
public:
	explicit reader(std::string_view xml, reader_blanks blanks_option = reader_blanks::keep)
		: m_xml(xml), m_ignore_blanks(blanks_option == reader_blanks::ignore)
	{
	}

	/**
	 * @brief Advances to the next node.
	 * @return true if a node was produced, false at end of input.
	 */
	bool read_next();

	/// @brief Text content of the current node ("" for element nodes).
	std::string_view content() const noexcept { return m_content; }
	/// @brief Local (unprefixed) name of the current node.
	std::string_view name() const noexcept { return m_name; }
	/// @brief Fully qualified name of the current node including prefix.
	std::string_view full_name() const noexcept { return m_full_name; }

	/**
	 * @brief Positions the reader on the first attribute of the current element.
	 * @return true if an attribute was found.
	 */
	bool move_to_first_attribute();
	/**
	 * @brief Positions the reader on the next attribute of the current element.
	 * @return true if an attribute was found.
	 */
	bool move_to_next_attribute();
	/// @brief Restores the reader to the current element.
	void move_to_element();

	/// @brief Returns the depth of the current node.
	/// @note Valid only after a successful `read_next()`.
	non_negative<int, safety_level> depth() const
	{
		const at_least<-1, int, safety_level> bounded{m_node_depth};
		return non_negative<int, safety_level>{bounded};
	}

	/// @brief Returns the type of the current node.
	node_type type() const noexcept { return m_type; }

	/// @brief Accessor for the shared traversal state.
	bool node_ahead_flag() const noexcept { return m_state.m_node_ahead_flag; }
	/// @brief Mutator for the shared traversal state.
	void set_node_ahead_flag(bool value) noexcept { m_state.m_node_ahead_flag = value; }

	/// @brief Accessor for the shared traversal state object.
	iterator_state& state() noexcept { return m_state; }
	/// @brief Const accessor for the shared traversal state object.
	const iterator_state& state() const noexcept { return m_state; }

private:
	std::string_view m_xml;
	std::size_t m_pos = 0;
	bool m_ignore_blanks = false;

	node_type m_type = node_type::none;
	int m_node_depth = -1;
	std::string_view m_content;
	std::string_view m_name;
	std::string_view m_full_name;

	int m_depth = -1;

	std::size_t m_attr_start = 0;
	std::size_t m_attr_end = 0;
	std::size_t m_attr_pos = 0;
	bool m_in_attributes = false;

	std::string_view m_saved_element_name;
	std::string_view m_saved_element_full_name;
	std::string_view m_saved_element_content;

	bool m_pending_end = false;
	std::string_view m_pending_end_name;
	std::string_view m_pending_end_full_name;

	bool m_at_end = false;

	struct open_name
	{
		std::uint32_t offset = 0;
		std::uint32_t length = 0;
	};
	std::array<open_name, xml_max_depth> m_open_names{};

	iterator_state m_state;

	void skip_ws()
	{
		while (m_pos < m_xml.size() && detail::is_xml_ws(m_xml[m_pos]))
			m_pos++;
	}

	bool parse_name_into(std::size_t& pos, std::string_view& out) const noexcept
	{
		std::size_t s = pos;
		if (pos >= m_xml.size() || !detail::is_xml_name_start(m_xml[pos]))
			return false;
		pos++;
		while (pos < m_xml.size() && detail::is_xml_name_char(m_xml[pos]))
			pos++;
		out = m_xml.substr(s, pos - s);
		return true;
	}

	void split_name(std::string_view full, std::string_view& local) const noexcept
	{
		const auto c = full.find(':');
		local = (c == std::string_view::npos) ? full : full.substr(c + 1);
	}

	bool parse_attribute_at(std::size_t& pos, std::size_t end,
	                        std::string_view& attr_name,
	                        std::string_view& attr_value) const noexcept
	{
		while (pos < end && detail::is_xml_ws(m_xml[pos]))
			pos++;
		if (pos >= end)
			return false;
		std::string_view n;
		if (!parse_name_into(pos, n))
			return false;
		while (pos < end && detail::is_xml_ws(m_xml[pos]))
			pos++;
		if (pos >= end || m_xml[pos] != '=')
			return false;
		pos++;
		while (pos < end && detail::is_xml_ws(m_xml[pos]))
			pos++;
		if (pos >= end)
			return false;
		const char q = m_xml[pos];
		if (q != '"' && q != '\'')
			return false;
		pos++;
		const std::size_t vstart = pos;
		while (pos < end && m_xml[pos] != q)
			pos++;
		if (pos >= end)
			return false;
		attr_value = m_xml.substr(vstart, pos - vstart);
		pos++;
		attr_name = n;
		return true;
	}

	void malformed()
	{
		if constexpr (policy == reader_policy::strict)
		{
			throw DF0_MAKE_ERROR("Malformed XML", errors::uninterpretable_data{});
		}
		m_at_end = true;
	}
};

template<safety_policy safety_level, reader_policy policy>
bool reader<safety_level, policy>::read_next()
{
	if (m_in_attributes)
		move_to_element();

	if (m_pending_end)
	{
		m_type = node_type::end_element;
		m_node_depth = m_depth;
		m_content = {};
		m_name = m_pending_end_name;
		m_full_name = m_pending_end_full_name;
		m_pending_end = false;
		m_depth--;
		return true;
	}

	if (m_at_end)
		return false;

	for (;;)
	{
		skip_ws();

		if (m_at_end)
			break;

		if (m_pos >= m_xml.size())
			break;

		if (m_xml[m_pos] == '<')
		{
			if (m_pos + 1 >= m_xml.size())
			{
				malformed();
				continue;
			}
			const char n = m_xml[m_pos + 1];

			if (n == '!')
			{
				// Comment
				if (m_pos + 3 < m_xml.size() && m_xml[m_pos + 2] == '-' && m_xml[m_pos + 3] == '-')
				{
					const std::size_t cstart = m_pos + 4;
					const std::size_t cend = m_xml.find("-->", cstart);
					if (cend == std::string_view::npos)
					{
						malformed();
						continue;
					}
					m_pos = cend + 3;
					m_type = node_type::comment;
					m_content = m_xml.substr(cstart, cend - cstart);
					m_name = {};
					m_full_name = {};
					m_node_depth = m_depth + 1;
					return true;
				}
				// CDATA
				if (m_pos + 8 < m_xml.size() &&
				    m_xml.substr(m_pos + 2, 7) == "[CDATA[")
				{
					const std::size_t cstart = m_pos + 9;
					const std::size_t cend = m_xml.find("]]>", cstart);
					if (cend == std::string_view::npos)
					{
						malformed();
						continue;
					}
					m_pos = cend + 3;
					m_type = node_type::cdata;
					m_content = m_xml.substr(cstart, cend - cstart);
					m_name = {};
					m_full_name = {};
					m_node_depth = m_depth + 1;
					return true;
				}
				// DOCTYPE or other <! ... >
				const std::size_t dend = m_xml.find('>', m_pos);
				if (dend == std::string_view::npos)
				{
					malformed();
					continue;
				}
				m_pos = dend + 1;
				m_type = node_type::document_type;
				m_content = {};
				m_name = "DOCTYPE";
				m_full_name = "DOCTYPE";
				m_node_depth = m_depth + 1;
				return true;
			}

			if (n == '?')
			{
				const std::size_t pend = m_xml.find("?>", m_pos + 2);
				if (pend == std::string_view::npos)
				{
					malformed();
					continue;
				}
				std::size_t nstart = m_pos + 2;
				std::size_t nend = nstart;
				while (nend < pend && !detail::is_xml_ws(m_xml[nend]))
					nend++;
				m_name = m_xml.substr(nstart, nend - nstart);
				m_full_name = m_name;
				m_content = {};
				m_pos = pend + 2;
				m_type = node_type::processing_instruction;
				m_node_depth = m_depth + 1;
				return true;
			}

			if (n == '/')
			{
				// Closing tag
				std::size_t pos = m_pos + 2;
				std::string_view tag_name;
				if (!parse_name_into(pos, tag_name))
				{
					malformed();
					continue;
				}
				while (pos < m_xml.size() && m_xml[pos] != '>')
					pos++;
				if (pos >= m_xml.size())
				{
					malformed();
					continue;
				}
				m_pos = pos + 1;

				if (m_depth < 0)
				{
					if constexpr (policy == reader_policy::strict)
					{
						throw DF0_MAKE_ERROR("Unexpected closing tag",
						                     errors::uninterpretable_data{});
					}
					// lenient: skip and continue
					continue;
				}

				if constexpr (policy == reader_policy::strict)
				{
					const auto& expected = m_open_names[m_depth];
					const std::string_view expected_name = m_xml.substr(expected.offset, expected.length);
					if (expected_name != tag_name)
					{
						throw DF0_MAKE_ERROR("Mismatched closing tag",
						                     errors::uninterpretable_data{});
					}
				}

				std::string_view local_name;
				split_name(tag_name, local_name);
				m_type = node_type::end_element;
				m_node_depth = m_depth;
				m_content = {};
				m_name = local_name;
				m_full_name = tag_name;
				m_depth--;
				return true;
			}

			// Opening tag
			std::size_t pos = m_pos + 1;
			const std::size_t name_start_in_xml = pos;
			std::string_view full_name;
			if (!parse_name_into(pos, full_name))
			{
				malformed();
				continue;
			}

			const std::size_t attr_start = pos;
			std::size_t attr_end = pos;
			std::size_t true_end = m_xml.size();
			bool self_closing = false;
			bool found = false;
			char quote = 0;

			while (pos < m_xml.size())
			{
				const char c = m_xml[pos];
				if (quote != 0)
				{
					if (c == quote)
						quote = 0;
					pos++;
					continue;
				}
				if (c == '"' || c == '\'')
				{
					quote = c;
					pos++;
					continue;
				}
				if (c == '>')
				{
					attr_end = pos;
					true_end = pos + 1;
					found = true;
					break;
				}
				if (c == '/' && pos + 1 < m_xml.size() && m_xml[pos + 1] == '>')
				{
					attr_end = pos;
					true_end = pos + 2;
					self_closing = true;
					found = true;
					break;
				}
				pos++;
			}

			if (!found)
			{
				malformed();
				continue;
			}

			if (m_depth + 1 >= static_cast<int>(xml_max_depth))
			{
				if constexpr (policy == reader_policy::strict)
				{
					throw DF0_MAKE_ERROR("XML depth limit exceeded",
					                     errors::uninterpretable_data{});
				}
				// lenient: skip this tag
				m_pos = true_end;
				continue;
			}

			m_pos = true_end;
			m_depth++;

			m_open_names[m_depth].offset = static_cast<std::uint32_t>(name_start_in_xml);
			m_open_names[m_depth].length = static_cast<std::uint32_t>(full_name.size());

			std::string_view local_name;
			split_name(full_name, local_name);
			m_name = local_name;
			m_full_name = full_name;
			m_content = {};
			m_type = node_type::element;
			m_node_depth = m_depth;

			m_attr_start = attr_start;
			m_attr_end = attr_end;
			m_attr_pos = attr_start;

			if (self_closing)
			{
				m_pending_end = true;
				m_pending_end_name = m_name;
				m_pending_end_full_name = m_full_name;
			}

			return true;
		}
		else
		{
			// Text content between tags
			const std::size_t start = m_pos;
			while (m_pos < m_xml.size() && m_xml[m_pos] != '<')
				m_pos++;
			const std::size_t end = m_pos;
			m_content = m_xml.substr(start, end - start);
			m_name = "#text";
			m_full_name = "#text";
			m_type = node_type::text;
			m_node_depth = m_depth + 1;
			if (m_ignore_blanks && detail::is_blank_text(m_content))
				continue;
			return true;
		}
	}

	// End of input
	if (!m_at_end && m_depth >= 0)
	{
		if constexpr (policy == reader_policy::lenient)
		{
			m_type = node_type::end_element;
			m_node_depth = m_depth;
			m_content = {};
			m_name = {};
			m_full_name = {};
			m_depth--;
			return true;
		}
		else
		{
			throw DF0_MAKE_ERROR("Unclosed XML elements",
			                     errors::uninterpretable_data{});
		}
	}

	m_at_end = true;
	m_type = node_type::none;
	m_node_depth = -1;
	return false;
}

template<safety_policy safety_level, reader_policy policy>
bool reader<safety_level, policy>::move_to_first_attribute()
{
	if (m_type != node_type::element)
		return false;

	m_saved_element_name = m_name;
	m_saved_element_full_name = m_full_name;
	m_saved_element_content = m_content;

	m_attr_pos = m_attr_start;

	std::string_view attr_name;
	std::string_view attr_value;
	if (!parse_attribute_at(m_attr_pos, m_attr_end, attr_name, attr_value))
		return false;

	std::string_view local_name;
	split_name(attr_name, local_name);
	m_name = local_name;
	m_full_name = attr_name;
	m_content = attr_value;
	m_type = node_type::attribute;
	m_in_attributes = true;
	return true;
}

template<safety_policy safety_level, reader_policy policy>
bool reader<safety_level, policy>::move_to_next_attribute()
{
	if (!m_in_attributes)
		return false;

	std::string_view attr_name;
	std::string_view attr_value;
	if (!parse_attribute_at(m_attr_pos, m_attr_end, attr_name, attr_value))
		return false;

	std::string_view local_name;
	split_name(attr_name, local_name);
	m_name = local_name;
	m_full_name = attr_name;
	m_content = attr_value;
	m_type = node_type::attribute;
	return true;
}

template<safety_policy safety_level, reader_policy policy>
void reader<safety_level, policy>::move_to_element()
{
	if (!m_in_attributes)
		return;
	m_in_attributes = false;
	m_type = node_type::element;
	m_name = m_saved_element_name;
	m_full_name = m_saved_element_full_name;
	m_content = m_saved_element_content;
}

} // namespace native::inlined

} // namespace df0::xml

#endif // DF0_XML_NATIVE_INLINED_READER_HPP
