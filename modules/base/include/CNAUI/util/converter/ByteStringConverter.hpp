// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>

#include "CNAUI/detail/BasicConverter.hpp"

namespace cnaui::util::converter
{
    using ByteStringConverter = detail::BasicConverter<std::int8_t>;
}
