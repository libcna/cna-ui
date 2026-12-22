// SPDX-License-Identifier: MIT
#pragma once

#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "CNAUI/stage/Window.hpp"

namespace cnaui::detail
{
    struct FileRequest;
}

namespace cnaui::stage
{
    /// Asks for files. The dialog is one of CNAUI, not the one of the system, and is shown inside the
    /// native window; that also works above a game.
    class FileChooser final
    {
    public:
        /// Which files are shown, such as `ExtensionFilter("Pictures", "*.png", "*.jpg")`. Upper and
        /// lower case are the same.
        class ExtensionFilter
        {
        public:
            /// Throws std::invalid_argument if something is empty.
            ExtensionFilter(std::string description, std::vector<std::string> extensions);
            template <typename... Extension>
                requires(sizeof...(Extension) > 0 && (std::convertible_to<Extension, std::string> && ...))
            explicit ExtensionFilter(std::string description, Extension... extensions) : ExtensionFilter(std::move(description), std::vector<std::string>{std::string(std::move(extensions))...})
            {
            }
            [[nodiscard]] const std::string& getDescription() const { return description_; }
            [[nodiscard]] const std::vector<std::string>& getExtensions() const { return extensions_; }
            friend bool operator==(const ExtensionFilter&, const ExtensionFilter&) = default;

        private:
            std::string description_;
            std::vector<std::string> extensions_;
        };
        using Path = std::filesystem::path;
        using SelectedFilter = std::optional<ExtensionFilter>;

        FileChooser() = default;
        CNAUI_PROPERTY(std::string, Title, title)
        /// Must exist, or the dialog throws std::invalid_argument; empty: the current directory.
        CNAUI_PROPERTY(Path, InitialDirectory, initialDirectory)
        CNAUI_PROPERTY(std::string, InitialFileName, initialFileName)
        [[nodiscard]] collections::ObservableList<ExtensionFilter>& getExtensionFilters() { return extensionFilters_; }
        /// The filter shown first, and afterwards the one the user has chosen.
        CNAUI_PROPERTY(SelectedFilter, SelectedExtensionFilter, selectedExtensionFilter)

        /// These return when the user has chosen; nothing if they did not. Only in standalone
        /// applications, as Stage::showAndWait().
        /// @{
        std::optional<Path> showOpenDialog(Window* ownerWindow);
        std::vector<Path> showOpenMultipleDialog(Window* ownerWindow);
        /// Asks before a file is replaced. A name without an extension gets the one of the filter.
        std::optional<Path> showSaveDialog(Window* ownerWindow);
        /// @}
        /// Not part of JavaFX: these return at once and call @p done later, also inside a game. The
        /// chooser must exist until then.
        /// @{
        void showOpenDialog(Window* ownerWindow, std::function<void(std::optional<Path>)> done);
        void showOpenMultipleDialog(Window* ownerWindow, std::function<void(std::vector<Path>)> done);
        void showSaveDialog(Window* ownerWindow, std::function<void(std::optional<Path>)> done);
        /// @}

    private:
        using Answer = std::optional<std::vector<Path>>;
        [[nodiscard]] detail::FileRequest request() const;
        Answer ask(detail::FileRequest request, Window* owner);
        void ask(detail::FileRequest request, Window* owner, std::function<void(const Answer&)> done);
        void filterUsed(int index);
        css::OwnedProperty<std::string> title_{this, "title", ""};
        css::OwnedProperty<Path> initialDirectory_{this, "initialDirectory", {}};
        css::OwnedProperty<std::string> initialFileName_{this, "initialFileName", ""};
        css::OwnedProperty<SelectedFilter> selectedExtensionFilter_{this, "selectedExtensionFilter", std::nullopt};
        collections::ObservableList<ExtensionFilter> extensionFilters_;
    };
}
