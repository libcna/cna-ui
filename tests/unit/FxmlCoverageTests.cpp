// SPDX-License-Identifier: MIT
// What an FXML document may set, next to JavaFX 21: tests/data/javafx-writable.txt names for every class of JavaFX the
// setters that it declares (W), the lists and maps that it can fill (L) and its static setters for children (S)
// (~/deps/cnaui-javafx-probes/WritableLab.java). Each of them is described for FXML here, or named below with the reason.
#include "UiFixture.hpp"

#include <fstream>
#include <map>
#include <set>
#include <sstream>

#include "CNAUI/fxml/ControlTypes.hpp"
#include "CNAUI/fxml/FXMLLoader.hpp"
#include "CNAUI/reflect/TypeRegistry.hpp"
#include "CNAUI/scene/control/Spinner.hpp"
#include "CNAUI/scene/control/TabPane.hpp"
#include "CNAUI/scene/layout/VBox.hpp"
#include "CNAUI/scene/text/Text.hpp"

using cnaui::reflect::TypeRegistry;

namespace
{
    // Classes that FXML cannot make here.
    const std::set<std::string> NOT_DESCRIBED{
        // the third dimension, which is not there
        "Box", "Camera", "Cylinder", "DirectionalLight", "LightBase", "MeshView", "PerspectiveCamera", "PhongMaterial", "PointLight", "Shape3D", "Sphere", "SpotLight", "SubScene",
        "TriangleMesh",
        // effects that are not there
        "DisplacementMap", "FloatMap",
        // cells, which factories make
        "Cell", "CheckBoxListCell", "CheckBoxTableCell", "CheckBoxTreeCell", "CheckBoxTreeTableCell", "ChoiceBoxListCell", "ChoiceBoxTableCell", "ChoiceBoxTreeCell",
        "ChoiceBoxTreeTableCell", "ComboBoxListCell", "ComboBoxTableCell", "ComboBoxTreeCell", "ComboBoxTreeTableCell", "TextFieldListCell", "TextFieldTableCell", "TextFieldTreeCell",
        "TextFieldTreeTableCell", "TreeCell", "TreeTableRow",
        // dialogs and choosers, which a program makes and shows
        "Alert", "ChoiceDialog", "Dialog", "DirectoryChooser", "FileChooser",
        // what a program makes or is given
        "CheckBoxTreeItem", "Clipboard", "DragEvent", "Dragboard", "GraphicsContext", "InputMethodEvent", "Mnemonic", "MouseEvent", "MultipleSelectionModel", "SkinBase",
        "SnapshotParameters", "SpinnerValueFactory", "TableSelectionModel", "TextFormatter", "Timeline"};
    // Members that FXML cannot set here.
    const std::set<std::string> NOT_SET{
        // the third dimension, which is not there
        "Affine mxz", "Affine myz", "Affine mzx", "Affine mzy", "Affine mzz", "Affine tz", "Node depthTest", "Node rotationAxis", "Node scaleZ", "Node translateZ", "Rotate axis",
        "RotateTransition axis", "ScaleTransition byZ", "ScaleTransition fromZ", "ScaleTransition toZ", "Scene camera", "TranslateTransition byZ", "TranslateTransition fromZ",
        "TranslateTransition toZ",
        // objects that a program makes: factories, models, converters, skins and the like
        "Affine toTransform", "ChoiceBox converter", "ChoiceBox selectionModel", "ComboBox buttonCell", "ComboBox cellFactory", "ComboBox converter", "ComboBox selectionModel",
        "Control skin", "DatePicker converter", "DatePicker dayCellFactory", "ListView cellFactory", "ListView focusModel", "ListView selectionModel", "Node eventDispatcher",
        "Node inputMethodRequests", "PopupControl skin", "Scene eventDispatcher", "TableColumn cellFactory", "TableColumnBase comparator", "TableView focusModel",
        "TableView rowFactory", "TableView selectionModel", "TableView sortPolicy", "TreeTableColumn cellFactory", "TreeTableView focusModel", "TreeTableView rowFactory",
        "TreeTableView selectionModel", "TreeTableView sortPolicy", "TreeView cellFactory", "TreeView focusModel", "TreeView selectionModel", "ValueAxis tickLabelFormatter",
        "Window eventDispatcher",
        // lists and maps that tell more than they take
        "Animation cuePoints", "Axis tickMarks", "ColorPicker customColors", "Parent childrenUnmodifiable", "Scene accelerators", "Scene mnemonics", "SplitPane dividers",
        "TableView visibleLeafColumns", "TextArea paragraphs", "ToggleGroup toggles", "TreeTableView visibleLeafColumns",
        // the map of a node is filled by <properties>, which the loader reads itself; the other maps are not
        "MenuItem properties", "Node properties", "Scene properties", "Tab properties", "TableColumnBase properties", "ToggleGroup properties", "Window properties",
        // not in the API, see docs/api-compatibility/differences.md
        "DatePicker chronology", "MenuBar useSystemMenuBar", "Stage fullScreenExitKeyCombination", "Window forceIntegerRenderScale", "Window renderScaleX", "Window renderScaleY",
        // the bounds of a viewport have no text
        "ScrollPane viewportBounds"};
}

class FxmlMembersLikeJavaFX : public cnaui::test::UiTest
{
};

TEST_F(FxmlMembersLikeJavaFX, WhatADocumentMaySet)
{
    cnaui::fxml::FXMLLoader loader; // describes the classes
    using Row = std::shared_ptr<std::string>;
    // Generic classes have no description of their own: the field of a controller chooses one.
    const std::map<std::string, const cnaui::reflect::Type*> generic{
        {"TableView", &TypeRegistry::get<cnaui::scene::control::TableView<Row>>()},
        {"TableColumn", &TypeRegistry::get<cnaui::scene::control::TableColumn<Row, std::string>>()},
        {"TableColumnBase", &TypeRegistry::get<cnaui::scene::control::TableColumn<Row, std::string>>()}, // which knows what its bases have
        {"TreeTableView", &TypeRegistry::get<cnaui::scene::control::TreeTableView<Row>>()},
        {"TreeTableColumn", &TypeRegistry::get<cnaui::scene::control::TreeTableColumn<Row, std::string>>()},
        {"ComboBoxBase", &TypeRegistry::get<cnaui::scene::control::ComboBoxBase<std::string>>()},
    };
    std::ifstream in(CNAUI_TEST_WRITABLE);
    ASSERT_TRUE(in.good()) << CNAUI_TEST_WRITABLE;
    std::set<std::string> classes, members, usedClasses, usedMembers;
    int found = 0;
    for (std::string line; std::getline(in, line);)
    {
        std::istringstream words(line);
        std::string name, kind, member;
        words >> name >> kind >> member;
        const std::string simple = name.substr(name.rfind('.') + 1);
        const auto known = generic.find(simple);
        const auto* type = known != generic.end() ? known->second : TypeRegistry::find(name);
        if (type == nullptr)
        {
            (NOT_DESCRIBED.contains(simple) ? usedClasses : classes).insert(simple);
            continue;
        }
        const auto* made = type->constructor();
        const bool has = kind == "S" ? type->attached(member) != nullptr
                                     : static_cast<bool>(type->member(member)) || (made != nullptr && std::ranges::find(made->arguments, member) != made->arguments.end());
        if (has)
            ++found;
        else
            (NOT_SET.contains(simple + " " + member) ? usedMembers : members).insert(simple + " " + member);
    }
    const auto listed = [](const std::set<std::string>& all) {
        std::string text;
        for (const auto& one : all)
            text += "\"" + one + "\", ";
        return text;
    };
    EXPECT_TRUE(classes.empty()) << "classes of JavaFX that are neither described nor named in NOT_DESCRIBED: " << listed(classes);
    EXPECT_TRUE(members.empty()) << "members of JavaFX that are neither described nor named in NOT_SET: " << listed(members);
    EXPECT_EQ(usedClasses.size(), NOT_DESCRIBED.size()) << "NOT_DESCRIBED names a class that is described by now";
    EXPECT_EQ(usedMembers.size(), NOT_SET.size()) << "NOT_SET names a member that is described by now";
    EXPECT_GT(found, 800);
}

TEST_F(FxmlMembersLikeJavaFX, ADocumentSetsThem)
{
    cnaui::fxml::FXMLLoader loader;
    std::istringstream document(R"(<?xml version="1.0" encoding="UTF-8"?>
<?import javafx.scene.control.*?>
<?import javafx.scene.layout.*?>
<?import javafx.scene.text.*?>
<VBox xmlns:fx="http://javafx.com/fxml" accessibleText="the box" accessibleHelp="holds things" accessibleRole="TOOL_BAR" accessibleRoleDescription="bar"
      blendMode="MULTIPLY" cache="true" cacheHint="SPEED" cacheShape="false">
    <Text fx:id="text" text="t" fontSmoothingType="LCD" boundsType="VISUAL"/>
    <TabPane fx:id="tabs" tabDragPolicy="REORDER" rotateGraphic="true"/>
    <Spinner fx:id="spinner" promptText="how many"/>
    <Spinner>
        <valueFactory>
            <SpinnerValueFactory.IntegerSpinnerValueFactory min="2" max="9" initialValue="5" amountToStepBy="2" wrapAround="true"/>
        </valueFactory>
    </Spinner>
</VBox>)");
    const auto root = loader.load<cnaui::scene::layout::VBox>(document);
    ASSERT_TRUE(root);
    EXPECT_EQ(root->getAccessibleText(), "the box");
    EXPECT_EQ(root->getAccessibleHelp(), "holds things");
    EXPECT_EQ(root->getAccessibleRole(), cnaui::scene::AccessibleRole::TOOL_BAR);
    EXPECT_EQ(root->getAccessibleRoleDescription(), "bar");
    EXPECT_EQ(root->getBlendMode(), cnaui::scene::effect::BlendMode::MULTIPLY);
    EXPECT_TRUE(root->isCache());
    EXPECT_EQ(root->getCacheHint(), cnaui::scene::CacheHint::SPEED);
    EXPECT_FALSE(root->isCacheShape());
    const auto text = std::dynamic_pointer_cast<cnaui::scene::text::Text>(root->getChildren().get(0));
    ASSERT_TRUE(text);
    EXPECT_EQ(text->getFontSmoothingType(), cnaui::scene::text::FontSmoothingType::LCD);
    EXPECT_EQ(text->getBoundsType(), cnaui::scene::text::TextBoundsType::VISUAL);
    const auto tabs = std::dynamic_pointer_cast<cnaui::scene::control::TabPane>(root->getChildren().get(1));
    ASSERT_TRUE(tabs);
    EXPECT_EQ(tabs->getTabDragPolicy(), cnaui::scene::control::TabPane::TabDragPolicy::REORDER);
    EXPECT_TRUE(tabs->isRotateGraphic());
    const auto spinner = std::dynamic_pointer_cast<cnaui::scene::control::Spinner<int>>(root->getChildren().get(2));
    ASSERT_TRUE(spinner);
    EXPECT_EQ(spinner->getPromptText(), "how many");
    const auto counted = std::dynamic_pointer_cast<cnaui::scene::control::Spinner<int>>(root->getChildren().get(3));
    ASSERT_TRUE(counted);
    const auto factory = std::dynamic_pointer_cast<cnaui::scene::control::IntegerSpinnerValueFactory>(counted->getValueFactory());
    ASSERT_TRUE(factory);
    EXPECT_EQ(factory->getMin(), 2);
    EXPECT_EQ(factory->getMax(), 9);
    EXPECT_EQ(factory->getAmountToStepBy(), 2);
    EXPECT_TRUE(factory->isWrapAround());
    EXPECT_EQ(counted->getValue(), 5);
    counted->increment();
    EXPECT_EQ(counted->getValue(), 7);
}
