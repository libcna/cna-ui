// SPDX-License-Identifier: MIT
// Notes.java in this directory, ported to CNAUI. The statements are in the same order as in the original, so the
// two files can be read next to each other. docs/development/porting.md explains the differences.
#include <algorithm>
#include <ctime>
#include <sstream>

#include <CNAUI/animation/Animation.hpp>
#include <CNAUI/animation/KeyFrame.hpp>
#include <CNAUI/animation/Timeline.hpp>
#include <CNAUI/application/Application.hpp>
#include <CNAUI/beans/binding/Bindings.hpp>
#include <CNAUI/beans/property/BooleanProperty.hpp>
#include <CNAUI/beans/property/SimpleBooleanProperty.hpp>
#include <CNAUI/geometry/Insets.hpp>
#include <CNAUI/geometry/Pos.hpp>
#include <CNAUI/scene/Scene.hpp>
#include <CNAUI/scene/control/Alert.hpp>
#include <CNAUI/scene/control/Button.hpp>
#include <CNAUI/scene/control/ButtonBar.hpp>
#include <CNAUI/scene/control/ButtonType.hpp>
#include <CNAUI/scene/control/CheckBox.hpp>
#include <CNAUI/scene/control/ComboBox.hpp>
#include <CNAUI/scene/control/Label.hpp>
#include <CNAUI/scene/control/SplitPane.hpp>
#include <CNAUI/scene/control/TextArea.hpp>
#include <CNAUI/scene/control/TextField.hpp>
#include <CNAUI/scene/control/TextInputDialog.hpp>
#include <CNAUI/scene/control/ToolBar.hpp>
#include <CNAUI/scene/control/TreeCell.hpp>
#include <CNAUI/scene/control/TreeItem.hpp>
#include <CNAUI/scene/control/TreeView.hpp>
#include <CNAUI/scene/input/KeyCode.hpp>
#include <CNAUI/scene/input/KeyCodeCombination.hpp>
#include <CNAUI/scene/input/KeyCombination.hpp>
#include <CNAUI/scene/layout/BorderPane.hpp>
#include <CNAUI/scene/layout/HBox.hpp>
#include <CNAUI/scene/layout/Priority.hpp>
#include <CNAUI/scene/layout/Region.hpp>
#include <CNAUI/scene/paint/Color.hpp>
#include <CNAUI/scene/text/Font.hpp>
#include <CNAUI/stage/Stage.hpp>
#include <CNAUI/util/Duration.hpp>

using namespace cnaui::animation;
using namespace cnaui::application;
using namespace cnaui::beans::binding;
using namespace cnaui::beans::property;
using namespace cnaui::geometry;
using namespace cnaui::scene;
using namespace cnaui::scene::control;
using namespace cnaui::scene::input;
using namespace cnaui::scene::layout;
using namespace cnaui::scene::text;
using namespace cnaui::stage;
using namespace cnaui::util;

/// A folder has no text; a note has.
class Entry
{
public:
    Entry(std::string title, std::string text, bool folder) : title_(std::move(title)), text_(std::move(text)), folder_(folder) {}
    const std::string& getTitle() const { return title_; }
    const std::string& getText() const { return text_; }
    void setText(std::string value) { text_ = std::move(value); }
    bool isFolder() const { return folder_; }

private:
    std::string title_;
    std::string text_;
    bool folder_;
};
// Java objects are references; in C++ the entries are shared.
using EntryPtr = std::shared_ptr<Entry>;
using EntryItem = std::shared_ptr<TreeItem<EntryPtr>>;

class Notes : public Application
{
    std::shared_ptr<TreeView<EntryPtr>> tree = std::make_shared<TreeView<EntryPtr>>();
    std::shared_ptr<TextArea> editor = std::make_shared<TextArea>();
    SimpleBooleanProperty changed{false};
    EntryItem shown;

    static EntryItem item(const std::string& title, const std::string& text, bool folder) { return std::make_shared<TreeItem<EntryPtr>>(std::make_shared<Entry>(title, text, folder)); }

public:
    void start(Stage& stage) override
    {
        EntryItem root = item("Notes", "", true);
        EntryItem work = item("Work", "", true);
        work->getChildren().add(item("Meeting", "Agenda:\n- budget\n- schedule", false));
        work->getChildren().add(item("Ideas", "A port of the user interface.", false));
        EntryItem home = item("Home", "", true);
        home->getChildren().add(item("Shopping", "milk, bread, apples", false));
        root->getChildren().add(work);
        root->getChildren().add(home);
        root->setExpanded(true);
        work->setExpanded(true);
        tree->setRoot(root);
        tree->setShowRoot(false);
        class EntryCell : public TreeCell<EntryPtr>
        {
        protected:
            void updateItem(const EntryPtr& entry, bool empty) override
            {
                TreeCell::updateItem(entry, empty);
                setText(empty || entry == nullptr ? "" : entry->getTitle());
                setStyle(!empty && entry != nullptr && entry->isFolder() ? "-fx-font-weight: bold;" : "");
            }
        };
        tree->setCellFactory([](auto&) { return std::make_shared<EntryCell>(); });

        // The editor shows the selected note and keeps its text when another one is selected.
        editor->setWrapText(true);
        editor->setPromptText("Select a note");
        editor->setDisable(true);
        tree->getSelectionModel()->selectedItemProperty().addListener([this](const auto&, const EntryItem&, const EntryItem& selected) {
            keep();
            shown = selected != nullptr && !selected->getValue()->isFolder() ? selected : nullptr;
            editor->setDisable(shown == nullptr);
            editor->setText(shown == nullptr ? "" : shown->getValue()->getText());
        });
        editor->textProperty().addListener([this](const auto&, const std::string&, const std::string& text) {
            if (shown != nullptr && text != shown->getValue()->getText())
                changed.set(true);
        });

        // Tools: a new note, the size of the letters, and saving.
        auto add = std::make_shared<Button>("New note");
        add->setOnAction([=, this, &stage] {
            TextInputDialog dialog("Untitled");
            dialog.setHeaderText("The title of the note");
            dialog.initOwner(&stage);
            if (const auto title = dialog.showAndWait(); title && !isBlank(*title))
            {
                EntryItem selected = tree->getSelectionModel()->getSelectedItem();
                EntryItem folder = selected == nullptr ? root->getChildren().get(0) : selected->getValue()->isFolder() ? selected : selected->getParent();
                EntryItem created = item(*title, "", false);
                folder->getChildren().add(created);
                folder->setExpanded(true);
                tree->getSelectionModel()->select(created);
                changed.set(true);
                editor->requestFocus();
            }
        });
        auto size = std::make_shared<ComboBox<int>>();
        size->getItems().addAll(11, 13, 16, 20);
        size->setValue(13);
        editor->fontProperty().bind(Bindings::createObjectBinding([size = size.get()] { return Font::font(size->getValue()); }, size->valueProperty()));
        auto wrap = std::make_shared<CheckBox>("Wrap lines");
        wrap->selectedProperty().bindBidirectional(editor->wrapTextProperty());
        auto save = std::make_shared<Button>("Save");
        save->disableProperty().bind(changed.not_());
        save->setOnAction([this] {
            keep();
            changed.set(false);
        });
        auto search = std::make_shared<TextField>();
        search->setPromptText("Find in the note");
        search->setOnAction([this, search = search.get()] {
            const std::string text = toLowerCase(editor->getText()), wanted = toLowerCase(search->getText());
            auto at = text.find(wanted, static_cast<std::size_t>(editor->getCaretPosition()));
            if (at == std::string::npos)
                at = text.find(wanted);
            if (at != std::string::npos && !wanted.empty())
            {
                editor->selectRange(static_cast<int>(at), static_cast<int>(at + wanted.size()));
                editor->requestFocus();
            }
        });
        auto spring = std::make_shared<Region>();
        HBox::setHgrow(spring, Priority::ALWAYS);
        auto tools = std::make_shared<ToolBar>(add, save, std::make_shared<Label>("Size:"), size, wrap, spring, search);

        // The status line counts words and shows the time.
        auto words = std::make_shared<Label>();
        words->textProperty().bind(Bindings::createStringBinding(
            [this] {
                std::istringstream text(editor->getText());
                int count = 0;
                for (std::string word; text >> word;)
                    ++count;
                return std::to_string(count) + " words, " + std::to_string(editor->getText().length()) + " characters";
            },
            editor->textProperty()));
        auto state = std::make_shared<Label>();
        state->textProperty().bind(Bindings::when(changed).then("Changed").otherwise("Saved"));
        state->textFillProperty().bind(Bindings::when(changed).then(paint::Paint(paint::Color::FIREBRICK)).otherwise(paint::Color::GRAY));
        auto clock = std::make_shared<Label>();
        auto ticking = std::make_shared<Timeline>(KeyFrame(Duration::ZERO, [clock = clock.get()] { clock->setText(now()); }), KeyFrame(Duration::seconds(1)));
        ticking->setCycleCount(Animation::INDEFINITE);
        ticking->play();
        auto gap = std::make_shared<Region>();
        HBox::setHgrow(gap, Priority::ALWAYS);
        auto status = std::make_shared<HBox>(12, words, state, gap, clock);
        status->setPadding(Insets(3, 8, 3, 8));
        status->setAlignment(Pos::CENTER_LEFT);

        auto split = std::make_shared<SplitPane>(tree, editor);
        split->setDividerPositions(0.3);
        auto pane = std::make_shared<BorderPane>(split, tools, nullptr, status, nullptr);
        auto scene = std::make_shared<Scene>(pane, 760, 440);
        scene->getAccelerators().put(KeyCodeCombination(KeyCode::S, KeyCombination::SHORTCUT_DOWN), [save] { save->fire(); });
        scene->getAccelerators().put(KeyCodeCombination(KeyCode::F, KeyCombination::SHORTCUT_DOWN), [search] { search->requestFocus(); });

        // Closing with unsaved changes asks first.
        stage.setOnCloseRequest([this, save, &stage](WindowEvent& event) {
            if (!changed.get())
                return;
            ButtonType discard("Discard", ButtonBar::ButtonData::NO);
            Alert alert(Alert::AlertType::CONFIRMATION, "Save the changes before closing?", ButtonType::YES, discard, ButtonType::CANCEL);
            alert.initOwner(&stage);
            ButtonType answer = alert.showAndWait().value_or(ButtonType::CANCEL);
            if (answer == ButtonType::CANCEL)
                event.consume();
            else if (answer == ButtonType::YES)
                save->fire();
        });
        stage.titleProperty().bind(Bindings::when(changed).then("Notes *").otherwise("Notes"));
        stage.setScene(scene);
        stage.show();
        tree->getSelectionModel()->select(work->getChildren().get(0));
    }

private:
    /// Puts the text of the editor into the note that is shown.
    void keep()
    {
        if (shown != nullptr)
            shown->getValue()->setText(editor->getText());
    }

    // In place of methods of java.lang.String and java.time.
    static std::string toLowerCase(std::string text)
    {
        std::ranges::transform(text, text.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return text;
    }
    static bool isBlank(const std::string& text) { return text.find_first_not_of(" \t\n") == std::string::npos; }
    static std::string now()
    {
        // The local time of the C library: std::chrono::current_zone() needs a database of time zones, which a page on the
        // web does not have.
        const std::time_t time = std::time(nullptr);
        char text[8] = {};
        std::strftime(text, sizeof text, "%H:%M", std::localtime(&time)); // NOLINT(concurrency-mt-unsafe): the UI thread only
        return text;
    }
};

int main(int argc, char** argv)
{
    return Application::launch<Notes>(argc, argv);
}
