// SPDX-License-Identifier: MIT
// Clips with an output that only remembers what it was asked for.
#include "UiFixture.hpp"

#include <unistd.h>
#include <filesystem>
#include <fstream>

#include "CNAUI/detail/AudioOutput.hpp"
#include "CNAUI/scene/media/AudioClip.hpp"
#include "CNAUI/scene/media/MediaException.hpp"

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

namespace cnaui::detail
{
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
