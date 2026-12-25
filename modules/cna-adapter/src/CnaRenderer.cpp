// SPDX-License-Identifier: MIT
#include "CnaRenderer.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>
#include <vector>

#include "Microsoft/Xna/Framework/Graphics/BlendState.hpp"
#include "Microsoft/Xna/Framework/Graphics/DepthStencilState.hpp"
#include "Microsoft/Xna/Framework/Graphics/RasterizerState.hpp"
#include "Microsoft/Xna/Framework/Graphics/SamplerState.hpp"

namespace cnaui::cna
{
    using namespace Microsoft::Xna::Framework;
    using namespace Microsoft::Xna::Framework::Graphics;

    namespace
    {
        VertexDeclaration vertexLayout()
        {
            return VertexDeclaration(static_cast<int>(sizeof(detail::Vertex)),
                                     {VertexElement(offsetof(detail::Vertex, x), VertexElementFormat::Vector2, VertexElementUsage::Position, 0),
                                      VertexElement(offsetof(detail::Vertex, u), VertexElementFormat::Vector2, VertexElementUsage::TextureCoordinate, 0),
                                      VertexElement(offsetof(detail::Vertex, color), VertexElementFormat::Color, VertexElementUsage::Color, 0)});
        }

        VertexDeclaration spaceLayout()
        {
            return VertexDeclaration(static_cast<int>(sizeof(detail::Vertex3D)),
                                     {VertexElement(offsetof(detail::Vertex3D, x), VertexElementFormat::Vector3, VertexElementUsage::Position, 0),
                                      VertexElement(offsetof(detail::Vertex3D, u), VertexElementFormat::Vector2, VertexElementUsage::TextureCoordinate, 0),
                                      VertexElement(offsetof(detail::Vertex3D, color), VertexElementFormat::Color, VertexElementUsage::Color, 0)});
        }

        /// XNA multiplies a row vector from the left, so its matrix is the transpose of a draw list's.
        Matrix rowMajor(const detail::Matrix4& m)
        {
            const auto f = [&](std::size_t row, std::size_t column) { return static_cast<float>(m.m[row * 4 + column]); };
            return Matrix(f(0, 0), f(1, 0), f(2, 0), f(3, 0), f(0, 1), f(1, 1), f(2, 1), f(3, 1), f(0, 2), f(1, 2), f(2, 2), f(3, 2), f(0, 3), f(1, 3), f(2, 3), f(3, 3));
        }

        SamplerState samplerFor(const detail::TextureSource& source, bool smooth)
        {
            SamplerState state;
            const auto address = source.wrap() == detail::TextureWrap::Clamp    ? TextureAddressMode::Clamp
                                 : source.wrap() == detail::TextureWrap::Repeat ? TextureAddressMode::Wrap
                                                                               : TextureAddressMode::Mirror;
            state.setFilterProperty(smooth && source.smooth() ? TextureFilter::Linear : TextureFilter::Point);
            state.setAddressUProperty(address);
            state.setAddressVProperty(address);
            return state;
        }

        BlendState blendFor(detail::BlendMode mode, GraphicsProfile profile)
        {
            if (mode == detail::BlendMode::SRC_OVER)
                return BlendState::AlphaBlend;
            BlendState state;
            // What is behind counts as opaque.
            state.setColorSourceBlendProperty(mode == detail::BlendMode::MULTIPLY ? Blend::DestinationColor : Blend::One);
            state.setColorDestinationBlendProperty(mode == detail::BlendMode::ADD ? Blend::One : mode == detail::BlendMode::SCREEN ? Blend::InverseSourceColor : Blend::InverseSourceAlpha);
            state.setAlphaSourceBlendProperty(Blend::One);
            state.setAlphaDestinationBlendProperty(Blend::InverseSourceAlpha);
            // Reach blends alpha as it blends colour; the colours come out the same, only the alpha of a layer that
            // is not opaque differs: added alphas are not reduced by their product, and multiplying keeps the alpha
            // behind.
            if (profile == GraphicsProfile::Reach)
            {
                if (mode == detail::BlendMode::ADD)
                    state.setAlphaDestinationBlendProperty(Blend::One);
                if (mode == detail::BlendMode::MULTIPLY)
                    state.setAlphaSourceBlendProperty(Blend::DestinationAlpha);
            }
            return state;
        }

        /// Remembers the device state that draw() touches and restores it.
        class SavedState
        {
        public:
            explicit SavedState(GraphicsDevice& device)
                : device_(device), blend_(device.getBlendStateProperty()), depth_(device.getDepthStencilStateProperty()),
                  rasterizer_(device.getRasterizerStateProperty()), sampler_(device.getSamplerStatesProperty()[0]), blendFactor_(device.getBlendFactorProperty()),
                  sampleMask_(device.getMultiSampleMaskProperty()), stencil_(device.getReferenceStencilProperty()), texture_(device.getTexturesProperty()[0]),
                  vertexBuffers_(device.GetVertexBuffers()), indices_(device.getIndicesProperty()), scissor_(device.getScissorRectangleProperty()),
                  viewport_(device.getViewportProperty())
            {
            }
            ~SavedState()
            {
                device_.setBlendStateProperty(blend_);
                device_.setDepthStencilStateProperty(depth_);
                device_.setRasterizerStateProperty(rasterizer_);
                device_.getSamplerStatesProperty()(0, sampler_);
                device_.setBlendFactorProperty(blendFactor_);
                device_.setMultiSampleMaskProperty(sampleMask_);
                device_.setReferenceStencilProperty(stencil_);
                device_.getTexturesProperty()(0, texture_);
                device_.SetVertexBuffers(vertexBuffers_);
                device_.setIndicesProperty(indices_);
                device_.setViewportProperty(viewport_);
                device_.setScissorRectangleProperty(scissor_);
            }
            SavedState(const SavedState&) = delete;
            SavedState& operator=(const SavedState&) = delete;

        private:
            GraphicsDevice& device_;
            BlendState blend_;
            DepthStencilState depth_;
            RasterizerState rasterizer_;
            SamplerState sampler_;
            Color blendFactor_;
            int sampleMask_;
            int stencil_;
            Texture* texture_;
            std::vector<VertexBufferBinding> vertexBuffers_;
            const IndexBuffer* indices_;
            Rectangle scissor_;
            Viewport viewport_;
        };
    }

    CnaRenderer::CnaRenderer(GraphicsDevice& device) : device_(device), effect_(device), spaceEffect_(device), layout_(vertexLayout()), spaceLayout_(spaceLayout())
    {
        effect_.setTextureEnabledProperty(true);
        effect_.setVertexColorEnabledProperty(true);
        spaceEffect_.setVertexColorEnabledProperty(true);
        spaceEffect_.setAlphaFunctionProperty(CompareFunction::Greater);
        spaceEffect_.setReferenceAlphaProperty(0);
    }

    CnaRenderer::~CnaRenderer() = default;

    Texture2D& CnaRenderer::textureFor(const detail::TexturePtr& source)
    {
        Uploaded& entry = textures_[source.get()];
        if (entry.source.lock() != source) // new, or another source at a reused address
            entry = {source, std::make_unique<Texture2D>(device_, source->width(), source->height()), 0};
        if (entry.revision != source->revision())
        {
            const auto& pixels = source->pixels();
            entry.texture->SetData(reinterpret_cast<const std::uint8_t*>(pixels.data()), static_cast<int>(pixels.size() * sizeof(detail::Pixel)));
            entry.revision = source->revision();
        }
        return *entry.texture;
    }

    namespace
    {
        /// Whether the bound target keeps what it holds while another one is bound: the back buffer, which CNA leaves
        /// as it was, and a render target that preserves its contents. A target that discards them loses the game's
        /// picture when it is bound again.
        bool keepsContent(const std::vector<RenderTargetBinding>& bound)
        {
            if (bound.empty())
                return true;
            if (bound.size() != 1)
                return false;
            const auto* target = dynamic_cast<const RenderTarget2D*>(bound[0].getRenderTargetProperty());
            return target != nullptr && target->getRenderTargetUsageProperty() == RenderTargetUsage::PreserveContents;
        }

        /// Added light (the highlight and self-illumination passes of a shape) on the picture of a view: the colour
        /// grows, the coverage of the shape stays, so the picture goes over the game as the shape does.
        BlendState addedLight()
        {
            BlendState state;
            state.setColorSourceBlendProperty(Blend::One);
            state.setColorDestinationBlendProperty(Blend::One);
            state.setAlphaSourceBlendProperty(Blend::Zero);
            state.setAlphaDestinationBlendProperty(Blend::One);
            return state;
        }
    }

    void CnaRenderer::drawBatch(const detail::DrawList& list, const detail::DrawBatch& batch, bool space)
    {
        Texture2D& texture = textureFor(batch.texture);
        if (space)
        {
            spaceEffect_.setTextureProperty(&texture);
            spaceEffect_.getCurrentTechniqueProperty()->getPassesProperty()[0]->Apply();
        }
        else
        {
            effect_.setTextureProperty(&texture);
            effect_.getCurrentTechniqueProperty()->getPassesProperty()[0]->Apply();
        }
        device_.getSamplerStatesProperty()(0, samplerFor(*batch.texture, batch.mode.smooth));
        if (space)
            device_.DrawUserIndexedPrimitives(batch.mode.lines ? PrimitiveType::LineList : PrimitiveType::TriangleList,
                                              static_cast<const void*>(list.vertices3D.data() + batch.firstVertex), 0, static_cast<int>(batch.vertexCount),
                                              list.indices.data() + batch.firstIndex, 0, static_cast<int>(batch.indexCount / (batch.mode.lines ? 2 : 3)), spaceLayout_);
        else
            device_.DrawUserIndexedPrimitives(PrimitiveType::TriangleList, static_cast<const void*>(list.vertices.data() + batch.firstVertex), 0,
                                              static_cast<int>(batch.vertexCount), list.indices.data() + batch.firstIndex, 0, static_cast<int>(batch.indexCount / 3),
                                              layout_);
    }

    void CnaRenderer::drawViewApart(const detail::DrawList& list, std::size_t first, std::size_t end, const std::vector<RenderTargetBinding>& bound,
                                    const Viewport& viewport, detail::BlendMode& blend)
    {
        const auto& v = list.views[static_cast<std::size_t>(list.batches[first].mode.view)];
        const int width = viewport.getWidthProperty(), height = viewport.getHeightProperty();
        const int left = std::clamp(static_cast<int>(std::floor(v.scissor.getMinX())), 0, width);
        const int top = std::clamp(static_cast<int>(std::floor(v.scissor.getMinY())), 0, height);
        const int right = std::clamp(static_cast<int>(std::ceil(v.scissor.getMaxX())), left, width);
        const int bottom = std::clamp(static_cast<int>(std::ceil(v.scissor.getMaxY())), top, height);
        if (right <= left || bottom <= top)
            return;
        const int w = right - left, h = bottom - top;
        if (!viewTarget_ || viewTarget_->getWidthProperty() < w || viewTarget_->getHeightProperty() < h)
        {
            const int targetWidth = std::max(w, viewTarget_ ? viewTarget_->getWidthProperty() : 0);
            const int targetHeight = std::max(h, viewTarget_ ? viewTarget_->getHeightProperty() : 0);
            viewTarget_.reset();
            viewTarget_ = std::make_unique<RenderTarget2D>(device_, targetWidth, targetHeight, false, SurfaceFormat::Color, DepthFormat::Depth24, 0,
                                                           RenderTargetUsage::PreserveContents);
        }
        {
            // Whatever happens, the game gets its target and viewport back.
            struct Rebind
            {
                GraphicsDevice& device;
                const std::vector<RenderTargetBinding>& bound;
                const Viewport& viewport;
                ~Rebind()
                {
                    if (bound.empty())
                        device.SetRenderTarget(nullptr);
                    else
                        device.SetRenderTargets(bound);
                    device.setViewportProperty(viewport);
                }
            } const rebind{device_, bound, viewport};
            device_.SetRenderTarget(viewTarget_.get());
            device_.setViewportProperty(Viewport(0, 0, w, h));
            device_.Clear(ClearOptions::Target | ClearOptions::DepthBuffer, Color::Transparent, 1.0f, 0);
            device_.setRasterizerStateProperty(RasterizerState::CullNone);
            spaceEffect_.setProjectionProperty(rowMajor(v.toDevice) * Matrix::CreateTranslation(-static_cast<float>(left) - 0.5f, -static_cast<float>(top) - 0.5f, 0.0f) *
                                               Matrix::CreateOrthographicOffCenter(0.0f, static_cast<float>(w), static_cast<float>(h), 0.0f, 0.0f, -1.0f));
            for (std::size_t i = first; i < end; ++i)
            {
                const auto& batch = list.batches[i];
                if (std::exchange(blend, batch.mode.blend) != batch.mode.blend)
                    device_.setBlendStateProperty(batch.mode.blend == detail::BlendMode::ADD ? addedLight() : blendFor(batch.mode.blend, device_.getGraphicsProfileProperty()));
                device_.setDepthStencilStateProperty(batch.mode.depthTest ? DepthStencilState::Default : DepthStencilState::None);
                drawBatch(list, batch, true);
            }
        }
        // The picture, of premultiplied colours, over the target of the game.
        device_.setBlendStateProperty(BlendState::AlphaBlend);
        blend = detail::BlendMode::SRC_OVER;
        device_.setDepthStencilStateProperty(DepthStencilState::None);
        device_.setRasterizerStateProperty(RasterizerState::CullNone);
        effect_.setTextureProperty(viewTarget_.get());
        effect_.getCurrentTechniqueProperty()->getPassesProperty()[0]->Apply();
        device_.getSamplerStatesProperty()(0, SamplerState::PointClamp);
        const float u = static_cast<float>(w) / static_cast<float>(viewTarget_->getWidthProperty());
        const float t = static_cast<float>(h) / static_cast<float>(viewTarget_->getHeightProperty());
        const auto l = static_cast<float>(left), r = static_cast<float>(right), tp = static_cast<float>(top), b = static_cast<float>(bottom);
        const detail::Vertex quad[] = {{l, tp, 0, 0, 0xffffffffU}, {r, tp, u, 0, 0xffffffffU}, {r, b, u, t, 0xffffffffU}, {l, b, 0, t, 0xffffffffU}};
        const std::uint16_t corners[] = {0, 1, 2, 0, 2, 3};
        device_.DrawUserIndexedPrimitives(PrimitiveType::TriangleList, static_cast<const void*>(quad), 0, 4, corners, 0, 2, layout_);
        effect_.setTextureProperty(nullptr);
    }

    void CnaRenderer::draw(const detail::DrawList& list)
    {
        std::erase_if(textures_, [](const auto& item) { return item.second.source.expired(); });
        if (list.batches.empty())
            return;
        const SavedState saved(device_);
        device_.setBlendStateProperty(BlendState::AlphaBlend);
        device_.setDepthStencilStateProperty(DepthStencilState::None);
        device_.setRasterizerStateProperty(RasterizerState::CullNone);

        // XNA puts pixel centers at whole coordinates, a draw list at halves. Depth 0 .. 1 stays as it is.
        const Viewport viewport = device_.getViewportProperty();
        const Matrix toTarget = Matrix::CreateTranslation(-0.5f, -0.5f, 0.0f) *
                                Matrix::CreateOrthographicOffCenter(0.0f, static_cast<float>(viewport.getWidthProperty()), static_cast<float>(viewport.getHeightProperty()), 0.0f,
                                                                    0.0f, -1.0f);
        effect_.setProjectionProperty(toTarget);
        // Views go into a target of their own where the game's target keeps its picture meanwhile (decision 19).
        const auto bound = device_.GetRenderTargets();
        const bool apart = keepsContent(bound);
        RasterizerState scissored;
        scissored.setCullModeProperty(CullMode::None);
        scissored.setScissorTestEnableProperty(true);
        auto blend = detail::BlendMode::SRC_OVER;
        int view = -1;
        bool inSpace = false;
        for (std::size_t i = 0; i < list.batches.size();)
        {
            const auto& batch = list.batches[i];
            const bool space = batch.mode.view >= 0 && static_cast<std::size_t>(batch.mode.view) < list.views.size();
            if (space && apart)
            {
                std::size_t end = i + 1;
                while (end < list.batches.size() && list.batches[end].mode.view == batch.mode.view)
                    ++end;
                drawViewApart(list, i, end, bound, viewport, blend);
                i = end;
                continue;
            }
            if (std::exchange(blend, batch.mode.blend) != batch.mode.blend)
                device_.setBlendStateProperty(blendFor(batch.mode.blend, device_.getGraphicsProfileProperty()));
            if (space && batch.mode.view != view)
            {
                const auto& v = list.views[static_cast<std::size_t>(batch.mode.view)];
                device_.Clear(ClearOptions::DepthBuffer, Color::Transparent, 1.0f, 0); // the depth buffer of each view starts empty
                view = batch.mode.view;
                spaceEffect_.setProjectionProperty(rowMajor(v.toDevice) * toTarget);
                const auto left = static_cast<int>(std::floor(v.scissor.getMinX())), top = static_cast<int>(std::floor(v.scissor.getMinY()));
                device_.setRasterizerStateProperty(scissored);
                device_.setScissorRectangleProperty(Rectangle(left, top, std::max(0, static_cast<int>(std::ceil(v.scissor.getMaxX())) - left),
                                                              std::max(0, static_cast<int>(std::ceil(v.scissor.getMaxY())) - top)));
            }
            else if (!space && inSpace)
            {
                view = -1;
                device_.setRasterizerStateProperty(RasterizerState::CullNone);
            }
            inSpace = space;
            device_.setDepthStencilStateProperty(space && batch.mode.depthTest ? DepthStencilState::Default : DepthStencilState::None);
            drawBatch(list, batch, space);
            ++i;
        }
        effect_.setTextureProperty(nullptr);
        spaceEffect_.setTextureProperty(nullptr);
    }
}
