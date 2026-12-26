// SPDX-License-Identifier: MIT
#include "Sample.hpp"

namespace samples
{
    std::vector<Sample>& all()
    {
        static std::vector<Sample> samples;
        return samples;
    }
}
