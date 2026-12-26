// SPDX-License-Identifier: MIT
// Making one's own: a control with a skin and properties that style sheets set, cells of one's own in lists and editing cells.
#include <format>

#include <CNAUI/collections/FXCollections.hpp>
#include <CNAUI/css/StyleablePropertyFactory.hpp>
#include <CNAUI/scene/control/Control.hpp>
#include <CNAUI/scene/control/ListCell.hpp>
#include <CNAUI/scene/control/ListView.hpp>
#include <CNAUI/scene/control/SkinBase.hpp>
#include <CNAUI/scene/control/cell/ChoiceBoxListCell.hpp>
#include <CNAUI/scene/control/cell/ComboBoxListCell.hpp>
#include <CNAUI/scene/paint/Color.hpp>
#include <CNAUI/scene/shape/Circle.hpp>
#include <CNAUI/scene/shape/Polygon.hpp>

#include "Parts.hpp"
#include "Sample.hpp"

using namespace cnaui;
using namespace cnaui::scene;
using namespace cnaui::scene::control;
using paint::Color;
using samples::button;
using samples::group;
using samples::row;

namespace
{
    /// A control of its own: a rating of stars, whose color, size and number style sheets can set (-rating-color, -rating-size,
    /// -rating-stars), drawn by a skin of its own.
    class Rating final : public Control
    {
    public:
        static inline css::StyleablePropertyFactory<Rating> FACTORY;
        beans::property::SimpleIntegerProperty value{3};
        css::StyleableProperty<Color> color = FACTORY.createStyleableColorProperty(this, "color", "-rating-color", [](Rating& r) { return &r.color; }, Color::GOLD);
        css::StyleableProperty<double> size = FACTORY.createStyleableNumberProperty(this, "size", "-rating-size", [](Rating& r) { return &r.size; }, 24.0);
        css::StyleableProperty<double> stars = FACTORY.createStyleableNumberProperty(this, "stars", "-rating-stars", [](Rating& r) { return &r.stars; }, 5.0);
        Rating() { getStyleClass().add("rating"); }

    protected:
        SkinPtr createDefaultSkin() override;
    };

    class RatingSkin final : public SkinBase<Rating>
    {
    public:
        explicit RatingSkin(Rating& rating) : SkinBase(rating)
        {
            rebuild();
            for (auto* property : std::vector<beans::Observable*>{&rating.value, &rating.color, &rating.size, &rating.stars})
                registerInvalidationListener(*property, [this] { rebuild(); });
        }
        [[nodiscard]] double computePrefWidth(double, double top, double right, double bottom, double left) const override
        {
            (void)top, (void)bottom;
            return left + right + getSkinnable().stars.get() * (getSkinnable().size.get() + 4);
        }
        [[nodiscard]] double computePrefHeight(double, double top, double right, double bottom, double left) const override
        {
            (void)right, (void)left;
            return top + bottom + getSkinnable().size.get();
        }

        /// The stars side by side: the layout of SkinBase would put each in the middle, as JavaFX's does.
        void layoutChildren(double x, double y, double, double) override
        {
            const double s = getSkinnable().size.get();
            int i = 0;
            for (const auto& star : getChildren())
                star->relocate(x + i++ * (s + 4), y);
        }

    private:
        void rebuild()
        {
            auto& rating = getSkinnable();
            std::vector<NodePtr> shapes;
            const double s = rating.size.get();
            for (int i = 0; i < static_cast<int>(rating.stars.get()); ++i)
            {
                std::vector<double> points;
                for (int k = 0; k < 10; ++k)
                {
                    const double angle = -std::numbers::pi / 2 + k * std::numbers::pi / 5, radius = k % 2 ? s * 0.2 : s / 2;
                    points.push_back(s / 2 + radius * std::cos(angle));
                    points.push_back(s / 2 + radius * std::sin(angle));
                }
                auto star = std::make_shared<shape::Polygon>(points);
                star->setFill(i < rating.value.get() ? rating.color.get() : Color::LIGHTGRAY);
                star->setOnMouseClicked([&rating, i](auto&) { rating.value.set(i + 1); });
                shapes.push_back(star);
            }
            getChildren().setAll(shapes);
        }
    };
    SkinPtr Rating::createDefaultSkin() { return std::make_shared<RatingSkin>(*this); }
}

CNAUI_SAMPLE("javafx.scene.control", "SkinBase",
             "A control of its own, as JavaFX writes one: a Control that holds the state and a Skin that draws it and lays it out; properties made "
             "by a StyleablePropertyFactory, so that style sheets set its color, size and number of stars. Click a star.",
             [](samples::Context& context) -> NodePtr {
                 auto plain = std::make_shared<Rating>();
                 auto styled = std::make_shared<Rating>();
                 styled->getStyleClass().add("big");
                 auto inline_ = std::make_shared<Rating>();
                 inline_->setStyle("-rating-color: #e03131; -rating-stars: 7; -rating-size: 18;");
                 for (const auto& rating : {plain, styled, inline_})
                     rating->value.addListener([&context](const auto&, int, int now) { context.log(std::format("rating {}", now)); });
                 auto root = std::make_shared<layout::VBox>(14, group("default", {plain}), group("from the style sheet: .rating.big { -rating-color: royalblue; -rating-size: 40; }", {styled}),
                                                            group("inline: -rating-color: #e03131; -rating-stars: 7; -rating-size: 18;", {inline_}));
                 root->getStylesheets().add("data:text/css,.rating.big { -rating-color: royalblue; -rating-size: 40; }");
                 std::string names;
                 for (const auto* data : Rating::FACTORY.getCssMetaData())
                     names += (names.empty() ? "" : ", ") + data->getProperty();
                 context.log("CSS properties of Rating: " + names);
                 return root;
             })

namespace
{
    struct Planet
    {
        std::string name;
        double radius = 0;
        std::string color;
        bool operator==(const Planet&) const = default;
    };
    class PlanetCell final : public ListCell<Planet>
    {
    protected:
        void updateItem(const Planet& planet, bool empty) override
        {
            ListCell::updateItem(planet, empty);
            setText(empty ? "" : std::format("{} ({:.0f} km)", planet.name, planet.radius));
            setGraphic(empty ? nullptr : std::make_shared<shape::Circle>(std::sqrt(planet.radius) / 25, Color::web(planet.color)));
        }
    };
}

CNAUI_SAMPLE("javafx.scene.control", "ListCell",
             "Cells of one's own: a cell factory makes cells whose updateItem shows each item with a text and a graphic, and is called again as "
             "cells are reused while the list scrolls. Cells that edit with a combo box or a choice box after a double click.",
             [](samples::Context& context) -> NodePtr {
                 auto planets = std::make_shared<ListView<Planet>>(collections::FXCollections::observableArrayList<Planet>(
                     Planet{"Mercury", 2440, "#9a9a9a"}, Planet{"Venus", 6052, "#d9b36c"}, Planet{"Earth", 6371, "#3f7fd0"}, Planet{"Mars", 3390, "#c1542d"},
                     Planet{"Jupiter", 69911, "#c99b72"}, Planet{"Saturn", 58232, "#e0c68a"}, Planet{"Uranus", 25362, "#8fd3dc"}, Planet{"Neptune", 24622, "#3b5fc4"}));
                 planets->setCellFactory([](ListView<Planet>&) { return std::make_shared<PlanetCell>(); });
                 planets->setPrefSize(240, 260);
                 auto combo = std::make_shared<ListView<std::string>>(collections::FXCollections::observableArrayList<std::string>("small", "medium", "large"));
                 combo->setEditable(true);
                 combo->setCellFactory(cell::ComboBoxListCell<std::string>::forListView(std::vector<std::string>{"small", "medium", "large", "huge"}));
                 combo->setPrefSize(160, 120);
                 auto choice = std::make_shared<ListView<std::string>>(collections::FXCollections::observableArrayList<std::string>("red", "green"));
                 choice->setEditable(true);
                 choice->setCellFactory(cell::ChoiceBoxListCell<std::string>::forListView(std::vector<std::string>{"red", "green", "blue"}));
                 choice->setPrefSize(160, 120);
                 for (const auto& list : {combo, choice})
                     list->setOnEditCommit([&context, raw = list.get()](auto& event) {
                         context.log(std::format("committed '{}' at {}", event.getNewValue(), event.getIndex()));
                         raw->getItems().set(event.getIndex(), event.getNewValue());
                     });
                 return row({group("a cell factory of its own", {planets}), group("ComboBoxListCell", {combo}), group("ChoiceBoxListCell", {choice})}, 16);
             })
