// SPDX-License-Identifier: MIT
#pragma once

#include <functional>
#include <vector>

namespace cnaui::scene::media
{
    /// Hears the spectrum of what a MediaPlayer plays, on the UI thread, every audioSpectrumInterval while it plays: the
    /// time of the playback and the length of the interval in seconds, and for each band, from 0 to half the rate of the
    /// samples, its magnitude in decibels, from the threshold up to 0, and its phase in radians. JavaFX's interface has
    /// one method, spectrumDataUpdate; here it is a function.
    using AudioSpectrumListener = std::function<void(double timestamp, double duration, const std::vector<float>& magnitudes, const std::vector<float>& phases)>;
}
