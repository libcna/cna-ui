// SPDX-License-Identifier: MIT
// What new objects tell of themselves, next to JavaFX 21: tests/data/javafx-defaults.txt holds what every class of
// JavaFX that can be made without arguments tells through its getters of numbers, truths, texts, enumerations and
// simple values (~/deps/cnaui-javafx-probes/DefaultsLab.java). Compared is what the descriptions for FXML can read.
#include "UiFixture.hpp"

#include <fstream>
#include <map>
#include <set>

#include "CNAUI/animation/PathTransition.hpp"
#include "CNAUI/detail/JavaFormat.hpp"
#include "CNAUI/fxml/FXMLLoader.hpp"
#include "CNAUI/reflect/TypeRegistry.hpp"
#include "CNAUI/scene/control/Labeled.hpp"
#include "CNAUI/scene/control/ScrollPane.hpp"
#include "CNAUI/scene/control/TabPane.hpp"
#include "CNAUI/scene/effect/Effects.hpp"
#include "CNAUI/scene/layout/Priority.hpp"
#include "CNAUI/scene/shape/Arc.hpp"
#include "CNAUI/scene/shape/Path.hpp"
#include "CNAUI/scene/text/Text.hpp"
#include "CNAUI/stage/PopupWindow.hpp"

using cnaui::reflect::Value;

namespace
{
    template <typename E>
    std::string enumeratorOfPlain(E value);
    template <typename E>
    std::string enumerator(E value)
    {
        if constexpr (requires { typename E::Value; }) // an enumeration with functions, which is a class around its values
            return enumerator(static_cast<typename E::Value>(value.ordinal()));
        else
            return enumeratorOfPlain(value);
    }
    template <typename E>
    std::string enumeratorOfPlain(E value)
    {
        static constexpr auto names = []<std::size_t... I>(std::index_sequence<I...>) { return std::array{cnaui::detail::enumeratorName<static_cast<E>(I)>()...}; }(std::make_index_sequence<64>());
        return std::string(names[static_cast<std::size_t>(value)]);
    }
    template <typename... E>
    std::optional<std::string> enumeratorOfAny(const Value& value)
    {
        std::optional<std::string> text;
        const auto one = [&]<typename T>(std::type_identity<T>) {
            if (const auto* v = std::any_cast<T>(&value))
                text = enumerator(*v);
            else if (const auto* o = std::any_cast<std::optional<T>>(&value))
                text = *o ? enumerator(**o) : "null";
        };
        (one(std::type_identity<E>()), ...);
        return text;
    }
    /// A value as Java writes it; empty if this test does not know its type.
    std::optional<std::string> text(const Value& value)
    {
        using namespace cnaui;
        if (!value.has_value())
            return "null";
        if (const auto* v = std::any_cast<std::string>(&value))
            return "\"" + *v + "\"";
        if (const auto* v = std::any_cast<bool>(&value))
            return *v ? "true" : "false";
        if (const auto* v = std::any_cast<double>(&value))
            return detail::javaText(*v);
        if (const auto* v = std::any_cast<int>(&value))
            return std::to_string(*v);
        if (const auto* v = std::any_cast<long long>(&value))
            return std::to_string(*v);
        if (const auto* v = std::any_cast<geometry::Insets>(&value))
            return v->toString();
        if (const auto* v = std::any_cast<util::Duration>(&value))
            return v->toString();
        if (const auto* v = std::any_cast<scene::paint::Color>(&value))
            return v->toString();
        if (const auto* v = std::any_cast<std::optional<scene::paint::Color>>(&value))
            return *v ? (*v)->toString() : "null";
        if (const auto* v = std::any_cast<std::optional<geometry::Insets>>(&value))
            return *v ? (*v)->toString() : "null";
        if (const auto* v = std::any_cast<std::optional<std::string>>(&value))
            return *v ? "\"" + **v + "\"" : "null";
        if (const auto* v = std::any_cast<scene::paint::Paint>(&value))
            return v->toString();
        return enumeratorOfAny<geometry::Pos, geometry::HPos, geometry::VPos, geometry::Orientation, geometry::NodeOrientation, geometry::Side, scene::control::ContentDisplay,
                               scene::control::OverrunStyle, scene::control::ScrollPane::ScrollBarPolicy, scene::control::TabPane::TabClosingPolicy, scene::effect::BlendMode,
                               scene::effect::BlurType, scene::shape::ArcType, scene::shape::FillRule, scene::shape::StrokeLineCap, scene::shape::StrokeLineJoin, scene::shape::StrokeType,
                               scene::text::TextAlignment, scene::layout::Priority, animation::PathTransition::OrientationType, scene::AccessibleRole, scene::CacheHint,
                               scene::text::FontSmoothingType, scene::text::TextBoundsType, scene::control::TabPane::TabDragPolicy, stage::PopupWindow::AnchorLocation>(value);
    }
}

class DefaultsLikeJavaFX : public cnaui::test::UiTest
{
};

TEST_F(DefaultsLikeJavaFX, WhatNewObjectsTell)
{
    cnaui::fxml::FXMLLoader loader; // describes the classes
    std::ifstream in(CNAUI_TEST_DEFAULTS);
    ASSERT_TRUE(in.good()) << CNAUI_TEST_DEFAULTS;
    // Deliberately different, see docs/api-compatibility/differences.md.
    const std::map<std::string, std::string> known{
        // The text field inside has the focus, not the control around it.
        {"Spinner focusTraversable", "false"},
        {"DatePicker focusTraversable", "false"},
        // An axis is at the bottom until its chart places it; JavaFX tells null.
        {"CategoryAxis side", "BOTTOM"},
        {"NumberAxis side", "BOTTOM"},
        // A window that was never shown is at 0, 0 and has no size; JavaFX tells NaN.
        {"Stage x", "0.0"}, {"Stage y", "0.0"}, {"Stage width", "0.0"}, {"Stage height", "0.0"},
        {"Popup x", "0.0"}, {"Popup y", "0.0"}, {"Popup width", "0.0"}, {"Popup height", "0.0"},
        {"PopupControl x", "0.0"}, {"PopupControl y", "0.0"}, {"ContextMenu x", "0.0"}, {"ContextMenu y", "0.0"}, {"Tooltip x", "0.0"}, {"Tooltip y", "0.0"},
    };
    std::map<std::string, cnaui::reflect::Object> objects;
    std::set<std::string> unknownTypes;
    int compared = 0;
    for (std::string line; std::getline(in, line);)
    {
        const auto space = line.find(' '), equals = line.find(" = ");
        ASSERT_NE(equals, std::string::npos) << line;
        const std::string name = line.substr(0, space), member = line.substr(space + 1, equals - space - 1), expected = line.substr(equals + 3);
        const auto* type = cnaui::reflect::TypeRegistry::find(name);
        if (type == nullptr || !type->isCreatable())
            continue;
        if (!objects.contains(name))
            objects[name] = type->create();
        const auto& object = objects[name];
        const auto found = type->member(member, object.get());
        if (!found)
            continue;
        const Value value = found.member->get(found.self);
        const auto ours = text(value);
        if (!ours)
        {
            unknownTypes.insert(value.type().name());
            continue;
        }
        ++compared;
        const std::string what = name.substr(name.rfind('.') + 1) + " " + member;
        if (const auto different = known.find(what); different != known.end())
            EXPECT_EQ(*ours, different->second) << what << ", where JavaFX has " << expected;
        else if (expected == "null" && *ours == "\"\"")
            continue; // a text is never null here
        else
            EXPECT_EQ(*ours, expected) << what;
    }
    EXPECT_GT(compared, 2200);
    std::string unknown;
    for (const auto& one : unknownTypes)
        unknown += one + " ";
    EXPECT_TRUE(unknownTypes.empty()) << "types that this test cannot write: " << unknown;
}
