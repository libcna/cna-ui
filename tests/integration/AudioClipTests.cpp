// SPDX-License-Identifier: MIT
// Clips with the sound of CNA. Without a sound device they are silent and the test is skipped.
#include <gtest/gtest.h>

#include <cmath>
#include <filesystem>
#include <fstream>
#include <thread>

#include "CNAUI/detail/AudioOutput.hpp"
#include "CNAUI/detail/UiThread.hpp"
#include "CNAUI/scene/media/AudioClip.hpp"
#include "CNAUI/scene/media/MediaException.hpp"
#include "CNAUI/scene/media/MediaPlayer.hpp"
#include "Microsoft/Xna/Framework/FrameworkDispatcher.hpp"

using cnaui::detail::UiThread;
using cnaui::scene::media::AudioClip;
using cnaui::scene::media::MediaException;

namespace
{
    void writeTone(const std::filesystem::path& path, double seconds)
    {
        const int rate = 22050, count = static_cast<int>(rate * seconds);
        std::ofstream file(path, std::ios::binary);
        const auto number = [&](std::uint32_t value, int bytes) {
            for (int i = 0; i < bytes; ++i)
                file.put(static_cast<char>(value >> (8 * i)));
        };
        file << "RIFF";
        number(static_cast<std::uint32_t>(36 + count * 2), 4);
        file << "WAVEfmt ";
        number(16, 4);
        number(1, 2); // PCM
        number(1, 2); // mono
        number(rate, 4);
        number(rate * 2, 4);
        number(2, 2);
        number(16, 2);
        file << "data";
        number(static_cast<std::uint32_t>(count * 2), 4);
        for (int i = 0; i < count; ++i)
            number(static_cast<std::uint32_t>(static_cast<int>(8000 * std::sin(i * 0.125))), 2);
    }
}

TEST(CnaAudio, PlaysAClipToItsEnd)
{
    const auto directory = std::filesystem::path(::testing::TempDir()) / "cnaui-cna-audio";
    std::filesystem::create_directories(directory);
    writeTone(directory / "tone.wav", 0.15);
    std::ofstream(directory / "text.wav") << "This is no sound.";
    if (!cnaui::detail::loadSound((directory / "tone.wav").string()))
        GTEST_SKIP() << "no sound device";
    EXPECT_THROW(AudioClip((directory / "text.wav").string()), MediaException);

    UiThread::instance().attach();
    const auto secondsUntilTheEnd = [](const AudioClip& clip) {
        const auto start = UiThread::Clock::now();
        const auto passed = [&] { return std::chrono::duration<double>(UiThread::Clock::now() - start).count(); };
        while (clip.isPlaying() && passed() < 5)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
            UiThread::instance().pump();
        }
        return passed();
    };
    AudioClip clip((directory / "tone.wav").string());
    clip.play();
    EXPECT_TRUE(clip.isPlaying());
    const double once = secondsUntilTheEnd(clip);
    EXPECT_GT(once, 0.1);
    EXPECT_LT(once, 2);
    clip.setCycleCount(4);
    clip.play();
    EXPECT_GT(secondsUntilTheEnd(clip), 0.45);
    clip.setCycleCount(AudioClip::INDEFINITE);
    clip.play();
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    UiThread::instance().pump();
    EXPECT_TRUE(clip.isPlaying());
    clip.stop();
    EXPECT_FALSE(clip.isPlaying());
    UiThread::instance().pump(UiThread::Clock::now() + std::chrono::seconds(1));
    std::filesystem::remove_all(directory);
}

TEST(CnaAudio, PlaysMusicToItsEnd)
{
    using cnaui::scene::media::Media;
    using cnaui::scene::media::MediaPlayer;
    const auto directory = std::filesystem::path(::testing::TempDir()) / "cnaui-cna-music";
    std::filesystem::create_directories(directory);
    writeTone(directory / "tune.wav", 0.4);
    UiThread::instance().attach();
    const auto wait = [](const std::function<bool()>& done) {
        const auto start = UiThread::Clock::now();
        while (!done() && std::chrono::duration<double>(UiThread::Clock::now() - start).count() < 5)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
            Microsoft::Xna::Framework::FrameworkDispatcher::Update(); // what a game does in every frame
            UiThread::instance().pump();
        }
        return done();
    };
    {
        MediaPlayer player(std::make_shared<Media>((directory / "tune.wav").string()));
        int ends = 0;
        player.setOnEndOfMedia([&] { ++ends; });
        player.setCycleCount(2);
        player.play();
        ASSERT_TRUE(wait([&] { return player.getStatus() == MediaPlayer::Status::PLAYING; })) << (player.getError() ? player.getError()->what() : "no error");
        EXPECT_NEAR(player.getMedia()->getDuration().toSeconds(), 0.4, 0.05);
        EXPECT_TRUE(wait([&] { return ends == 2; }));
        EXPECT_EQ(player.getStatus(), MediaPlayer::Status::PLAYING);
        EXPECT_EQ(player.getCurrentCount(), 2);
        player.stop();
        EXPECT_TRUE(wait([&] { return player.getStatus() == MediaPlayer::Status::STOPPED; }));
    }
    UiThread::instance().pump(UiThread::Clock::now() + std::chrono::seconds(1));
    std::filesystem::remove_all(directory);
}
