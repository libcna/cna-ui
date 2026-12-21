// SPDX-License-Identifier: MIT
#include "RenderFixture.hpp"

#include <fstream>

namespace cnaui::test
{
    using namespace Microsoft::Xna::Framework;
    using namespace Microsoft::Xna::Framework::Graphics;

    void Picture::save(const std::string& path) const
    {
        std::ofstream file(path, std::ios::binary);
        file << "P6\n" << width << ' ' << height << "\n255\n";
        for (const auto& p : pixels)
            file << static_cast<char>(p.getRProperty()) << static_cast<char>(p.getGProperty()) << static_cast<char>(p.getBProperty());
    }

    GraphicsDevice& RenderTest::device()
    {
        static const auto instance = [] {
            PresentationParameters parameters;
            parameters.setBackBufferWidthProperty(320);
            parameters.setBackBufferHeightProperty(240);
            return std::make_unique<GraphicsDevice>(GraphicsAdapter::getDefaultAdapterProperty(), GraphicsProfile::HiDef, parameters);
        }();
        return *instance;
    }

    cna::CnaRenderer& RenderTest::renderer()
    {
        (void)device(); // must outlive the renderer
        static cna::CnaRenderer instance(device());
        return instance;
    }

    Picture RenderTest::render(const detail::DrawList& list, int width, int height, const Color& background)
    {
        RenderTarget2D target(device(), width, height);
        device().SetRenderTarget(&target);
        device().Clear(background);
        renderer().draw(list);
        device().SetRenderTarget(nullptr);
        Picture picture{width, height, std::vector<Color>(static_cast<std::size_t>(width * height))};
        target.GetData(picture.pixels.data(), width * height);
        return picture;
    }

    Picture RenderTest::paint(int width, int height, const std::function<void(detail::Painter&)>& paint, double scale)
    {
        detail::RenderCache::instance().beginFrame();
        detail::DrawList list;
        detail::Painter painter(list, geometry::Bounds(0, 0, width, height), scale);
        paint(painter);
        return render(list, width, height);
    }
}
