// SPDX-License-Identifier: MIT
// Clips with an output that only remembers what it was asked for.
#include "UiFixture.hpp"

#include <unistd.h>
#include <filesystem>
#include <fstream>

#include "CNAUI/detail/AudioOutput.hpp"
#include "CNAUI/detail/SoundFile.hpp"
#include "CNAUI/scene/media/AudioClip.hpp"
#include "CNAUI/scene/media/MediaException.hpp"
#include "CNAUI/scene/media/MediaPlayer.hpp"

using cnaui::scene::media::AudioClip;
using cnaui::scene::media::MediaException;

namespace
{
    struct FakeVoice;
    std::vector<FakeVoice*> voices;
    std::size_t limit = 100;
    bool hardware = true;

    struct FakeVoice final : cnaui::detail::AudioVoice
    {
        explicit FakeVoice(const cnaui::detail::AudioParameters& p) : parameters(p) { voices.push_back(this); }
        ~FakeVoice() override { std::erase(voices, this); }
        [[nodiscard]] bool isPlaying() const override { return playing; }
        void restart() override
        {
            playing = true;
            ++starts;
        }
        cnaui::detail::AudioParameters parameters;
        bool playing = true;
        int starts = 1;
    };
    struct FakeSound final : cnaui::detail::AudioSound
    {
        [[nodiscard]] std::unique_ptr<cnaui::detail::AudioVoice> play(const cnaui::detail::AudioParameters& p) override
        {
            return voices.size() < limit ? std::make_unique<FakeVoice>(p) : nullptr;
        }
    };
}

namespace
{
    /// Music that only remembers what it was asked for; the test moves its place.
    struct FakeMusic final : cnaui::detail::MusicOutput
    {
        [[nodiscard]] double duration(const std::string& path) override
        {
            if (path.ends_with(".txt"))
                throw std::invalid_argument("not music");
            return 1;
        }
        void play(const std::string& path) override
        {
            playing = path;
            place = 0;
            active = true;
            paused = false;
            ++starts;
        }
        void pause() override { paused = true; }
        void resume() override { paused = false; }
        void stop() override { active = false; }
        void setVolume(double value, bool mute) override
        {
            volume = value;
            muted = mute;
        }
        [[nodiscard]] double position() const override { return place; }
        [[nodiscard]] bool isActive() const override { return active; }
        void listen(bool on) override { listening = on; }
        [[nodiscard]] std::vector<float> heard() const override { return listening ? samples : std::vector<float>(); }
        bool listening = false;
        std::vector<float> samples;
        std::string playing;
        double place = 0, volume = 1;
        bool active = false, paused = false, muted = false;
        int starts = 0;
    };
    FakeMusic music;
}

namespace cnaui::detail
{
    MusicOutput* musicOutput() { return hardware ? &music : nullptr; }

    std::shared_ptr<AudioSound> loadSound(const std::string& path)
    {
        if (path.ends_with(".txt"))
            throw std::invalid_argument("not a sound");
        return hardware ? std::make_shared<FakeSound>() : nullptr;
    }
}

class AudioClips : public cnaui::test::UiTest
{
protected:
    void SetUp() override
    {
        limit = 100;
        hardware = true;
        music = FakeMusic();
        // Tests run side by side, each in a process of its own.
        directory = std::filesystem::path(::testing::TempDir()) / ("cnaui-audio-clips-" + std::to_string(getpid()));
        std::filesystem::create_directories(directory);
        for (const char* name : {"a.wav", "a.txt"})
            std::ofstream(directory / name) << "x";
    }
    void TearDown() override
    {
        voices.empty() ? void() : ends();
        std::filesystem::remove_all(directory);
    }
    /// Lets all voices end, and repeats that for those that begin again.
    void ends()
    {
        for (int i = 0; i < 10 && !voices.empty(); ++i)
        {
            for (auto* voice : voices)
            {
                voice->playing = false;
                voice->parameters.endless = false;
            }
            frame(std::chrono::milliseconds(20));
        }
    }
    [[nodiscard]] std::string file(const std::string& name) const { return (directory / name).string(); }
    std::filesystem::path directory;
};

TEST_F(AudioClips, PlayWithTheirPropertiesOrOtherValues)
{
    AudioClip clip("file:" + file("a.wav"));
    EXPECT_EQ(clip.getVolume(), 1);
    EXPECT_EQ(clip.getCycleCount(), 1);
    EXPECT_FALSE(clip.isPlaying());
    clip.setVolume(0.5);
    clip.setRate(2);
    clip.play();
    ASSERT_EQ(voices.size(), 1U);
    EXPECT_TRUE(clip.isPlaying());
    EXPECT_EQ(voices[0]->parameters.volume, 0.5);
    EXPECT_EQ(voices[0]->parameters.rate, 2);
    clip.play(3, 0.25, 100, 0.5, 0); // at the same time; the values are brought into their ranges
    ASSERT_EQ(voices.size(), 2U);
    EXPECT_EQ(voices[1]->parameters.volume, 1);
    EXPECT_EQ(voices[1]->parameters.pan, 0.75);
    EXPECT_EQ(voices[1]->parameters.rate, 8);
    EXPECT_EQ(clip.getVolume(), 0.5);
    voices[0]->playing = false;
    frame(std::chrono::milliseconds(20));
    EXPECT_EQ(voices.size(), 1U);
    EXPECT_TRUE(clip.isPlaying());
    clip.stop();
    EXPECT_TRUE(voices.empty());
    EXPECT_FALSE(clip.isPlaying());
}

TEST_F(AudioClips, RepeatAndOutliveTheirObject)
{
    {
        AudioClip clip(file("a.wav"));
        clip.setCycleCount(3);
        clip.play();
    }
    ASSERT_EQ(voices.size(), 1U);
    for (int starts = 2; starts <= 3; ++starts)
    {
        voices[0]->playing = false;
        frame(std::chrono::milliseconds(20));
        ASSERT_EQ(voices.size(), 1U);
        EXPECT_EQ(voices[0]->starts, starts);
    }
    voices[0]->playing = false;
    frame(std::chrono::milliseconds(20));
    EXPECT_TRUE(voices.empty());

    AudioClip endless(file("a.wav"));
    endless.setCycleCount(AudioClip::INDEFINITE);
    endless.play();
    EXPECT_TRUE(voices.at(0)->parameters.endless);
    endless.stop();
    frame(std::chrono::milliseconds(20));
    EXPECT_TRUE(voices.empty());
}

TEST_F(AudioClips, ThePriorityDecidesIfThereAreTooMany)
{
    limit = 2;
    AudioClip low(file("a.wav")), high(file("a.wav"));
    low.setPriority(-1);
    low.play();
    high.play();
    low.play(); // no room
    EXPECT_EQ(voices.size(), 2U);
    high.play();
    EXPECT_FALSE(low.isPlaying());
    EXPECT_EQ(voices.size(), 2U);
}

TEST_F(AudioClips, ReportFilesTheyCannotRead)
{
    const auto typeOf = [&](const std::string& name) {
        try
        {
            AudioClip clip(file(name));
        }
        catch (const MediaException& error)
        {
            return error.getType();
        }
        return MediaException::Type::UNKNOWN;
    };
    EXPECT_EQ(typeOf("none.wav"), MediaException::Type::MEDIA_UNAVAILABLE);
    EXPECT_EQ(typeOf("a.txt"), MediaException::Type::MEDIA_UNSUPPORTED);
    hardware = false;
    AudioClip silent(file("a.wav"));
    silent.play();
    EXPECT_FALSE(silent.isPlaying());
}

using cnaui::scene::media::Media;
using cnaui::scene::media::MediaPlayer;
using cnaui::util::Duration;
using Status = MediaPlayer::Status;

TEST_F(AudioClips, MediaPlayerGoesThroughItsStatesLikeJavaFX) // the order and the moments were seen in JavaFX 21
{
    const auto media = std::make_shared<Media>("file:" + (directory / "a.wav").string());
    EXPECT_TRUE(media->getDuration().isUnknown());
    MediaPlayer player(media);
    std::string log;
    player.setOnReady([&] { log += "ready "; });
    player.setOnPlaying([&] { log += "playing "; });
    player.setOnPaused([&] { log += "paused "; });
    player.setOnStopped([&] { log += "stopped "; });
    player.setOnEndOfMedia([&] { log += "end" + std::to_string(player.getCurrentCount()) + " "; });
    player.setOnRepeat([&] { log += "repeat "; });
    EXPECT_EQ(player.getStatus(), Status::UNKNOWN);
    player.play(); // before it is ready
    EXPECT_EQ(player.getStatus(), Status::UNKNOWN);
    frame();
    EXPECT_EQ(player.getStatus(), Status::READY);
    EXPECT_EQ(media->getDuration(), Duration::seconds(1));
    EXPECT_EQ(player.getTotalDuration(), Duration::seconds(1));
    EXPECT_EQ(music.starts, 1);
    frame();
    EXPECT_EQ(player.getStatus(), Status::PLAYING);
    music.place = 0.6;
    frame();
    EXPECT_EQ(player.getCurrentTime(), Duration::millis(600));
    player.pause();
    EXPECT_EQ(player.getStatus(), Status::PLAYING); // a moment later
    frame();
    EXPECT_EQ(player.getStatus(), Status::PAUSED);
    EXPECT_TRUE(music.paused);
    player.play();
    frame();
    EXPECT_EQ(player.getStatus(), Status::PLAYING);
    EXPECT_FALSE(music.paused);
    EXPECT_EQ(log, "ready playing paused playing ");

    // The end: told once, and the player stays PLAYING at the end of the media.
    music.place = 1;
    music.active = false;
    frame();
    frame();
    EXPECT_EQ(log, "ready playing paused playing end1 ");
    EXPECT_EQ(player.getStatus(), Status::PLAYING);
    EXPECT_EQ(player.getCurrentTime(), Duration::seconds(1));
    EXPECT_EQ(player.getCurrentCount(), 1);
    player.play(); // does nothing there
    frame();
    EXPECT_EQ(music.starts, 1);
    player.seek(Duration::ZERO); // but this begins again
    EXPECT_EQ(music.starts, 2);
    music.place = 0.4;
    frame();
    EXPECT_EQ(player.getCurrentTime(), Duration::millis(400));
    player.seek(Duration::millis(700)); // cannot be done
    EXPECT_EQ(music.starts, 2);

    player.stop();
    frame();
    EXPECT_EQ(player.getStatus(), Status::STOPPED);
    EXPECT_EQ(player.getCurrentTime(), Duration::ZERO);
    EXPECT_EQ(player.getCurrentCount(), 0);
    EXPECT_FALSE(music.active);

    log.clear();
    player.setCycleCount(2);
    EXPECT_EQ(player.getTotalDuration(), Duration::seconds(2));
    player.play();
    frame();
    music.place = 1;
    frame();
    EXPECT_EQ(log, "playing end1 repeat ");
    EXPECT_EQ(music.starts, 4);
    EXPECT_EQ(player.getCurrentTime(), Duration::ZERO);
    music.place = 1;
    frame();
    frame();
    EXPECT_EQ(log, "playing end1 repeat end2 ");
    EXPECT_EQ(player.getStatus(), Status::PLAYING);

    player.dispose();
    EXPECT_EQ(player.getStatus(), Status::DISPOSED); // at once
    player.play();
    frame();
    EXPECT_EQ(player.getStatus(), Status::DISPOSED);
    EXPECT_EQ(music.starts, 4);
}

TEST_F(AudioClips, OnlyOneMediaPlayerSounds)
{
    const auto media = std::make_shared<Media>((directory / "a.wav").string());
    MediaPlayer first(media);
    auto second = std::make_unique<MediaPlayer>(media);
    first.setVolume(0.25);
    first.setAutoPlay(true);
    frame();
    frame();
    EXPECT_EQ(first.getStatus(), Status::PLAYING);
    EXPECT_EQ(music.volume, 0.25);
    first.setMute(true);
    EXPECT_TRUE(music.muted);
    second->play();
    frame();
    frame();
    EXPECT_EQ(second->getStatus(), Status::PLAYING);
    EXPECT_EQ(first.getStatus(), Status::STOPPED);
    EXPECT_EQ(music.volume, 1);
    second.reset(); // a player ends with its object
    EXPECT_FALSE(music.active);
    first.setCycleCount(MediaPlayer::INDEFINITE);
    EXPECT_EQ(first.getTotalDuration(), Duration::INDEFINITE);
    first.play();
    frame();
    for (int i = 0; i < 3; ++i)
    {
        music.place = 1;
        frame();
    }
    EXPECT_EQ(first.getCurrentCount(), 3);
    EXPECT_TRUE(music.active);
}

TEST_F(AudioClips, MediaThatCannotBePlayed)
{
    EXPECT_THROW(Media(""), std::invalid_argument);
    EXPECT_THROW(Media((directory / "none.wav").string()), MediaException);
    const auto media = std::make_shared<Media>((directory / "a.txt").string());
    MediaPlayer player(media);
    std::string log;
    player.setOnError([&] { log += "error "; });
    player.setOnHalted([&] { log += "halted "; });
    media->setOnError([&] { log += "media "; });
    player.play();
    frame();
    frame();
    EXPECT_EQ(player.getStatus(), Status::HALTED);
    EXPECT_EQ(log, "media error halted ");
    ASSERT_TRUE(player.getError());
    EXPECT_EQ(player.getError()->getType(), MediaException::Type::MEDIA_UNSUPPORTED);
    EXPECT_EQ(media->getError(), player.getError());
    EXPECT_EQ(music.starts, 0);

    hardware = false; // a computer without sound: the player goes through its states in silence
    const auto silent = std::make_shared<Media>((directory / "a.wav").string());
    MediaPlayer mute(silent);
    mute.play();
    frame();
    frame();
    EXPECT_EQ(mute.getStatus(), Status::PLAYING);
    EXPECT_TRUE(silent->getDuration().isUnknown());
}

TEST(SoundFiles, TellTheirLength)
{
    using cnaui::detail::readSoundFile;
    using cnaui::detail::SoundFileKind;
    const auto directory = std::filesystem::path(::testing::TempDir()) / ("cnaui-sound-files-" + std::to_string(getpid()));
    std::filesystem::create_directories(directory);
    const auto write = [&](const char* name, const std::string& bytes) {
        std::ofstream(directory / name, std::ios::binary) << bytes;
        return (directory / name).string();
    };
    const auto number = [](std::uint64_t value, int bytes) {
        std::string text;
        for (int i = 0; i < bytes; ++i)
            text += static_cast<char>(value >> (8 * i));
        return text;
    };
    // One second of 8 bit mono at 8000 samples a second, with a chunk before the data.
    const auto wave = readSoundFile(write("a.wav", "RIFF" + number(0, 4) + "WAVE" + "LIST" + number(2, 4) + "ab" + "fmt " + number(16, 4) + number(1, 2) + number(1, 2) + number(8000, 4) + number(8000, 4) +
                                                       number(1, 2) + number(8, 2) + "data" + number(8000, 4) + std::string(8000, '\x80')));
    EXPECT_EQ(wave.kind, SoundFileKind::Wave);
    EXPECT_DOUBLE_EQ(wave.seconds, 1);
    // Two pages of Ogg: the head of Vorbis at 44100, and a last page that ends at sample 88200.
    const auto page = [&](std::uint64_t samples, const std::string& packet) { return "OggS" + std::string(2, '\0') + number(samples, 8) + std::string(12, '\0') + std::string(1, '\1') + std::string(1, static_cast<char>(packet.size())) + packet; };
    const auto ogg = readSoundFile(write("a.ogg", page(0, std::string("\x01vorbis", 7) + number(0, 4) + "\x02" + number(44100, 4) + std::string(13, '\0')) + page(88200, "end")));
    EXPECT_EQ(ogg.kind, SoundFileKind::Ogg);
    EXPECT_DOUBLE_EQ(ogg.seconds, 2);
    // FLAC: 48000 samples a second, 96000 samples.
    const std::uint64_t packed = (48000ULL << 44) | (1ULL << 41) | (15ULL << 36) | 96000ULL;
    std::string big;
    for (int i = 7; i >= 0; --i)
        big += static_cast<char>(packed >> (8 * i));
    const auto flac = readSoundFile(write("a.flac", "fLaC" + std::string("\x80\0\0\x22", 4) + std::string(10, '\0') + big + std::string(16, '\0')));
    EXPECT_EQ(flac.kind, SoundFileKind::Flac);
    EXPECT_DOUBLE_EQ(flac.seconds, 2);
    // MPEG 1 layer III, 128 kbit/s, 44100, stereo: 16000 bytes a second; and the same with a count of frames.
    const std::string frame = std::string("\xFF\xFB\x90\x00", 4);
    const auto steady = readSoundFile(write("a.mp3", "ID3" + std::string("\x03\0\0\0\0\0\x0A", 7) + std::string(10, '\0') + frame + std::string(31996, '\0')));
    EXPECT_EQ(steady.kind, SoundFileKind::Mp3);
    EXPECT_DOUBLE_EQ(steady.seconds, 2);
    const auto counted = readSoundFile(write("b.mp3", frame + std::string(32, '\0') + "Xing" + std::string("\0\0\0\x01", 4) + std::string("\0\0\0\x64", 4) + std::string(400, '\0')));
    EXPECT_NEAR(counted.seconds, 100 * 1152 / 44100.0, 1e-9);
    EXPECT_EQ(readSoundFile(write("a.txt", "This is no sound.")).kind, SoundFileKind::Unknown);
    EXPECT_EQ(readSoundFile((directory / "none").string()).kind, SoundFileKind::Unknown);
    std::filesystem::remove_all(directory);
}

// JavaFX 21, tools/javafx-probes/SpectrumLab-fx.txt and SpectrumLimitsLab-fx.txt: 128 bands, 0.1 s and -60 dB by default, any
// value kept; while it plays the listener hears every interval of the playback, on the UI thread, the magnitudes of the bands
// from 0 to half the rate in decibels, and their phases; a sine of 1000 Hz of amplitude 0.5 and one of 5000 Hz of 0.25 played
// at 44100 Hz give these magnitudes. Paused, it hears nothing.
TEST_F(AudioClips, TheSpectrumOfAMediaPlayerLikeJavaFX)
{
    const auto media = std::make_shared<Media>("file:" + (directory / "a.wav").string());
    MediaPlayer player(media);
    EXPECT_EQ(player.getAudioSpectrumNumBands(), 128);
    EXPECT_EQ(player.getAudioSpectrumInterval(), 0.1);
    EXPECT_EQ(player.getAudioSpectrumThreshold(), -60);
    EXPECT_FALSE(player.getAudioSpectrumListener());
    player.setAudioSpectrumNumBands(1);
    EXPECT_EQ(player.getAudioSpectrumNumBands(), 1);
    player.setAudioSpectrumNumBands(128);
    for (int i = 0; i < 256; ++i)
    {
        constexpr double pi = 3.14159265358979323846;
        music.samples.push_back(static_cast<float>(0.5 * std::sin(2 * pi * 1000 * i / 44100) + 0.25 * std::sin(2 * pi * 5000 * i / 44100)));
    }
    std::vector<std::pair<double, double>> times;
    std::vector<float> magnitudes, phases;
    player.setAudioSpectrumListener([&](double timestamp, double duration, const std::vector<float>& m, const std::vector<float>& p) {
        times.emplace_back(timestamp, duration);
        magnitudes = m;
        phases = p;
    });
    player.play();
    frame();
    frame();
    ASSERT_EQ(player.getStatus(), Status::PLAYING);
    EXPECT_TRUE(music.listening);
    for (const double place : {0.02, 0.07, 0.11, 0.15, 0.19, 0.23, 0.33})
    {
        music.place = place;
        frame();
    }
    ASSERT_EQ(times.size(), 3U); // at 0.11, 0.23 and 0.33: one on each step of 0.1 s of the playback
    EXPECT_DOUBLE_EQ(times[0].first, 0.11);
    EXPECT_DOUBLE_EQ(times[1].first, 0.23);
    EXPECT_DOUBLE_EQ(times[0].second, 0.1);
    ASSERT_EQ(magnitudes.size(), 128U);
    ASSERT_EQ(phases.size(), 128U);
    const std::vector<std::pair<int, double>> seen{{0, -60}, {1, -60}, {5, -27.55}, {6, -23.84}, {7, -35.30}, {28, -34.03}, {29, -29.73}, {30, -40.54}, {127, -60}};
    for (const auto& [band, decibels] : seen)
        EXPECT_NEAR(magnitudes[static_cast<std::size_t>(band)], decibels, 0.3) << "band " << band;
    EXPECT_EQ(*std::ranges::max_element(magnitudes), magnitudes[6]);
    // 64 bands and a threshold of -40
    player.setAudioSpectrumNumBands(64);
    player.setAudioSpectrumThreshold(-40);
    music.place = 0.45;
    frame();
    ASSERT_EQ(magnitudes.size(), 64U);
    EXPECT_NEAR(magnitudes[2], -28.73, 0.3);
    EXPECT_NEAR(magnitudes[3], -23.58, 0.3);
    EXPECT_NEAR(magnitudes[4], -33.30, 0.3);
    EXPECT_EQ(magnitudes[0], -40);
    // paused: nothing
    const auto heard = times.size();
    player.pause();
    frame();
    music.place = 0.8;
    frame();
    EXPECT_EQ(times.size(), heard);
    // without a listener the output keeps nothing
    player.play();
    frame();
    player.setAudioSpectrumListener(nullptr);
    music.place = 0.9;
    frame();
    EXPECT_FALSE(music.listening);
    player.setAudioSpectrumListener([&](double, double, const std::vector<float>&, const std::vector<float>&) {});
    frame();
    EXPECT_TRUE(music.listening);
    player.dispose();
    EXPECT_FALSE(music.listening);
}
