// SPDX-License-Identifier: MIT
#pragma once

#include <memory>
#include <string>

#include "CNAUI/util/ResourceBundle.hpp"

namespace cnaui::fxml
{
    /// A controller that wants to know where it comes from. A method `initialize` without
    /// parameters that is described in the TypeRegistry does as well. Describe this class as a base:
    /// `.base<fxml::Initializable>()`.
    class Initializable
    {
    public:
        virtual ~Initializable() = default;
        /// Called when everything is loaded and the fields are set. @p resources may be null.
        virtual void initialize(const std::string& location, const std::shared_ptr<util::ResourceBundle>& resources) = 0;
    };
}
