// SPDX-License-Identifier: MIT
#include <algorithm>
#include <cmath>
#include <stdexcept>

#include "CNAUI/detail/UiHost.hpp"
#include "CNAUI/detail/render/Painter.hpp"
#include "CNAUI/detail/render/SoftwareRenderer.hpp"
#include "CNAUI/scene/Parent.hpp"
#include "CNAUI/scene/Scene.hpp"
#include "CNAUI/scene/SnapshotResult.hpp"
#include "CNAUI/detail/UiThread.hpp"
#include "CNAUI/scene/image/WritableImage.hpp"

namespace cnaui::scene::image
{
    namespace
    {
        using detail::Pixel;
        std::uint32_t swapRedBlue(std::uint32_t p) { return (p & 0xff00ff00U) | ((p & 255U) << 16) | ((p >> 16) & 255U); }
        std::uint32_t toStraight(std::uint32_t p)
        {
            const std::uint32_t a = p >> 24;
            if (a == 0 || a == 255)
                return a == 0 ? 0 : p;
            const auto channel = [&](unsigned shift) { return std::min(255U, (((p >> shift) & 255U) * 255U + a / 2) / a) << shift; };
            return (a << 24) | channel(0) | channel(8) | channel(16);
        }
        std::uint32_t toPremultiplied(std::uint32_t p)
        {
            const std::uint32_t a = p >> 24;
            const auto channel = [&](unsigned shift) { return (((p >> shift) & 255U) * a + 127U) / 255U << shift; };
            return (a << 24) | channel(0) | channel(8) | channel(16);
        }
        void checkArea(const detail::TextureSource& image, int x, int y, int width, int height)
        {
            if (x < 0 || y < 0 || width < 0 || height < 0 || x > image.width() - width || y > image.height() - height)
                throw std::out_of_range("The pixels " + std::to_string(x) + ", " + std::to_string(y) + " are outside the image");
        }
        /// Checks an array and tells its elements per pixel.
        int checkBuffer(const PixelFormat& format, bool bytes, std::size_t size, int width, int height, int offset, int stride)
        {
            using Type = PixelFormat::Type;
            const auto type = format.getType();
            if (bytes == (type == Type::INT_ARGB || type == Type::INT_ARGB_PRE))
                throw std::invalid_argument("The pixel format does not fit the type of the array");
            const int step = !bytes ? 1 : type == Type::BYTE_RGB ? 3 : type == Type::BYTE_INDEXED ? 1 : 4;
            if (width > 0 && height > 0 &&
                (offset < 0 || stride < 0 || static_cast<std::size_t>(offset) + static_cast<std::size_t>(height - 1) * static_cast<std::size_t>(stride) + static_cast<std::size_t>(width * step) > size))
                throw std::out_of_range("The pixels do not fit into the array");
            return step;
        }
        Pixel at(const detail::TextureSource& image, int x, int y) { return image.pixels()[static_cast<std::size_t>(y) * static_cast<std::size_t>(image.width()) + static_cast<std::size_t>(x)]; }
    }

    std::uint32_t PixelFormat::getArgb(std::span<const std::uint32_t> buffer, int x, int y, int stride) const
    {
        (void)checkBuffer(*this, false, buffer.size(), 1, 1, y * stride + x, stride);
        const std::uint32_t p = buffer[static_cast<std::size_t>(y * stride + x)];
        return isPremultiplied() ? toStraight(p) : p;
    }
    std::uint32_t PixelFormat::getArgb(std::span<const unsigned char> buffer, int x, int y, int stride) const
    {
        const int step = type_ == Type::BYTE_RGB ? 3 : type_ == Type::BYTE_INDEXED ? 1 : 4;
        (void)checkBuffer(*this, true, buffer.size(), 1, 1, y * stride + x * step, stride);
        const auto* b = buffer.data() + y * stride + x * step;
        const std::uint32_t p = step == 1 ? colorAt(*b) : step == 3 ? detail::packPixel(b[2], b[1], b[0], 255) : detail::packPixel(b[0], b[1], b[2], b[3]);
        return isPremultiplied() ? toStraight(p) : p;
    }

    const WritablePixelFormat& PixelFormat::getIntArgbInstance()
    {
        static const WritablePixelFormat format(Type::INT_ARGB);
        return format;
    }
    const WritablePixelFormat& PixelFormat::getIntArgbPreInstance()
    {
        static const WritablePixelFormat format(Type::INT_ARGB_PRE);
        return format;
    }
    const WritablePixelFormat& PixelFormat::getByteBgraInstance()
    {
        static const WritablePixelFormat format(Type::BYTE_BGRA);
        return format;
    }
    const WritablePixelFormat& PixelFormat::getByteBgraPreInstance()
    {
        static const WritablePixelFormat format(Type::BYTE_BGRA_PRE);
        return format;
    }
    void WritablePixelFormat::setArgb(std::span<std::uint32_t> buffer, int x, int y, int stride, std::uint32_t argb) const
    {
        (void)checkBuffer(*this, false, buffer.size(), 1, 1, y * stride + x, stride);
        buffer[static_cast<std::size_t>(y * stride + x)] = isPremultiplied() ? toPremultiplied(argb) : argb;
    }
    void WritablePixelFormat::setArgb(std::span<unsigned char> buffer, int x, int y, int stride, std::uint32_t argb) const
    {
        (void)checkBuffer(*this, true, buffer.size(), 1, 1, y * stride + x * 4, stride);
        const std::uint32_t p = isPremultiplied() ? toPremultiplied(argb) : argb;
        for (int i = 0; i < 4; ++i)
            buffer[static_cast<std::size_t>(y * stride + x * 4 + i)] = static_cast<unsigned char>(p >> (8 * i));
    }

    std::uint32_t PixelReader::getArgb(int x, int y) const
    {
        checkArea(*source_, x, y, 1, 1);
        return swapRedBlue(toStraight(at(*source_, x, y)));
    }
    paint::Color PixelReader::getColor(int x, int y) const
    {
        const std::uint32_t argb = getArgb(x, y);
        const auto part = [&](unsigned shift) { return ((argb >> shift) & 255U) / 255.0; };
        return {part(16), part(8), part(0), part(24)};
    }
    void PixelReader::getPixels(int x, int y, int width, int height, const PixelFormat& format, std::span<std::uint32_t> buffer, int offset, int stride) const
    {
        checkArea(*source_, x, y, width, height);
        (void)checkBuffer(format, false, buffer.size(), width, height, offset, stride);
        for (int row = 0; row < height; ++row)
            for (int column = 0; column < width; ++column)
            {
                const Pixel p = at(*source_, x + column, y + row);
                buffer[static_cast<std::size_t>(offset + row * stride + column)] = swapRedBlue(format.isPremultiplied() ? p : toStraight(p));
            }
    }
    void PixelReader::getPixels(int x, int y, int width, int height, const PixelFormat& format, std::span<unsigned char> buffer, int offset, int stride) const
    {
        if (!format.isWritable())
            throw std::invalid_argument("Pixels cannot be read in this format");
        checkArea(*source_, x, y, width, height);
        (void)checkBuffer(format, true, buffer.size(), width, height, offset, stride);
        for (int row = 0; row < height; ++row)
            for (int column = 0; column < width; ++column)
            {
                Pixel p = at(*source_, x + column, y + row);
                p = swapRedBlue(format.isPremultiplied() ? p : toStraight(p));
                for (int i = 0; i < 4; ++i)
                    buffer[static_cast<std::size_t>(offset + row * stride + column * 4 + i)] = static_cast<unsigned char>(p >> (8 * i));
            }
    }

    void PixelWriter::check(int x, int y, int width, int height) const
    {
        if (!provider_)
            checkArea(*target_, x, y, width, height);
    }
    void PixelWriter::write(int x, int y, int width, int height, const Pixel* pixels)
    {
        if (provider_)
        {
            target_ = provider_();
            const int x0 = std::max(0, x), x1 = std::min(target_->width(), x + width);
            for (int row = std::max(0, y); row < std::min(target_->height(), y + height) && x0 < x1; ++row)
                target_->write(x0, row, x1 - x0, 1, pixels + static_cast<std::ptrdiff_t>(row - y) * width + (x0 - x));
        }
        else
            target_->write(x, y, width, height, pixels);
        if (auto* host = detail::UiHost::current())
            host->requestFrame();
    }
    void PixelWriter::setArgb(int x, int y, std::uint32_t argb)
    {
        check(x, y, 1, 1);
        const Pixel p = toPremultiplied(swapRedBlue(argb));
        write(x, y, 1, 1, &p);
    }
    void PixelWriter::setColor(int x, int y, const paint::Color& color)
    {
        const auto part = [](double value, unsigned shift) { return static_cast<std::uint32_t>(std::lround(value * 255)) << shift; };
        setArgb(x, y, part(color.getOpacity(), 24) | part(color.getRed(), 16) | part(color.getGreen(), 8) | part(color.getBlue(), 0));
    }
    void PixelWriter::setPixels(int x, int y, int width, int height, const PixelFormat& format, std::span<const std::uint32_t> buffer, int offset, int stride)
    {
        check(x, y, width, height);
        (void)checkBuffer(format, false, buffer.size(), width, height, offset, stride);
        std::vector<Pixel> block;
        for (int row = 0; row < height; ++row)
            for (int column = 0; column < width; ++column)
            {
                const Pixel p = swapRedBlue(buffer[static_cast<std::size_t>(offset + row * stride + column)]);
                block.push_back(format.isPremultiplied() ? p : toPremultiplied(p));
            }
        write(x, y, width, height, block.data());
    }
    void PixelWriter::setPixels(int x, int y, int width, int height, const PixelFormat& format, std::span<const unsigned char> buffer, int offset, int stride)
    {
        check(x, y, width, height);
        const int step = checkBuffer(format, true, buffer.size(), width, height, offset, stride);
        std::vector<Pixel> block;
        for (int row = 0; row < height; ++row)
            for (int column = 0; column < width; ++column)
            {
                const auto* p = buffer.data() + offset + row * stride + column * step;
                if (step == 1)
                {
                    const Pixel pixel = swapRedBlue(format.colorAt(*p));
                    block.push_back(format.isPremultiplied() ? pixel : toPremultiplied(pixel));
                }
                else if (step == 3)
                    block.push_back(detail::packPixel(p[0], p[1], p[2], 255));
                else
                {
                    const Pixel pixel = detail::packPixel(p[2], p[1], p[0], p[3]);
                    block.push_back(format.isPremultiplied() ? pixel : toPremultiplied(pixel));
                }
            }
        write(x, y, width, height, block.data());
    }
    void PixelWriter::setPixels(int x, int y, int width, int height, const PixelReader& reader, int sourceX, int sourceY)
    {
        check(x, y, width, height);
        checkArea(*reader.source(), sourceX, sourceY, width, height);
        std::vector<Pixel> block;
        for (int row = 0; row < height; ++row)
            for (int column = 0; column < width; ++column)
                block.push_back(at(*reader.source(), sourceX + column, sourceY + row));
        write(x, y, width, height, block.data());
    }

    WritableImage::WritableImage(int width, int height)
    {
        if (width <= 0 || height <= 0)
            throw std::invalid_argument("Image dimensions must be positive (w,h > 0)");
        target_ = std::make_shared<detail::TextureSource>(width, height);
        setTexture(target_);
    }
    std::shared_ptr<PixelWriter> WritableImage::getPixelWriter() const
    {
        if (buffer_)
            throw std::logic_error("PixelWriter is not supported with PixelBuffer");
        return std::make_shared<PixelWriter>(target_);
    }
    template <typename T>
    void WritableImage::show(const std::shared_ptr<PixelBuffer<T>>& buffer)
    {
        const auto copy = [target = target_, pixels = buffer.get()](const geometry::Rectangle2D& area) {
            const int x0 = std::max(0, static_cast<int>(std::floor(area.getMinX()))), x1 = std::min(pixels->getWidth(), static_cast<int>(std::ceil(area.getMaxX())));
            const int y0 = std::max(0, static_cast<int>(std::floor(area.getMinY()))), y1 = std::min(pixels->getHeight(), static_cast<int>(std::ceil(area.getMaxY())));
            if (x0 >= x1 || y0 >= y1)
                return;
            const int step = std::is_same_v<T, unsigned char> ? 4 : 1;
            PixelWriter(target).setPixels(x0, y0, x1 - x0, y1 - y0, pixels->getPixelFormat(), std::span<const T>(pixels->getBuffer()), (y0 * pixels->getWidth() + x0) * step, pixels->getWidth() * step);
        };
        copy({0, 0, static_cast<double>(buffer->getWidth()), static_cast<double>(buffer->getHeight())});
        bufferChanges_ = buffer->onChanged(copy);
        buffer_ = buffer;
    }
    WritableImage::WritableImage(const std::shared_ptr<PixelBuffer<std::uint32_t>>& buffer) : WritableImage(buffer->getWidth(), buffer->getHeight()) { show(buffer); }
    WritableImage::WritableImage(const std::shared_ptr<PixelBuffer<unsigned char>>& buffer) : WritableImage(buffer->getWidth(), buffer->getHeight()) { show(buffer); }

    WritableImage::WritableImage(const PixelReader& reader, int x, int y, int width, int height) : WritableImage(width, height)
    {
        getPixelWriter()->setPixels(0, 0, width, height, reader, x, y);
    }
}

namespace cnaui::scene
{
    using geometry::Bounds;

    namespace
    {
        /// Draws an area whose top left corner is (x, y).
        template <typename F>
        std::shared_ptr<image::WritableImage> picture(double x, double y, double width, double height, std::shared_ptr<image::WritableImage> image, F paint)
        {
            constexpr double limit = 16384;
            if (width > limit || height > limit)
                throw std::invalid_argument("The snapshot would be too large");
            if (!image)
                image = std::make_shared<image::WritableImage>(std::max(1, static_cast<int>(width)), std::max(1, static_cast<int>(height)));
            const int w = static_cast<int>(image->getWidth()), h = static_cast<int>(image->getHeight());
            detail::DrawList list;
            {
                detail::Painter painter(list, {0, 0, static_cast<double>(w), static_cast<double>(h)});
                painter.concat(transform::Matrix::translation(-x, -y));
                paint(painter, Bounds(x, y, w, h));
            }
            std::vector<detail::Pixel> pixels(static_cast<std::size_t>(w) * static_cast<std::size_t>(h));
            detail::drawSoftware(list, pixels, w, h);
            const auto reader = std::make_shared<detail::TextureSource>(w, h, std::move(pixels));
            image->getPixelWriter()->setPixels(0, 0, w, h, image::PixelReader(reader), 0, 0);
            return image;
        }
    }

    std::shared_ptr<image::WritableImage> Node::snapshot(const SnapshotParameters& parameters, std::shared_ptr<image::WritableImage> image)
    {
        if (getScene() != nullptr)
            getScene()->pulse();
        else if (auto* parent = dynamic_cast<Parent*>(this))
            parent->layout();
        const auto own = parameters.getTransform() ? parameters.getTransform()->toMatrix() : transform::Matrix();
        Bounds area = own.transform(getBoundsInParent());
        if (const auto& view = parameters.getViewport())
            area = {view->getMinX(), view->getMinY(), view->getWidth(), view->getHeight()};
        else if (area.isEmpty())
            area = {0, 0, 1, 1};
        const double x = std::floor(area.getMinX()), y = std::floor(area.getMinY());
        return picture(x, y, std::ceil(area.getMaxX()) - x, std::ceil(area.getMaxY()) - y, std::move(image), [&](detail::Painter& painter, const Bounds& all) {
            painter.fillRect(all, parameters.getFill());
            painter.concat(own);
            if (getParent() != nullptr && getParent()->flipped_) // render() mirrors only what differs from the parent
                painter.concat(transform::Matrix(-1, 0, getBoundsInParent().getMinX() + getBoundsInParent().getMaxX(), 0, 1, 0));
            render(painter);
        });
    }

    std::shared_ptr<image::WritableImage> Node::snapshot(std::nullptr_t, std::shared_ptr<image::WritableImage> image) { return snapshot(SnapshotParameters(), std::move(image)); }

    void Node::snapshotLater(std::function<void(const SnapshotResult<Node>&)> callback, const SnapshotParameters& parameters, std::shared_ptr<image::WritableImage> image)
    {
        detail::UiThread::instance().post([self = shared_from_this(), callback = std::move(callback), parameters, image = std::move(image)] {
            callback(SnapshotResult<Node>(self->snapshot(parameters, image), *self, parameters));
        });
    }
    void Scene::snapshotLater(std::function<void(const SnapshotResult<Scene>&)> callback, std::shared_ptr<image::WritableImage> image)
    {
        detail::UiThread::instance().post([scene = weak_from_this(), callback = std::move(callback), image = std::move(image)] {
            if (const auto self = scene.lock())
                callback(SnapshotResult<Scene>(self->snapshot(image), *self, SnapshotParameters()));
        });
    }

    std::shared_ptr<image::WritableImage> Scene::snapshot(std::shared_ptr<image::WritableImage> image)
    {
        pulse();
        const bool needed = frameNeeded_;
        image = picture(0, 0, std::ceil(getWidth()), std::ceil(getHeight()), std::move(image), [this](detail::Painter& painter, const Bounds&) { paint(painter); });
        frameNeeded_ = needed; // the window still has to show it
        return image;
    }
}
