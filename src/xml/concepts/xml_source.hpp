/**************************************************************************/
/*                                                                        */
/*  DF-0: Data processing Framework with Zero-overhead                    */
/*                                                                        */
/*  Copyright (c) DF-0 Team               https://github.com/df0-io/df0   */
/*  SPDX-License-Identifier: AGPL-3.0-only OR LicenseRef-DF0-Commercial   */
/*                                                                        */
/**************************************************************************/

#ifndef DF0_XML_CONCEPTS_XML_SOURCE_HPP
#define DF0_XML_CONCEPTS_XML_SOURCE_HPP

#include "../../stream/concepts/contiguous_source.hpp"
#include "../../stream/concepts/seekable_stream_source.hpp"
#include "../../stream/concepts/unseekable_stream_source.hpp"

#include <concepts>
#include <string_view>

namespace df0::xml::concepts
{

/**
 * @brief Concept for a valid XML source.
 *
 * Satisfied by:
 *  - string-like sources convertible to `std::string_view`
 *    (contiguous in-memory XML, such as `std::string` or `const char*`),
 *  - `df0::stream::concepts::contiguous_source`,
 *  - `df0::stream::concepts::seekable_stream_source`,
 *  - `df0::stream::concepts::unseekable_stream_source`.
 *
 * This reuses the stream taxonomy from `[API-STREAM-SOURCE-TAXONOMY]`
 * rather than inventing XML-specific byte-source categories.
 *
 * @note Streaming source support in `df0::xml::cursor` is pending; the
 *       current implementation accepts these sources at the concept
 *       boundary but only compiles the string-like path.
 *
 * @tparam Source Candidate source type.
 */
template<typename Source>
concept xml_source =
    std::convertible_to<const Source&, std::string_view> ||
    df0::stream::concepts::contiguous_source<Source> ||
    df0::stream::concepts::seekable_stream_source<Source> ||
    df0::stream::concepts::unseekable_stream_source<Source>;

} // namespace df0::xml::concepts

#endif // DF0_XML_CONCEPTS_XML_SOURCE_HPP
