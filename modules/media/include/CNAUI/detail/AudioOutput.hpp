// SPDX-License-Identifier: MIT
#pragma once

#include <memory>
#include <string>
#include <vector>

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

    /// The one player of music that the platform has: a file is read while it plays.
    class MusicOutput
    {
    public:
        virtual ~MusicOutput() = default;
        /// The length of a file in seconds. Throws std::invalid_argument if the file cannot be played.
        [[nodiscard]] virtual double duration(const std::string& path) = 0;
        /// Plays a file from its beginning; what was playing ends.
        virtual void play(const std::string& path) = 0;
        virtual void pause() = 0;
        virtual void resume() = 0;
        virtual void stop() = 0;
        /// @param volume from 0 to 1
        virtual void setVolume(double volume, bool muted) = 0;
        /// Seconds since the beginning of the file.
        [[nodiscard]] virtual double position() const = 0;
        /// False when the file has come to its end or was stopped; true also while it is paused.
        [[nodiscard]] virtual bool isActive() const = 0;
        /// Starts or ends keeping the last samples of all that the platform plays, for heard().
        virtual void listen(bool on) = 0;
        /// The last samples played, mono from -1 to 1, oldest first; none while nothing is kept or nothing was played.
        [[nodiscard]] virtual std::vector<float> heard() const = 0;
    };
    /// Null if the computer has no sound. Implemented like loadSound().
    [[nodiscard]] MusicOutput* musicOutput();

    /// Reads a file, or throws std::invalid_argument if its format is unknown. Null if the computer has no
    /// sound. Implemented by the module that knows the platform; cnaui::cna_media in this repository.
    [[nodiscard]] std::shared_ptr<AudioSound> loadSound(const std::string& path);
}
