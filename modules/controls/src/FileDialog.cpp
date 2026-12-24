// SPDX-License-Identifier: MIT
#include "FileDialog.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>

#include "CNAUI/detail/UiThread.hpp"
#include "CNAUI/scene/control/Alert.hpp"
#include "CNAUI/scene/control/TextInputDialog.hpp"
#include "CNAUI/scene/layout/HBox.hpp"
#include "CNAUI/scene/layout/StackPane.hpp"
#include "CNAUI/scene/layout/VBox.hpp"
#include "CNAUI/stage/DirectoryChooser.hpp"

namespace cnaui::detail
{
    using namespace scene::control;
    using scene::input::KeyCode;
    using scene::input::KeyEvent;
    using scene::input::MouseButton;
    using scene::input::MouseEvent;
    using scene::layout::HBox;
    using scene::layout::Priority;
    using scene::layout::Region;
    using scene::layout::VBox;

    namespace
    {
        std::string textOf(const Path& path)
        {
            const auto text = path.u8string();
            return {text.begin(), text.end()};
        }
        Path pathOf(const std::string& text) { return {std::u8string(text.begin(), text.end())}; }

        std::string sizeText(std::uintmax_t bytes)
        {
            constexpr const char* units[] = {"B", "kB", "MB", "GB", "TB"};
            auto value = static_cast<double>(bytes);
            std::size_t unit = 0;
            for (; value >= 1000 && unit + 1 < std::size(units); ++unit)
                value /= 1000;
            char text[32];
            std::snprintf(text, sizeof text, unit == 0 || value >= 100 ? "%.0f %s" : "%.1f %s", value, units[unit]);
            return text;
        }

        class FileCell final : public ListCell<FileEntry>
        {
        public:
            FileCell()
            {
                getStyleClass().add("file-cell");
                icon_->getStyleClass().add("icon");
                size_->getStyleClass().add("size");
                size_->setMinWidth(Region::USE_PREF_SIZE);
                HBox::setHgrow(name_, Priority::ALWAYS);
                name_->setMaxWidth(Region::MAX_VALUE);
                row_->setAlignment(geometry::Pos::CENTER_LEFT);
                setContentDisplay(ContentDisplay::GRAPHIC_ONLY);
                setPrefWidth(0); // as wide as the list
                row_->prefWidthProperty().bind(widthProperty().map([this](double width) { return std::max(0.0, width - snappedLeftInset() - snappedRightInset()); }));
                auto place = std::make_shared<scene::layout::StackPane>(icon_); // the names begin at the same place
                place->setMinWidth(15);
                row_->getChildren().add(0, place);
            }

        protected:
            void updateItem(const FileEntry& item, bool empty) override
            {
                ListCell::updateItem(item, empty);
                setGraphic(empty ? nullptr : row_);
                if (empty)
                    return;
                name_->setText(textOf(item.path.filename()));
                size_->setText(item.directory ? "" : sizeText(item.size));
                icon_->pseudoClassStateChanged(css::PseudoClass::getPseudoClass("directory"), item.directory);
            }

        private:
            std::shared_ptr<Region> icon_ = std::make_shared<Region>();
            std::shared_ptr<Label> name_ = std::make_shared<Label>(), size_ = std::make_shared<Label>();
            std::shared_ptr<HBox> row_ = std::make_shared<HBox>(6, name_, size_);
        };

        /// Directories that people look for, as far as they exist.
        std::vector<std::pair<std::string, Path>> places()
        {
            std::vector<std::pair<std::string, Path>> result;
            std::error_code error;
#if defined(_WIN32)
            const char* home = std::getenv("USERPROFILE");
#else
            const char* home = std::getenv("HOME");
#endif
            if (home != nullptr && std::filesystem::is_directory(home, error))
            {
                result.emplace_back("Home", home);
                for (const char* name : {"Desktop", "Documents", "Downloads", "Music", "Pictures", "Videos"})
                    if (const Path path = Path(home) / name; std::filesystem::is_directory(path, error))
                        result.emplace_back(name, path);
            }
#if defined(_WIN32)
            for (char letter = 'A'; letter <= 'Z'; ++letter)
                if (const Path path = std::string(1, letter) + ":\\"; std::filesystem::is_directory(path, error))
                    result.emplace_back(path.string(), path);
#else
            result.emplace_back("File system", "/");
#endif
            return result;
        }
    }

    bool matchesPattern(const std::string& name, const std::vector<std::string>& patterns)
    {
        const auto same = [](char a, char b) { return std::tolower(static_cast<unsigned char>(a)) == std::tolower(static_cast<unsigned char>(b)); };
        const auto fits = [&](const auto& self, std::string_view text, std::string_view pattern) -> bool {
            for (; !pattern.empty(); pattern.remove_prefix(1), text.remove_prefix(1))
            {
                if (pattern.front() == '*')
                {
                    pattern.remove_prefix(std::min(pattern.find_first_not_of('*'), pattern.size()));
                    for (std::size_t skip = 0; skip <= text.size(); ++skip)
                        if (self(self, text.substr(skip), pattern))
                            return true;
                    return false;
                }
                if (text.empty() || (pattern.front() != '?' && !same(text.front(), pattern.front())))
                    return false;
            }
            return text.empty();
        };
        return std::ranges::any_of(patterns, [&](const std::string& pattern) { return pattern == "*.*" || fits(fits, name, pattern); });
    }

    FileDialog::FileDialog(FileRequest request, stage::Window* owner)
        : request_(std::move(request)), place_(std::make_shared<TextField>()), name_(std::make_shared<TextField>()), list_(std::make_shared<ListView<FileEntry>>()),
          hidden_(std::make_shared<CheckBox>("Hidden files")), up_(std::make_shared<Button>())
    {
        initOwner(owner);
        const bool saving = request_.kind == Kind::SAVE, folders = request_.kind == Kind::DIRECTORY;
        setTitle(!request_.title.empty() ? request_.title : saving ? "Save As" : folders ? "Select Folder" : "Open");
        setResizable(true);

        auto upIcon = std::make_shared<Region>();
        upIcon->getStyleClass().add("up-icon");
        up_->setGraphic(upIcon);
        up_->getStyleClass().add("up-button");
        up_->setOnAction([this] { go(directory_.parent_path()); });
        place_->setId("place");
        place_->setOnAction([this] { go(pathOf(place_->getText())); });
        auto top = std::make_shared<HBox>(6, up_, place_);
        HBox::setHgrow(place_, Priority::ALWAYS);
        if (saving || folders)
        {
            auto create = std::make_shared<Button>("New Folder");
            create->setId("new-folder");
            create->setOnAction([this] { createFolder(); });
            top->getChildren().add(create);
        }

        auto side = std::make_shared<VBox>();
        side->getStyleClass().add("places");
        for (const auto& [name, path] : places())
        {
            auto button = std::make_shared<Button>(name);
            button->setMaxWidth(Region::MAX_VALUE);
            button->setFocusTraversable(false);
            button->setOnAction([this, path] { go(path); });
            side->getChildren().add(button);
        }

        list_->setId("files");
        list_->setPrefSize(430, 300);
        list_->setCellFactory([](ListView<FileEntry>&) { return std::make_shared<FileCell>(); });
        if (request_.kind == Kind::OPEN_MULTIPLE)
            list_->getSelectionModel()->setSelectionMode(SelectionMode::MULTIPLE);
        list_->setPlaceholder(std::make_shared<Label>("Empty"));
        list_->getSelectionModel()->selectedItemProperty().addListener([this](const auto&, const FileEntry&, const FileEntry& now) {
            if (!now.path.empty() && (!now.directory || request_.kind == Kind::DIRECTORY))
                name_->setText(textOf(now.path.filename()));
        });
        list_->addEventHandler(MouseEvent::MOUSE_CLICKED, [this](MouseEvent& event) {
            if (event.getButton() != MouseButton::PRIMARY || event.getClickCount() != 2)
                return;
            const auto* pick = event.getPickResult().getIntersectedNode(); // not an empty row or the scroll bar
            while (pick != nullptr && dynamic_cast<const FileCell*>(pick) == nullptr)
                pick = pick->getParent();
            if (const auto* cell = dynamic_cast<const FileCell*>(pick); cell != nullptr && !cell->isEmpty())
                use(FileEntry(cell->getItem()));
        });
        list_->addEventFilter(KeyEvent::KEY_PRESSED, [this](KeyEvent& event) {
            const auto chosen = selection();
            if (event.getCode() == KeyCode::ENTER && chosen.size() == 1)
                use(chosen.front());
            else if (event.getCode() == KeyCode::BACK_SPACE)
                go(directory_.parent_path());
            else
                return;
            event.consume();
        });
        auto middle = std::make_shared<HBox>(8, side, list_);
        HBox::setHgrow(list_, Priority::ALWAYS);

        name_->setId("name");
        name_->setText(request_.fileName);
        auto label = std::make_shared<Label>(folders ? "Folder:" : "Name:");
        label->setMinWidth(Region::USE_PREF_SIZE);
        auto bottom = std::make_shared<HBox>(8, label, name_, hidden_);
        bottom->setAlignment(geometry::Pos::CENTER_LEFT);
        hidden_->setMinWidth(Region::USE_PREF_SIZE);
        HBox::setHgrow(name_, Priority::ALWAYS);
        hidden_->selectedProperty().addListener([this](const auto&, bool, bool) { refresh(); });
        if (!request_.filters.empty())
        {
            filters_ = std::make_shared<ComboBox<std::string>>();
            filters_->setId("filters");
            for (const auto& filter : request_.filters)
            {
                std::string all;
                for (const auto& extension : filter.getExtensions())
                    all += (all.empty() ? "" : ", ") + extension;
                filters_->getItems().add(filter.getDescription().find(all) != std::string::npos ? filter.getDescription() : filter.getDescription() + " (" + all + ")");
            }
            filters_->getSelectionModel()->select(std::clamp(request_.filter, 0, static_cast<int>(request_.filters.size()) - 1));
            filters_->getSelectionModel()->selectedIndexProperty().addListener([this](const auto&, int, int) { refresh(); });
            bottom->getChildren().add(2, filters_);
        }

        auto box = std::make_shared<VBox>(8, top, middle, bottom);
        VBox::setVgrow(middle, Priority::ALWAYS);
        auto& pane = *getDialogPane();
        pane.getStyleClass().add("file-dialog");
        pane.setContent(box);
        const ButtonType yes(saving ? "Save" : folders ? "Select" : "Open", ButtonBar::ButtonData::OK_DONE);
        pane.getButtonTypes().setAll(yes, ButtonType::CANCEL);
        // The button closes the dialog only if there is something to return.
        pane.lookupButton(yes)->addEventFilter(event::ActionEvent::ACTION, [this](event::ActionEvent& event) {
            event.consume();
            accept();
        });
        addEventHandler(DialogEvent::DIALOG_SHOWN, [this] {
            if (request_.kind != Kind::SAVE)
                return list_->requestFocus();
            name_->requestFocus();
            const auto dot = name_->getText().rfind('.');
            name_->selectRange(0, static_cast<int>(dot == std::string::npos || dot == 0 ? name_->getText().size() : dot));
        });
        directory_ = std::filesystem::absolute(request_.directory.empty() ? std::filesystem::current_path() : request_.directory).lexically_normal();
        if (!directory_.has_filename() && directory_.has_relative_path())
            directory_ = directory_.parent_path();
        refresh();
    }
    FileDialog::~FileDialog() = default;

    void FileDialog::open(const std::shared_ptr<FileDialog>& dialog, std::function<void(FileDialog&)> done)
    {
        // The dialog must not end while one of its own handlers runs.
        dialog->addEventHandler(DialogEvent::DIALOG_HIDDEN, [dialog = std::make_shared<std::shared_ptr<FileDialog>>(dialog), done = std::move(done)] {
            UiThread::instance().post([keep = std::exchange(*dialog, nullptr), done] {
                if (keep)
                    done(*keep);
            });
        });
        dialog->show();
    }

    void FileDialog::go(const Path& to)
    {
        std::error_code error;
        const Path target = (directory_ / to).lexically_normal();
        if (!std::filesystem::is_directory(target, error))
            return complain("There is no folder “" + textOf(target) + "”.");
        const Path before = directory_;
        directory_ = target.has_filename() || !target.has_relative_path() ? target : target.parent_path();
        if (request_.kind != Kind::SAVE)
            name_->clear();
        refresh();
        // On the way up the folder that was left is selected.
        for (int i = 0; i < list_->getItems().size(); ++i)
            if (list_->getItems().get(i).path == before)
            {
                list_->getSelectionModel()->clearAndSelect(i);
                list_->scrollTo(i);
            }
    }

    void FileDialog::refresh()
    {
        std::vector<FileEntry> entries;
        std::error_code error;
        const int filter = filterIndex();
        for (std::filesystem::directory_iterator it(directory_, std::filesystem::directory_options::skip_permission_denied, error), end; !error && it != end; it.increment(error))
        {
            std::error_code ignored;
            FileEntry entry{it->path(), it->is_directory(ignored)};
            const std::string name = textOf(entry.path.filename());
            if (name.starts_with('.') && !hidden_->isSelected())
                continue;
            if (!entry.directory)
            {
                if (request_.kind == Kind::DIRECTORY || (filter >= 0 && !matchesPattern(name, request_.filters[static_cast<std::size_t>(filter)].getExtensions())))
                    continue;
                entry.size = it->file_size(ignored);
                if (ignored)
                    entry.size = 0;
            }
            entries.push_back(std::move(entry));
        }
        const auto key = [](const FileEntry& entry) {
            std::string name = textOf(entry.path.filename());
            std::ranges::transform(name, name.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return std::tuple(!entry.directory, name, entry.path);
        };
        std::ranges::sort(entries, {}, key);
        list_->getSelectionModel()->clearSelection();
        list_->getItems().setAll(std::move(entries));
        if (list_->getItems().size() > 0)
            list_->scrollTo(0);
        place_->setText(textOf(directory_));
        up_->setDisable(!directory_.has_relative_path());
        if (error)
            complain("“" + textOf(directory_) + "” cannot be read: " + error.message());
    }

    std::vector<FileEntry> FileDialog::selection() const { return list_->getSelectionModel()->getSelectedItems().asVector(); }

    void FileDialog::use(const FileEntry& entry)
    {
        if (entry.directory)
            return go(entry.path);
        name_->setText(textOf(entry.path.filename()));
        accept();
    }

    void FileDialog::accept()
    {
        std::error_code error;
        std::vector<Path> files;
        for (const auto& entry : selection())
            if (!entry.directory)
                files.push_back(entry.path);
        if (request_.kind == Kind::OPEN_MULTIPLE && files.size() > 1)
            return choose(std::move(files));

        const std::string name = name_->getText();
        if (request_.kind == Kind::DIRECTORY)
        {
            const Path target = name.empty() ? directory_ : (directory_ / pathOf(name)).lexically_normal();
            return std::filesystem::is_directory(target, error) ? choose({target}) : complain("There is no folder “" + textOf(target) + "”.");
        }
        if (name.empty())
        {
            if (const auto chosen = selection(); chosen.size() == 1)
                go(chosen.front().path);
            return;
        }
        Path target = (directory_ / pathOf(name)).lexically_normal();
        if (std::filesystem::is_directory(target, error))
        {
            name_->clear();
            return go(target);
        }
        if (request_.kind != Kind::SAVE)
            return std::filesystem::exists(target, error) ? choose({target}) : complain("There is no file “" + textOf(target) + "”.");
        if (const int filter = filterIndex(); filter >= 0 && !target.has_extension())
            if (const auto& pattern = request_.filters[static_cast<std::size_t>(filter)].getExtensions().front(); pattern.starts_with("*.") && pattern.find_first_of("*?", 2) == std::string::npos)
                target += pathOf(pattern.substr(1));
        if (!std::filesystem::is_directory(target.parent_path(), error))
            return complain("There is no folder “" + textOf(target.parent_path()) + "”.");
        if (!std::filesystem::exists(target, error))
            return choose({target});
        const ButtonType replace("Replace", ButtonBar::ButtonData::OK_DONE);
        auto question = std::make_unique<Alert>(Alert::AlertType::CONFIRMATION, "“" + textOf(target.filename()) + "” exists already. Replace it?", std::vector<ButtonType>{replace, ButtonType::CANCEL});
        question->setHeaderText("");
        question->setTitle(getTitle());
        question->initOwner(ownWindow());
        question->setOnHidden([this, target, replace, raw = question.get()] {
            if (raw->getResult() == replace)
                choose({target});
        });
        question_ = std::move(question);
        question_->show();
    }

    void FileDialog::choose(std::vector<Path> files) { setResult(std::move(files)); }

    stage::Window* FileDialog::ownWindow() const
    {
        const auto& scene = getDialogPane()->getScene();
        return scene && scene->getWindow() != nullptr ? scene->getWindow() : getOwner();
    }

    void FileDialog::complain(const std::string& text)
    {
        if (!isShowing())
            return; // the list is empty then
        auto message = std::make_unique<Alert>(Alert::AlertType::ERROR, text);
        message->setHeaderText("");
        message->setTitle(getTitle());
        message->initOwner(ownWindow());
        question_ = std::move(message);
        question_->show();
    }

    void FileDialog::createFolder()
    {
        auto question = std::make_unique<TextInputDialog>("New Folder");
        question->setHeaderText("");
        question->setContentText("Name:");
        question->setTitle("New Folder");
        question->initOwner(ownWindow());
        question->setOnHidden([this, raw = question.get()] {
            if (!raw->getResult() || raw->getResult()->empty())
                return;
            const Path target = directory_ / pathOf(*raw->getResult());
            // The next message takes the place of this dialog, whose handler is still running.
            UiThread::instance().post([self = std::weak_ptr<scene::Node>(list_->weak_from_this()), this, target] {
                if (self.expired())
                    return;
                std::error_code error;
                if (std::filesystem::create_directory(target, error))
                    go(target);
                else
                    complain("The folder could not be created" + (error ? ": " + error.message() : std::string(": it exists already")) + ".");
            });
        });
        question_ = std::move(question);
        question_->show();
    }
}

namespace cnaui::stage
{
    using detail::FileDialog;
    using detail::FileRequest;

    namespace
    {
        void checkDirectory(const std::filesystem::path& directory, const char* what)
        {
            std::error_code error;
            if (!directory.empty() && !std::filesystem::is_directory(directory, error))
                throw std::invalid_argument(std::string(what) + ": the initial directory is not a directory: " + directory.string());
        }
        std::optional<std::filesystem::path> first(const std::optional<std::vector<std::filesystem::path>>& files)
        {
            return files && !files->empty() ? std::optional(files->front()) : std::nullopt;
        }
    }

    FileChooser::ExtensionFilter::ExtensionFilter(std::string description, std::vector<std::string> extensions) : description_(std::move(description)), extensions_(std::move(extensions))
    {
        if (description_.empty() || extensions_.empty() || std::ranges::any_of(extensions_, [](const auto& each) { return each.empty(); }))
            throw std::invalid_argument("FileChooser.ExtensionFilter: the description and the extensions must not be empty");
    }

    FileRequest FileChooser::request() const
    {
        checkDirectory(getInitialDirectory(), "FileChooser");
        FileRequest result;
        result.title = getTitle();
        result.directory = getInitialDirectory();
        result.fileName = getInitialFileName();
        result.filters = extensionFilters_.asVector();
        if (getSelectedExtensionFilter())
            result.filter = std::max(0, extensionFilters_.indexOf(*getSelectedExtensionFilter()));
        return result;
    }
    void FileChooser::filterUsed(int index)
    {
        if (index >= 0 && index < extensionFilters_.size())
            setSelectedExtensionFilter(extensionFilters_.get(index));
    }

    namespace
    {
        FileRequest as(FileRequest::Kind kind, FileRequest request)
        {
            request.kind = kind;
            return request;
        }
    }
    FileChooser::Answer FileChooser::ask(FileRequest request, Window* owner)
    {
        FileDialog dialog(std::move(request), owner);
        const auto files = dialog.showAndWait();
        if (files)
            filterUsed(dialog.filterIndex());
        return files;
    }
    void FileChooser::ask(FileRequest request, Window* owner, std::function<void(const Answer&)> done)
    {
        FileDialog::open(std::make_shared<FileDialog>(std::move(request), owner), [this, done = std::move(done)](FileDialog& dialog) {
            if (dialog.getResult())
                filterUsed(dialog.filterIndex());
            done(dialog.getResult());
        });
    }

    using Kind = FileRequest::Kind;
    std::optional<FileChooser::Path> FileChooser::showOpenDialog(Window* ownerWindow) { return first(ask(as(Kind::OPEN, request()), ownerWindow)); }
    std::vector<FileChooser::Path> FileChooser::showOpenMultipleDialog(Window* ownerWindow) { return ask(as(Kind::OPEN_MULTIPLE, request()), ownerWindow).value_or(std::vector<Path>()); }
    std::optional<FileChooser::Path> FileChooser::showSaveDialog(Window* ownerWindow) { return first(ask(as(Kind::SAVE, request()), ownerWindow)); }
    void FileChooser::showOpenDialog(Window* ownerWindow, std::function<void(std::optional<Path>)> done)
    {
        ask(as(Kind::OPEN, request()), ownerWindow, [done = std::move(done)](const Answer& files) { done(first(files)); });
    }
    void FileChooser::showOpenMultipleDialog(Window* ownerWindow, std::function<void(std::vector<Path>)> done)
    {
        ask(as(Kind::OPEN_MULTIPLE, request()), ownerWindow, [done = std::move(done)](const Answer& files) { done(files.value_or(std::vector<Path>())); });
    }
    void FileChooser::showSaveDialog(Window* ownerWindow, std::function<void(std::optional<Path>)> done)
    {
        ask(as(Kind::SAVE, request()), ownerWindow, [done = std::move(done)](const Answer& files) { done(first(files)); });
    }

    namespace
    {
        FileRequest directoryRequest(const DirectoryChooser& chooser)
        {
            checkDirectory(chooser.getInitialDirectory(), "DirectoryChooser");
            FileRequest result;
            result.kind = FileRequest::Kind::DIRECTORY;
            result.title = chooser.getTitle();
            result.directory = chooser.getInitialDirectory();
            return result;
        }
    }
    std::optional<std::filesystem::path> DirectoryChooser::showDialog(Window* ownerWindow) { return first(FileDialog(directoryRequest(*this), ownerWindow).showAndWait()); }
    void DirectoryChooser::showDialog(Window* ownerWindow, std::function<void(std::optional<std::filesystem::path>)> done)
    {
        FileDialog::open(std::make_shared<FileDialog>(directoryRequest(*this), ownerWindow), [done = std::move(done)](FileDialog& dialog) { done(first(dialog.getResult())); });
    }
}
