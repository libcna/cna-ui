// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/scene/control/Button.hpp"
#include "CNAUI/scene/control/CheckBox.hpp"
#include "CNAUI/scene/control/ComboBox.hpp"
#include "CNAUI/scene/control/Dialog.hpp"
#include "CNAUI/scene/control/ListView.hpp"
#include "CNAUI/scene/control/TextField.hpp"
#include "CNAUI/stage/FileChooser.hpp"

namespace cnaui::scene::control
{
    class Alert;
}

namespace cnaui::detail
{
    using Path = std::filesystem::path;

    /// What a dialog for files asks for.
    struct FileRequest
    {
        enum class Kind { OPEN, OPEN_MULTIPLE, SAVE, DIRECTORY };
        Kind kind = Kind::OPEN;
        std::string title;
        Path directory;
        std::string fileName;
        std::vector<stage::FileChooser::ExtensionFilter> filters;
        int filter = 0;
    };

    /// Whether a name fits one of the patterns, which may contain `*` and `?`.
    [[nodiscard]] bool matchesPattern(const std::string& name, const std::vector<std::string>& patterns);

    struct FileEntry
    {
        Path path;
        bool directory = false;
        std::uintmax_t size = 0;
        friend bool operator==(const FileEntry&, const FileEntry&) = default;
    };

    /// The dialog of FileChooser and DirectoryChooser.
    class FileDialog final : public scene::control::Dialog<std::vector<Path>>
    {
    public:
        explicit FileDialog(FileRequest request, stage::Window* owner);
        ~FileDialog() override;
        [[nodiscard]] int filterIndex() const { return filters_ ? filters_->getSelectionModel()->getSelectedIndex() : -1; }
        /// Shows the dialog and keeps it until it is closed.
        static void open(const std::shared_ptr<FileDialog>& dialog, std::function<void(FileDialog&)> done);

    private:
        using Kind = FileRequest::Kind;
        void go(const Path& directory);
        void refresh();
        void use(const FileEntry& entry);
        void accept();
        void choose(std::vector<Path> files);
        void complain(const std::string& text);
        void createFolder();
        /// The window of this dialog, which owns its questions: owned by the window below, a question and this dialog
        /// would keep the input from each other.
        [[nodiscard]] stage::Window* ownWindow() const;
        [[nodiscard]] std::vector<FileEntry> selection() const;
        FileRequest request_;
        Path directory_;
        std::shared_ptr<scene::control::TextField> place_, name_;
        std::shared_ptr<scene::control::ListView<FileEntry>> list_;
        std::shared_ptr<scene::control::ComboBox<std::string>> filters_;
        std::shared_ptr<scene::control::CheckBox> hidden_;
        std::shared_ptr<scene::control::Button> up_;
        std::unique_ptr<scene::control::DialogBase> question_;
    };
}
