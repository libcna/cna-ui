// SPDX-License-Identifier: MIT
#pragma once

#include <memory>
#include <unordered_map>

#include "CNAUI/detail/render/DrawList.hpp"
#include "Microsoft/Xna/Framework/Graphics/AlphaTestEffect.hpp"
#include "Microsoft/Xna/Framework/Graphics/BasicEffect.hpp"
#include "Microsoft/Xna/Framework/Graphics/GraphicsDevice.hpp"
#include "Microsoft/Xna/Framework/Graphics/Texture2D.hpp"
#include "Microsoft/Xna/Framework/Graphics/VertexDeclaration.hpp"

namespace cnaui::cna
{
    /// Submits draw lists to a CNA GraphicsDevice through its public API.
    ///
    /// Everything it changes on the device is put back afterwards, so a game's own drawing is not
    /// affected by the user interface drawn between two of its calls.
    class CnaRenderer
    {
    public:
        explicit CnaRenderer(Microsoft::Xna::Framework::Graphics::GraphicsDevice& device);
        ~CnaRenderer();
        CnaRenderer(const CnaRenderer&) = delete;
        CnaRenderer& operator=(const CnaRenderer&) = delete;

        /// Draws into the current viewport; one draw list unit is one pixel of it.
        void draw(const detail::DrawList& list);
        [[nodiscard]] std::size_t textureCount() const { return textures_.size(); }

    private:
        struct Uploaded
        {
            std::weak_ptr<const detail::TextureSource> source;
            std::unique_ptr<Microsoft::Xna::Framework::Graphics::Texture2D> texture;
            std::uint64_t revision = 0;
        };
        Microsoft::Xna::Framework::Graphics::Texture2D& textureFor(const detail::TexturePtr& source);

        Microsoft::Xna::Framework::Graphics::GraphicsDevice& device_;
        Microsoft::Xna::Framework::Graphics::BasicEffect effect_;
        /// For triangles in space: what is transparent neither shows nor hides what is behind, as in JavaFX.
        Microsoft::Xna::Framework::Graphics::AlphaTestEffect spaceEffect_;
        Microsoft::Xna::Framework::Graphics::VertexDeclaration layout_;
        Microsoft::Xna::Framework::Graphics::VertexDeclaration spaceLayout_; ///< of the triangles in space
        std::unordered_map<const detail::TextureSource*, Uploaded> textures_;
    };
}
