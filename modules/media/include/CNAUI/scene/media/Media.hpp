// SPDX-License-Identifier: MIT
#pragma once

#include <map>
#include <string>

#include "CNAUI/css/StyleableProperty.hpp"
#include "CNAUI/detail/PropertyMacros.hpp"
#include "CNAUI/scene/media/MediaException.hpp"
#include "CNAUI/util/Duration.hpp"

namespace cnaui::scene::media
{
    /// A file with music or other sound, to be played by a MediaPlayer. Video is not played.
    class Media
    {
    public:
        /// @param source a path or a file: URL. Throws std::invalid_argument for an empty text and MediaException if
        /// there is no such file. Whether it can be played is known when a player is ready.
        explicit Media(std::string source);
        Media(const Media&) = delete;
        Media& operator=(const Media&) = delete;

        [[nodiscard]] const std::string& getSource() const { return source_; }
        /// Duration::UNKNOWN until a player is ready.
        CNAUI_READ_ONLY_PROPERTY(util::Duration, Duration, duration)
        /// Why the file cannot be played, if a player has found that out.
        CNAUI_READ_ONLY_PROPERTY(std::shared_ptr<MediaException>, Error, error)
        CNAUI_PROPERTY(std::function<void()>, OnError, onError)
        /// Sound has no size: both are 0.
        CNAUI_READ_ONLY_PROPERTY(int, Width, width)
        CNAUI_READ_ONLY_PROPERTY(int, Height, height)
        /// Points in time with a name. A player does not report them.
        [[nodiscard]] std::map<std::string, util::Duration>& getMarkers() { return markers_; }

        /// @internal
        [[nodiscard]] const std::string& path() const { return path_; }

    private:
        friend class MediaPlayer;
        std::string source_, path_;
        std::map<std::string, util::Duration> markers_;
        css::StoredProperty<util::Duration> duration_{this, "duration", util::Duration::UNKNOWN};
        css::StoredProperty<std::shared_ptr<MediaException>> error_{this, "error", nullptr};
        css::StoredProperty<int> width_{this, "width", 0}, height_{this, "height", 0};
        css::OwnedProperty<std::function<void()>> onError_{this, "onError", nullptr};
    };
}
