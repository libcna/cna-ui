// SPDX-License-Identifier: MIT
#include "UiFixture.hpp"

#include <fstream>

#include "../../modules/controls/src/FileDialog.hpp"
#include "CNAUI/scene/layout/Pane.hpp"
#include "CNAUI/stage/DirectoryChooser.hpp"

using namespace cnaui::scene::control;
using cnaui::stage::DirectoryChooser;
using cnaui::stage::FileChooser;
using cnaui::stage::Window;
using Path = std::filesystem::path;

class FileChoosers : public cnaui::test::UiTest
{
protected:
    FileChoosers() : root(std::filesystem::temp_directory_path() / ("cnaui-files-" + std::to_string(::testing::UnitTest::GetInstance()->random_seed()) + "-" + std::to_string(getpid())))
    {
        std::filesystem::create_directories(root / "Sub");
        for (const char* name : {"b.txt", "A.txt", "c.PNG", ".hidden", "Sub/d.txt"})
            std::ofstream(root / name) << "x";
        chooser.setInitialDirectory(root);
        show(std::make_shared<cnaui::scene::layout::Pane>(), 800, 600);
    }
    ~FileChoosers() override
    {
        std::error_code error;
        std::filesystem::remove_all(root, error);
    }
    [[nodiscard]] std::shared_ptr<cnaui::scene::Scene> top() const { return host.layers().back()->getScene(); }
    template <typename T>
    std::shared_ptr<T> find(const std::string& selector)
    {
        return std::dynamic_pointer_cast<T>(top()->lookup(selector));
    }
    std::string names()
    {
        std::string result;
        for (const auto& entry : find<ListView<cnaui::detail::FileEntry>>("#files")->getItems())
            result += entry.path.filename().string() + " ";
        return result;
    }
    void fire(const std::string& text)
    {
        for (const auto& node : top()->getRoot()->lookupAll(".button"))
            if (auto button = std::dynamic_pointer_cast<Button>(node); button && button->getText() == text)
            {
                button->fire();
                return frame();
            }
        ADD_FAILURE() << "no button " << text;
    }
    Path root;
    FileChooser chooser;
};

TEST_F(FileChoosers, Open)
{
    chooser.getExtensionFilters().addAll(FileChooser::ExtensionFilter("Text", "*.txt"), FileChooser::ExtensionFilter("Pictures", "*.png", "*.jpg"));
    std::optional<Path> result;
    int calls = 0;
    chooser.showOpenDialog(&stage, [&](std::optional<Path> file) {
        result = std::move(file);
        ++calls;
    });
    frame();
    EXPECT_EQ(names(), "Sub A.txt b.txt ");
    const auto filters = find<ComboBox<std::string>>("#filters");
    EXPECT_EQ(filters->getItems().get(1), "Pictures (*.png, *.jpg)");
    filters->getSelectionModel()->select(1);
    frame();
    EXPECT_EQ(names(), "Sub c.PNG ");

    fire("Open"); // nothing is chosen
    EXPECT_EQ(calls, 0);
    find<TextField>("#name")->setText("nothing.png");
    fire("Open");
    ASSERT_EQ(host.layers().size(), 2U); // a message
    fire("OK");
    ASSERT_EQ(host.layers().size(), 1U);
    find<ListView<cnaui::detail::FileEntry>>("#files")->getSelectionModel()->select(1);
    EXPECT_EQ(find<TextField>("#name")->getText(), "c.PNG");
    fire("Open");
    EXPECT_EQ(calls, 1);
    EXPECT_EQ(result, root / "c.PNG");
    EXPECT_EQ(chooser.getSelectedExtensionFilter()->getDescription(), "Pictures");
    EXPECT_TRUE(host.layers().empty());

    chooser.showOpenDialog(&stage, [&](std::optional<Path> file) { result = std::move(file); });
    frame();
    EXPECT_EQ(names(), "Sub c.PNG ");
    fire("Cancel");
    EXPECT_FALSE(result.has_value());
}

TEST_F(FileChoosers, MouseAndKeys)
{
    std::vector<Path> result;
    chooser.showOpenMultipleDialog(&stage, [&](std::vector<Path> files) { result = std::move(files); });
    frame();
    const auto list = find<ListView<cnaui::detail::FileEntry>>("#files");
    const auto row = [&](double y) { return list->localToScreen(Point2D(60, y)); };
    click(row(10));
    click(row(10)); // the folder
    EXPECT_EQ(names(), "d.txt ");
    list->requestFocus();
    type(KeyCode::BACK_SPACE);
    EXPECT_EQ(names(), "Sub A.txt b.txt c.PNG ");
    EXPECT_EQ(list->getSelectionModel()->getSelectedIndex(), 0);
    click(row(list->getHeight() - 5)); // below the last file
    click(row(list->getHeight() - 5));
    EXPECT_EQ(host.layers().size(), 1U);
    find<CheckBox>(".check-box")->setSelected(true);
    EXPECT_EQ(names(), "Sub .hidden A.txt b.txt c.PNG ");
    list->getSelectionModel()->clearAndSelect(2);
    list->getSelectionModel()->select(3);
    fire("Open");
    EXPECT_EQ(result, (std::vector<Path>{root / "A.txt", root / "b.txt"}));
}

TEST_F(FileChoosers, Save)
{
    chooser.getExtensionFilters().add(FileChooser::ExtensionFilter("Text", "*.txt"));
    chooser.setInitialFileName("b");
    std::optional<Path> result;
    const auto done = [&](std::optional<Path> file) { result = std::move(file); };
    chooser.showSaveDialog(&stage, done);
    frame();
    fire("Save"); // b.txt exists
    ASSERT_EQ(host.layers().size(), 2U);
    EXPECT_EQ(dynamic_cast<cnaui::stage::Stage&>(*host.layers().back()).getOwner(), host.layers().front());
    fire("Cancel");
    EXPECT_EQ(host.layers().size(), 1U);
    fire("Save");
    fire("Replace");
    frame();
    EXPECT_EQ(result, root / "b.txt");
    EXPECT_TRUE(host.layers().empty());

    chooser.showSaveDialog(&stage, done);
    frame();
    fire("New Folder");
    // The question belongs to the file dialog, not to the window below it: owned by the same window, two modal dialogs
    // could keep the input from each other (reported with native windows).
    ASSERT_EQ(host.layers().size(), 2U);
    EXPECT_EQ(dynamic_cast<cnaui::stage::Stage&>(*host.layers().back()).getOwner(), host.layers().front());
    find<TextField>(".text-field")->setText("Made");
    fire("OK");
    frame();
    EXPECT_TRUE(std::filesystem::is_directory(root / "Made"));
    find<TextField>("#name")->setText("new");
    type(KeyCode::ENTER); // presses the default button
    frame();
    EXPECT_EQ(result, root / "Made" / "new.txt");
}

TEST_F(FileChoosers, Directory)
{
    DirectoryChooser folders;
    folders.setInitialDirectory(root / "missing");
    std::optional<Path> result;
    const auto done = [&](std::optional<Path> file) { result = std::move(file); };
    EXPECT_THROW(folders.showDialog(&stage, done), std::invalid_argument);
    folders.setInitialDirectory(root);
    folders.showDialog(&stage, done);
    frame();
    EXPECT_EQ(names(), "Sub ");
    fire("Select");
    EXPECT_EQ(result, root);
    folders.showDialog(&stage, done);
    frame();
    find<ListView<cnaui::detail::FileEntry>>("#files")->getSelectionModel()->select(0);
    fire("Select");
    EXPECT_EQ(result, root / "Sub");
}

TEST(FileFilters, Patterns)
{
    using cnaui::detail::matchesPattern;
    EXPECT_TRUE(matchesPattern("a.TXT", {"*.txt"}));
    EXPECT_FALSE(matchesPattern("a.txt.bak", {"*.txt"}));
    EXPECT_TRUE(matchesPattern("Makefile", {"*.*"}));
    EXPECT_TRUE(matchesPattern("archive.tar.gz", {"*.zip", "*.tar.*"}));
    EXPECT_TRUE(matchesPattern("a1", {"a?"}));
    EXPECT_FALSE(matchesPattern("a", {"a?"}));
    EXPECT_THROW(FileChooser::ExtensionFilter("Nothing", std::vector<std::string>()), std::invalid_argument);
}
