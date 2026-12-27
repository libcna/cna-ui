// SPDX-License-Identifier: MIT
// Numbers and orders were observed in JavaFX 21 unless a comment says otherwise.
#include "UiFixture.hpp"

#include <format>

#include "CNAUI/scene/control/ChoiceBox.hpp"
#include "CNAUI/scene/control/ComboBox.hpp"
#include "CNAUI/collections/transformation/FilteredList.hpp"
#include "CNAUI/scene/control/Label.hpp"
#include "CNAUI/scene/control/ListView.hpp"
#include "CNAUI/scene/control/SplitPane.hpp"
#include "CNAUI/scene/control/Spinner.hpp"
#include "CNAUI/scene/control/TabPane.hpp"
#include "CNAUI/scene/control/cell/ChoiceBoxListCell.hpp"
#include "CNAUI/scene/control/cell/ComboBoxListCell.hpp"
#include "CNAUI/scene/control/cell/TextFieldListCell.hpp"
#include "CNAUI/scene/layout/VBox.hpp"
#include "CNAUI/util/StringConverter.hpp"

using namespace cnaui::scene;
using namespace cnaui::scene::control;
using namespace cnaui::scene::layout;
using cnaui::collections::FXCollections;
using Indices = std::vector<int>;

class Lists : public cnaui::test::UiTest
{
protected:
    static std::shared_ptr<ListView<std::string>> make(int count)
    {
        auto view = std::make_shared<ListView<std::string>>();
        for (int i = 0; i < count; ++i)
            view->getItems().add("i" + std::to_string(i));
        return view;
    }
    void showList(const std::shared_ptr<ListView<std::string>>& view)
    {
        view->setMinHeight(200);
        view->setMaxHeight(200);
        show(std::make_shared<VBox>(view));
        view->requestFocus();
        frame();
    }
    template <typename T>
    static std::shared_ptr<ListCell<T>> cell(ListView<T>& view, int index)
    {
        for (const auto& node : view.lookupAll(".list-cell"))
            if (auto found = std::dynamic_pointer_cast<ListCell<T>>(node); found && found->getIndex() == index && found->isVisible())
                return found;
        return nullptr;
    }
    void expect(const ListView<std::string>& view, int lead, const Indices& all, int focus, const char* what)
    {
        EXPECT_EQ(view.getSelectionModel()->getSelectedIndex(), lead) << what;
        EXPECT_EQ(view.getSelectionModel()->getSelectedItem(), lead < 0 ? "" : view.getItems().get(lead)) << what;
        EXPECT_EQ(view.getSelectionModel()->getSelectedIndices().asVector(), all) << what;
        EXPECT_EQ(view.getFocusModel()->getFocusedIndex(), focus) << what;
    }
};

TEST_F(Lists, KeyboardSelection)
{
    auto view = make(50);
    showList(view);
    const Modifiers shift{.shift = true}, control{.control = true};
    EXPECT_EQ(cell(*view, 0)->getText(), "i0");
    EXPECT_NEAR(cell(*view, 0)->getHeight(), 22, 1); // as in JavaFX with this font
    expect(*view, -1, {}, 0, "initial");
    type(KeyCode::END);
    expect(*view, 49, {49}, 49, "end");
    EXPECT_NE(cell(*view, 49), nullptr);
    EXPECT_EQ(cell(*view, 0), nullptr);
    type(KeyCode::HOME);
    expect(*view, 0, {0}, 0, "home");
    type(KeyCode::PAGE_DOWN);
    const int page = view->getSelectionModel()->getSelectedIndex();
    EXPECT_NEAR(page, 7, 1); // to the last visible one
    type(KeyCode::PAGE_DOWN);
    EXPECT_GE(view->getSelectionModel()->getSelectedIndex(), 2 * page - 1);
    type(KeyCode::HOME);
    type(KeyCode::UP);
    expect(*view, 0, {0}, 0, "up at the start");
    view->getSelectionModel()->setSelectionMode(SelectionMode::MULTIPLE);
    type(KeyCode::DOWN, shift);
    type(KeyCode::DOWN, shift);
    expect(*view, 2, {0, 1, 2}, 2, "shift down");
    type(KeyCode::UP, shift);
    expect(*view, 1, {0, 1}, 1, "shift up");
    type(KeyCode::DOWN, control);
    expect(*view, 1, {0, 1}, 2, "control down");
    type(KeyCode::DOWN, control);
    type(KeyCode::SPACE, control);
    expect(*view, 3, {0, 1, 3}, 3, "control space");
    type(KeyCode::A, control);
    EXPECT_EQ(view->getSelectionModel()->getSelectedIndices().size(), 50);
    EXPECT_EQ(view->getSelectionModel()->getSelectedIndex(), 3);
    type(KeyCode::DOWN);
    expect(*view, 4, {4}, 4, "down after all");
}

TEST_F(Lists, MouseSelection)
{
    auto view = make(50);
    view->getSelectionModel()->setSelectionMode(SelectionMode::MULTIPLE);
    showList(view);
    const auto pick = [&](int index, const Modifiers& modifiers = {}) {
        const auto at = center(*cell(*view, index));
        host.mouseMoved(at, modifiers);
        host.mousePressed(at, MouseButton::PRIMARY, modifiers);
        host.mouseReleased(at, MouseButton::PRIMARY, modifiers);
        frame(std::chrono::milliseconds(600)); // no double clicks
    };
    pick(2);
    expect(*view, 2, {2}, 2, "click");
    EXPECT_TRUE(cell(*view, 2)->isSelected());
    pick(4, {.control = true});
    expect(*view, 4, {2, 4}, 4, "control click");
    pick(4, {.control = true});
    EXPECT_EQ(view->getSelectionModel()->getSelectedIndices().asVector(), (Indices{2}));
    pick(5, {.shift = true});
    expect(*view, 5, {4, 5}, 5, "shift click");
    pick(1, {.shift = true});
    expect(*view, 1, {1, 2, 3, 4}, 1, "shift click back");
}

TEST_F(Lists, SelectionFollowsTheItems)
{
    auto view = make(50);
    auto& items = view->getItems();
    const auto model = view->getSelectionModel();
    model->setSelectionMode(SelectionMode::MULTIPLE);
    model->clearAndSelect(3);
    model->selectIndices(5, 7);
    expect(*view, 7, {3, 5, 7}, 7, "indices");
    items.add(0, "new");
    expect(*view, 8, {4, 6, 8}, 8, "insert");
    items.removeAt(4);
    expect(*view, 7, {5, 7}, 7, "remove one");
    items.removeAll("i5", "i7");
    expect(*view, 4, {4}, 4, "remove the rest");
    items.setAll("x", "y", "z");
    expect(*view, -1, {}, 0, "set all");
    model->select(1);
    items.set(1, "w");
    expect(*view, 1, {1}, 1, "set");
    model->clearAndSelect(0);
    // Everything is replaced, so the selection goes, as for setAll(). JavaFX keeps the index here (0, now another
    // item) and clears it after rotate(); a table follows the item in both.
    FXCollections::reverse(items);
    expect(*view, -1, {}, 0, "reverse");
    items.clear();
    expect(*view, -1, {}, -1, "clear");

    auto other = make(5);
    other->getSelectionModel()->select(4);
    other->getItems().removeAt(4);
    expect(*other, 3, {3}, 3, "remove the last");
    other->getSelectionModel()->select(0);
    other->getItems().removeAt(0);
    expect(*other, 0, {0}, 0, "remove the first");
    other->getSelectionModel()->select("nope");
    EXPECT_EQ(other->getSelectionModel()->getSelectedIndex(), -1);
    EXPECT_EQ(other->getSelectionModel()->getSelectedItem(), "nope");
    other->setItems(FXCollections::observableArrayList<std::string>("a", "b"));
    expect(*other, -1, {}, 0, "new list");
}

TEST_F(Lists, OnlyVisibleCellsExist)
{
    static int made = 0;
    made = 0;
    struct Big final : ListCell<int>
    {
        Big() { ++made; }
        void updateItem(const int& item, bool empty) override
        {
            ListCell::updateItem(item, empty);
            setText(empty ? "" : "number " + std::to_string(item));
            setPrefHeight(empty ? 20 : 20 + item % 3 * 10); // cells of different sizes
        }
    };
    std::vector<int> numbers(200000);
    std::iota(numbers.begin(), numbers.end(), 0);
    auto view = std::make_shared<ListView<int>>(FXCollections::observableArrayList<int>(std::move(numbers)));
    view->setCellFactory([](ListView<int>&) { return std::make_shared<Big>(); });
    view->setMinHeight(200);
    view->setMaxHeight(200);
    show(std::make_shared<VBox>(view));
    const auto contiguous = [&] {
        std::map<int, Big*> cells;
        for (const auto& node : view->lookupAll(".list-cell"))
            if (auto* c = dynamic_cast<Big*>(node.get()); c->isVisible())
                cells[c->getIndex()] = c;
        double at = cells.begin()->second->getLayoutY();
        EXPECT_LE(at, 0);
        for (const auto& [index, c] : cells)
        {
            EXPECT_EQ(c->getLayoutY(), at);
            EXPECT_EQ(c->getText(), "number " + std::to_string(index));
            at += c->getHeight();
        }
        EXPECT_GE(at, 198);
        return cells.begin()->first;
    };
    EXPECT_EQ(contiguous(), 0);
    view->scrollTo(150000);
    frame();
    EXPECT_EQ(contiguous(), 150000);
    for (int i = 0; i < 5; ++i)
        host.scrolled(center(*view), 0, 40);
    frame();
    EXPECT_NEAR(contiguous(), 149993, 1);
    auto bar = std::dynamic_pointer_cast<ScrollBar>(view->lookup(".scroll-bar"));
    EXPECT_NEAR(bar->getValue(), 0.75, 0.001);
    bar->setValue(1);
    frame();
    EXPECT_NE(cell(*view, 199999), nullptr);
    EXPECT_GT(contiguous(), 199985);
    bar->setValue(0);
    frame();
    EXPECT_EQ(contiguous(), 0);
    EXPECT_LT(made, 40);
}

TEST_F(Lists, EditingInATextField)
{
    auto view = make(3);
    std::string log;
    view->setCellFactory(cell::TextFieldListCell<std::string>::forListView());
    view->setOnEditStart([&](const auto& event) { log += "start" + std::to_string(event.getIndex()) + " "; });
    view->setOnEditCancel([&](const auto& event) { log += "cancel" + std::to_string(event.getIndex()) + " "; });
    showList(view);
    view->getSelectionModel()->select(1);
    type(KeyCode::F2);
    EXPECT_EQ(view->getEditingIndex(), -1); // not editable yet
    view->setEditable(true);
    type(KeyCode::F2);
    EXPECT_EQ(view->getEditingIndex(), 1);
    type(KeyCode::ESCAPE);
    EXPECT_EQ(view->getEditingIndex(), -1);
    EXPECT_TRUE(view->isFocused());
    type(KeyCode::ENTER);
    type("new");
    type(KeyCode::ENTER);
    EXPECT_EQ(view->getItems().asVector(), (std::vector<std::string>{"i0", "new", "i2"}));
    EXPECT_EQ(cell(*view, 1)->getText(), "new");
    EXPECT_EQ(view->getEditingIndex(), -1);
    EXPECT_EQ(log, "start1 cancel1 start1 ");
}

TEST_F(Lists, ComboBoxSelection)
{
    auto box = std::make_shared<ComboBox<std::string>>(FXCollections::observableArrayList<std::string>("a", "b", "c"));
    std::string log;
    box->setOnAction([&](const cnaui::event::ActionEvent&) { log += "[" + box->getValue() + "]"; });
    show(std::make_shared<VBox>(box));
    box->requestFocus();
    const auto model = box->getSelectionModel();
    type(KeyCode::DOWN);
    EXPECT_EQ(box->getValue(), "a");
    EXPECT_FALSE(box->isShowing());
    type(KeyCode::DOWN);
    type(KeyCode::UP);
    EXPECT_EQ(log, "[a][b][a]");
    type(KeyCode::F4);
    EXPECT_TRUE(box->isShowing());
    type(KeyCode::ESCAPE);
    EXPECT_FALSE(box->isShowing());
    box->setValue("b");
    EXPECT_EQ(model->getSelectedIndex(), 1);
    box->getItems().remove("b");
    EXPECT_EQ(box->getValue(), "a");
    box->getItems().remove("a");
    EXPECT_EQ(box->getValue(), "");
    EXPECT_EQ(model->getSelectedIndex(), -1);
    box->setValue("q");
    EXPECT_EQ(model->getSelectedIndex(), -1);
    box->getItems().add("q");
    EXPECT_EQ(model->getSelectedIndex(), 1);
    box->getItems().setAll("q", "a");
    EXPECT_EQ(box->getValue(), "q"); // the value stays when the items are replaced, as in JavaFX
    EXPECT_EQ(model->getSelectedIndex(), 0);
    box->getItems().setAll("x", "y", "z");
    click(*box);
    ASSERT_TRUE(box->isShowing());
    frame();
    const auto at = box->localToScreen(box->getLayoutBounds());
    click(Point2D(at.getMinX() + 15, at.getMaxY() + 1 + 24 * 1.5)); // the second row
    EXPECT_FALSE(box->isShowing());
    EXPECT_EQ(box->getValue(), "y");
}

TEST_F(Lists, EditableComboBox)
{
    auto box = std::make_shared<ComboBox<int>>(FXCollections::observableArrayList<int>(1, 2, 3));
    box->setEditable(true);
    show(std::make_shared<VBox>(box));
    box->setValue(2);
    EXPECT_EQ(box->getEditor()->getText(), "2");
    box->requestFocus();
    EXPECT_TRUE(box->getEditor()->isFocused());
    box->getEditor()->setText("7");
    EXPECT_EQ(box->getValue(), 2);
    type(KeyCode::ENTER);
    EXPECT_EQ(box->getValue(), 7);
    EXPECT_EQ(box->getSelectionModel()->getSelectedIndex(), -1);
    box->getEditor()->setText("x");
    type(KeyCode::ENTER);
    EXPECT_EQ(box->getValue(), 7);
    EXPECT_EQ(box->getEditor()->getText(), "7");
    box->getEditor()->setText("three");
    EXPECT_THROW(box->commitValue(), std::invalid_argument);
}

TEST_F(Lists, ChoiceBoxSelection)
{
    auto box = std::make_shared<ChoiceBox<std::string>>(FXCollections::observableArrayList<std::string>("a", "b", "c"));
    show(std::make_shared<VBox>(box));
    box->requestFocus();
    type(KeyCode::ENTER);
    EXPECT_FALSE(box->isShowing()); // only the space bar opens the list, as in JavaFX
    type(KeyCode::SPACE);
    EXPECT_TRUE(box->isShowing());
    type(KeyCode::DOWN);
    type(KeyCode::DOWN);
    type(KeyCode::ENTER);
    EXPECT_FALSE(box->isShowing());
    EXPECT_EQ(box->getValue(), "b");
    box->getItems().add(0, "z");
    EXPECT_EQ(box->getSelectionModel()->getSelectedIndex(), 2);
    box->getItems().remove("b");
    EXPECT_EQ(box->getValue(), "b"); // the value stays
    EXPECT_EQ(box->getSelectionModel()->getSelectedIndex(), -1);
}

TEST_F(Lists, SpinnerValues)
{
    auto spinner = std::make_shared<Spinner<int>>(0, 10, 5, 2);
    show(std::make_shared<VBox>(spinner));
    spinner->requestFocus();
    type(KeyCode::UP);
    EXPECT_EQ(spinner->getValue(), 7);
    EXPECT_EQ(spinner->getEditor()->getText(), "7");
    type(KeyCode::DOWN);
    type(KeyCode::DOWN);
    EXPECT_EQ(spinner->getValue(), 3);
    spinner->getValueFactory()->setWrapAround(true);
    spinner->decrement(3);
    EXPECT_EQ(spinner->getValue(), 8);
    spinner->getValueFactory()->setValue(99);
    EXPECT_EQ(spinner->getValue(), 10);
    spinner->setEditable(true);
    spinner->getEditor()->setText("4");
    spinner->commitValue();
    EXPECT_EQ(spinner->getValue(), 4);
    spinner->getEditor()->setText("x");
    EXPECT_THROW(spinner->commitValue(), std::invalid_argument);
    type(KeyCode::ENTER);
    EXPECT_EQ(spinner->getEditor()->getText(), "4");
    press(center(*spinner->lookup(".increment-arrow-button")));
    EXPECT_EQ(spinner->getValue(), 6);
    frame(std::chrono::milliseconds(310)); // held: it repeats
    EXPECT_EQ(spinner->getValue(), 8);
    release(center(*spinner->lookup(".increment-arrow-button")));
    frame(std::chrono::milliseconds(310));
    EXPECT_EQ(spinner->getValue(), 8);

    Spinner<double> real(0.0, 1.0, 0.5, 0.1);
    real.increment();
    EXPECT_EQ(real.getEditor()->getText(), "0.6");
    real.getValueFactory()->setValue(0.123456);
    EXPECT_EQ(real.getEditor()->getText(), "0.12");
    Spinner<std::string> names(FXCollections::observableArrayList<std::string>("a", "b", "c"));
    names.increment();
    EXPECT_EQ(names.getValue(), "b");
    names.decrement(5);
    EXPECT_EQ(names.getValue(), "a");
}

TEST_F(Lists, KeysOfAnEditableComboBoxLikeJavaFX)
{
    // JavaFX 21 (tools/javafx-probes/EditableComboKeysLab, keys typed for real): with the list closed the arrows do
    // nothing; in the open list they change the value at once; ENTER reads the editor through the converter once.
    struct Counting final : cnaui::util::StringConverter<std::string>
    {
        mutable int reads = 0;
        [[nodiscard]] std::string toString(const std::string& s) const override { return s; }
        [[nodiscard]] std::string fromString(const std::string& s) const override
        {
            ++reads;
            return s;
        }
    };
    auto converter = std::make_shared<Counting>();
    auto box = std::make_shared<ComboBox<std::string>>(FXCollections::observableArrayList<std::string>("one", "two", "three"));
    box->setEditable(true);
    box->setConverter(converter);
    int actions = 0;
    box->setOnAction([&](cnaui::event::ActionEvent&) { ++actions; });
    show(std::make_shared<VBox>(box));
    box->getEditor()->requestFocus();
    type(KeyCode::DOWN);
    type(KeyCode::DOWN);
    type(KeyCode::UP);
    EXPECT_EQ(box->getSelectionModel()->getSelectedIndex(), -1);
    EXPECT_EQ(box->getValue(), "");
    EXPECT_FALSE(box->isShowing());
    EXPECT_EQ(actions, 0);
    EXPECT_EQ(converter->reads, 0);
    box->show();
    frame();
    type(KeyCode::DOWN);
    EXPECT_EQ(box->getValue(), "one");
    type(KeyCode::DOWN);
    EXPECT_EQ(box->getValue(), "two");
    EXPECT_EQ(box->getSelectionModel()->getSelectedIndex(), 1);
    EXPECT_EQ(actions, 2);
    EXPECT_EQ(converter->reads, 0);
    type(KeyCode::ENTER);
    EXPECT_FALSE(box->isShowing());
    EXPECT_EQ(box->getValue(), "two");
    EXPECT_EQ(converter->reads, 1);
    EXPECT_EQ(actions, 2);
    converter->reads = 0;
    box->getEditor()->selectAll();
    type("x");
    EXPECT_EQ(converter->reads, 0);
    type(KeyCode::ENTER);
    EXPECT_EQ(box->getValue(), "x");
    EXPECT_EQ(box->getSelectionModel()->getSelectedIndex(), -1);
    EXPECT_EQ(converter->reads, 1);
    EXPECT_EQ(actions, 3);
    type(KeyCode::ENTER);
    EXPECT_EQ(converter->reads, 2);
    EXPECT_EQ(actions, 3);
}

TEST_F(Lists, AComboBoxWhoseWindowClosesKeepsTheTypedTextLikeJavaFX)
{
    // JavaFX 21 (tools/javafx-probes/ComboCloseCommitLab): text typed into the editor without ENTER is not read
    // through the converter when the window hides.
    int reads = 0;
    auto box = std::make_shared<ComboBox<std::string>>();
    box->setEditable(true);
    box->setConverter(cnaui::util::StringConverter<std::string>::of([](const std::string& s) { return s; }, [&reads](const std::string& s) {
        ++reads;
        return s;
    }));
    show(std::make_shared<VBox>(box));
    box->getEditor()->requestFocus();
    type("a");
    EXPECT_EQ(box->getEditor()->getText(), "a");
    box->getScene()->getWindow()->hide();
    frame();
    EXPECT_EQ(reads, 0);
    EXPECT_EQ(box->getValue(), "");
}

TEST(ComboBoxes, OrderOfTheReportsOfValueItemAndIndexLikeJavaFX)
{
    // JavaFX 21 (tools/javafx-probes/ComboValueOrderLab); "" stands for null.
    auto box = std::make_shared<ComboBox<std::string>>(FXCollections::observableArrayList<std::string>("a", "b"));
    std::string log;
    box->getSelectionModel()->selectedIndexProperty().addListener(
        cnaui::beans::value::ChangeListener<int>([&](const auto&, int a, int b) { log += std::format("index {} -> {}\n", a, b); }));
    box->getSelectionModel()->selectedItemProperty().addListener(
        cnaui::beans::value::ChangeListener<std::string>([&](const auto&, const std::string& a, const std::string& b) { log += "item " + a + " -> " + b + "\n"; }));
    box->valueProperty().addListener(
        cnaui::beans::value::ChangeListener<std::string>([&](const auto&, const std::string& a, const std::string& b) { log += "value " + a + " -> " + b + "\n"; }));
    box->getSelectionModel()->select(1);
    EXPECT_EQ(log, "value  -> b\nitem  -> b\nindex -1 -> 1\n");
    log.clear();
    box->setValue("z");
    EXPECT_EQ(log, "index 1 -> -1\nitem b -> z\nvalue b -> z\n");
    log.clear();
    box->setValue("a");
    EXPECT_EQ(log, "item z -> a\nindex -1 -> 0\nvalue z -> a\n");
    log.clear();
    box->setValue("y");
    EXPECT_EQ(log, "index 0 -> -1\nitem a -> y\nvalue a -> y\n");
    log.clear();
    box->setValue("");
    EXPECT_EQ(log, "item y -> \nvalue y -> \n");
}

TEST_F(Lists, EnumeratorsShowTheirNamesLikeJavaFX)
{
    // JavaFX 21 shows an enum by its toString(), its name (Learn JavaFX 17, TabClosingTest: a ChoiceBox of
    // TabClosingPolicy); one not among the first values of the enumeration shows its number. (The first enumerator is
    // T(), which stands for null: docs/api-compatibility/differences.md, "No value".)
    using Policy = TabPane::TabClosingPolicy;
    auto box = std::make_shared<ChoiceBox<Policy>>(FXCollections::observableArrayList<Policy>(Policy::ALL_TABS, Policy::SELECTED_TAB, Policy::UNAVAILABLE));
    box->setValue(Policy::ALL_TABS);
    auto combo = std::make_shared<ComboBox<Policy>>(FXCollections::observableArrayList<Policy>(Policy::UNAVAILABLE));
    combo->setValue(Policy::UNAVAILABLE);
    auto list = std::make_shared<ListView<Policy>>(FXCollections::observableArrayList<Policy>(Policy::ALL_TABS));
    show(std::make_shared<VBox>(box, combo, list));
    const auto label = std::dynamic_pointer_cast<Label>(box->lookup(".label"));
    ASSERT_NE(label, nullptr);
    EXPECT_EQ(label->getText(), "ALL_TABS");
    const auto shown = std::dynamic_pointer_cast<ListCell<Policy>>(combo->lookup(".list-cell"));
    ASSERT_NE(shown, nullptr);
    EXPECT_EQ(shown->getText(), "UNAVAILABLE");
    const auto cell = std::dynamic_pointer_cast<ListCell<Policy>>(list->lookup(".list-cell"));
    ASSERT_NE(cell, nullptr);
    EXPECT_EQ(cell->getText(), "ALL_TABS");
    EXPECT_EQ(cnaui::detail::itemText(static_cast<Policy>(200)), "200");
}

// tools/javafx-probes/AxisFromLowerLab: cells show Double and Float items as Java writes them.
TEST_F(Lists, NumbersAreWrittenLikeJava)
{
    auto doubles = std::make_shared<ListView<double>>(FXCollections::observableArrayList<double>(50.0, 0.1, 1e7, 1.5e-4, -0.0));
    auto floats = std::make_shared<ListView<float>>(FXCollections::observableArrayList<float>(50.0F, 0.1F, 1e7F));
    show(std::make_shared<VBox>(doubles, floats));
    const auto texts = [](auto& view) {
        std::vector<std::string> seen;
        for (const auto& node : view->lookupAll(".list-cell"))
            if (const auto* cell = dynamic_cast<const Labeled*>(node.get()); cell && !cell->getText().empty())
                seen.push_back(cell->getText());
        return seen;
    };
    EXPECT_EQ(texts(doubles), (std::vector<std::string>{"50.0", "0.1", "1.0E7", "1.5E-4", "-0.0"}));
    EXPECT_EQ(texts(floats), (std::vector<std::string>{"50.0", "0.1", "1.0E7"}));
    EXPECT_EQ(cnaui::detail::itemText(42), "42");
    // Java has no long double: such items are written as other numbers, and a list of them still compiles.
    auto longs = std::make_shared<ListView<long double>>(FXCollections::observableArrayList<long double>(2.5L));
    show(std::make_shared<VBox>(longs));
    EXPECT_EQ(texts(longs), (std::vector<std::string>{"2.5"}));
    EXPECT_EQ(cnaui::beans::binding::Bindings::textOf(2.5L), "2.5");
    EXPECT_EQ(cnaui::detail::valueText(2.5L), "2.5");
}

TEST(ChoiceBoxes, ShowingEvents)
{
    cnaui::scene::control::ChoiceBox<std::string> box;
    std::string log;
    box.setOnShowing([&](cnaui::event::Event&) { log += box.isShowing() ? "! " : "showing "; });
    box.setOnShown([&](cnaui::event::Event&) { log += box.isShowing() ? "shown " : "! "; });
    box.setOnHiding([&](cnaui::event::Event&) { log += "hiding "; });
    box.setOnHidden([&](cnaui::event::Event&) { log += "hidden "; });
    box.show();
    box.show();
    box.hide();
    EXPECT_EQ(log, "showing shown hiding hidden ");
}

TEST_F(Lists, SpinnerArrowPlaces)
{
    using S = Spinner<int>;
    auto spinner = std::make_shared<S>(0, 10, 5);
    show(std::make_shared<VBox>(spinner));
    const auto places = [&](const char* name) {
        spinner->getStyleClass().setAll("spinner", name);
        frame();
        const auto at = [&](const char* part) { return spinner->lookup(part)->getBoundsInParent(); };
        const auto up = at(".increment-arrow-button"), down = at(".decrement-arrow-button"), text = at(".text-field");
        std::string order = up.getMaxX() <= text.getMinX() ? "<" : up.getMinX() >= text.getMaxX() ? ">" : "|";
        order += down.getMaxX() <= text.getMinX() ? "<" : down.getMinX() >= text.getMaxX() ? ">" : "|";
        return order + (up.getMaxY() <= down.getMinY() ? "v" : up.getMinX() >= down.getMaxX() ? "h" : "?");
    };
    EXPECT_EQ(places("x"), ">>v");
    EXPECT_EQ(places(S::STYLE_CLASS_ARROWS_ON_RIGHT_HORIZONTAL), ">>h");
    EXPECT_EQ(places(S::STYLE_CLASS_ARROWS_ON_LEFT_VERTICAL), "<<v");
    EXPECT_EQ(places(S::STYLE_CLASS_ARROWS_ON_LEFT_HORIZONTAL), "<<h");
    EXPECT_EQ(places(S::STYLE_CLASS_SPLIT_ARROWS_HORIZONTAL), "><h");
    const double before = spinner->getHeight();
    EXPECT_EQ(places(S::STYLE_CLASS_SPLIT_ARROWS_VERTICAL), "||v");
    EXPECT_GT(spinner->getHeight(), before);
    click(*spinner->lookup(".increment-arrow-button"));
    EXPECT_EQ(spinner->getValue(), 6);
}

TEST(CellFactories, ChoicesAsArguments)
{
    using namespace cnaui::scene::control;
    const auto one = cell::ComboBoxListCell<std::string>::forListView("a", "b");
    const auto two = cell::ChoiceBoxListCell<std::string>::forListView(std::vector<std::string>{"a", "b"});
    ListView<std::string> view;
    const auto combo = std::dynamic_pointer_cast<cell::ComboBoxListCell<std::string>>(one(view));
    ASSERT_TRUE(combo);
    EXPECT_EQ(combo->getItems().size(), 2);
    EXPECT_TRUE(two(view));
}

TEST_F(Lists, SelectionWithAFilter) // JavaFX 21
{
    using cnaui::collections::transformation::FilteredList;
    const auto source = FXCollections::observableArrayList<std::string>("a", "b", "c", "d", "e");
    const auto filtered = std::make_shared<FilteredList<std::string>>(source);
    std::string log;
    filtered->addListener([&](cnaui::collections::ObservableList<std::string>::Change& c) {
        while (c.next())
            log += "[" + std::to_string(c.getFrom()) + "-" + std::to_string(c.getTo()) + " -" + std::to_string(c.getRemovedSize()) + "]";
    });
    const auto view = std::make_shared<ListView<std::string>>(filtered);
    showList(view);
    const auto model = view->getSelectionModel();
    model->select(2);
    filtered->setPredicate([](const std::string& item) { return item != "a"; }); // a new predicate replaces everything
    EXPECT_EQ(log, "[0-4 -5]");
    EXPECT_EQ(model->getSelectedIndex(), -1);
    EXPECT_EQ(model->getSelectedItem(), "");
    log.clear();
    filtered->setPredicate([](const std::string&) { return false; });
    filtered->setPredicate(nullptr);
    EXPECT_EQ(log, "[0-0 -4][0-5 -0]");
    model->select(2);
    source->remove("c"); // a change of the source is reported as it is
    EXPECT_EQ(model->getSelectedIndex(), 1);
    EXPECT_EQ(model->getSelectedItem(), "b");
}

TEST_F(Lists, PlaceholderInPlaceOfTheRowsAndNoFrameInASplitPane)
{
    auto alone = make(0), side = make(2);
    alone->setPlaceholder(std::make_shared<Label>("Nothing"));
    auto split = std::make_shared<SplitPane>(side, std::make_shared<Label>("other"));
    show(std::make_shared<VBox>(alone, split));
    frame();
    const auto flow = alone->lookup(".virtual-flow");
    const auto placeholder = alone->lookup(".placeholder");
    ASSERT_TRUE(flow && placeholder);
    EXPECT_FALSE(flow->isVisible()); // no striped cells behind the text
    EXPECT_TRUE(placeholder->isVisible());
    alone->getItems().add("one");
    frame();
    EXPECT_TRUE(flow->isVisible());
    EXPECT_FALSE(placeholder->isVisible());
    alone->getItems().clear();
    alone->setPlaceholder(nullptr); // without a placeholder the empty cells are seen
    frame();
    EXPECT_TRUE(flow->isVisible());

    EXPECT_EQ(alone->getInsets(), cnaui::geometry::Insets(1));
    EXPECT_EQ(side->getInsets(), cnaui::geometry::Insets(0));
    side->requestFocus();
    frame();
    EXPECT_EQ(side->getInsets(), cnaui::geometry::Insets(0));
    EXPECT_EQ(side->getBackground().getFills().size(), 1U);
}

// JavaFX 21 with DejaVu Sans, tools/javafx-probes/ListCellLengthLab.java (listcell-fx.txt): a cell of a list is as long as it
// wants, in parts of a pixel, and lies where the lengths before it end, rounded.
TEST_F(Lists, CellsLieAsInJavaFX)
{
    const auto make = [](bool across, const char* font) {
        auto list = std::make_shared<ListView<std::string>>(FXCollections::observableArrayList<std::string>("One", "Two", "Three", "Four"));
        if (across)
            list->setOrientation(cnaui::geometry::Orientation::HORIZONTAL);
        if (font != nullptr)
            list->setStyle(std::string("-fx-font-size: ") + font + "px;");
        list->setPrefSize(300, 120);
        return list;
    };
    const auto across = make(true, nullptr), down = make(false, nullptr), downOdd = make(false, "9.5"), acrossOdd = make(true, "9.5");
    auto box = std::make_shared<VBox>(across, down, downOdd, acrossOdd);
    box->setStyle("-fx-font-family: 'DejaVu Sans';");
    show(box, 400, 600);
    frame();
    std::string log;
    const std::pair<const char*, std::shared_ptr<ListView<std::string>>> lists[] = {{"across 13", across}, {"down 13", down}, {"down 9.5", downOdd}, {"across 9.5", acrossOdd}};
    for (const auto& [name, list] : lists)
    {
        log += std::string(name) + ":";
        for (const auto& node : list->lookupAll(".list-cell"))
            if (const auto cell = std::dynamic_pointer_cast<ListCell<std::string>>(node); cell && !cell->isEmpty() && cell->isVisible())
                log += std::format(" {} at {:.4f},{:.4f} size {:.4f}x{:.4f} pref {:.4f}x{:.4f}", cell->getItem(), cell->getLayoutX(), cell->getLayoutY(), cell->getWidth(), cell->getHeight(),
                                   cell->prefWidth(-1), cell->prefHeight(-1));
        log += "\n";
    }
    EXPECT_EQ(log, R"fx(across 13: One at 0.0000,0.0000 size 42.4697x118.0000 pref 42.4697x22.0000 Two at 42.0000,0.0000 size 42.5269x118.0000 pref 42.5269x22.0000 Three at 85.0000,0.0000 size 53.5210x118.0000 pref 53.5210x22.0000 Four at 139.0000,0.0000 size 45.0151x118.0000 pref 45.0151x22.0000
down 13: One at 0.0000,0.0000 size 398.0000x22.0000 pref 42.4697x22.0000 Two at 0.0000,22.0000 size 398.0000x22.0000 pref 42.5269x22.0000 Three at 0.0000,44.0000 size 398.0000x22.0000 pref 53.5210x22.0000 Four at 0.0000,66.0000 size 398.0000x22.0000 pref 45.0151x22.0000
down 9.5: One at 0.0000,0.0000 size 398.0000x15.0000 pref 31.3433x15.0000 Two at 0.0000,15.0000 size 398.0000x15.0000 pref 31.3850x15.0000 Three at 0.0000,30.0000 size 398.0000x15.0000 pref 39.4192x15.0000 Four at 0.0000,45.0000 size 398.0000x15.0000 pref 33.2034x15.0000
across 9.5: One at 0.0000,0.0000 size 31.3433x118.0000 pref 31.3433x15.0000 Two at 31.0000,0.0000 size 31.3850x118.0000 pref 31.3850x15.0000 Three at 63.0000,0.0000 size 39.4192x118.0000 pref 39.4192x15.0000 Four at 102.0000,0.0000 size 33.2034x118.0000 pref 33.2034x15.0000
)fx");
}

namespace
{
    using Name = std::shared_ptr<cnaui::beans::property::SimpleStringProperty>;
    int nameUpdates = 0;
    class NameCell : public ListCell<Name>
    {
    protected:
        void updateItem(const Name& item, bool empty) override
        {
            ListCell::updateItem(item, empty);
            ++nameUpdates;
            setText(empty || !item ? "" : item->get());
        }
    };
}

// JavaFX 21, tools/javafx-probes/ExtractorCellLab-fx.txt: the cell of an item that changes inside, as a list with an extractor tells,
// shows it again at once; updateItem runs once for it, though the item is the same object.
TEST_F(Lists, ACellShowsAnUpdatedItemLikeJavaFX)
{
    auto people = FXCollections::observableArrayList<Name>([](const Name& name) { return std::vector<cnaui::beans::Observable*>{name.get()}; });
    for (const char* name : {"Ada", "Grace", "Linus"})
        people->add(std::make_shared<cnaui::beans::property::SimpleStringProperty>(name));
    auto view = std::make_shared<ListView<Name>>(people);
    view->setCellFactory([](ListView<Name>&) { return std::make_shared<NameCell>(); });
    show(std::make_shared<VBox>(view));
    frame();
    const int before = nameUpdates;
    people->get(1)->set("Barbara");
    frame();
    EXPECT_EQ(cell(*view, 1)->getText(), "Barbara");
    EXPECT_EQ(nameUpdates - before, 1);
    EXPECT_EQ(cell(*view, 0)->getText(), "Ada");
}

// JavaFX 21, tools/javafx-probes/SelectionApiLab-fx.txt: a sequence of calls on the selection and focus models of a list of ten items,
// with the selected index, item and indices and the focused index after each. One step differs on purpose (see SelectionTests and
// differences.md): after select("zz"), an item the list has not, JavaFX keeps it when select(-1) clears the index; CNAUI clears it.
TEST_F(Lists, TheSelectionModelStepByStepLikeJavaFX)
{
    auto view = std::make_shared<ListView<std::string>>(FXCollections::observableArrayList<std::string>("a", "b", "c", "d", "e", "f", "g", "h", "i", "j"));
    showList(view);
    auto m = view->getSelectionModel();
    auto f = view->getFocusModel();
    m->setSelectionMode(SelectionMode::MULTIPLE);
    std::string log;
    const auto step = [&](const std::string& what, const std::function<void()>& action) {
        action();
        std::string indices;
        for (const int i : m->getSelectedIndices().asVector())
            indices += (indices.empty() ? "" : ", ") + std::to_string(i);
        const std::string item = m->getSelectedItem().empty() ? "null" : m->getSelectedItem();
        log += std::format("{} -> index {} item {} indices [{}] focus {} empty {}\n", what, m->getSelectedIndex(), item, indices, f->getFocusedIndex(), m->isEmpty());
    };
    step("start", [] {});
    step("select(3)", [&] { m->select(3); });
    step("select(5)", [&] { m->select(5); });
    step("selectRange(7, 9)", [&] { m->selectRange(7, 9); });
    step("selectRange(2, 0)", [&] { m->selectRange(2, 0); });
    step("clearSelection(5)", [&] { m->clearSelection(5); });
    step("clearSelection(8)", [&] { m->clearSelection(8); });
    step("selectIndices(4, 12, -1, 6)", [&] { m->selectIndices(4, 12, -1, 6); });
    step("selectNext()", [&] { m->selectNext(); });
    step("selectPrevious()", [&] { m->selectPrevious(); });
    step("clearAndSelect(9)", [&] { m->clearAndSelect(9); });
    step("selectNext() at the end", [&] { m->selectNext(); });
    step("selectFirst()", [&] { m->selectFirst(); });
    step("selectLast()", [&] { m->selectLast(); });
    step("select(\"e\")", [&] { m->select(std::string("e")); });
    step("select(\"zz\")", [&] { m->select(std::string("zz")); });
    step("select(-1)", [&] { m->select(-1); });
    step("select(20)", [&] { m->select(20); });
    step("focus(2)", [&] { f->focus(2); });
    step("focusNext()", [&] { f->focusNext(); });
    step("focusPrevious()", [&] { f->focusPrevious(); });
    step("focus(50)", [&] { f->focus(50); });
    step("selectAll()", [&] { m->selectAll(); });
    step(std::string("isSelected(4) ") + (m->isSelected(4) ? "true" : "false"), [] {});
    step("clearSelection()", [&] { m->clearSelection(); });
    step("setSelectionMode(SINGLE) after selectIndices(1, 2)", [&] {
        m->setSelectionMode(SelectionMode::MULTIPLE);
        m->selectIndices(1, 2);
        m->setSelectionMode(SelectionMode::SINGLE);
    });
    step("SINGLE selectRange(4, 7)", [&] { m->selectRange(4, 7); });
    step("SINGLE selectAll()", [&] { m->selectAll(); });
    EXPECT_EQ(log, "start -> index -1 item null indices [] focus 0 empty true\n"
                   "select(3) -> index 3 item d indices [3] focus 3 empty false\n"
                   "select(5) -> index 5 item f indices [3, 5] focus 5 empty false\n"
                   "selectRange(7, 9) -> index 8 item i indices [3, 5, 7, 8] focus 8 empty false\n"
                   "selectRange(2, 0) -> index 1 item b indices [1, 2, 3, 5, 7, 8] focus 1 empty false\n"
                   "clearSelection(5) -> index 1 item b indices [1, 2, 3, 7, 8] focus 1 empty false\n"
                   "clearSelection(8) -> index 1 item b indices [1, 2, 3, 7] focus 1 empty false\n"
                   "selectIndices(4, 12, -1, 6) -> index 6 item g indices [1, 2, 3, 4, 6, 7] focus 6 empty false\n"
                   "selectNext() -> index 7 item h indices [1, 2, 3, 4, 6, 7] focus 7 empty false\n"
                   "selectPrevious() -> index 6 item g indices [1, 2, 3, 4, 6, 7] focus 6 empty false\n"
                   "clearAndSelect(9) -> index 9 item j indices [9] focus 9 empty false\n"
                   "selectNext() at the end -> index 9 item j indices [9] focus 9 empty false\n"
                   "selectFirst() -> index 0 item a indices [0, 9] focus 0 empty false\n"
                   "selectLast() -> index 9 item j indices [0, 9] focus 9 empty false\n"
                   "select(\"e\") -> index 4 item e indices [0, 4, 9] focus 4 empty false\n"
                   "select(\"zz\") -> index -1 item zz indices [0, 4, 9] focus 4 empty false\n"
                   "select(-1) -> index -1 item null indices [] focus -1 empty true\n"
                   "select(20) -> index -1 item null indices [] focus -1 empty true\n"
                   "focus(2) -> index -1 item null indices [] focus 2 empty true\n"
                   "focusNext() -> index -1 item null indices [] focus 3 empty true\n"
                   "focusPrevious() -> index -1 item null indices [] focus 2 empty true\n"
                   "focus(50) -> index -1 item null indices [] focus -1 empty true\n"
                   "selectAll() -> index 9 item j indices [0, 1, 2, 3, 4, 5, 6, 7, 8, 9] focus 9 empty false\n"
                   "isSelected(4) true -> index 9 item j indices [0, 1, 2, 3, 4, 5, 6, 7, 8, 9] focus 9 empty false\n"
                   "clearSelection() -> index -1 item null indices [] focus -1 empty true\n"
                   "setSelectionMode(SINGLE) after selectIndices(1, 2) -> index 2 item c indices [2] focus 2 empty false\n"
                   "SINGLE selectRange(4, 7) -> index 6 item g indices [6] focus 6 empty false\n"
                   "SINGLE selectAll() -> index 6 item g indices [6] focus 6 empty false\n");
}
