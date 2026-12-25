/**************************************************************************/
/*                                                                        */
/*  DF-0: Data processing Framework with Zero-overhead                    */
/*                                                                        */
/*  Copyright (c) DF-0 Team               https://github.com/df0-io/df0   */
/*  SPDX-License-Identifier: AGPL-3.0-only OR LicenseRef-DF0-Commercial   */
/*                                                                        */
/**************************************************************************/

#ifndef DF0_XML_EVENT_HPP
#define DF0_XML_EVENT_HPP

#include <string_view>

namespace df0::xml
{

/**
 * @brief Event emitted when an XML element is opened.
 *
 * @note All `string_view` members point into the underlying source payload.
 *       Their lifetime is bound to the source handed to the cursor.
 */
struct begin_element
{
	std::string_view name;
	std::string_view full_name;
	std::string_view attributes_raw;
	int depth = 0;
};

/** @brief Event emitted when an XML element is closed. */
struct end_element
{
	std::string_view name;
	std::string_view full_name;
	int depth = 0;
};

/**
 * @brief Event emitted for character data between tags.
 *
 * @note A logical XML text run may be emitted as multiple `text` events.
 *       Predefined XML entities (`&amp;`, `&lt;`, `&gt;`, `&quot;`,
 *       `&apos;`) are decoded and may be delivered as separate events.
 *       Receivers must concatenate consecutive `text` events when a
 *       single logical text value is required.
 */
struct text
{
	std::string_view content;
	int depth = 0;
};

/** @brief Event emitted for CDATA sections. */
struct cdata
{
	std::string_view content;
	int depth = 0;
};

/** @brief Event emitted for XML comments. */
struct comment
{
	std::string_view content;
	int depth = 0;
};

/** @brief Event emitted for processing instructions. */
struct processing_instruction
{
	std::string_view name;
	int depth = 0;
};

/** @brief Event emitted for the XML declaration `<?xml ... ?>`. */
struct xml_declaration
{
	std::string_view name;
	int depth = 0;
};

/** @brief Event emitted for a `<!DOCTYPE ...>` declaration. */
struct doctype
{
	int depth = 0;
};

} // namespace df0::xml

#endif // DF0_XML_EVENT_HPP
