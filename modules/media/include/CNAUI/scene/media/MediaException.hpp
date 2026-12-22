// SPDX-License-Identifier: MIT
#pragma once

#include <stdexcept>
#include <string>

namespace cnaui::scene::media
{
    /// A sound that cannot be read or played.
    class MediaException : public std::runtime_error
    {
    public:
        enum class Type
        {
            MEDIA_CORRUPTED, MEDIA_INACCESSIBLE, MEDIA_UNAVAILABLE, MEDIA_UNSPECIFIED, MEDIA_UNSUPPORTED, OPERATION_UNSUPPORTED, PLAYBACK_ERROR, PLAYBACK_HALTED, UNKNOWN
        };
        MediaException(Type type, const std::string& message) : std::runtime_error(message), type_(type) {}
        [[nodiscard]] Type getType() const { return type_; }

    private:
        Type type_;
    };
}
