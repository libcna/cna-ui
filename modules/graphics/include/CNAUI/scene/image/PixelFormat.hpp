// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>
#include <memory>
#include <span>
#include <vector>

namespace cnaui::scene::image
{
    class WritablePixelFormat;

    /// How the pixels in an array are arranged. "PRE" formats hold colors multiplied with alpha.
    class PixelFormat
    {
    public:
        enum class Type { INT_ARGB_PRE, INT_ARGB, BYTE_BGRA_PRE, BYTE_BGRA, BYTE_RGB, BYTE_INDEXED };

        [[nodiscard]] static const WritablePixelFormat& getIntArgbInstance();
        [[nodiscard]] static const WritablePixelFormat& getIntArgbPreInstance();
        [[nodiscard]] static const WritablePixelFormat& getByteBgraInstance();
        [[nodiscard]] static const WritablePixelFormat& getByteBgraPreInstance();
        [[nodiscard]] static const PixelFormat& getByteRgbInstance() { return instance<Type::BYTE_RGB>(); }

        /// Bytes that are places in a list of ARGB colors. Places behind its end are transparent.
        [[nodiscard]] static PixelFormat createByteIndexedInstance(std::span<const std::uint32_t> colors) { return PixelFormat(colors, false); }
        [[nodiscard]] static PixelFormat createByteIndexedPremultipliedInstance(std::span<const std::uint32_t> colors) { return PixelFormat(colors, true); }

        [[nodiscard]] Type getType() const { return type_; }
        /// Whether pixels can also be read into arrays of this format.
        [[nodiscard]] bool isWritable() const { return type_ != Type::BYTE_RGB && type_ != Type::BYTE_INDEXED; }
        [[nodiscard]] bool isPremultiplied() const { return type_ == Type::INT_ARGB_PRE || type_ == Type::BYTE_BGRA_PRE || (colors_ && premultiplied_); }
        /// A pixel of an array in this format as straight ARGB.
        [[nodiscard]] std::uint32_t getArgb(std::span<const std::uint32_t> buffer, int x, int y, int scanlineStride) const;
        [[nodiscard]] std::uint32_t getArgb(std::span<const unsigned char> buffer, int x, int y, int scanlineStride) const;

        /// @internal The color of a byte, as it is in the list.
        [[nodiscard]] std::uint32_t colorAt(unsigned char index) const { return index < colors_->size() ? (*colors_)[index] : 0; }

    protected:
        explicit PixelFormat(Type type) : type_(type) {}

    private:
        PixelFormat(std::span<const std::uint32_t> colors, bool premultiplied)
            : type_(Type::BYTE_INDEXED), premultiplied_(premultiplied), colors_(std::make_shared<const std::vector<std::uint32_t>>(colors.begin(), colors.end()))
        {
        }
        template <Type T>
        static const PixelFormat& instance()
        {
            static const PixelFormat format(T);
            return format;
        }
        Type type_;
        bool premultiplied_ = false;
        std::shared_ptr<const std::vector<std::uint32_t>> colors_;
    };

    /// A format in which pixels can also be written.
    class WritablePixelFormat : public PixelFormat
    {
    public:
        /// Stores a straight ARGB color as a pixel of an array in this format.
        void setArgb(std::span<std::uint32_t> buffer, int x, int y, int scanlineStride, std::uint32_t argb) const;
        void setArgb(std::span<unsigned char> buffer, int x, int y, int scanlineStride, std::uint32_t argb) const;

    private:
        friend class PixelFormat;
        explicit WritablePixelFormat(Type type) : PixelFormat(type) {}
    };
}
