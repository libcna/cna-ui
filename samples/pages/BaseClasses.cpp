// SPDX-License-Identifier: MIT
// The base classes of controls (javafx.scene.control): one function serves every Labeled, ButtonBase, TextInputControl, ComboBoxBase or
// selection model; and the value factories of spinners by their JavaFX names.
#include <format>

#include <CNAUI/collections/FXCollections.hpp>
#include <CNAUI/scene/control/ButtonBase.hpp>
#include <CNAUI/scene/control/CheckBox.hpp>
#include <CNAUI/scene/control/ChoiceBox.hpp>
#include <CNAUI/scene/control/ColorPicker.hpp>
#include <CNAUI/scene/control/ComboBox.hpp>
#include <CNAUI/scene/control/ComboBoxBase.hpp>
#include <CNAUI/scene/control/Hyperlink.hpp>
#include <CNAUI/scene/control/Label.hpp>
#include <CNAUI/scene/control/Labeled.hpp>
#include <CNAUI/scene/control/ListView.hpp>
#include <CNAUI/scene/control/PasswordField.hpp>
#include <CNAUI/scene/control/SelectionModel.hpp>
#include <CNAUI/scene/control/SingleSelectionModel.hpp>
#include <CNAUI/scene/control/Spinner.hpp>
#include <CNAUI/scene/control/SpinnerValueFactory.hpp>
#include <CNAUI/scene/control/TabPane.hpp>
#include <CNAUI/scene/control/TextArea.hpp>
#include <CNAUI/scene/control/TextField.hpp>
#include <CNAUI/scene/control/TextInputControl.hpp>
#include <CNAUI/scene/control/ToggleButton.hpp>
#include <CNAUI/scene/layout/VBox.hpp>

#include "Parts.hpp"
#include "Sample.hpp"

using namespace cnaui;
using namespace cnaui::scene;
using namespace cnaui::scene::control;
using collections::FXCollections;
using samples::button;
using samples::group;
using samples::row;

namespace
{
    // One function for every kind of labeled control.
    void emphasize(Labeled& labeled, bool on)
    {
        labeled.setUnderline(on);
        labeled.setContentDisplay(on ? ContentDisplay::TOP : ContentDisplay::LEFT);
        labeled.setGraphic(on ? std::make_shared<Label>("*") : nullptr);
    }
    // One for every text input control.
    void shout(TextInputControl& input)
    {
        input.appendText("!");
        input.selectAll();
    }
    // One for every combo box base, whatever its value.
    template <typename T>
    std::string describe(const ComboBoxBase<T>& box)
    {
        return std::format("{}: editable {}, showing {}, armed {}", box.getTypeSelector(), box.isEditable(), box.isShowing(), box.isArmed());
    }
    // One for every selection model.
    template <typename T>
    void next(SelectionModel<T>& model)
    {
        model.selectNext();
    }
    // And one for every single selection model.
    template <typename T>
    std::string selected(const SingleSelectionModel<T>& model)
    {
        return std::format("index {}", model.getSelectedIndex());
    }
}

CNAUI_SAMPLE("javafx.scene.control", "Labeled",
             "The base classes of controls: functions written for Labeled, ButtonBase, TextInputControl, ComboBoxBase, SelectionModel and "
             "SingleSelectionModel serve every control of that kind at once.",
             [](samples::Context& context) -> NodePtr {
                 auto label = std::make_shared<Label>("a label");
                 auto check = std::make_shared<CheckBox>("a check box");
                 auto toggle = std::make_shared<ToggleButton>("a toggle button");
                 auto link = std::make_shared<Hyperlink>("a hyperlink");
                 const std::vector<std::shared_ptr<Labeled>> labeled{label, check, toggle, link};
                 const std::vector<std::shared_ptr<ButtonBase>> buttons{check, toggle, link};
                 for (const auto& each : buttons)
                     each->setOnAction([&context, raw = each.get()] { context.log(raw->getText() + " fired"); });
                 auto field = std::make_shared<TextField>("field");
                 auto password = std::make_shared<PasswordField>();
                 password->setText("secret");
                 auto area = std::make_shared<TextArea>("area");
                 area->setPrefRowCount(2);
                 const std::vector<std::shared_ptr<TextInputControl>> inputs{field, password, area};
                 auto combo = std::make_shared<ComboBox<std::string>>(FXCollections::observableArrayList<std::string>("one", "two", "three"));
                 auto picker = std::make_shared<ColorPicker>();
                 auto choice = std::make_shared<ChoiceBox<std::string>>(FXCollections::observableArrayList<std::string>("red", "green", "blue"));
                 auto tabs = std::make_shared<TabPane>(std::make_shared<Tab>("first"), std::make_shared<Tab>("second"), std::make_shared<Tab>("third"));
                 tabs->setPrefHeight(60);
                 auto list = std::make_shared<ListView<std::string>>(FXCollections::observableArrayList<std::string>("a", "b", "c", "d"));
                 list->setPrefHeight(100);
                 auto emphasized = std::make_shared<bool>(false);
                 return std::make_shared<layout::VBox>(
                     10, group("Labeled and ButtonBase", {row({label, check, toggle, link}), row({button("emphasize every Labeled", [labeled, emphasized] {
                                                                                                   *emphasized = !*emphasized;
                                                                                                   for (const auto& each : labeled)
                                                                                                       emphasize(*each, *emphasized);
                                                                                               }),
                                                                                               button("fire every ButtonBase", [buttons] {
                                                                                                   for (const auto& each : buttons)
                                                                                                       each->fire();
                                                                                               })})}),
                     group("TextInputControl", {row({field, password, area}), button("append and select in every TextInputControl", [inputs] {
                                                                                      for (const auto& each : inputs)
                                                                                          shout(*each);
                                                                                  })}),
                     group("ComboBoxBase", {row({combo, picker}), button("describe every ComboBoxBase", [combo, picker, &context] {
                                                                      context.log(describe(*combo));
                                                                      context.log(describe(*picker));
                                                                  })}),
                     group("SelectionModel and SingleSelectionModel", {row({choice, tabs, list}), button("selectNext() in every model", [choice, tabs, list, &context] {
                                                                                                         next(*choice->getSelectionModel());
                                                                                                         next(*tabs->getSelectionModel());
                                                                                                         next(*list->getSelectionModel());
                                                                                                         context.log(std::format("choice {}, tabs {}, list index {}", selected(*choice->getSelectionModel()),
                                                                                                                                 selected(*tabs->getSelectionModel()), list->getSelectionModel()->getSelectedIndex()));
                                                                                                     })}));
             })

CNAUI_SAMPLE("javafx.scene.control", "SpinnerValueFactory",
             "The values of a spinner come from its SpinnerValueFactory: an IntegerSpinnerValueFactory steps by a whole amount, a "
             "DoubleSpinnerValueFactory by a fraction, a ListSpinnerValueFactory through a list; wrapAround makes the last value lead to the "
             "first. One function steps any of them.",
             [](samples::Context& context) -> NodePtr {
                 using Ints = SpinnerValueFactory<int>::IntegerSpinnerValueFactory;
                 using Doubles = SpinnerValueFactory<double>::DoubleSpinnerValueFactory;
                 using Words = SpinnerValueFactory<std::string>::ListSpinnerValueFactory;
                 auto ints = std::make_shared<Ints>(0, 100, 50, 5);
                 auto doubles = std::make_shared<Doubles>(0.0, 1.0, 0.5, 0.05);
                 auto words = std::make_shared<Words>(FXCollections::observableArrayList<std::string>("spring", "summer", "autumn", "winter"));
                 words->setWrapAround(true);
                 auto a = std::make_shared<Spinner<int>>(ints);
                 auto b = std::make_shared<Spinner<double>>(doubles);
                 auto c = std::make_shared<Spinner<std::string>>(words);
                 const auto step = []<typename T>(SpinnerValueFactory<T>& factory, int steps) { factory.increment(steps); };
                 auto wrap = std::make_shared<CheckBox>("wrapAround for the numbers");
                 wrap->selectedProperty().addListener([ints, doubles](const auto&, bool, bool on) {
                     ints->setWrapAround(on);
                     doubles->setWrapAround(on);
                 });
                 return std::make_shared<layout::VBox>(10, row({std::make_shared<Label>("IntegerSpinnerValueFactory"), a}), row({std::make_shared<Label>("DoubleSpinnerValueFactory"), b}),
                                                       row({std::make_shared<Label>("ListSpinnerValueFactory"), c}), wrap,
                                                       button("three steps in every factory", [ints, doubles, words, step, &context] {
                                                           step(*ints, 3);
                                                           step(*doubles, 3);
                                                           step(*words, 3);
                                                           context.log(std::format("{}, {:.2f}, {}", ints->getValue(), doubles->getValue(), words->getValue()));
                                                       }));
             })
