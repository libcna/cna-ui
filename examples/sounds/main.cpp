// SPDX-License-Identifier: MIT
// A small piano: one AudioClip that is played faster for higher notes. Click the keys or press A S D F G H J K,
// and W E T Z U for the black ones.
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <map>
#include <numbers>

#include <CNAUI/application/Application.hpp>
#include <CNAUI/scene/control/Label.hpp>
#include <CNAUI/scene/control/Slider.hpp>
#include <CNAUI/scene/layout/HBox.hpp>
#include <CNAUI/scene/layout/Pane.hpp>
#include <CNAUI/scene/layout/VBox.hpp>
#include <CNAUI/scene/media/AudioClip.hpp>
#include <CNAUI/scene/shape/Rectangle.hpp>

using namespace cnaui;
using namespace cnaui::scene;
using paint::Color;

class Sounds : public application::Application
{
    static constexpr int RATE = 44100;
    std::filesystem::path file_;
    std::shared_ptr<media::AudioClip> note_;
    std::map<input::KeyCode, std::function<void(bool)>> keys_;

    /// A string that is struck, with a few overtones: the C in the middle of the piano.
    void writeNote() const
    {
        std::ofstream file(file_, std::ios::binary);
        const auto number = [&file](std::uint32_t value, int bytes) {
            for (int i = 0; i < bytes; ++i)
                file.put(static_cast<char>(value >> (8 * i)));
        };
        const auto count = static_cast<std::uint32_t>(RATE * 3 / 2);
        file << "RIFF";
        number(36 + count * 2, 4);
        file << "WAVEfmt ";
        number(16, 4);
        number(1, 2);
        number(1, 2);
        number(RATE, 4);
        number(RATE * 2, 4);
        number(2, 2);
        number(16, 2);
        file << "data";
        number(count * 2, 4);
        for (std::uint32_t i = 0; i < count; ++i)
        {
            const double t = static_cast<double>(i) / RATE, phase = 2 * std::numbers::pi * 261.63 * t;
            const double tone = std::sin(phase) + 0.4 * std::sin(2 * phase) * std::exp(-3 * t) + 0.2 * std::sin(3 * phase) * std::exp(-6 * t);
            const double loudness = std::min(1.0, t * 200) * std::exp(-3.5 * t) * std::min(1.0, (1.5 - t) * 20);
            number(static_cast<std::uint32_t>(static_cast<int>(12000 * tone * loudness)), 2);
        }
    }
    std::shared_ptr<shape::Rectangle> key(double x, double width, double height, bool black, int semitone, input::KeyCode code)
    {
        const Color usual = black ? Color::web("#222222") : Color::WHITE;
        auto shape = std::make_shared<shape::Rectangle>(x, 0, width, height);
        shape->setFill(usual);
        shape->setStroke(Color::GRAY);
        shape->setArcWidth(8);
        shape->setArcHeight(8);
        const auto press = [this, raw = shape.get(), usual, semitone](bool down) {
            raw->setFill(down ? Color::ORANGE : usual);
            if (down) // twelve semitones are an octave, which is twice as fast
                note_->play(note_->getVolume(), 0, std::pow(2.0, semitone / 12.0), semitone / 12.0 - 0.5, 0);
        };
        shape->setOnMousePressed([press](input::MouseEvent&) { press(true); });
        shape->setOnMouseReleased([press](input::MouseEvent&) { press(false); });
        keys_[code] = [press, down = false](bool now) mutable {
            if (std::exchange(down, now) != now) // held keys repeat
                press(now);
        };
        return shape;
    }

public:
    void start(stage::Stage& stage) override
    {
        file_ = std::filesystem::temp_directory_path() / "cnaui-example-note.wav";
        writeNote();
        note_ = std::make_shared<media::AudioClip>(file_.string());

        using input::KeyCode;
        auto piano = std::make_shared<layout::Pane>();
        constexpr double WIDTH = 60;
        const std::array white{std::pair(0, KeyCode::A), std::pair(2, KeyCode::S), std::pair(4, KeyCode::D), std::pair(5, KeyCode::F), std::pair(7, KeyCode::G), std::pair(9, KeyCode::H), std::pair(11, KeyCode::J), std::pair(12, KeyCode::K)};
        for (std::size_t i = 0; i < white.size(); ++i)
            piano->getChildren().add(key(static_cast<double>(i) * WIDTH, WIDTH, 220, false, white[i].first, white[i].second));
        const std::array black{std::tuple(1, 1, KeyCode::W), std::tuple(2, 3, KeyCode::E), std::tuple(4, 6, KeyCode::T), std::tuple(5, 8, KeyCode::Z), std::tuple(6, 10, KeyCode::U)};
        for (const auto& [place, semitone, code] : black)
            piano->getChildren().add(key(place * WIDTH - 18, 36, 130, true, semitone, code));

        auto volume = std::make_shared<control::Slider>(0, 1, 0.7);
        note_->volumeProperty().bind(volume->valueProperty());
        volume->setFocusTraversable(false);
        auto row = std::make_shared<layout::HBox>(10, std::make_shared<control::Label>("Volume"), volume);
        row->setAlignment(geometry::Pos::CENTER_LEFT);
        auto root = std::make_shared<layout::VBox>(16, piano, row, std::make_shared<control::Label>("Click, or press A S D F G H J K and W E T Z U."));
        root->setPadding(geometry::Insets(20));
        auto scene = std::make_shared<Scene>(root);
        const auto pass = [this](input::KeyEvent& event, bool down) {
            if (const auto found = keys_.find(event.getCode()); found != keys_.end())
                found->second(down);
        };
        scene->setOnKeyPressed([pass](input::KeyEvent& event) { pass(event, true); });
        scene->setOnKeyReleased([pass](input::KeyEvent& event) { pass(event, false); });
        stage.setTitle("Sounds");
        stage.setScene(scene);
        stage.show();
    }
    void stop() override
    {
        std::error_code ignored;
        std::filesystem::remove(file_, ignored);
    }
};

int main(int argc, char** argv) { return application::Application::launch<Sounds>(argc, argv); }
