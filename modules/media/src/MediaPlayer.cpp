// SPDX-License-Identifier: MIT
// The order and the moments of the changes follow what a MediaPlayer of JavaFX 21 was seen to do.
#include "CNAUI/scene/media/MediaPlayer.hpp"

#include <algorithm>
#include <filesystem>
#include <utility>

#include "CNAUI/detail/AudioOutput.hpp"
#include "CNAUI/detail/UiThread.hpp"

namespace cnaui::scene::media
{
    using util::Duration;

    namespace
    {
        /// The player whose media the one output of the platform is playing or pausing.
        MediaPlayer*& sounding()
        {
            static MediaPlayer* player = nullptr;
            return player;
        }
    }

    Media::Media(std::string source) : source_(std::move(source))
    {
        if (source_.empty())
            throw std::invalid_argument("Media: the source is empty");
        path_ = source_;
        if (path_.starts_with("file://"))
            path_.erase(0, 7);
        else if (path_.starts_with("file:"))
            path_.erase(0, 5);
        if (std::error_code error; !std::filesystem::is_regular_file(path_, error))
            throw MediaException(MediaException::Type::MEDIA_UNAVAILABLE, "Media: there is no file " + path_);
    }

    MediaPlayer::MediaPlayer(std::shared_ptr<Media> media)
        : media_(std::move(media)), volume_(this, "volume", 1.0,
                                            [this] {
                                                if (owns())
                                                    detail::musicOutput()->setVolume(std::clamp(getVolume(), 0.0, 1.0), isMute());
                                            }),
          mute_(this, "mute", false,
                [this] {
                    if (owns())
                        detail::musicOutput()->setVolume(std::clamp(getVolume(), 0.0, 1.0), isMute());
                }),
          cycleCount_(this, "cycleCount", 1, [this] {
              const auto one = getCycleDuration();
              totalDuration_.store(getCycleCount() == INDEFINITE ? Duration::INDEFINITE : one.isUnknown() ? one : one.multiply(std::max(1, getCycleCount())));
          })
    {
        if (!media_)
            throw std::invalid_argument("MediaPlayer: the media is null");
        // Ready a moment later, as in JavaFX: handlers that are set after the constructor still hear of it.
        detail::UiThread::instance().post([this, alive = std::weak_ptr<bool>(alive_)] {
            if (alive.expired() || getStatus() != Status::UNKNOWN)
                return;
            try
            {
                auto* output = detail::musicOutput();
                const double seconds = output != nullptr ? output->duration(media_->path()) : -1;
                const Duration length = seconds >= 0 ? Duration::seconds(seconds) : Duration::UNKNOWN;
                media_->duration_.store(length);
                cycleDuration_.store(length);
                totalDuration_.store(getCycleCount() == INDEFINITE ? Duration::INDEFINITE : length.isUnknown() ? length : length.multiply(std::max(1, getCycleCount())));
            }
            catch (const std::invalid_argument& problem)
            {
                const auto error = std::make_shared<MediaException>(MediaException::Type::MEDIA_UNSUPPORTED, std::string("MediaPlayer: ") + problem.what());
                media_->error_.store(error);
                error_.store(error);
                status_.store(Status::HALTED);
                for (const auto* handler : {&media_->onError_, &onError_, &onHalted_})
                    if (const auto call = handler->get())
                        call();
                return;
            }
            status_.store(Status::READY);
            if (const auto call = getOnReady())
                call();
            if ((wanted_ || isAutoPlay()) && getStatus() == Status::READY)
                start();
        });
    }
    MediaPlayer::~MediaPlayer()
    {
        timer_ = {};
        released();
    }

    bool MediaPlayer::owns() const { return sounding_ && sounding() == this && detail::musicOutput() != nullptr; }

    void MediaPlayer::released()
    {
        if (owns())
            detail::musicOutput()->stop();
        if (sounding() == this)
            sounding() = nullptr;
        sounding_ = false;
    }

    /// The status changes a moment after the call, and then the handler runs.
    void MediaPlayer::set(Status status, const css::OwnedProperty<std::function<void()>>& handler)
    {
        detail::UiThread::instance().post([this, status, &handler, alive = std::weak_ptr<bool>(alive_)] {
            if (alive.expired() || getStatus() == Status::DISPOSED || getStatus() == status)
                return;
            status_.store(status);
            if (const auto call = handler.get())
                call();
        });
    }

    void MediaPlayer::start()
    {
        ended_ = false;
        currentCount_.store(0);
        currentTime_.store(Duration::ZERO);
        if (auto* output = detail::musicOutput())
        {
            // The platform has one player: whoever sounded until now is stopped.
            if (auto* other = sounding(); other != nullptr && other != this)
                other->stop();
            output->setVolume(std::clamp(getVolume(), 0.0, 1.0), isMute());
            output->play(media_->path());
            sounding() = this;
            sounding_ = true;
        }
        if (!std::exchange(watching_, true))
            timer_ = detail::UiThread::instance().addTimer([this](long long) { frame(); });
        set(Status::PLAYING, onPlaying_);
    }

    void MediaPlayer::play()
    {
        switch (getStatus())
        {
        case Status::UNKNOWN: wanted_ = true; break;
        case Status::READY:
        case Status::STOPPED: start(); break;
        case Status::PAUSED:
            if (owns())
                detail::musicOutput()->resume();
            else
                return start(); // another player has taken the output meanwhile
            set(Status::PLAYING, onPlaying_);
            break;
        default: break; // also at the end of the media, where JavaFX does nothing either
        }
    }
    void MediaPlayer::pause()
    {
        wanted_ = false;
        if (getStatus() != Status::PLAYING || ended_)
            return;
        if (owns())
            detail::musicOutput()->pause();
        set(Status::PAUSED, onPaused_);
    }
    void MediaPlayer::stop()
    {
        wanted_ = false;
        const auto status = getStatus();
        if (status != Status::PLAYING && status != Status::PAUSED && status != Status::READY)
            return;
        released();
        timer_ = {};
        watching_ = false;
        ended_ = false;
        currentTime_.store(Duration::ZERO);
        currentCount_.store(0);
        set(Status::STOPPED, onStopped_);
    }
    void MediaPlayer::seek(const util::Duration& time)
    {
        if (time.greaterThan(Duration::ZERO) || (getStatus() != Status::PLAYING && getStatus() != Status::PAUSED))
            return;
        const bool paused = getStatus() == Status::PAUSED;
        ended_ = false;
        currentTime_.store(Duration::ZERO);
        if (auto* output = detail::musicOutput(); output != nullptr && (owns() || sounding() == nullptr))
        {
            output->play(media_->path());
            sounding() = this;
            sounding_ = true;
            if (paused)
                output->pause();
        }
    }
    void MediaPlayer::dispose()
    {
        if (getStatus() == Status::DISPOSED)
            return;
        wanted_ = false;
        released();
        timer_ = {};
        watching_ = false;
        currentTime_.store(Duration::ZERO);
        status_.store(Status::DISPOSED);
    }

    void MediaPlayer::frame()
    {
        if (getStatus() != Status::PLAYING || ended_)
            return;
        auto* output = detail::musicOutput();
        const auto length = getCycleDuration();
        const bool active = owns() && output->isActive();
        Duration now = active ? Duration::seconds(output->position()) : length.isUnknown() ? getCurrentTime() : length;
        if (!length.isUnknown() && now.greaterThan(length))
            now = length;
        const bool end = output == nullptr || !active || (!length.isUnknown() && now.greaterThanOrEqualTo(length));
        if (!end)
            return currentTime_.store(now);
        // The end of the media: told every time, then it either begins again or stays at its end, still PLAYING.
        if (!length.isUnknown())
            currentTime_.store(length);
        currentCount_.store(getCurrentCount() + 1);
        if (const auto call = getOnEndOfMedia())
            call();
        if (getStatus() != Status::PLAYING)
            return; // the handler has stopped or disposed the player
        if (output != nullptr && (getCycleCount() == INDEFINITE || getCurrentCount() < getCycleCount()))
        {
            currentTime_.store(Duration::ZERO);
            if (const auto call = getOnRepeat())
                call();
            if (getStatus() != Status::PLAYING)
                return;
            if (sounding() == this || sounding() == nullptr)
            {
                output->play(media_->path());
                sounding() = this;
                sounding_ = true;
            }
            return;
        }
        ended_ = true;
        if (sounding() == this)
            sounding() = nullptr;
        sounding_ = false;
    }
}
