// SPDX-License-Identifier: MIT
// A small text editor: opens and saves files that are chosen in a dialog.
#include <CNAUI/application/Application.hpp>
#include <CNAUI/scene/control/Alert.hpp>
#include <CNAUI/scene/control/Label.hpp>
#include <CNAUI/scene/control/MenuBar.hpp>
#include <CNAUI/scene/control/TextArea.hpp>
#include <CNAUI/scene/layout/BorderPane.hpp>
#include <CNAUI/stage/DirectoryChooser.hpp>
#include <CNAUI/stage/FileChooser.hpp>
#include <CNAUI/stage/Screen.hpp>

#include <algorithm>
#include <fstream>
#include <iterator>

using namespace cnaui;
using namespace cnaui::scene::control;
using scene::input::KeyCombination;
using stage::FileChooser;

class TextEditor : public application::Application
{
public:
    void start(stage::Stage& stage) override
    {
        stage_ = &stage;
        chooser_.getExtensionFilters().addAll(FileChooser::ExtensionFilter("Text files", "*.txt", "*.md"), FileChooser::ExtensionFilter("Sources", "*.cpp", "*.hpp"),
                                              FileChooser::ExtensionFilter("All files", "*.*"));
        const auto item = [](const std::string& text, const std::string& keys, auto action) {
            auto result = std::make_shared<MenuItem>(text);
            if (!keys.empty())
                result->setAccelerator(KeyCombination::keyCombination(keys));
            result->setOnAction(action);
            return result;
        };
        auto file = std::make_shared<Menu>("_File");
        file->getItems().addAll(item("_Open…", "Shortcut+O", [this] { open(); }), item("_Save as…", "Shortcut+S", [this] { save(); }),
                                item("Choose _folder…", "", [this] { chooseFolder(); }), std::make_shared<SeparatorMenuItem>(), item("_Quit", "Shortcut+Q", [] { application::Platform::exit(); }));
        auto view = std::make_shared<Menu>("_View");
        view->getItems().add(item("_Full screen", "F11", [this] { stage_->setFullScreen(!stage_->isFullScreen()); }));

        status_->setPadding(geometry::Insets(4, 8, 4, 8));
        auto root = std::make_shared<scene::layout::BorderPane>();
        root->setTop(std::make_shared<MenuBar>(file, view));
        root->setCenter(text_);
        root->setBottom(status_);
        stage.setTitle("CNAUI text editor");
        const auto screen = stage::Screen::getPrimary().getVisualBounds();
        stage.setScene(std::make_shared<scene::Scene>(root, std::min(820.0, screen.getWidth()), std::min(560.0, screen.getHeight())));
        stage.show();
        status_->setText("Ctrl+O opens a file.");
    }

private:
    void open()
    {
        const auto path = chooser_.showOpenDialog(stage_);
        if (!path)
            return;
        std::ifstream in(*path, std::ios::binary);
        text_->setText({std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()});
        chooser_.setInitialDirectory(path->parent_path());
        chooser_.setInitialFileName(path->filename().string());
        status_->setText(path->string());
    }
    void save()
    {
        const auto path = chooser_.showSaveDialog(stage_);
        if (!path)
            return;
        std::ofstream out(*path, std::ios::binary);
        out << text_->getText();
        out.close();
        if (!out)
            Alert(Alert::AlertType::ERROR, "The file could not be written.").showAndWait();
        else
            status_->setText(path->string() + " saved");
    }
    void chooseFolder()
    {
        stage::DirectoryChooser folders;
        if (const auto path = folders.showDialog(stage_))
        {
            chooser_.setInitialDirectory(*path);
            status_->setText("Files are looked for in " + path->string());
        }
    }

    stage::Stage* stage_ = nullptr;
    FileChooser chooser_;
    std::shared_ptr<TextArea> text_ = std::make_shared<TextArea>();
    std::shared_ptr<Label> status_ = std::make_shared<Label>();
};

int main(int argc, char** argv) { return application::Application::launch<TextEditor>(argc, argv); }
