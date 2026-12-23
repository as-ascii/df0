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
 * @brief Forward-only, non-cached XML reader.
 *
 * This is an alias for the native inlined XML reader. Selecting
 * `reader_policy::lenient` enables best-effort recovery for malformed input
 * without allocating a repaired document.
 *
 * @tparam safety_level The safety policy to use.
 * @tparam policy        Strict or lenient malformed-input behaviour.
 * @warning This is a single-pass reader. Once the reader advances, previous
 *          nodes cannot be revisited.
 * @sa @ref xml_parsing_example.cpp "XML parsing example"
 */
template<
	safety_policy safety_level = default_safety_level,
	native::inlined::reader_policy policy = native::inlined::reader_policy::strict>
using reader = native::inlined::reader<safety_level, policy>;

} // namespace df0::xml

#endif // DF0_XML_READER_H
