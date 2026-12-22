// SPDX-License-Identifier: MIT
#include "CNAUI/scene/media/AudioClip.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <vector>

#include "CNAUI/detail/AudioOutput.hpp"
#include "CNAUI/detail/UiThread.hpp"
#include "CNAUI/scene/media/MediaException.hpp"

namespace cnaui::scene::media
{
    struct AudioClip::Playing : std::enable_shared_from_this<Playing>
    {
        struct Voice
        {
            std::unique_ptr<detail::AudioVoice> voice;
            int priority;
            int left; ///< how often it is to be played again
            bool endless;
        };
        std::shared_ptr<detail::AudioSound> sound;
        std::vector<Voice> voices;
        bool watching = false;

        /// All clips that are playing something.
        static std::vector<std::weak_ptr<Playing>>& all()
        {
            static std::vector<std::weak_ptr<Playing>> list;
            return list;
        }
        /// Ends the least important sound below a priority. Returns false if there is none.
        static bool makeRoom(int priority)
        {
            std::shared_ptr<Playing> owner;
            std::size_t index = 0;
            for (const auto& each : all())
                if (const auto playing = each.lock())
                    for (std::size_t i = 0; i < playing->voices.size(); ++i)
                        if (const int own = playing->voices[i].priority; own < priority)
                        {
                            priority = own;
                            owner = playing;
                            index = i;
                        }
            if (owner)
                owner->voices.erase(owner->voices.begin() + static_cast<std::ptrdiff_t>(index));
            return owner != nullptr;
        }
        /// Forgets what has ended and repeats what is to be repeated.
        void update()
        {
            std::erase_if(voices, [](Voice& each) {
                if (each.voice->isPlaying())
                    return false;
                if (each.endless || each.left > 0)
                {
                    each.left -= each.endless ? 0 : 1;
                    each.voice->restart();
                    return false;
                }
                return true;
            });
        }
        void watch()
        {
            if (std::exchange(watching, true))
                return;
            all().push_back(weak_from_this());
            next();
        }
        void next()
        {
            (void)detail::UiThread::instance().schedule(std::chrono::milliseconds(10), [self = shared_from_this()] {
                self->update();
                if (!self->voices.empty())
                    return self->next();
                self->watching = false;
                std::erase_if(all(), [&](const auto& each) { return each.expired() || each.lock() == self; });
            });
        }
    };

    AudioClip::AudioClip(std::string source) : source_(std::move(source)), playing_(std::make_shared<Playing>())
    {
        if (source_.empty())
            throw std::invalid_argument("AudioClip: the source is empty");
        std::string path = source_;
        if (path.starts_with("file://"))
            path.erase(0, 7);
        else if (path.starts_with("file:"))
            path.erase(0, 5);
        if (std::error_code error; !std::filesystem::is_regular_file(path, error))
            throw MediaException(MediaException::Type::MEDIA_UNAVAILABLE, "AudioClip: there is no file " + path);
        try
        {
            playing_->sound = detail::loadSound(path);
        }
        catch (const std::invalid_argument& error)
        {
            throw MediaException(MediaException::Type::MEDIA_UNSUPPORTED, std::string("AudioClip: ") + error.what());
        }
    }
    AudioClip::~AudioClip() = default;

    void AudioClip::play(double volume, double balance, double rate, double pan, int priority)
    {
        const int cycles = getCycleCount();
        if (!playing_->sound || (cycles <= 0 && cycles != INDEFINITE))
            return;
        detail::AudioParameters parameters;
        parameters.volume = std::clamp(volume, 0.0, 1.0);
        parameters.pan = std::clamp(std::clamp(pan, -1.0, 1.0) + std::clamp(balance, -1.0, 1.0), -1.0, 1.0);
        parameters.rate = std::clamp(rate, 0.125, 8.0);
        parameters.endless = cycles == INDEFINITE;
        auto voice = playing_->sound->play(parameters);
        if (!voice && Playing::makeRoom(priority))
            voice = playing_->sound->play(parameters);
        if (!voice)
            return;
        playing_->voices.push_back({std::move(voice), priority, cycles - 1, parameters.endless});
        playing_->watch();
    }
    bool AudioClip::isPlaying() const
    {
        return std::ranges::any_of(playing_->voices, [](const auto& each) { return each.endless || each.left > 0 || each.voice->isPlaying(); });
    }
    void AudioClip::stop() { playing_->voices.clear(); }
}
