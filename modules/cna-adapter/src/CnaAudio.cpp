// SPDX-License-Identifier: MIT
#include <algorithm>
#include <cmath>
#include <optional>
#include <stdexcept>

#include "CNAUI/detail/AudioOutput.hpp"
#include "Microsoft/Xna/Framework/Audio/InstancePlayLimitException.hpp"
#include "Microsoft/Xna/Framework/Audio/NoAudioHardwareException.hpp"
#include "Microsoft/Xna/Framework/Audio/SoundEffect.hpp"
#include "Microsoft/Xna/Framework/Audio/SoundEffectInstance.hpp"
#include "Microsoft/Xna/Framework/Audio/SoundState.hpp"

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

namespace cnaui::detail
{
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
