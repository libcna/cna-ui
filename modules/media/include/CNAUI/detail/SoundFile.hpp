// SPDX-License-Identifier: MIT
#pragma once

#include <string>

namespace cnaui::detail
{
    enum class SoundFileKind { Unknown, Wave, Ogg, Flac, Mp3 };

    struct SoundFile
    {
        SoundFileKind kind = SoundFileKind::Unknown;
        double seconds = -1; ///< negative if the file does not tell
    };

    /// Looks at the beginning and the end of a file to see what sound it holds and how long it plays. Nothing is
    /// decoded, so this is quick also for long music.
    [[nodiscard]] SoundFile readSoundFile(const std::string& path);
}
