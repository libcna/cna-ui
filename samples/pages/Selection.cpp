// SPDX-License-Identifier: MIT
// The selection and focus models of a list (javafx.scene.control): each button calls one method, and the log tells the selected
// index, item and indices and the focused index after it.
#include <format>

#include <CNAUI/collections/FXCollections.hpp>
#include <CNAUI/scene/control/ListView.hpp>
#include <CNAUI/scene/control/SelectionMode.hpp>
#include <CNAUI/scene/control/ToggleButton.hpp>

#include "Parts.hpp"
#include "Sample.hpp"

using namespace cnaui;
using namespace cnaui::scene;
using namespace cnaui::scene::control;
using collections::FXCollections;
using samples::button;
using samples::group;
using samples::row;

CNAUI_SAMPLE("javafx.scene.control", "MultipleSelectionModel",
             "The models behind a list: a MultipleSelectionModel (select, selectRange, selectIndices, clearSelection, selectAll, selectNext "
             "and the rest) and a FocusModel (focus, focusNext, focusPrevious). The selection mode switches between SINGLE and MULTIPLE; "
             "each call is logged with what it left.",
             [](samples::Context& context) -> NodePtr {
                 auto list = std::make_shared<ListView<std::string>>(FXCollections::observableArrayList<std::string>("alpha", "bravo", "charlie", "delta", "echo", "foxtrot", "golf", "hotel"));
                 list->setPrefHeight(200);
                 auto m = list->getSelectionModel();
                 auto f = list->getFocusModel();
                 m->setSelectionMode(SelectionMode::MULTIPLE);
                 const auto call = [m, f, &context](std::string name, std::function<void()> action) {
                     return button(name, [m, f, name, action, &context] {
                         action();
                         std::string indices;
                         for (const int i : m->getSelectedIndices().asVector())
                             indices += (indices.empty() ? "" : ", ") + std::to_string(i);
                         context.log(std::format("{}: index {}, item '{}', indices [{}], focus {}", name, m->getSelectedIndex(), m->getSelectedItem(), indices, f->getFocusedIndex()));
                     });
                 };
                 auto mode = std::make_shared<ToggleButton>("MULTIPLE");
                 mode->setSelected(true);
                 mode->selectedProperty().addListener([m, mode](const auto&, bool, bool now) {
                     m->setSelectionMode(now ? SelectionMode::MULTIPLE : SelectionMode::SINGLE);
                     mode->setText(now ? "MULTIPLE" : "SINGLE");
                 });
                 auto selection = samples::flow({call("select(2)", [m] { m->select(2); }), call("select(\"golf\")", [m] { m->select(std::string("golf")); }),
                                                 call("selectRange(3, 6)", [m] { m->selectRange(3, 6); }), call("selectIndices(0, 7)", [m] { m->selectIndices(0, 7); }),
                                                 call("clearSelection(3)", [m] { m->clearSelection(3); }), call("clearAndSelect(1)", [m] { m->clearAndSelect(1); }),
                                                 call("selectNext()", [m] { m->selectNext(); }), call("selectPrevious()", [m] { m->selectPrevious(); }),
                                                 call("selectFirst()", [m] { m->selectFirst(); }), call("selectLast()", [m] { m->selectLast(); }),
                                                 call("selectAll()", [m] { m->selectAll(); }), call("clearSelection()", [m] { m->clearSelection(); })});
                 auto focus = samples::flow({call("focus(4)", [f] { f->focus(4); }), call("focusNext()", [f] { f->focusNext(); }), call("focusPrevious()", [f] { f->focusPrevious(); })});
                 return std::make_shared<layout::VBox>(10, row({list, mode}), group("MultipleSelectionModel", {selection}), group("FocusModel", {focus}));
             })
