// SPDX-License-Identifier: MIT
#include "CnaRenderer.hpp"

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
                  vertexBuffers_(device.GetVertexBuffers()), indices_(device.getIndicesProperty())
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
        };
    }

    CnaRenderer::CnaRenderer(GraphicsDevice& device) : device_(device), effect_(device), layout_(vertexLayout())
    {
        effect_.setTextureEnabledProperty(true);
        effect_.setVertexColorEnabledProperty(true);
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

    void CnaRenderer::draw(const detail::DrawList& list)
    {
        std::erase_if(textures_, [](const auto& item) { return item.second.source.expired(); });
        if (list.batches.empty())
            return;
        const SavedState saved(device_);
        device_.setBlendStateProperty(BlendState::AlphaBlend);
        device_.setDepthStencilStateProperty(DepthStencilState::None);
        device_.setRasterizerStateProperty(RasterizerState::CullNone);

        // XNA puts pixel centers at whole coordinates, a draw list at halves.
        const auto& viewport = device_.getViewportProperty();
        effect_.setProjectionProperty(Matrix::CreateTranslation(-0.5f, -0.5f, 0.0f) *
                                      Matrix::CreateOrthographicOffCenter(0.0f, static_cast<float>(viewport.getWidthProperty()),
                                                                          static_cast<float>(viewport.getHeightProperty()), 0.0f, 0.0f, 1.0f));
        auto blend = detail::BlendMode::SRC_OVER;
        for (const auto& batch : list.batches)
        {
            if (std::exchange(blend, batch.mode.blend) != batch.mode.blend)
                device_.setBlendStateProperty(blendFor(batch.mode.blend, device_.getGraphicsProfileProperty()));
            Texture2D& texture = textureFor(batch.texture);
            effect_.setTextureProperty(&texture);
            effect_.getCurrentTechniqueProperty()->getPassesProperty()[0]->Apply();
            device_.getSamplerStatesProperty()(0, samplerFor(*batch.texture, batch.mode.smooth));
            device_.DrawUserIndexedPrimitives(PrimitiveType::TriangleList, static_cast<const void*>(list.vertices.data() + batch.firstVertex), 0,
                                              static_cast<int>(batch.vertexCount), list.indices.data() + batch.firstIndex, 0,
                                              static_cast<int>(batch.indexCount / 3), layout_);
        }
        effect_.setTextureProperty(nullptr);
    }
}
