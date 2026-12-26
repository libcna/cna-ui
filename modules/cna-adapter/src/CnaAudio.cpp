// SPDX-License-Identifier: MIT
#include <algorithm>
#include <cmath>
#include <optional>
#include <stdexcept>

#include "CNAUI/detail/AudioOutput.hpp"
#include "CNAUI/detail/SoundFile.hpp"
#include "Microsoft/Xna/Framework/Audio/InstancePlayLimitException.hpp"
#include "Microsoft/Xna/Framework/Audio/NoAudioHardwareException.hpp"
#include "Microsoft/Xna/Framework/Audio/SoundEffect.hpp"
#include "Microsoft/Xna/Framework/Audio/SoundEffectInstance.hpp"
#include "Microsoft/Xna/Framework/Audio/SoundState.hpp"
#include "Microsoft/Xna/Framework/Media/MediaPlayer.hpp"
#include "Microsoft/Xna/Framework/Media/MediaState.hpp"
#include "Microsoft/Xna/Framework/Media/Song.hpp"

namespace cnaui::cna
{
    using namespace Microsoft::Xna::Framework::Audio;

    namespace
    {
        class Voice final : public detail::AudioVoice
        {
        public:
            Voice(std::shared_ptr<SoundEffect> sound, const detail::AudioParameters& parameters) : sound_(std::move(sound)), instance_(sound_->CreateInstance())
            {
                instance_.setIsLoopedProperty(bool(parameters.endless));
                instance_.setVolumeProperty(static_cast<float>(parameters.volume));
                instance_.setPanProperty(static_cast<float>(parameters.pan));
                instance_.setPitchProperty(static_cast<float>(std::clamp(std::log2(parameters.rate), -1.0, 1.0))); // in octaves
                instance_.Play();
            }
            ~Voice() override { instance_.Dispose(); }
            [[nodiscard]] bool isPlaying() const override { return instance_.getStateProperty() != SoundState::Stopped; }
            void restart() override { instance_.Play(); }

        private:
            std::shared_ptr<SoundEffect> sound_; ///< must live as long as the instance
            SoundEffectInstance instance_;
        };

        class Sound final : public detail::AudioSound
        {
        public:
            explicit Sound(const std::string& path) : effect_(std::make_shared<SoundEffect>(path)) {}
            [[nodiscard]] std::unique_ptr<detail::AudioVoice> play(const detail::AudioParameters& parameters) override
            {
                try
                {
                    return std::make_unique<Voice>(effect_, parameters);
                }
                catch (const InstancePlayLimitException&)
                {
                    return nullptr;
                }
            }

        private:
            std::shared_ptr<SoundEffect> effect_;
        };
    }
}

namespace cnaui::cna
{
    namespace
    {
        /// The music of CNA: one song at a time, read from its file while it plays.
        class Music final : public detail::MusicOutput
        {
        public:
            using Player = Microsoft::Xna::Framework::Media::MediaPlayer;
            using Song = Microsoft::Xna::Framework::Media::Song;
            [[nodiscard]] double duration(const std::string& path) override
            {
                // CNA does not tell how long a song is that was made from a file, so the file is asked.
                const auto file = detail::readSoundFile(path);
                if (file.kind == detail::SoundFileKind::Unknown)
                    throw std::invalid_argument("the file " + path + " holds no sound that is known");
                return file.seconds;
            }
            void play(const std::string& path) override
            {
                Player::Stop();
                song_ = std::make_unique<Song>(path);
                Player::setIsRepeatingProperty(false);
                Player::Play(song_.get());
            }
            void pause() override { Player::Pause(); }
            void resume() override { Player::Resume(); }
            void stop() override
            {
                Player::Stop();
                song_.reset();
            }
            void setVolume(double volume, bool muted) override
            {
                Player::setVolumeProperty(static_cast<float>(volume));
                Player::setIsMutedProperty(muted);
            }
            [[nodiscard]] double position() const override { return Player::getPlayPositionProperty().getTotalSecondsProperty(); }
            [[nodiscard]] bool isActive() const override { return song_ != nullptr && Player::getStateProperty() != Microsoft::Xna::Framework::Media::MediaState::Stopped; }
            void listen(bool on) override { Player::setIsVisualizationEnabledProperty(on); }
            [[nodiscard]] std::vector<float> heard() const override
            {
                if (!Player::getIsVisualizationEnabledProperty())
                    return {};
                Microsoft::Xna::Framework::Media::VisualizationData data;
                Player::GetVisualizationData(data);
                const auto& samples = data.getSamplesProperty();
                return {samples.begin(), samples.end()};
            }

        private:
            std::unique_ptr<Song> song_; ///< must live as long as it plays
        };
    }
}

namespace cnaui::detail
{
    MusicOutput* musicOutput()
    {
        static cna::Music music;
        return &music;
    }

    std::shared_ptr<AudioSound> loadSound(const std::string& path)
    {
        try
        {
            return std::make_shared<cna::Sound>(path);
        }
        catch (const Microsoft::Xna::Framework::Audio::NoAudioHardwareException&)
        {
            return nullptr;
        }
        catch (const std::exception& error)
        {
            throw std::invalid_argument(error.what());
        }
    }
}
