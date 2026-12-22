// SPDX-License-Identifier: MIT
#pragma once

#include <array>
#include <compare>
#include <string_view>

namespace cnaui::scene::input
{
    /// What happens with dragged data. A class that behaves like an enumeration, because the
    /// JavaFX enum has constants with several modes.
    class TransferMode
    {
    public:
        enum Mode { Copy, Move, Link }; ///< for switch; use the constants otherwise

        static const TransferMode COPY;
        static const TransferMode MOVE;
        static const TransferMode LINK;
        static const std::array<TransferMode, 3> ANY;
        static const std::array<TransferMode, 2> COPY_OR_MOVE;
        static const std::array<TransferMode, 0> NONE;

        constexpr TransferMode(Mode mode) : mode_(mode) {}
        constexpr operator Mode() const { return mode_; }
        [[nodiscard]] constexpr std::string_view name() const { return mode_ == Copy ? "COPY" : mode_ == Move ? "MOVE" : "LINK"; }

    private:
        Mode mode_;
    };

    inline constexpr TransferMode TransferMode::COPY{Copy};
    inline constexpr TransferMode TransferMode::MOVE{Move};
    inline constexpr TransferMode TransferMode::LINK{Link};
    inline constexpr std::array<TransferMode, 3> TransferMode::ANY{TransferMode(Copy), TransferMode(Move), TransferMode(Link)};
    inline constexpr std::array<TransferMode, 2> TransferMode::COPY_OR_MOVE{TransferMode(Copy), TransferMode(Move)};
    inline constexpr std::array<TransferMode, 0> TransferMode::NONE{};
}
