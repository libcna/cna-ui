// SPDX-License-Identifier: MIT
#pragma once

#include <memory>
#include <string>

namespace cnaui::detail
{
    /// One playback of a sound. It ends with the object.
    class AudioVoice
    {
    public:
        virtual ~AudioVoice() = default;
        [[nodiscard]] virtual bool isPlaying() const = 0;
        /// Starts again from the beginning.
        virtual void restart() = 0;
    };
    struct AudioParameters
    {
        double volume = 1; ///< 0 to 1
        double pan = 0;    ///< -1 (left) to 1 (right)
        double rate = 1;
        bool endless = false;
    };
    /// A sound in memory.
    class AudioSound
    {
    public:
        virtual ~AudioSound() = default;
        /// Null if no more sounds can be played at the same time.
        [[nodiscard]] virtual std::unique_ptr<AudioVoice> play(const AudioParameters& parameters) = 0;
    };

    /// Reads a file, or throws std::invalid_argument if its format is unknown. Null if the computer has no
    /// sound. Implemented by the module that knows the platform; cnaui::cna_media in this repository.
    [[nodiscard]] std::shared_ptr<AudioSound> loadSound(const std::string& path);
}
