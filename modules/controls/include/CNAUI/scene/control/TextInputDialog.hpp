// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/control/Dialog.hpp"
#include "CNAUI/scene/control/TextField.hpp"

namespace cnaui::scene::control
{
    /// Asks for a line of text.
    class TextInputDialog : public Dialog<std::string>
    {
    public:
        explicit TextInputDialog(const std::string& defaultValue = {});
        [[nodiscard]] const std::shared_ptr<TextField>& getEditor() const { return editor_; }
        [[nodiscard]] const std::string& getDefaultValue() const { return defaultValue_; }

    private:
        std::shared_ptr<TextField> editor_;
        std::string defaultValue_;
    };
}
