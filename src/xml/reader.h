/**************************************************************************/
/*                                                                        */
/*  DF-0: Data processing Framework with Zero-overhead                    */
/*                                                                        */
/*  Copyright (c) DF-0 Team               https://github.com/df0-io/df0   */
/*  SPDX-License-Identifier: AGPL-3.0-only OR LicenseRef-DF0-Commercial   */
/*                                                                        */
/**************************************************************************/

/**************************************************************************/
/*                                                                        */
/*  DF-0: Data processing Framework with Zero-overhead                    */
/*                                                                        */
/*  Copyright (c) DF-0 Team               https://github.com/df0-io/df0   */
/*  SPDX-License-Identifier: AGPL-3.0-only OR LicenseRef-DF0-Commercial   */
/*                                                                        */
/**************************************************************************/

#ifndef DF0_XML_READER_H
#define DF0_XML_READER_H

#include "native/inlined/reader.hpp"

namespace df0::xml
{

/**
 * @brief Compatibility alias for the string-view XML cursor.
 *
 * Resolves to `cursor<std::string_view, safety_level, policy>`. This is
 * kept for source compatibility; the primary streaming XML type is
 * `xml::cursor`. Selecting `reader_policy::lenient` enables best-effort
 * recovery for malformed input without allocating a repaired document.
 *
 * @tparam safety_level The safety policy to use.
 * @tparam policy        Strict or lenient malformed-input behaviour.
 * @warning This is a single-pass cursor. Once it advances, previous
 *          nodes cannot be revisited.
 * @sa cursor
 * @sa @ref xml_parsing_example.cpp "XML parsing example"
 */
template<
	safety_policy safety_level = default_safety_level,
	native::inlined::reader_policy policy = native::inlined::reader_policy::strict>
using reader = native::inlined::cursor<std::string_view, safety_level, policy>;

} // namespace df0::xml

#endif // DF0_XML_READER_H
