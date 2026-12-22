// SPDX-License-Identifier: MIT
#pragma once

#include <memory>
#include <string>

#include "CNAUI/css/StyleableProperty.hpp"
#include "CNAUI/detail/PropertyMacros.hpp"

namespace cnaui::scene::media
{
    /// A short sound that is kept in memory and starts at once. It can be played several times at the same
    /// time. The properties are the defaults for later calls of play(); a sound that is playing keeps its own.
    ///
    /// Like scenes, clips belong to the UI thread.
    class AudioClip
    {
    public:
        static constexpr int INDEFINITE = -1;
        /// @param source a path or a file: URL. Throws MediaException if it cannot be read. On a computer without
        /// sound the clip stays silent.
        explicit AudioClip(std::string source);
        ~AudioClip();
        AudioClip(const AudioClip&) = delete;
        AudioClip& operator=(const AudioClip&) = delete;

        [[nodiscard]] const std::string& getSource() const { return source_; }
        /// From 0 to 1.
        CNAUI_PROPERTY(double, Volume, volume)
        /// How much louder one side is, from -1 (left) to 1 (right).
        CNAUI_PROPERTY(double, Balance, balance)
        /// How fast it is played, from 0.125 to 8, which also changes the pitch. CNA can do 0.5 to 2.
        CNAUI_PROPERTY(double, Rate, rate)
        /// Where it is, from -1 (left) to 1 (right).
        CNAUI_PROPERTY(double, Pan, pan)
        /// If too many sounds are playing, those of a lower priority end first.
        CNAUI_PROPERTY(int, Priority, priority)
        /// How often it is played, or INDEFINITE.
        CNAUI_PROPERTY(int, CycleCount, cycleCount)

        void play() { play(getVolume()); }
        void play(double volume) { play(volume, getBalance(), getRate(), getPan(), getPriority()); }
        /// Plays with these values instead of the properties, which do not change.
        void play(double volume, double balance, double rate, double pan, int priority);
        [[nodiscard]] bool isPlaying() const;
        /// Ends all playbacks of this clip.
        void stop();

    private:
        struct Playing;
        std::string source_;
        std::shared_ptr<Playing> playing_; ///< goes on when the clip is gone
        css::OwnedProperty<double> volume_{this, "volume", 1.0}, balance_{this, "balance", 0.0}, rate_{this, "rate", 1.0}, pan_{this, "pan", 0.0};
        css::OwnedProperty<int> priority_{this, "priority", 0}, cycleCount_{this, "cycleCount", 1};
    };
}
