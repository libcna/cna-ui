// SPDX-License-Identifier: MIT
// Dashboard.java in this directory, ported to CNAUI. The statements are in the same order as in the original, so the
// two files can be read next to each other; both use dashboard.css. docs/development/porting.md explains the differences.
#include <cmath>
#include <random>
#include <regex>
#include <vector>

#include <CNAUI/animation/Animation.hpp>
#include <CNAUI/animation/AnimationTimer.hpp>
#include <CNAUI/animation/FadeTransition.hpp>
#include <CNAUI/animation/Interpolator.hpp>
#include <CNAUI/animation/KeyFrame.hpp>
#include <CNAUI/animation/ParallelTransition.hpp>
#include <CNAUI/animation/RotateTransition.hpp>
#include <CNAUI/animation/Timeline.hpp>
#include <CNAUI/animation/TranslateTransition.hpp>
#include <CNAUI/application/Application.hpp>
#include <CNAUI/beans/binding/Bindings.hpp>
#include <CNAUI/beans/binding/BooleanBinding.hpp>
#include <CNAUI/collections/FXCollections.hpp>
#include <CNAUI/collections/ObservableList.hpp>
#include <CNAUI/css/PseudoClass.hpp>
#include <CNAUI/geometry/Insets.hpp>
#include <CNAUI/geometry/Pos.hpp>
#include <CNAUI/scene/Node.hpp>
#include <CNAUI/scene/Scene.hpp>
#include <CNAUI/scene/canvas/Canvas.hpp>
#include <CNAUI/scene/canvas/GraphicsContext.hpp>
#include <CNAUI/scene/chart/LineChart.hpp>
#include <CNAUI/scene/chart/NumberAxis.hpp>
#include <CNAUI/scene/chart/PieChart.hpp>
#include <CNAUI/scene/chart/XYChart.hpp>
#include <CNAUI/scene/control/Button.hpp>
#include <CNAUI/scene/control/Label.hpp>
#include <CNAUI/scene/control/Slider.hpp>
#include <CNAUI/scene/control/Tab.hpp>
#include <CNAUI/scene/control/TabPane.hpp>
#include <CNAUI/scene/control/TextField.hpp>
#include <CNAUI/scene/control/TextFormatter.hpp>
#include <CNAUI/scene/layout/ColumnConstraints.hpp>
#include <CNAUI/scene/layout/GridPane.hpp>
#include <CNAUI/scene/layout/HBox.hpp>
#include <CNAUI/scene/layout/Pane.hpp>
#include <CNAUI/scene/layout/Priority.hpp>
#include <CNAUI/scene/layout/StackPane.hpp>
#include <CNAUI/scene/layout/VBox.hpp>
#include <CNAUI/scene/paint/Color.hpp>
#include <CNAUI/scene/shape/Rectangle.hpp>
#include <CNAUI/stage/Stage.hpp>
#include <CNAUI/util/Duration.hpp>

using namespace cnaui::animation;
using namespace cnaui::application;
using namespace cnaui::beans::binding;
using namespace cnaui::collections;
using namespace cnaui::css;
using namespace cnaui::geometry;
using namespace cnaui::scene;
using namespace cnaui::scene::canvas;
using namespace cnaui::scene::chart;
using namespace cnaui::scene::control;
using namespace cnaui::scene::layout;
using namespace cnaui::scene::paint;
using namespace cnaui::scene::shape;
using namespace cnaui::stage;
using namespace cnaui::util;

class Dashboard : public Application
{
    static inline const PseudoClass INVALID = PseudoClass::getPseudoClass("invalid");
    static inline const PseudoClass PROBLEM = PseudoClass::getPseudoClass("problem");
    std::mt19937 random{7};
    int nextInt(int bound) { return std::uniform_int_distribution<int>(0, bound - 1)(random); } // Random.nextInt(bound)

public:
    void start(Stage& stage) override
    {
        auto tabs = std::make_shared<TabPane>(std::make_shared<Tab>("Charts", charts()), std::make_shared<Tab>("Form", form()), std::make_shared<Tab>("Motion", motion()),
                                              std::make_shared<Tab>("Canvas", canvas()));
        tabs->setTabClosingPolicy(TabPane::TabClosingPolicy::UNAVAILABLE);
        auto scene = std::make_shared<Scene>(tabs, 720, 460);
        scene->getStylesheets().add(std::string(CNAUI_EXAMPLE_RESOURCES) + "/dashboard.css"); // in place of getClass().getResource()
        stage.setTitle("Dashboard");
        stage.setScene(scene);
        stage.show();
    }

private:
    /// A line chart that gets a new value every half second, and a pie chart that follows a slider.
    NodePtr charts()
    {
        auto time = std::make_shared<NumberAxis>(0, 20, 5);
        time->setLabel("Seconds");
        auto load = std::make_shared<NumberAxis>(0, 100, 25);
        load->setLabel("Load");
        auto line = std::make_shared<LineChart<double, double>>(time, load);
        line->setTitle("Load");
        line->setAnimated(false);
        line->setCreateSymbols(false);
        line->setLegendVisible(false);
        auto series = std::make_shared<XYChart<double, double>::Series>();
        line->getData().add(series);
        auto seconds = std::make_shared<double>(0); // Java uses an array of one element for this
        auto feed = std::make_shared<Timeline>(KeyFrame(Duration::millis(500), [=, this] {
            series->getData().add(std::make_shared<XYChart<double, double>::Data>(*seconds, 20 + nextInt(60)));
            *seconds += 0.5;
            if (*seconds > 20)
            {
                series->getData().removeAt(0);
                time->setLowerBound(*seconds - 20);
                time->setUpperBound(*seconds);
            }
        }));
        feed->setCycleCount(Timeline::INDEFINITE);
        feed->play();

        auto used = std::make_shared<PieChart::Data>("Used", 30);
        auto free = std::make_shared<PieChart::Data>("Free", 70);
        auto pie = std::make_shared<PieChart>(FXCollections::observableArrayList(used, free));
        pie->setTitle("Disk");
        pie->setLabelsVisible(false);
        auto share = std::make_shared<Slider>(0, 100, 30);
        used->pieValueProperty().bind(share->valueProperty());
        free->pieValueProperty().bind(share->valueProperty().multiply(-1)->add(100));
        auto shown = std::make_shared<Label>();
        shown->textProperty().bind(Bindings::format("%.0f %% used", share->valueProperty()));
        auto right = std::make_shared<VBox>(6, pie, share, shown);
        right->setAlignment(Pos::CENTER);
        right->setPrefWidth(260);
        auto box = std::make_shared<HBox>(10, line, right);
        HBox::setHgrow(line, Priority::ALWAYS);
        box->setPadding(Insets(10));
        return box;
    }

    /// Fields that are checked while the user types; the button is on when all is well.
    NodePtr form()
    {
        auto name = std::make_shared<TextField>();
        auto age = std::make_shared<TextField>();
        age->setTextFormatter(std::make_shared<TextFormatter<std::string>>(
            [](TextFormatterBase::Change& change) { return std::regex_match(change.getControlNewText(), std::regex("\\d{0,3}")) ? &change : nullptr; }));
        auto email = std::make_shared<TextField>();
        auto hint = std::make_shared<Label>("All fields are needed.");
        hint->getStyleClass().add("hint");
        auto nameBad = name->textProperty().isEmpty();
        auto ageBad = Bindings::createBooleanBinding([age = age.get()] { return age->getText().empty() || std::stoi(age->getText()) > 120; }, age->textProperty());
        auto emailBad = Bindings::createBooleanBinding([email = email.get()] { return !std::regex_match(email->getText(), std::regex("[^@ ]+@[^@ ]+\\.[a-z]+")); }, email->textProperty());
        name->textProperty().addListener([=, name = name.get()](const auto&) { name->pseudoClassStateChanged(INVALID, nameBad->get()); });
        age->textProperty().addListener([=, age = age.get()](const auto&) { age->pseudoClassStateChanged(INVALID, ageBad->get()); });
        email->textProperty().addListener([=, email = email.get()](const auto&) { email->pseudoClassStateChanged(INVALID, emailBad->get()); });
        auto send = std::make_shared<Button>("Send");
        send->disableProperty().bind(nameBad->or_(ageBad)->or_(emailBad));
        send->setOnAction([=] {
            hint->setText("Sent: " + name->getText() + ", " + age->getText() + ", " + email->getText());
            hint->pseudoClassStateChanged(PROBLEM, false);
        });
        age->focusedProperty().addListener([=](const auto&, bool, bool is) {
            if (!is && ageBad->get())
            {
                hint->setText("The age is a number up to 120.");
                hint->pseudoClassStateChanged(PROBLEM, true);
            }
        });

        auto grid = std::make_shared<GridPane>();
        grid->setHgap(8);
        grid->setVgap(8);
        auto labels = std::make_shared<ColumnConstraints>();
        labels->setPercentWidth(25);
        auto fields = std::make_shared<ColumnConstraints>();
        fields->setHgrow(Priority::ALWAYS);
        grid->getColumnConstraints().addAll(labels, fields);
        grid->addRow(0, std::make_shared<Label>("Name"), name);
        grid->addRow(1, std::make_shared<Label>("Age"), age);
        grid->addRow(2, std::make_shared<Label>("E-mail"), email);
        grid->add(send, 1, 3);
        grid->add(hint, 0, 4, 2, 1);
        auto heading = std::make_shared<Label>("Registration");
        heading->getStyleClass().add("heading");
        auto card = std::make_shared<VBox>(heading, grid);
        card->getStyleClass().add("card");
        card->setMaxWidth(380);
        auto pane = std::make_shared<StackPane>(card);
        pane->setPadding(Insets(20));
        StackPane::setAlignment(card, Pos::TOP_CENTER);
        return pane;
    }

    /// A square that moves, turns and fades when a button says so.
    NodePtr motion()
    {
        auto square = std::make_shared<Rectangle>(60, 60, Color::CORNFLOWERBLUE);
        square->setArcWidth(12);
        square->setArcHeight(12);
        auto move = std::make_shared<TranslateTransition>(Duration::seconds(1), square);
        move->setByX(300);
        move->setInterpolator(Interpolator::EASE_BOTH);
        auto turn = std::make_shared<RotateTransition>(Duration::seconds(1), square);
        turn->setByAngle(180);
        auto fade = std::make_shared<FadeTransition>(Duration::millis(500), square);
        fade->setFromValue(1);
        fade->setToValue(0.3);
        fade->setAutoReverse(true);
        fade->setCycleCount(2);
        auto all = std::make_shared<ParallelTransition>(move, turn, fade);
        auto state = std::make_shared<Label>("Ready");
        all->setOnFinished([state = state.get(), square = square.get()] { state->setText("Finished at x = " + std::to_string(std::lround(square->getTranslateX()))); });
        auto go = std::make_shared<Button>("Go");
        go->getStyleClass().add("ball-button");
        go->setOnAction([=] {
            state->setText("Running");
            all->playFromStart();
        });
        auto back = std::make_shared<Button>("Back");
        back->setOnAction([=] {
            all->stop();
            square->setTranslateX(0);
            square->setRotate(0);
            square->setOpacity(1);
            state->setText("Ready");
        });
        go->disableProperty().bind(all->statusProperty().isEqualTo(Animation::Status::RUNNING));
        auto track = std::make_shared<Pane>(square);
        track->setPrefHeight(120);
        square->setLayoutX(20);
        square->setLayoutY(30);
        auto box = std::make_shared<VBox>(10, std::make_shared<HBox>(8, go, back, state), track);
        box->setPadding(Insets(20));
        return box;
    }

    /// Balls that bounce on a canvas, drawn in every frame.
    NodePtr canvas()
    {
        auto canvas = std::make_shared<Canvas>(680, 380);
        std::vector<std::array<double, 6>> balls;
        for (int i = 0; i < 12; ++i)
            balls.push_back({40.0 + nextInt(600), 40.0 + nextInt(300), nextInt(240) - 120.0, nextInt(240) - 120.0, 8.0 + nextInt(14), static_cast<double>(nextInt(360))});
        class Bouncing : public AnimationTimer
        {
        public:
            Bouncing(std::shared_ptr<Canvas> canvas, std::vector<std::array<double, 6>> balls) : canvas_(std::move(canvas)), balls_(std::move(balls)) {}
            void handle(long long now) override
            {
                double seconds = last_ == 0 ? 0 : static_cast<double>(now - last_) / 1e9;
                last_ = now;
                GraphicsContext& g = canvas_->getGraphicsContext2D();
                g.setFill(Color::web("#1d2330"));
                g.fillRect(0, 0, canvas_->getWidth(), canvas_->getHeight());
                for (auto& ball : balls_)
                {
                    ball[0] += ball[2] * seconds;
                    ball[1] += ball[3] * seconds;
                    if (ball[0] < ball[4] || ball[0] > canvas_->getWidth() - ball[4])
                        ball[2] = -ball[2];
                    if (ball[1] < ball[4] || ball[1] > canvas_->getHeight() - ball[4])
                        ball[3] = -ball[3];
                    g.setFill(Color::hsb(ball[5], 0.6, 1));
                    g.fillOval(ball[0] - ball[4], ball[1] - ball[4], 2 * ball[4], 2 * ball[4]);
                }
                g.setFill(Color::WHITE);
                g.fillText(std::to_string(balls_.size()) + " balls", 10, 20);
            }

        private:
            std::shared_ptr<Canvas> canvas_;
            std::vector<std::array<double, 6>> balls_;
            long long last_ = 0;
        };
        auto timer = std::make_shared<Bouncing>(canvas, std::move(balls));
        timer->start();
        auto pane = std::make_shared<StackPane>(canvas);
        pane->setPadding(Insets(10));
        return pane;
    }
};

int main(int argc, char** argv)
{
    return Application::launch<Dashboard>(argc, argv);
}
