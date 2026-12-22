// SPDX-License-Identifier: MIT
#pragma once

#include <memory>

#include "CNAUI/scene/media/Media.hpp"
#include "CNAUI/util/Subscription.hpp"

namespace cnaui::scene::media
{
    /// Plays the sound of a Media, usually music: `auto player = std::make_shared<MediaPlayer>(media); player->play();`.
    ///
    /// As in JavaFX the player becomes READY a moment after it was made, changes of the status arrive a moment after
    /// the call that caused them, and at the end of the media the status stays PLAYING. Other than there, only one
    /// player sounds at a time: the platform has one player of music, so playing another media stops the first. The
    /// place can only be set to the beginning. A player belongs to the UI thread and ends with its object.
    class MediaPlayer
    {
    public:
        enum class Status { UNKNOWN, READY, PAUSED, PLAYING, STOPPED, STALLED, HALTED, DISPOSED };
        static constexpr int INDEFINITE = -1;

        explicit MediaPlayer(std::shared_ptr<Media> media);
        ~MediaPlayer();
        MediaPlayer(const MediaPlayer&) = delete;
        MediaPlayer& operator=(const MediaPlayer&) = delete;

        [[nodiscard]] const std::shared_ptr<Media>& getMedia() const { return media_; }
        CNAUI_READ_ONLY_PROPERTY(Status, Status, status)
        CNAUI_READ_ONLY_PROPERTY(std::shared_ptr<MediaException>, Error, error)
        /// Where the playback is.
        CNAUI_READ_ONLY_PROPERTY(util::Duration, CurrentTime, currentTime)
        /// How often the media has been played to its end since the last start.
        CNAUI_READ_ONLY_PROPERTY(int, CurrentCount, currentCount)
        /// The length of one cycle, which is that of the media.
        CNAUI_READ_ONLY_PROPERTY(util::Duration, CycleDuration, cycleDuration)
        /// The length of all cycles; Duration::INDEFINITE for an endless player.
        CNAUI_READ_ONLY_PROPERTY(util::Duration, TotalDuration, totalDuration)
        /// From 0 to 1.
        CNAUI_PROPERTY(double, Volume, volume)
        CNAUI_BOOL_PROPERTY(Mute, mute)
        /// How often the media is played, or INDEFINITE.
        CNAUI_PROPERTY(int, CycleCount, cycleCount)
        /// Whether it plays as soon as it is ready.
        CNAUI_BOOL_PROPERTY(AutoPlay, autoPlay)
        CNAUI_PROPERTY(std::function<void()>, OnReady, onReady)
        CNAUI_PROPERTY(std::function<void()>, OnPlaying, onPlaying)
        CNAUI_PROPERTY(std::function<void()>, OnPaused, onPaused)
        CNAUI_PROPERTY(std::function<void()>, OnStopped, onStopped)
        CNAUI_PROPERTY(std::function<void()>, OnEndOfMedia, onEndOfMedia)
        CNAUI_PROPERTY(std::function<void()>, OnRepeat, onRepeat)
        CNAUI_PROPERTY(std::function<void()>, OnHalted, onHalted)
        CNAUI_PROPERTY(std::function<void()>, OnError, onError)

        /// Plays, or goes on after a pause. Before the player is ready it plays as soon as it is. At the end of the
        /// media it does nothing: use seek() or stop() first.
        void play();
        void pause();
        /// Ends the playback and goes back to the beginning.
        void stop();
        /// Goes to the beginning for a time of zero or less; other places cannot be reached and are ignored.
        void seek(const util::Duration& time);
        /// Gives up the sound for good; the status is DISPOSED at once.
        void dispose();

    private:
        struct Core;
        void set(Status status, const css::OwnedProperty<std::function<void()>>& handler);
        void start();
        void frame();
        void released();
        [[nodiscard]] bool owns() const;

        std::shared_ptr<Media> media_;
        std::shared_ptr<bool> alive_ = std::make_shared<bool>(true); ///< for actions that arrive later
        util::ScopedSubscription timer_;
        bool watching_ = false;
        bool wanted_ = false; ///< play() before the player was ready
        bool sounding_ = false; ///< the output is playing or pausing this media
        bool ended_ = false;
        css::StoredProperty<Status> status_{this, "status", Status::UNKNOWN};
        css::StoredProperty<std::shared_ptr<MediaException>> error_{this, "error", nullptr};
        css::StoredProperty<util::Duration> currentTime_{this, "currentTime", util::Duration::ZERO};
        css::StoredProperty<int> currentCount_{this, "currentCount", 0};
        css::StoredProperty<util::Duration> cycleDuration_{this, "cycleDuration", util::Duration::UNKNOWN};
        css::StoredProperty<util::Duration> totalDuration_{this, "totalDuration", util::Duration::UNKNOWN};
        css::OwnedProperty<double> volume_;
        css::OwnedProperty<bool> mute_;
        css::OwnedProperty<int> cycleCount_;
        css::OwnedProperty<bool> autoPlay_{this, "autoPlay", false};
        css::OwnedProperty<std::function<void()>> onReady_{this, "onReady", nullptr}, onPlaying_{this, "onPlaying", nullptr}, onPaused_{this, "onPaused", nullptr},
            onStopped_{this, "onStopped", nullptr}, onEndOfMedia_{this, "onEndOfMedia", nullptr}, onRepeat_{this, "onRepeat", nullptr}, onHalted_{this, "onHalted", nullptr},
            onError_{this, "onError", nullptr};
    };
}
