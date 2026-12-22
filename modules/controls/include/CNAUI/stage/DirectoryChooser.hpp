// SPDX-License-Identifier: MIT
#pragma once

#include <filesystem>
#include <functional>
#include <optional>
#include <string>

#include "CNAUI/stage/Window.hpp"

namespace cnaui::stage
{
    /// Asks for a directory; see FileChooser.
    class DirectoryChooser final
    {
    public:
        DirectoryChooser() = default;
        CNAUI_PROPERTY(std::string, Title, title)
        /// Must exist, or the dialog throws std::invalid_argument; empty: the current directory.
        CNAUI_PROPERTY(std::filesystem::path, InitialDirectory, initialDirectory)

        /// Returns when the user has chosen; nothing if they did not. Only in standalone applications.
        std::optional<std::filesystem::path> showDialog(Window* ownerWindow);
        /// Not part of JavaFX: returns at once and calls @p done later, also inside a game.
        void showDialog(Window* ownerWindow, std::function<void(std::optional<std::filesystem::path>)> done);

    private:
        css::OwnedProperty<std::string> title_{this, "title", ""};
        css::OwnedProperty<std::filesystem::path> initialDirectory_{this, "initialDirectory", {}};
    };
}
