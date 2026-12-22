// SPDX-License-Identifier: MIT
#pragma once

#include <stdexcept>

namespace cnaui::fxml
{
    /// An FXML document that cannot be loaded. The message begins with the file and the line.
    class LoadException : public std::runtime_error
    {
    public:
        using std::runtime_error::runtime_error;
    };
}
