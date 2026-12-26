// SPDX-License-Identifier: MIT
// A small piano: one AudioClip that is played faster for higher notes, and a MediaPlayer with music behind it, whose
// spectrum is shown below the keys.
// Click the keys or press A S D F G H J K, and W E T Z U for the black ones.
#include <array>
#include <cmath>
#include <format>
#include <filesystem>
#include <fstream>
#include <map>
#include <numbers>
#include <vector>

#include <CNAUI/application/Application.hpp>
#include <CNAUI/beans/binding/Bindings.hpp>
#include <CNAUI/scene/control/Label.hpp>
#include <CNAUI/scene/control/Slider.hpp>
#include <CNAUI/scene/control/ToggleButton.hpp>
#include <CNAUI/scene/layout/HBox.hpp>
#include <CNAUI/scene/layout/Pane.hpp>
#include <CNAUI/scene/layout/VBox.hpp>
#include <CNAUI/scene/media/AudioClip.hpp>
#include <CNAUI/scene/media/MediaPlayer.hpp>
#include <CNAUI/scene/shape/Rectangle.hpp>

using namespace cnaui;
using namespace cnaui::scene;
using paint::Color;

class Sounds : public application::Application
{
    static constexpr int RATE = 44100;
    std::filesystem::path file_, tune_;
    std::shared_ptr<media::AudioClip> note_;
    std::shared_ptr<media::MediaPlayer> music_;
    std::map<input::KeyCode, std::function<void(bool)>> keys_;

    /// Writes a sound of one channel as a WAV file.
    static void writeWave(const std::filesystem::path& path, double seconds, const std::function<double(double)>& sample)
    {
        std::ofstream file(path, std::ios::binary);
        const auto number = [&file](std::uint32_t value, int bytes) {
            for (int i = 0; i < bytes; ++i)
                file.put(static_cast<char>(value >> (8 * i)));
        };
        const auto count = static_cast<std::uint32_t>(RATE * seconds);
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
            number(static_cast<std::uint32_t>(static_cast<int>(12000 * sample(static_cast<double>(i) / RATE))), 2);
    }
    /// A string that is struck, with a few overtones: the C in the middle of the piano.
    void writeNote() const
    {
        writeWave(file_, 1.5, [](double t) {
            const double phase = 2 * std::numbers::pi * 261.63 * t;
            const double tone = std::sin(phase) + 0.4 * std::sin(2 * phase) * std::exp(-3 * t) + 0.2 * std::sin(3 * phase) * std::exp(-6 * t);
            return tone * std::min(1.0, t * 200) * std::exp(-3.5 * t) * std::min(1.0, (1.5 - t) * 20);
        });
    }
    /// Eight soft notes, half a second each, for the player of music.
    void writeTune() const
    {
        writeWave(tune_, 4, [](double t) {
            constexpr std::array steps{0, 4, 7, 12, 9, 7, 4, 2};
            const double inNote = std::fmod(t, 0.5);
            const double pitch = 196.0 * std::pow(2.0, steps[static_cast<std::size_t>(t / 0.5) % steps.size()] / 12.0);
            return 0.5 * std::sin(2 * std::numbers::pi * pitch * t) * std::min(1.0, inNote * 40) * std::min(1.0, (0.5 - inNote) * 12);
        });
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
        tune_ = std::filesystem::temp_directory_path() / "cnaui-example-tune.wav";
        writeTune();
        music_ = std::make_shared<media::MediaPlayer>(std::make_shared<media::Media>(tune_.string()));
        music_->setCycleCount(media::MediaPlayer::INDEFINITE);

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
        // Music in the background: one file that is read while it plays, again and again.
        music_->volumeProperty().bind(volume->valueProperty().multiply(0.5));
        auto music = std::make_shared<control::ToggleButton>("Music");
        music->setFocusTraversable(false);
        music->selectedProperty().addListener([this](const auto&, bool, bool on) { on ? music_->play() : music_->pause(); });
        auto time = std::make_shared<control::Label>();
        time->textProperty().bind(beans::binding::Bindings::createStringBinding(
            [this] { return music_->getStatus() == media::MediaPlayer::Status::PLAYING ? std::format("{:.1f} s, round {}", music_->getCurrentTime().toSeconds(), music_->getCurrentCount() + 1) : std::string(); },
            music_->currentTimeProperty(), music_->currentCountProperty(), music_->statusProperty()));
        // The spectrum of what plays, 32 bands from 0 to half the rate of the samples, every 0.05 s.
        auto bars = std::make_shared<layout::HBox>(2);
        bars->setAlignment(geometry::Pos::BOTTOM_LEFT);
        bars->setMinHeight(60);
        bars->setPrefHeight(60);
        std::vector<std::shared_ptr<shape::Rectangle>> heights;
        for (int i = 0; i < 32; ++i)
        {
            heights.push_back(std::make_shared<shape::Rectangle>(13, 1, Color::web("#3a7bd5")));
            bars->getChildren().add(heights.back());
        }
        music_->setAudioSpectrumNumBands(32);
        music_->setAudioSpectrumInterval(0.05);
        music_->setAudioSpectrumListener([heights, this](double, double, const std::vector<float>& magnitudes, const std::vector<float>&) {
            const double threshold = music_->getAudioSpectrumThreshold();
            for (std::size_t i = 0; i < heights.size() && i < magnitudes.size(); ++i)
                heights[i]->setHeight(std::max(1.0, (magnitudes[i] - threshold) / -threshold * 60));
        });
        auto row = std::make_shared<layout::HBox>(10, std::make_shared<control::Label>("Volume"), volume, music, time);
        row->setAlignment(geometry::Pos::CENTER_LEFT);
        auto root = std::make_shared<layout::VBox>(16, piano, bars, row, std::make_shared<control::Label>("Click, or press A S D F G H J K and W E T Z U."));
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
        music_.reset(); // the player ends with its object
        std::error_code ignored;
        std::filesystem::remove(file_, ignored);
        std::filesystem::remove(tune_, ignored);
    }
};

int main(int argc, char** argv) { return application::Application::launch<Sounds>(argc, argv); }
