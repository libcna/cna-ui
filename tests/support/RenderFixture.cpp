// SPDX-License-Identifier: MIT
#include "RenderFixture.hpp"

#include <cstdlib>
#include <fstream>
#include <string_view>
#include <utility>

namespace
{
    /// These tests must not touch the desktop or the loudspeakers of whoever runs them. Unless a real renderer is
    /// asked for with CNA_GRAPHICS_RENDERER, as under `xvfb-run -a env CNA_GRAPHICS_RENDERER=OPENGLES3
    /// SDL_VIDEODRIVER=x11`, everything goes to memory: this runs before main(), whatever the environment says.
    const struct QuietEnvironment
    {
        QuietEnvironment()
        {
            const char* renderer = std::getenv("CNA_GRAPHICS_RENDERER");
            if (renderer != nullptr && *renderer != 0 && std::string_view(renderer) != "SOFTWARE")
                return;
            for (const auto& [name, value] : {std::pair{"CNA_GRAPHICS_RENDERER", "SOFTWARE"}, std::pair{"SDL_VIDEODRIVER", "dummy"}, std::pair{"SDL_VIDEO_DRIVER", "dummy"},
                                              std::pair{"SDL_AUDIODRIVER", "dummy"}, std::pair{"SDL_AUDIO_DRIVER", "dummy"}})
                ::setenv(name, value, 1);
        }
    } quietEnvironment;
}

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

    GraphicsDevice& RenderTest::device(bool reach)
    {
        const auto make = [](GraphicsProfile profile) {
            PresentationParameters parameters;
            parameters.setBackBufferWidthProperty(320);
            parameters.setBackBufferHeightProperty(240);
            return std::make_unique<GraphicsDevice>(GraphicsAdapter::getDefaultAdapterProperty(), profile, parameters);
        };
        if (reach)
        {
            static const auto instance = make(GraphicsProfile::Reach);
            return *instance;
        }
        static const auto instance = make(GraphicsProfile::HiDef);
        return *instance;
    }

    cna::CnaRenderer& RenderTest::renderer(bool reach)
    {
        (void)device(reach); // must outlive the renderer
        if (reach)
        {
            static cna::CnaRenderer instance(device(true));
            return instance;
        }
        static cna::CnaRenderer instance(device());
        return instance;
    }

    Picture RenderTest::render(const detail::DrawList& list, int width, int height, const Color& background, bool reach, bool depth)
    {
        GraphicsDevice& device = RenderTest::device(reach);
        // A target that keeps its content, as the back buffer of a game does: the renderer draws 3D views into a target of
        // its own then (decision 19).
        RenderTarget2D target(device, width, height, false, SurfaceFormat::Color, depth ? DepthFormat::Depth24 : DepthFormat::None, 0, RenderTargetUsage::PreserveContents);
        device.SetRenderTarget(&target);
        device.Clear(background);
        renderer(reach).draw(list);
        device.SetRenderTarget(nullptr);
        Picture picture{width, height, std::vector<Color>(static_cast<std::size_t>(width * height))};
        target.GetData(picture.pixels.data(), width * height);
        return picture;
    }

    Picture RenderTest::paint(int width, int height, const std::function<void(detail::Painter&)>& paint, double scale, bool reach, bool depth, bool lit)
    {
        detail::RenderCache::instance().beginFrame();
        detail::DrawList list;
        list.litMeshes = lit && renderer(reach).lightsMeshes();
        detail::Painter painter(list, geometry::Bounds(0, 0, width, height), scale);
        paint(painter);
        return render(list, width, height, Color::Black, reach, depth);
    }
}
