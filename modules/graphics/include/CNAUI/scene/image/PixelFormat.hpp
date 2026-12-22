// SPDX-License-Identifier: MIT
#pragma once

namespace cnaui::scene::image
{
    /// How the pixels in an array are arranged. "PRE" formats hold colors multiplied with alpha.
    class PixelFormat
    {
    public:
        enum class Type { INT_ARGB_PRE, INT_ARGB, BYTE_BGRA_PRE, BYTE_BGRA, BYTE_RGB };

        [[nodiscard]] static const PixelFormat& getIntArgbInstance() { return instance<Type::INT_ARGB>(); }
        [[nodiscard]] static const PixelFormat& getIntArgbPreInstance() { return instance<Type::INT_ARGB_PRE>(); }
        [[nodiscard]] static const PixelFormat& getByteBgraInstance() { return instance<Type::BYTE_BGRA>(); }
        [[nodiscard]] static const PixelFormat& getByteBgraPreInstance() { return instance<Type::BYTE_BGRA_PRE>(); }
        [[nodiscard]] static const PixelFormat& getByteRgbInstance() { return instance<Type::BYTE_RGB>(); }

        [[nodiscard]] Type getType() const { return type_; }
        /// Whether pixels can also be read into arrays of this format.
        [[nodiscard]] bool isWritable() const { return type_ != Type::BYTE_RGB; }
        [[nodiscard]] bool isPremultiplied() const { return type_ == Type::INT_ARGB_PRE || type_ == Type::BYTE_BGRA_PRE; }

    private:
        explicit constexpr PixelFormat(Type type) : type_(type) {}
        template <Type T>
        static const PixelFormat& instance()
        {
            static constexpr PixelFormat format(T);
            return format;
        }
        Type type_;
    };
}
