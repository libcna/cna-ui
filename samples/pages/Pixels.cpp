// SPDX-License-Identifier: MIT
// javafx.scene.image: pixels in each PixelFormat, read with getPixels into a WritablePixelFormat, and a PixelBuffer whose memory the
// program changes and a WritableImage shows.
#include <cmath>
#include <format>

#include <CNAUI/animation/AnimationTimer.hpp>
#include <CNAUI/scene/image/ImageView.hpp>
#include <CNAUI/scene/image/PixelBuffer.hpp>
#include <CNAUI/scene/image/PixelFormat.hpp>
#include <CNAUI/scene/image/WritableImage.hpp>
#include <CNAUI/scene/image/WritablePixelFormat.hpp>

#include "Parts.hpp"
#include "Sample.hpp"

using namespace cnaui;
using namespace cnaui::scene;
using namespace cnaui::scene::image;
using control::Label;
using samples::button;
using samples::group;
using samples::row;

namespace
{
    NodePtr shown(const std::shared_ptr<Image>& image, const std::string& caption)
    {
        auto view = std::make_shared<ImageView>(image);
        view->setFitWidth(120);
        view->setPreserveRatio(true);
        view->setSmooth(false);
        return std::make_shared<layout::VBox>(4, view, std::make_shared<Label>(caption));
    }

    /// Fills the memory of a PixelBuffer with moving waves, as a program that draws by itself would.
    class Waves final : public animation::AnimationTimer
    {
    public:
        explicit Waves(std::shared_ptr<PixelBuffer<std::uint32_t>> buffer) : buffer_(std::move(buffer)) {}
        void handle(long long now) override
        {
            const double t = static_cast<double>(now) / 1e9;
            buffer_->updateBuffer([t](PixelBuffer<std::uint32_t>& b) -> std::optional<geometry::Rectangle2D> {
                auto pixels = b.getBuffer();
                for (int y = 0; y < b.getHeight(); ++y)
                    for (int x = 0; x < b.getWidth(); ++x)
                    {
                        const double v = std::sin(x / 9.0 + t * 2) + std::sin(y / 7.0 - t * 1.5) + std::sin((x + y) / 13.0 + t);
                        const auto level = static_cast<std::uint32_t>((v + 3) / 6 * 255);
                        pixels[static_cast<std::size_t>(y * b.getWidth() + x)] = 0xff000000U | (level << 16) | ((255 - level) / 2 << 8) | 200U; // INT_ARGB_PRE, opaque
                    }
                return std::nullopt; // all of it changed
            });
        }

    private:
        std::shared_ptr<PixelBuffer<std::uint32_t>> buffer_;
    };
}

CNAUI_SAMPLE("javafx.scene.image", "PixelFormat",
             "Pixels in their formats: an image written from bytes that are places in a palette (createByteIndexedInstance), from INT_ARGB "
             "numbers and from BYTE_RGB bytes; one read back with getPixels as BYTE_BGRA bytes and written inverted; and a PixelBuffer, "
             "memory of the program shown by a WritableImage, changed every frame through updateBuffer.",
             [](samples::Context& context) -> NodePtr {
                 constexpr int size = 32;
                 const std::uint32_t palette[] = {0xff212529, 0xfffa5252, 0xfffab005, 0xff40c057, 0xff228be6};
                 std::vector<unsigned char> places(size * size);
                 for (int y = 0; y < size; ++y)
                     for (int x = 0; x < size; ++x)
                         places[static_cast<std::size_t>(y * size + x)] = static_cast<unsigned char>((x / 8 + y / 8) % 5);
                 auto indexed = std::make_shared<WritableImage>(size, size);
                 indexed->getPixelWriter()->setPixels(0, 0, size, size, PixelFormat::createByteIndexedInstance(palette), places, 0, size);

                 std::vector<std::uint32_t> argb(size * size);
                 for (int y = 0; y < size; ++y)
                     for (int x = 0; x < size; ++x)
                         argb[static_cast<std::size_t>(y * size + x)] = (static_cast<std::uint32_t>(x * 8) << 24) | 0x00ff6b6bU; // alpha grows to the right
                 auto ints = std::make_shared<WritableImage>(size, size);
                 ints->getPixelWriter()->setPixels(0, 0, size, size, PixelFormat::getIntArgbInstance(), argb, 0, size);

                 std::vector<unsigned char> rgb(size * size * 3);
                 for (int y = 0; y < size; ++y)
                     for (int x = 0; x < size; ++x)
                     {
                         auto* p = &rgb[static_cast<std::size_t>((y * size + x) * 3)];
                         p[0] = static_cast<unsigned char>(x * 8);
                         p[1] = static_cast<unsigned char>(y * 8);
                         p[2] = 160;
                     }
                 auto bytes = std::make_shared<WritableImage>(size, size);
                 bytes->getPixelWriter()->setPixels(0, 0, size, size, PixelFormat::getByteRgbInstance(), rgb, 0, size * 3);

                 std::vector<unsigned char> bgra(size * size * 4);
                 bytes->getPixelReader()->getPixels(0, 0, size, size, PixelFormat::getByteBgraInstance(), bgra, size * 4);
                 for (std::size_t i = 0; i < bgra.size(); i += 4)
                     for (std::size_t c = 0; c < 3; ++c)
                         bgra[i + c] = static_cast<unsigned char>(255 - bgra[i + c]);
                 auto inverted = std::make_shared<WritableImage>(size, size);
                 inverted->getPixelWriter()->setPixels(0, 0, size, size, PixelFormat::getByteBgraInstance(), bgra, 0, size * 4);

                 struct Memory
                 {
                     std::vector<std::uint32_t> pixels = std::vector<std::uint32_t>(160 * 90);
                 };
                 auto memory = std::make_shared<Memory>();
                 auto buffer = std::make_shared<PixelBuffer<std::uint32_t>>(160, 90, std::span(memory->pixels), PixelFormat::getIntArgbPreInstance());
                 auto live = std::make_shared<WritableImage>(buffer);
                 auto view = std::make_shared<ImageView>(live);
                 auto formats = button("describe the formats", [&context] {
                     for (const auto& [name, format] : {std::pair<const char*, const PixelFormat*>{"IntArgb", &PixelFormat::getIntArgbInstance()},
                                                        {"IntArgbPre", &PixelFormat::getIntArgbPreInstance()}, {"ByteBgra", &PixelFormat::getByteBgraInstance()},
                                                        {"ByteBgraPre", &PixelFormat::getByteBgraPreInstance()}, {"ByteRgb", &PixelFormat::getByteRgbInstance()}})
                         context.log(std::format("{}: premultiplied {}, writable {}", name, format->isPremultiplied(), format->isWritable()));
                 });
                 auto root = std::make_shared<layout::VBox>(12, row({shown(indexed, "BYTE_INDEXED"), shown(ints, "INT_ARGB"), shown(bytes, "BYTE_RGB"), shown(inverted, "read as BYTE_BGRA, inverted")}, 16),
                                                         group("a PixelBuffer changed every frame", {view}), formats);
                 samples::keep(*root, memory);
                 samples::keep(*root, buffer);
                 samples::whileShown(*root, std::make_shared<Waves>(buffer));
                 return root;
             })
