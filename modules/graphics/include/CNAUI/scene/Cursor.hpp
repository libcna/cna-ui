// SPDX-License-Identifier: MIT
#pragma once

#include <cstddef>
#include <memory>
#include <string>

#include "CNAUI/css/StyleConverter.hpp"

namespace cnaui::scene
{
    /// Shape of the mouse pointer: one of the constants, an ImageCursor, or nullptr, which leaves the
    /// choice to the parent.
    class Cursor
    {
    public:
        enum class Value { Null, Custom, DEFAULT, CROSSHAIR, TEXT, WAIT, SW_RESIZE, SE_RESIZE, NW_RESIZE, NE_RESIZE, N_RESIZE, S_RESIZE, W_RESIZE, E_RESIZE, OPEN_HAND, CLOSED_HAND, HAND, MOVE, DISAPPEAR, H_RESIZE, V_RESIZE, NONE };
        /// @internal The picture of an ImageCursor.
        struct Picture;

        constexpr Cursor(std::nullptr_t = nullptr) {}
        constexpr explicit Cursor(Value value) : value_(value) {}

        /// A constant by its name in any case, such as "HAND", or an ImageCursor from a file. Any other text
        /// throws std::invalid_argument.
        [[nodiscard]] static Cursor cursor(const std::string& identifier);

        static const Cursor DEFAULT, CROSSHAIR, TEXT, WAIT, SW_RESIZE, SE_RESIZE, NW_RESIZE, NE_RESIZE, N_RESIZE, S_RESIZE, W_RESIZE, E_RESIZE, OPEN_HAND, CLOSED_HAND, HAND, MOVE, DISAPPEAR, H_RESIZE, V_RESIZE, NONE;

        /// For a `switch`.
        [[nodiscard]] Value value() const { return value_; }
        [[nodiscard]] std::string toString() const;
        /// @internal
        [[nodiscard]] const std::shared_ptr<const Picture>& picture() const { return picture_; }
        friend bool operator==(const Cursor&, const Cursor&) = default;

    protected:
        explicit Cursor(std::shared_ptr<const Picture> picture) : value_(Value::Custom), picture_(std::move(picture)) {}

    private:
        Value value_ = Value::Null;
        std::shared_ptr<const Picture> picture_;
    };
    inline constinit const Cursor Cursor::DEFAULT{Cursor::Value::DEFAULT};
    inline constinit const Cursor Cursor::CROSSHAIR{Cursor::Value::CROSSHAIR};
    inline constinit const Cursor Cursor::TEXT{Cursor::Value::TEXT};
    inline constinit const Cursor Cursor::WAIT{Cursor::Value::WAIT};
    inline constinit const Cursor Cursor::SW_RESIZE{Cursor::Value::SW_RESIZE};
    inline constinit const Cursor Cursor::SE_RESIZE{Cursor::Value::SE_RESIZE};
    inline constinit const Cursor Cursor::NW_RESIZE{Cursor::Value::NW_RESIZE};
    inline constinit const Cursor Cursor::NE_RESIZE{Cursor::Value::NE_RESIZE};
    inline constinit const Cursor Cursor::N_RESIZE{Cursor::Value::N_RESIZE};
    inline constinit const Cursor Cursor::S_RESIZE{Cursor::Value::S_RESIZE};
    inline constinit const Cursor Cursor::W_RESIZE{Cursor::Value::W_RESIZE};
    inline constinit const Cursor Cursor::E_RESIZE{Cursor::Value::E_RESIZE};
    inline constinit const Cursor Cursor::OPEN_HAND{Cursor::Value::OPEN_HAND};
    inline constinit const Cursor Cursor::CLOSED_HAND{Cursor::Value::CLOSED_HAND};
    inline constinit const Cursor Cursor::HAND{Cursor::Value::HAND};
    inline constinit const Cursor Cursor::MOVE{Cursor::Value::MOVE};
    inline constinit const Cursor Cursor::DISAPPEAR{Cursor::Value::DISAPPEAR};
    inline constinit const Cursor Cursor::H_RESIZE{Cursor::Value::H_RESIZE};
    inline constinit const Cursor Cursor::V_RESIZE{Cursor::Value::V_RESIZE};
    inline constinit const Cursor Cursor::NONE{Cursor::Value::NONE};
}
namespace cnaui::css
{
    /// The name of a constant in small letters with dashes, or the url() of an image.
    template <>
    struct StyleConverter<scene::Cursor>
    {
        static std::optional<scene::Cursor> convert(const CssValue& value, const Units& units);
    };
}
