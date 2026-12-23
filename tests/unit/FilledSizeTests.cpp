// SPDX-License-Identifier: MIT
// Sizes of controls that hold something, next to JavaFX 21 with the same font
// (~/deps/cnaui-javafx-probes/ProbeSizes2.java): preferred, minimal and laid-out sizes, and the sizes of some parts.
// The output of JavaFX stands below.
#include "UiFixture.hpp"

#include <format>
#include <map>

#include "CNAUI/beans/property/Properties.hpp"
#include "CNAUI/collections/FXCollections.hpp"
#include "CNAUI/scene/control/Accordion.hpp"
#include "CNAUI/scene/control/Button.hpp"
#include "CNAUI/scene/control/ButtonBar.hpp"
#include "CNAUI/scene/control/CheckBox.hpp"
#include "CNAUI/scene/control/Hyperlink.hpp"
#include "CNAUI/scene/control/Label.hpp"
#include "CNAUI/scene/control/ListView.hpp"
#include "CNAUI/scene/control/MenuBar.hpp"
#include "CNAUI/scene/control/Pagination.hpp"
#include "CNAUI/scene/control/ProgressBar.hpp"
#include "CNAUI/scene/control/ScrollPane.hpp"
#include "CNAUI/scene/control/Separator.hpp"
#include "CNAUI/scene/control/Slider.hpp"
#include "CNAUI/scene/control/Spinner.hpp"
#include "CNAUI/scene/control/SplitPane.hpp"
#include "CNAUI/scene/control/TabPane.hpp"
#include "CNAUI/scene/control/TableView.hpp"
#include "CNAUI/scene/control/TextArea.hpp"
#include "CNAUI/scene/control/TextField.hpp"
#include "CNAUI/scene/control/TitledPane.hpp"
#include "CNAUI/scene/control/ToggleButton.hpp"
#include "CNAUI/scene/control/ToolBar.hpp"
#include "CNAUI/scene/control/TreeView.hpp"
#include "CNAUI/scene/layout/VBox.hpp"
#include "CNAUI/scene/shape/Rectangle.hpp"

using namespace cnaui::scene;
using namespace cnaui::scene::control;
using cnaui::collections::FXCollections;
using cnaui::geometry::Orientation;
using cnaui::scene::layout::VBox;
using cnaui::scene::shape::Rectangle;

namespace
{
    const char* const JAVAFX = R"fx(
Button with a graphic            pref   69.91 x   24.00  min   50.40 x   24.00  size   70.00 x   24.00
Button of a graphic              pref   34.00 x   24.00  min   34.00 x   24.00  size   34.00 x   24.00
Button graphic on top            pref   49.91 x   44.00  min   34.00 x   44.00  size   50.00 x   44.00
Label wrapped at 100             pref  100.00 x   16.00  min   12.40 x   16.00  size  100.00 x   64.00
Label of two lines               pref   30.23 x   32.00  min   12.40 x   16.00  size   31.00 x   32.00
CheckBox without a text          pref   18.00 x   17.50  min   18.00 x   17.50  size   18.00 x   18.00
ToggleButton selected            pref   36.47 x   24.00  min   30.40 x   24.00  size   37.00 x   24.00
ListView of three                pref  247.21 x  400.00  min    2.00 x    2.00  size  248.00 x  400.00 | .list-cell 246.00x22.00 | .virtual-flow 246.00x398.00
ListView across                  pref  247.21 x  400.00  min    2.00 x    2.00  size  248.00 x  400.00 | .list-cell 42.47x398.00
TreeView of two                  pref  247.21 x  400.00  min    2.00 x    2.00  size  248.00 x  400.00 | .tree-cell 246.00x22.00 | .tree-disclosure-node 20.00x17.00 | .tree-disclosure-node > .arrow 6.00x9.00
TableView of two columns         pref  247.21 x  400.00  min   14.00 x   28.00  size  248.00 x  400.00 | .column-header-background 246.00x26.00 | .column-header 0.00x0.00 | .column-header .label 43.00x26.00 | .table-row-cell 246.00x24.00 | .table-cell 47.00x24.00 | .filler 85.20x26.00
TitledPane with a box            pref   66.00 x   77.00  min   66.00 x   77.00  size   66.00 x   77.00 | .title 66.00x24.00 | .content 66.00x53.00
TitledPane collapsed             pref   66.00 x   24.00  min   66.00 x   24.00  size   66.00 x   24.00
TabPane of two                   pref  130.00 x   47.00  min    0.00 x    0.00  size  130.00 x   47.00 | .tab-header-area 130.00x31.00 | .tab 43.00x26.00 | .tab-label 29.00x16.00
ToolBar of four                  pref  303.00 x   34.00  min   24.00 x   34.00  size  303.00 x   34.00 | .separator 6.00x24.00 | .button 47.00x24.00
MenuBar of three                 pref  155.00 x   27.00  min  115.00 x   27.00  size  155.00 x   27.00 | .menu-button 41.00x27.00 | .container 137.00x27.00
ButtonBar of two                 pref  200.00 x   24.00  min  200.00 x   24.00  size  200.00 x   24.00 | .button 85.00x24.00
SplitPane of two labels          pref   61.00 x   18.00  min   34.00 x   18.00  size   61.00 x   18.00 | .split-pane-divider 6.00x16.00
ScrollPane 100x80 of 300x200     pref  100.00 x   80.00  min   36.00 x   36.00  size  100.00 x   80.00 | .viewport 84.00x64.00 | .scroll-bar:vertical 14.00x66.00 | .scroll-bar:horizontal 14.00x66.00 | .corner 14.00x14.00
Slider with ticks                pref  140.00 x   39.91  min   45.60 x   39.91  size  140.00 x   40.00 | .thumb 16.00x16.00 | .track 130.00x7.00 | .axis 124.00x22.71
Spinner editable                 pref  170.25 x   24.00  min   16.00 x   24.00  size  171.00 x   24.00
Accordion of two                 pref   64.00 x   48.00  min   64.00 x   48.00  size   64.00 x   48.00
Separator                        pref   10.00 x    3.00  min   10.00 x    3.00  size   10.00 x    3.00 | .line 10.00x3.00
Separator vertical               pref    6.00 x   10.00  min    6.00 x   10.00  size    6.00 x   10.00
TextArea 3 rows 10 columns       pref  160.54 x   67.40  min   44.85 x   37.13  size  161.00 x   68.00 | .content 159.00x66.00 | .viewport 159.00x66.00
ProgressBar 30%                  pref  100.00 x   19.60  min    0.00 x    0.00  size  100.00 x   20.00 | .track 100.00x20.00 | .bar 30.00x20.00
Pagination of three with pages   pref  118.00 x   62.00  min   70.00 x   62.00  size  118.00 x   62.00
Hyperlink                        pref   44.02 x   22.00  min   20.40 x   22.00  size   45.00 x   22.00
)fx";

    std::string javafx(const std::string& name)
    {
        const std::string all = JAVAFX;
        const auto at = all.find("\n" + name + " ");
        if (at == std::string::npos)
            return "(JavaFX has no line " + name + ")";
        return all.substr(at + 1, all.find('\n', at + 1) - at - 1);
    }
}

class FilledSizesLikeJavaFX : public cnaui::test::UiTest
{
protected:
    static std::string part(Node& owner, const std::string& selector)
    {
        const auto found = owner.lookup(selector);
        return !found ? selector + " none" : selector + std::format(" {:.2f}x{:.2f}", found->getLayoutBounds().getWidth(), found->getLayoutBounds().getHeight());
    }
};

TEST_F(FilledSizesLikeJavaFX, ControlsThatHoldSomething)
{
    std::vector<std::pair<std::string, std::shared_ptr<Control>>> c;
    std::map<std::string, std::vector<std::string>> parts;
    // What is different here, with what it is, so that a change of it shows.
    std::map<std::string, std::string> known{
        // The cell is as wide as its text in whole pixels; JavaFX does not round it.
        {"ListView across", "ListView across                  pref  247.21 x  400.00  min    2.00 x    2.00  size  248.00 x  400.00 | .list-cell 43.00x398.00"},
        // The arrow of a row is as high as the row leaves it, 16; in JavaFX it reaches a pixel over it.
        {"TreeView of two", "TreeView of two                  pref  247.21 x  400.00  min    2.00 x    2.00  size  248.00 x  400.00 | .tree-cell 246.00x22.00 | .tree-disclosure-node 20.00x16.00 | "
                            ".tree-disclosure-node > .arrow 6.00x9.00"},
        // A column is as wide as its heading with the room for the arrow of the sorting; the least size is another one.
        {"TableView of two columns", "TableView of two columns         pref  247.21 x  400.00  min   34.00 x   34.00  size  248.00 x  400.00 | .column-header-background 246.00x26.00 | "
                                     ".column-header .label 51.00x26.00 | .table-row-cell 246.00x24.00 | .table-cell 51.00x24.00"},
        // The titles are 26 high and the bar has a line of 1 below them; the least width is that of the insets.
        {"MenuBar of three", "MenuBar of three                 pref  155.00 x   27.00  min   27.00 x   27.00  size  155.00 x   27.00 | .menu-button 41.00x26.00 | .container 137.00x26.00"},
        // Other least sizes.
        {"ScrollPane 100x80 of 300x200", "ScrollPane 100x80 of 300x200     pref  100.00 x   80.00  min   44.00 x   44.00  size  100.00 x   80.00 | .viewport 84.00x64.00 | .corner 14.00x14.00"},
        {"Spinner editable", "Spinner editable                 pref  170.25 x   24.00  min   46.00 x   24.00  size  171.00 x   24.00"},
        {"Pagination of three with pages", "Pagination of three with pages   pref  118.00 x   62.00  min  118.00 x   62.00  size  118.00 x   62.00"},
        // The marks and numbers of a slider are 1.7 lower, and the track is as long as the slider.
        {"Slider with ticks", "Slider with ticks                pref  140.00 x   38.20  min   45.60 x   38.20  size  140.00 x   39.00 | .thumb 15.20x15.20 | .track 140.00x5.00"},
        // The line of a separator is 1 thick inside a padding of 1; in JavaFX the line itself is 3 thick.
        {"Separator", "Separator                        pref   10.00 x    3.00  min   10.00 x    3.00  size   10.00 x    3.00 | .line 10.00x1.00"},
        // A text area is a pixel higher and its least size is another one.
        {"TextArea 3 rows 10 columns", "TextArea 3 rows 10 columns       pref  160.20 x   68.60  min   53.42 x   32.27  size  161.00 x   69.00"},
    };
    const auto put = [&](const char* name, std::shared_ptr<Control> control, std::vector<std::string> wanted = {}) {
        c.emplace_back(name, std::move(control));
        if (!wanted.empty())
            parts[name] = std::move(wanted);
    };
    const auto label = [](const char* text) { return std::make_shared<Label>(text); };
    const auto items = [] { return FXCollections::observableArrayList<std::string>("One", "Two", "Three"); };
    put("Button with a graphic", std::make_shared<Button>("Save", std::make_shared<Rectangle>(16, 16)));
    put("Button of a graphic", std::make_shared<Button>("", std::make_shared<Rectangle>(16, 16)));
    auto top = std::make_shared<Button>("Save", std::make_shared<Rectangle>(16, 16));
    top->setContentDisplay(ContentDisplay::TOP);
    put("Button graphic on top", top);
    auto wrapped = label("A text of several words that is wrapped");
    wrapped->setWrapText(true);
    wrapped->setPrefWidth(100);
    put("Label wrapped at 100", wrapped);
    put("Label of two lines", label("two\nlines"));
    put("CheckBox without a text", std::make_shared<CheckBox>());
    auto selected = std::make_shared<ToggleButton>("On");
    selected->setSelected(true);
    put("ToggleButton selected", selected);
    put("ListView of three", std::make_shared<ListView<std::string>>(items()), {".list-cell", ".virtual-flow"});
    auto across = std::make_shared<ListView<std::string>>(items());
    across->setOrientation(Orientation::HORIZONTAL);
    put("ListView across", across, {".list-cell"});
    auto root = std::make_shared<TreeItem<std::string>>("Root");
    root->getChildren().add(std::make_shared<TreeItem<std::string>>("Child"));
    root->setExpanded(true);
    put("TreeView of two", std::make_shared<TreeView<std::string>>(root), {".tree-cell", ".tree-disclosure-node", ".tree-disclosure-node > .arrow"});
    auto table = std::make_shared<TableView<std::string>>();
    table->getItems().addAll({"a", "b"});
    auto first = std::make_shared<TableColumn<std::string, std::string>>("First"), second = std::make_shared<TableColumn<std::string, std::string>>("Second column");
    first->setCellValueFactory([](const auto& d) { return std::make_shared<cnaui::beans::property::StringProperty>(d.getValue()); });
    second->setCellValueFactory([](const auto& d) { return std::make_shared<cnaui::beans::property::StringProperty>(d.getValue() + d.getValue()); });
    table->getColumns().addAll({first, second});
    put("TableView of two columns", table, {".column-header-background", ".column-header .label", ".table-row-cell", ".table-cell"});
    auto inner = std::make_shared<VBox>(label("one"), label("two"));
    put("TitledPane with a box", std::make_shared<TitledPane>("Title", inner), {".title", ".content"});
    auto closed = std::make_shared<TitledPane>("Title", label("content"));
    closed->setAnimated(false);
    closed->setExpanded(false);
    put("TitledPane collapsed", closed);
    auto tabs = std::make_shared<TabPane>(std::make_shared<Tab>("First", label("content")), std::make_shared<Tab>("Second", label("more content")));
    tabs->setTabClosingPolicy(TabPane::TabClosingPolicy::UNAVAILABLE);
    put("TabPane of two", tabs, {".tab-header-area", ".tab", ".tab-label"});
    put("ToolBar of four", std::make_shared<ToolBar>(std::make_shared<Button>("New"), std::make_shared<Separator>(Orientation::VERTICAL), std::make_shared<Button>("Open"), std::make_shared<TextField>()),
        {".separator", ".button"});
    put("MenuBar of three", std::make_shared<MenuBar>(std::make_shared<Menu>("File"), std::make_shared<Menu>("Edit"), std::make_shared<Menu>("Help")), {".menu-button", ".container"});
    auto buttons = std::make_shared<ButtonBar>();
    buttons->getButtons().addAll({std::make_shared<Button>("OK"), std::make_shared<Button>("Cancel")});
    put("ButtonBar of two", buttons, {".button"});
    put("SplitPane of two labels", std::make_shared<SplitPane>(label("left"), label("right")), {".split-pane-divider"});
    auto scroll = std::make_shared<ScrollPane>(std::make_shared<Rectangle>(300, 200));
    scroll->setPrefSize(100, 80);
    put("ScrollPane 100x80 of 300x200", scroll, {".viewport", ".corner"});
    auto ticks = std::make_shared<Slider>(0, 100, 40);
    ticks->setShowTickMarks(true);
    ticks->setShowTickLabels(true);
    put("Slider with ticks", ticks, {".thumb", ".track"});
    auto spinner = std::make_shared<Spinner<int>>(0, 100, 5);
    spinner->setEditable(true);
    put("Spinner editable", spinner);
    put("Accordion of two", std::make_shared<Accordion>(std::make_shared<TitledPane>("One", label("a")), std::make_shared<TitledPane>("Two", label("b"))));
    put("Separator", std::make_shared<Separator>(), {".line"});
    put("Separator vertical", std::make_shared<Separator>(Orientation::VERTICAL));
    auto area = std::make_shared<TextArea>("one\ntwo");
    area->setPrefRowCount(3);
    area->setPrefColumnCount(10);
    put("TextArea 3 rows 10 columns", area);
    put("ProgressBar 30%", std::make_shared<ProgressBar>(0.3), {".track", ".bar"});
    auto pages = std::make_shared<Pagination>(3);
    pages->setPageFactory([](int i) -> NodePtr { return std::make_shared<Label>("Page " + std::to_string(i)); });
    put("Pagination of three with pages", pages);
    put("Hyperlink", std::make_shared<Hyperlink>("A link"));

    auto box = std::make_shared<VBox>();
    box->setFillWidth(false);
    for (const auto& [name, control] : c)
        box->getChildren().add(control);
    show(box, 900, 4000);
    frame();
    frame();
    for (const auto& [name, k] : c)
    {
        std::string ours = std::format("{:<32} pref {:7.2f} x {:7.2f}  min {:7.2f} x {:7.2f}  size {:7.2f} x {:7.2f}", name, k->prefWidth(-1), k->prefHeight(-1), k->minWidth(-1), k->minHeight(-1),
                                       k->getWidth(), k->getHeight());
        std::string expected = javafx(name);
        if (const auto wanted = parts.find(name); wanted != parts.end())
        {
            // only the parts that are asked for here
            std::string kept = expected.substr(0, expected.find(" | "));
            for (const auto& selector : wanted->second)
            {
                ours += " | " + part(*k, selector);
                const auto at = expected.find(" | " + selector + " ");
                if (at != std::string::npos)
                    kept += expected.substr(at, expected.find(" | ", at + 3) - at);
            }
            expected = kept;
        }
        else
            expected = expected.substr(0, expected.find(" | "));
        if (const auto different = known.find(name); different != known.end())
            EXPECT_EQ(ours, different->second) << "where JavaFX has: " << expected;
        else
            EXPECT_EQ(ours, expected);
    }
}

// The height of a label of one line and of two lines and its baseline for 25 sizes of DejaVu Sans, as JavaFX 21 tells
// them (~/deps/cnaui-javafx-probes/LineLab3.java): the text is centred on the height of the capital letters and every
// part counts in whole pixels, see TextLayout::controlLine().
TEST_F(FilledSizesLikeJavaFX, TheLinesOfLabels)
{
    struct Case
    {
        double size;
        int one, two, baseline;
    };
    const Case cases[] = {{6.0, 9, 18, 7}, {7.0, 9, 18, 7}, {8.0, 10, 20, 8}, {8.3, 10, 20, 8}, {9.0, 11, 22, 9}, {10.0, 14, 28, 11}, {11.0, 14, 28, 11}, {11.9, 15, 30, 12}, {12.0, 15, 30, 12}, {13.0, 16, 32, 13}, {13.5, 16, 32, 13}, {14.0, 18, 36, 14}, {15.0, 19, 38, 15}, {15.2, 19, 38, 15}, {16.0, 20, 40, 16}, {17.0, 21, 42, 17}, {18.0, 21, 42, 17}, {18.3, 24, 48, 19}, {20.0, 25, 50, 20}, {22.0, 26, 52, 21}, {24.0, 30, 60, 24}, {28.0, 35, 70, 28}, {32.0, 40, 80, 32}, {40.0, 49, 98, 39}, {48.0, 59, 118, 47}};
    auto box = std::make_shared<VBox>();
    std::vector<std::pair<std::shared_ptr<Label>, std::shared_ptr<Label>>> labels;
    for (const auto& c : cases)
    {
        labels.emplace_back(std::make_shared<Label>("Xg"), std::make_shared<Label>("Xg\nXg"));
        labels.back().first->setFont(cnaui::scene::text::Font::font("DejaVu Sans", c.size));
        labels.back().second->setFont(cnaui::scene::text::Font::font("DejaVu Sans", c.size));
        box->getChildren().addAll({labels.back().first, labels.back().second});
    }
    show(box, 300, 3000);
    frame();
    for (std::size_t i = 0; i < std::size(cases); ++i)
    {
        EXPECT_EQ(labels[i].first->prefHeight(-1), cases[i].one) << "size " << cases[i].size;
        EXPECT_EQ(labels[i].second->prefHeight(-1), cases[i].two) << "two lines, size " << cases[i].size;
        EXPECT_EQ(labels[i].first->getBaselineOffset(), cases[i].baseline) << "baseline, size " << cases[i].size;
    }
}
