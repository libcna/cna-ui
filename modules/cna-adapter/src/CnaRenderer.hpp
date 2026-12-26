// SPDX-License-Identifier: MIT
#pragma once

#include <memory>
#include <optional>
#include <unordered_map>
#include <vector>

#include "CNAUI/detail/render/DrawList.hpp"
#include "CnaPicture.hpp"
#include "Microsoft/Xna/Framework/Graphics/AlphaTestEffect.hpp"
#include "Microsoft/Xna/Framework/Graphics/BasicEffect.hpp"
#include "Microsoft/Xna/Framework/Graphics/DynamicVertexBuffer.hpp"
#include "Microsoft/Xna/Framework/Graphics/GraphicsDevice.hpp"
#include "Microsoft/Xna/Framework/Graphics/IndexBuffer.hpp"
#include "Microsoft/Xna/Framework/Graphics/RenderTarget2D.hpp"
#include "Microsoft/Xna/Framework/Graphics/RenderTargetBinding.hpp"
#include "Microsoft/Xna/Framework/Graphics/ShaderEffect.hpp"
#include "Microsoft/Xna/Framework/Graphics/Texture2D.hpp"
#include "Microsoft/Xna/Framework/Graphics/VertexBuffer.hpp"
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
        /// Whether this renderer lights shapes in space itself, per pixel (decision 19): the device executes GLSL and
        /// CNAUI's shader compiled for it. Asked once; give the answer to DrawList::litMeshes.
        [[nodiscard]] bool lightsMeshes();
        [[nodiscard]] std::size_t meshCount() const { return meshes_.size(); }

    private:
        struct Uploaded
        {
            std::weak_ptr<const detail::TextureSource> source;
            std::unique_ptr<Microsoft::Xna::Framework::Graphics::Texture2D> texture;
            std::uint64_t revision = 0;
        };
        Microsoft::Xna::Framework::Graphics::Texture2D& textureFor(const detail::TexturePtr& source);
        /// What a CnaView has drawn, in a target with a depth and a stencil buffer of its own.
        struct Drawn
        {
            std::weak_ptr<CnaPicture> source;
            std::unique_ptr<Microsoft::Xna::Framework::Graphics::RenderTarget2D> target;
            std::uint64_t revision = 0;
            int samples = 0;
        };
        /// Lets the views of a list draw what they have not drawn yet, before anything of the list is drawn.
        void preparePictures(const detail::DrawList& list, const std::vector<Microsoft::Xna::Framework::Graphics::RenderTargetBinding>& bound,
                             const Microsoft::Xna::Framework::Graphics::Viewport& viewport);
        struct UploadedMesh
        {
            std::weak_ptr<const detail::MeshGeometry> source;
            std::uint64_t revision = 0;
            std::unique_ptr<Microsoft::Xna::Framework::Graphics::VertexBuffer> vertices;
            std::unique_ptr<Microsoft::Xna::Framework::Graphics::IndexBuffer> indices;
            int vertexCount = 0, triangleCount = 0;
        };
        /// The mesh in buffers of the device, uploaded when it is new or has another revision.
        UploadedMesh& meshFor(const std::shared_ptr<const detail::MeshGeometry>& mesh);
        /// Sets on the device what a mesh draw needs, but what the last one left set.
        void prepareMesh(const detail::DrawList& list, const detail::MeshDraw& draw, const Microsoft::Xna::Framework::Matrix& toClip, bool scissored, bool instanced);
        /// The lights, eye, material and culling of a mesh draw, where they differ from the last one's.
        void prepareShared(const detail::MeshDraw& draw, bool fresh, bool scissored);
        /// Whether two mesh batches can be instances of one draw: one mesh, material, light, culling and depth test.
        [[nodiscard]] static bool drawsTogether(const detail::DrawList& list, const detail::DrawBatch& a, const detail::DrawBatch& b);
        /// Draws mesh batches that draw together as instances of one draw.
        void drawMeshes(const detail::DrawList& list, const std::vector<std::size_t>& batches, const Microsoft::Xna::Framework::Matrix& toClip);
        /// Draws a MeshDraw with CNAUI's shader; @p toClip takes the coordinates of its view to the clip space of the target.
        void drawMesh(const detail::DrawList& list, const detail::DrawBatch& batch, const Microsoft::Xna::Framework::Matrix& toClip, bool scissored);
        /// Draws one batch with the effect for its kind, its texture and its sampler.
        void drawBatch(const detail::DrawList& list, const detail::DrawBatch& batch, bool space);
        /// Draws the batches [first, end) of one view into viewTarget_ and its picture over the bound target.
        void drawViewApart(const detail::DrawList& list, std::size_t first, std::size_t end,
                           const std::vector<Microsoft::Xna::Framework::Graphics::RenderTargetBinding>& bound,
                           const Microsoft::Xna::Framework::Graphics::Viewport& viewport, detail::BlendMode& blend);

        Microsoft::Xna::Framework::Graphics::GraphicsDevice& device_;
        Microsoft::Xna::Framework::Graphics::BasicEffect effect_;
        /// For triangles in space: what is transparent neither shows nor hides what is behind, as in JavaFX.
        Microsoft::Xna::Framework::Graphics::AlphaTestEffect spaceEffect_;
        Microsoft::Xna::Framework::Graphics::VertexDeclaration layout_;
        Microsoft::Xna::Framework::Graphics::VertexDeclaration spaceLayout_; ///< of the triangles in space
        std::unordered_map<const detail::TextureSource*, Uploaded> textures_;
        std::unordered_map<const detail::DevicePicture*, Drawn> pictures_;
        /// The picture of a 3D view, with a depth buffer of its own (decision 19); grows as views need it.
        std::unique_ptr<Microsoft::Xna::Framework::Graphics::RenderTarget2D> viewTarget_;
        /// The same for views with SceneAntialiasing.BALANCED, with four samples a pixel where the device has them.
        std::unique_ptr<Microsoft::Xna::Framework::Graphics::RenderTarget2D> smoothViewTarget_;
        std::unordered_map<const detail::MeshGeometry*, UploadedMesh> meshes_;
        std::unique_ptr<Microsoft::Xna::Framework::Graphics::ShaderEffect> meshEffect_;
        std::optional<bool> lightsMeshes_;
        std::unique_ptr<Microsoft::Xna::Framework::Graphics::Texture2D> white_; ///< for the samplers of maps a mesh has not
        /// What the last mesh draw left set on the device, while nothing else is drawn in between.
        struct MeshRun
        {
            const detail::DrawList* list = nullptr;
            Microsoft::Xna::Framework::Matrix toClip;
            const detail::MeshDraw* previous = nullptr;
            float opacity = -1;
            bool instanced = false;
        } meshRun_;
        /// What each instance of an instanced mesh draw gets: its transforms, column by column, and its opacity.
        struct Instance
        {
            float world[16], scene[16], more[4];
        };
        std::vector<Instance> instances_;
        std::unique_ptr<Microsoft::Xna::Framework::Graphics::DynamicVertexBuffer> instanceBuffer_;
    };
}
