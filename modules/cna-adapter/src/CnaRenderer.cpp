// SPDX-License-Identifier: MIT
#include "CnaRenderer.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <utility>
#include <cstdint>
#include <string>
#include <vector>

#include "MeshShader.hpp"
#include "Microsoft/Xna/Framework/Graphics/DynamicVertexBuffer.hpp"
#include "Microsoft/Xna/Framework/Graphics/SetDataOptions.hpp"
#include "Microsoft/Xna/Framework/Graphics/BlendState.hpp"
#include "Microsoft/Xna/Framework/Graphics/DepthStencilState.hpp"
#include "Microsoft/Xna/Framework/Graphics/RasterizerState.hpp"
#include "Microsoft/Xna/Framework/Graphics/SamplerState.hpp"
#include "Microsoft/Xna/Framework/Graphics/VertexPositionNormalTexture.hpp"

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
                  rasterizer_(device.getRasterizerStateProperty()),
                  samplers_{device.getSamplerStatesProperty()[0], device.getSamplerStatesProperty()[1], device.getSamplerStatesProperty()[2],
                            device.getSamplerStatesProperty()[3]},
                  blendFactor_(device.getBlendFactorProperty()),
                  sampleMask_(device.getMultiSampleMaskProperty()), stencil_(device.getReferenceStencilProperty()),
                  textures_{device.getTexturesProperty()[0], device.getTexturesProperty()[1], device.getTexturesProperty()[2], device.getTexturesProperty()[3]},
                  vertexBuffers_(device.GetVertexBuffers()), indices_(device.getIndicesProperty()), scissor_(device.getScissorRectangleProperty()),
                  viewport_(device.getViewportProperty())
            {
            }
            ~SavedState()
            {
                device_.setBlendStateProperty(blend_);
                device_.setDepthStencilStateProperty(depth_);
                device_.setRasterizerStateProperty(rasterizer_);
                for (int unit = 0; unit < 4; ++unit)
                    device_.getSamplerStatesProperty()(unit, samplers_[static_cast<std::size_t>(unit)]);
                device_.setBlendFactorProperty(blendFactor_);
                device_.setMultiSampleMaskProperty(sampleMask_);
                device_.setReferenceStencilProperty(stencil_);
                for (int unit = 0; unit < 4; ++unit)
                    device_.getTexturesProperty()(unit, textures_[static_cast<std::size_t>(unit)]);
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
            std::array<SamplerState, 4> samplers_; ///< the maps of a mesh take the first four
            Color blendFactor_;
            int sampleMask_;
            int stencil_;
            std::array<Texture*, 4> textures_;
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

    CnaRenderer::~CnaRenderer()
    {
        // The device may go next, and the views outlive it: what they keep on it has to go now.
        for (auto& [address, drawn] : pictures_)
            if (const auto picture = drawn.source.lock())
                picture->release();
    }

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

    void CnaRenderer::preparePictures(const detail::DrawList& list, const std::vector<RenderTargetBinding>& bound, const Viewport& viewport)
    {
        // Whatever a view does, the target and the viewport of the game come back.
        struct Rebind
        {
            GraphicsDevice& device;
            const std::vector<RenderTargetBinding>& bound;
            const Viewport& viewport;
            bool needed = false;
            ~Rebind()
            {
                if (!needed)
                    return;
                if (bound.empty())
                    device.SetRenderTarget(nullptr);
                else
                    device.SetRenderTargets(bound);
                device.setViewportProperty(viewport);
            }
        } rebind{device_, bound, viewport};
        for (const auto& entry : list.pictures)
        {
            const auto picture = std::dynamic_pointer_cast<CnaPicture>(entry);
            if (!picture || picture->width <= 0 || picture->height <= 0)
                continue;
            Drawn& drawn = pictures_[picture.get()];
            if (drawn.source.lock() != picture)
                drawn = {picture, nullptr, 0, 0};
            if (!drawn.target || drawn.target->getWidthProperty() != picture->width || drawn.target->getHeightProperty() != picture->height ||
                drawn.samples != picture->samples)
            {
                drawn.target.reset();
                drawn.target = std::make_unique<RenderTarget2D>(device_, picture->width, picture->height, false, SurfaceFormat::Color, DepthFormat::Depth24Stencil8,
                                                                picture->samples, RenderTargetUsage::DiscardContents);
                drawn.samples = picture->samples;
                drawn.revision = 0;
            }
            if (drawn.revision == picture->revision && !drawn.target->getIsContentLostProperty())
                continue;
            drawn.revision = picture->revision; // before it draws: it may ask for the next picture meanwhile
            rebind.needed = true;
            device_.SetRenderTarget(drawn.target.get());
            device_.setViewportProperty(Viewport(0, 0, picture->width, picture->height));
            picture->draw(device_);
        }
    }

    bool CnaRenderer::lightsMeshes()
    {
        if (lightsMeshes_)
            return *lightsMeshes_;
        lightsMeshes_ = false;
        const auto dialect = device_.GetShaderDialectEXT();
        // GLSL is CNAUI's first dialect; Reach would need meshes of 65535 corners at most.
        if (!device_.ExecutesShaderEffectSourceEXT() || (dialect != CNA::ShaderDialectEXT::GlslEs && dialect != CNA::ShaderDialectEXT::GlslDesktop) ||
            device_.getGraphicsProfileProperty() != GraphicsProfile::HiDef)
            return false;
        try
        {
            const bool es = dialect == CNA::ShaderDialectEXT::GlslEs;
            auto effect = std::make_unique<ShaderEffect>(device_, meshVertexShader(es), meshFragmentShader(es));
            if (!effect->IsEffectValid())
                return false;
            meshEffect_ = std::move(effect);
            white_ = std::make_unique<Texture2D>(device_, 1, 1);
            const std::uint32_t white = 0xffffffffU;
            white_->SetData(reinterpret_cast<const std::uint8_t*>(&white), 4);
            lightsMeshes_ = true;
        }
        catch (const std::exception&)
        {
            meshEffect_.reset();
        }
        return *lightsMeshes_;
    }

    CnaRenderer::UploadedMesh& CnaRenderer::meshFor(const std::shared_ptr<const detail::MeshGeometry>& mesh)
    {
        UploadedMesh& entry = meshes_[mesh.get()];
        if (entry.source.lock() != mesh || entry.revision != mesh->revision || !entry.vertices)
        {
            static_assert(sizeof(detail::MeshVertex) == 8 * sizeof(float), "a corner is a position, a normal and texture coordinates");
            entry = {};
            entry.source = mesh;
            entry.revision = mesh->revision;
            // The geometry has three corners of its own per triangle; equal corners are shared here, so that the device
            // transforms each once (a sphere of 64 divisions: 2145 corners instead of 12288).
            struct Hash
            {
                std::size_t operator()(const std::array<std::uint32_t, 8>& key) const
                {
                    std::size_t h = 1469598103934665603ULL;
                    for (const std::uint32_t k : key)
                        h = (h ^ k) * 1099511628211ULL;
                    return h;
                }
            };
            std::unordered_map<std::array<std::uint32_t, 8>, std::uint32_t, Hash> seen;
            seen.reserve(mesh->triangles.size());
            std::vector<detail::MeshVertex> corners;
            std::vector<std::uint32_t> indices;
            indices.reserve(mesh->triangles.size());
            for (const std::uint32_t t : mesh->triangles)
            {
                const detail::MeshVertex& v = mesh->vertices[t];
                const std::array<std::uint32_t, 8> key{std::bit_cast<std::uint32_t>(v.x),  std::bit_cast<std::uint32_t>(v.y), std::bit_cast<std::uint32_t>(v.z),
                                                       std::bit_cast<std::uint32_t>(v.nx), std::bit_cast<std::uint32_t>(v.ny), std::bit_cast<std::uint32_t>(v.nz),
                                                       std::bit_cast<std::uint32_t>(v.u),  std::bit_cast<std::uint32_t>(v.v)};
                const auto [at, added] = seen.try_emplace(key, static_cast<std::uint32_t>(corners.size()));
                if (added)
                    corners.push_back(v);
                indices.push_back(at->second);
            }
            entry.vertexCount = static_cast<int>(corners.size());
            entry.triangleCount = static_cast<int>(indices.size() / 3);
            entry.vertices = std::make_unique<VertexBuffer>(device_, VertexPositionNormalTexture::getVertexDeclarationStatic(), entry.vertexCount, BufferUsage::WriteOnly);
            entry.vertices->SetData(corners.data(), entry.vertexCount);
            entry.indices = std::make_unique<IndexBuffer>(device_, IndexElementSize::ThirtyTwoBits, static_cast<int>(indices.size()), BufferUsage::WriteOnly);
            entry.indices->SetData(indices.data(), static_cast<int>(indices.size()));
        }
        return entry;
    }

    namespace
    {
        bool sameLamps(const detail::MeshDraw& a, const detail::MeshDraw& b)
        {
            if (a.eye != b.eye || a.ambient != b.ambient || a.lamps.size() != b.lamps.size())
                return false;
            for (std::size_t i = 0; i < a.lamps.size(); ++i)
            {
                const detail::MeshLamp &x = a.lamps[i], &y = b.lamps[i];
                if (x.kind != y.kind || x.color != y.color || x.position != y.position || x.direction != y.direction || x.constant != y.constant ||
                    x.linear != y.linear || x.quadratic != y.quadratic || x.range != y.range || x.cosInner != y.cosInner || x.cosOuter != y.cosOuter ||
                    x.falloff != y.falloff)
                    return false;
            }
            return true;
        }

        bool sameMaterial(const detail::MeshDraw& a, const detail::MeshDraw& b)
        {
            return a.diffuse == b.diffuse && a.specular == b.specular && a.power == b.power && a.diffuseMap == b.diffuseMap && a.specularMap == b.specularMap &&
                   a.glowMap == b.glowMap && a.bumpMap == b.bumpMap;
        }
    }

    void CnaRenderer::prepareMesh(const detail::DrawList& list, const detail::MeshDraw& draw, const Matrix& toClip, bool scissored, bool instanced)
    {
        ShaderEffect& effect = *meshEffect_;
        // Shapes after one another mostly share their lights, eye and material: what the previous one set stays, as long as
        // nothing else has been drawn in between (meshRun_ is reset then).
        const bool fresh = meshRun_.list != &list || meshRun_.toClip != toClip;
        if (fresh)
        {
            meshRun_ = {};
            meshRun_.list = &list;
            meshRun_.toClip = toClip;
            effect.setViewProperty(Matrix::getIdentityProperty());
            effect.setProjectionProperty(toClip);
        }
        if (!instanced)
            effect.setWorldProperty(rowMajor(draw.toView));
        if (fresh)
        {
            effect.getCurrentTechniqueProperty()->getPassesProperty()[0]->Apply();
            const char* samplers[] = {"diffuseMap", "specularMap", "glowMap", "bumpMap"};
            for (int unit = 0; unit < 4; ++unit)
                effect.SetUniformInt(samplers[unit], unit);
        }
        if (fresh || meshRun_.instanced != instanced)
            effect.SetUniformInt("instanced", instanced ? 1 : 0);
        meshRun_.instanced = instanced;
        if (instanced)
            return prepareShared(draw, fresh, scissored);
        float columns[16];
        rowMajor(draw.toScene).ToColumnMajor(columns);
        effect.SetUniformMat4("toScene", columns);
        if (fresh || meshRun_.opacity != draw.opacity)
            effect.SetUniformFloat("opacity", draw.opacity);
        meshRun_.opacity = draw.opacity;
        prepareShared(draw, fresh, scissored);
    }

    void CnaRenderer::prepareShared(const detail::MeshDraw& draw, bool fresh, bool scissored)
    {
        ShaderEffect& effect = *meshEffect_;
        if (fresh || !sameLamps(*meshRun_.previous, draw))
        {
            static const char* const colors[] = {"lampColor[0]", "lampColor[1]", "lampColor[2]"};
            static const char* const positions[] = {"lampPosition[0]", "lampPosition[1]", "lampPosition[2]"};
            static const char* const directions[] = {"lampDirection[0]", "lampDirection[1]", "lampDirection[2]"};
            static const char* const weakenings[] = {"lampWeakening[0]", "lampWeakening[1]", "lampWeakening[2]"};
            static const char* const inners[] = {"lampInner[0]", "lampInner[1]", "lampInner[2]"};
            effect.SetUniformVec3("eye", draw.eye[0], draw.eye[1], draw.eye[2]);
            effect.SetUniformVec3("ambient", draw.ambient[0], draw.ambient[1], draw.ambient[2]);
            const int lamps = static_cast<int>(std::min<std::size_t>(3, draw.lamps.size()));
            effect.SetUniformInt("lampCount", lamps);
            for (int l = 0; l < lamps; ++l)
            {
                const detail::MeshLamp& lamp = draw.lamps[static_cast<std::size_t>(l)];
                effect.SetUniformVec4(colors[l], lamp.color[0], lamp.color[1], lamp.color[2], static_cast<float>(static_cast<int>(lamp.kind)));
                effect.SetUniformVec4(positions[l], lamp.position[0], lamp.position[1], lamp.position[2], lamp.range);
                effect.SetUniformVec4(directions[l], lamp.direction[0], lamp.direction[1], lamp.direction[2], lamp.falloff);
                effect.SetUniformVec4(weakenings[l], lamp.constant, lamp.linear, lamp.quadratic, lamp.cosOuter);
                effect.SetUniformVec4(inners[l], lamp.cosInner, 0, 0, 0);
            }
        }
        if (fresh || !sameMaterial(*meshRun_.previous, draw))
        {
            effect.SetUniformVec4("diffuseColor", draw.diffuse[0], draw.diffuse[1], draw.diffuse[2], draw.diffuse[3]);
            effect.SetUniformVec3("specularColor", draw.specular[0], draw.specular[1], draw.specular[2]);
            effect.SetUniformFloat("specularPower", draw.power);
            int maps = 0;
            const detail::TexturePtr* sources[] = {&draw.diffuseMap, &draw.specularMap, &draw.glowMap, &draw.bumpMap};
            for (int unit = 0; unit < 4; ++unit)
            {
                const detail::TexturePtr& source = *sources[unit];
                if (source && source->width() > 0 && source->height() > 0)
                {
                    maps |= 1 << unit;
                    effect.SetTexture(unit, textureFor(source));
                    device_.getSamplerStatesProperty()(unit, samplerFor(*source, true));
                }
                else
                    effect.SetTexture(unit, *white_);
            }
            effect.SetUniformInt("maps", maps);
        }
        if (fresh || meshRun_.previous->cull != draw.cull)
        {
            RasterizerState rasterizer;
            // Front faces are counter-clockwise on the screen, where XNA's front faces are clockwise.
            rasterizer.setCullModeProperty(draw.cull == detail::MeshDraw::Cull::None    ? CullMode::None
                                           : draw.cull == detail::MeshDraw::Cull::Back ? CullMode::CullClockwiseFace
                                                                                       : CullMode::CullCounterClockwiseFace);
            rasterizer.setScissorTestEnableProperty(scissored); // drawn in place, within the box of its view
            device_.setRasterizerStateProperty(rasterizer);
        }
        meshRun_.previous = &draw;
    }

    void CnaRenderer::drawMesh(const detail::DrawList& list, const detail::DrawBatch& batch, const Matrix& toClip, bool scissored)
    {
        if (!meshEffect_ || batch.mode.mesh < 0 || static_cast<std::size_t>(batch.mode.mesh) >= list.meshes.size())
            return;
        const detail::MeshDraw& draw = list.meshes[static_cast<std::size_t>(batch.mode.mesh)];
        if (!draw.mesh || draw.mesh->vertices.empty() || draw.mesh->triangles.empty())
            return;
        UploadedMesh& mesh = meshFor(draw.mesh);
        prepareMesh(list, draw, toClip, scissored, false);
        device_.SetVertexBuffer(mesh.vertices.get());
        device_.setIndicesProperty(mesh.indices.get());
        device_.DrawIndexedPrimitives(PrimitiveType::TriangleList, 0, 0, mesh.vertexCount, 0, mesh.triangleCount);
    }

    bool CnaRenderer::drawsTogether(const detail::DrawList& list, const detail::DrawBatch& a, const detail::DrawBatch& b)
    {
        if (a.mode.mesh < 0 || b.mode.mesh < 0 || a.mode.view != b.mode.view || a.mode.depthTest != b.mode.depthTest)
            return false;
        const detail::MeshDraw &x = list.meshes[static_cast<std::size_t>(a.mode.mesh)], &y = list.meshes[static_cast<std::size_t>(b.mode.mesh)];
        return x.mesh == y.mesh && x.cull == y.cull && sameMaterial(x, y) && sameLamps(x, y);
    }

    void CnaRenderer::drawMeshes(const detail::DrawList& list, const std::vector<std::size_t>& batches, const Matrix& toClip)
    {
        const detail::MeshDraw& draw = list.meshes[static_cast<std::size_t>(list.batches[batches.front()].mode.mesh)];
        if (!meshEffect_ || !draw.mesh || draw.mesh->vertices.empty() || draw.mesh->triangles.empty())
            return;
        UploadedMesh& mesh = meshFor(draw.mesh);
        // The transforms and opacity of each instance: columns of the matrices, as the shader takes them.
        instances_.clear();
        for (const std::size_t i : batches)
        {
            const detail::MeshDraw& one = list.meshes[static_cast<std::size_t>(list.batches[i].mode.mesh)];
            Instance instance{};
            for (int c = 0; c < 4; ++c)
                for (int r = 0; r < 4; ++r)
                {
                    instance.world[c * 4 + r] = static_cast<float>(one.toView.m[static_cast<std::size_t>(r * 4 + c)]);
                    instance.scene[c * 4 + r] = static_cast<float>(one.toScene.m[static_cast<std::size_t>(r * 4 + c)]);
                }
            instance.more[0] = one.opacity;
            instances_.push_back(instance);
        }
        const int count = static_cast<int>(instances_.size());
        if (!instanceBuffer_ || instanceBuffer_->getVertexCountProperty() < count)
        {
            std::vector<VertexElement> elements;
            for (int k = 0; k < 9; ++k)
                elements.emplace_back(k * 16, VertexElementFormat::Vector4, VertexElementUsage::TextureCoordinate, k + 1);
            const VertexDeclaration layout(static_cast<int>(sizeof(Instance)), elements);
            const int room = std::max({count, 256, instanceBuffer_ ? 2 * instanceBuffer_->getVertexCountProperty() : 0});
            instanceBuffer_.reset();
            instanceBuffer_ = std::make_unique<DynamicVertexBuffer>(device_, layout, room, BufferUsage::WriteOnly);
        }
        instanceBuffer_->SetData(instances_.data(), 0, count, SetDataOptions::Discard);
        prepareMesh(list, draw, toClip, false, true);
        device_.SetVertexBuffers({VertexBufferBinding(mesh.vertices.get(), 0, 0), VertexBufferBinding(instanceBuffer_.get(), 0, 1)});
        device_.setIndicesProperty(mesh.indices.get());
        device_.DrawInstancedPrimitives(PrimitiveType::TriangleList, 0, 0, mesh.vertexCount, 0, mesh.triangleCount, count);
        device_.SetVertexBuffers({}); // an instance stream left bound would refuse the next plain draw
    }

    void CnaRenderer::drawBatch(const detail::DrawList& list, const detail::DrawBatch& batch, bool space)
    {
        meshRun_ = {}; // another effect: the next mesh sets everything again
        // The picture of a view, unless there is none: then the texture that stands for it.
        Texture2D* picture = nullptr;
        if (batch.mode.picture >= 0 && static_cast<std::size_t>(batch.mode.picture) < list.pictures.size())
            if (const auto drawn = pictures_.find(list.pictures[static_cast<std::size_t>(batch.mode.picture)].get()); drawn != pictures_.end())
                picture = drawn->second.target.get();
        Texture2D& texture = picture != nullptr ? *picture : textureFor(batch.texture);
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
        // A view with SceneAntialiasing.BALANCED gets four samples a pixel where the device has them.
        auto& target = v.smooth ? smoothViewTarget_ : viewTarget_;
        if (!target || target->getWidthProperty() < w || target->getHeightProperty() < h)
        {
            const int targetWidth = std::max(w, target ? target->getWidthProperty() : 0);
            const int targetHeight = std::max(h, target ? target->getHeightProperty() : 0);
            target.reset();
            target = std::make_unique<RenderTarget2D>(device_, targetWidth, targetHeight, false, SurfaceFormat::Color, DepthFormat::Depth24, v.smooth ? 4 : 0,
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
            device_.SetRenderTarget(target.get());
            device_.setViewportProperty(Viewport(0, 0, w, h));
            device_.Clear(ClearOptions::Target | ClearOptions::DepthBuffer, Color::Transparent, 1.0f, 0);
            device_.setRasterizerStateProperty(RasterizerState::CullNone);
            const Matrix toClip = rowMajor(v.toDevice) * Matrix::CreateTranslation(-static_cast<float>(left) - 0.5f, -static_cast<float>(top) - 0.5f, 0.0f) *
                                  Matrix::CreateOrthographicOffCenter(0.0f, static_cast<float>(w), static_cast<float>(h), 0.0f, 0.0f, -1.0f);
            spaceEffect_.setProjectionProperty(toClip);
            for (std::size_t i = first; i < end; ++i)
            {
                const auto& batch = list.batches[i];
                if (batch.mode.mesh >= 0)
                {
                    if (std::exchange(blend, detail::BlendMode::SRC_OVER) != detail::BlendMode::SRC_OVER)
                        device_.setBlendStateProperty(BlendState::AlphaBlend);
                    device_.setDepthStencilStateProperty(batch.mode.depthTest ? DepthStencilState::Default : DepthStencilState::None);
                    // Shapes with one mesh, material and light go to the device as instances of one draw. Where all shapes of a
                    // run are opaque and depth-tested, their order does not change the picture, so equal ones are gathered
                    // from the whole run; otherwise only those after one another.
                    std::size_t last = i;
                    bool opaque = true;
                    while (last + 1 < end && list.batches[last + 1].mode.mesh >= 0)
                        ++last;
                    for (std::size_t k = i; k <= last && opaque; ++k)
                    {
                        const detail::MeshDraw& m = list.meshes[static_cast<std::size_t>(list.batches[k].mode.mesh)];
                        opaque = list.batches[k].mode.depthTest && m.opacity >= 1 && m.diffuse[3] >= 1 && !m.diffuseMap;
                    }
                    std::vector<std::vector<std::size_t>> groups;
                    for (std::size_t k = i; k <= last; ++k)
                    {
                        if (!groups.empty() && drawsTogether(list, list.batches[k], list.batches[groups.back().front()]))
                            groups.back().push_back(k);
                        else if (const auto same = opaque ? std::ranges::find_if(groups, [&](const auto& g) { return drawsTogether(list, list.batches[k], list.batches[g.front()]); })
                                                          : groups.end();
                                 same != groups.end())
                            same->push_back(k);
                        else
                            groups.push_back({k});
                    }
                    for (const auto& group : groups)
                    {
                        device_.setDepthStencilStateProperty(list.batches[group.front()].mode.depthTest ? DepthStencilState::Default : DepthStencilState::None);
                        if (group.size() > 1)
                            drawMeshes(list, group, toClip);
                        else
                            drawMesh(list, list.batches[group.front()], toClip, false);
                    }
                    i = last;
                    continue;
                }
                if (std::exchange(blend, batch.mode.blend) != batch.mode.blend)
                    device_.setBlendStateProperty(batch.mode.blend == detail::BlendMode::ADD ? addedLight() : blendFor(batch.mode.blend, device_.getGraphicsProfileProperty()));
                device_.setDepthStencilStateProperty(batch.mode.depthTest ? DepthStencilState::Default : DepthStencilState::None);
                drawBatch(list, batch, true);
            }
        }
        // The picture, of premultiplied colours, over the target of the game.
        meshRun_ = {};
        device_.setBlendStateProperty(BlendState::AlphaBlend);
        blend = detail::BlendMode::SRC_OVER;
        device_.setDepthStencilStateProperty(DepthStencilState::None);
        device_.setRasterizerStateProperty(RasterizerState::CullNone);
        effect_.setTextureProperty(target.get());
        effect_.getCurrentTechniqueProperty()->getPassesProperty()[0]->Apply();
        device_.getSamplerStatesProperty()(0, SamplerState::PointClamp);
        const float u = static_cast<float>(w) / static_cast<float>(target->getWidthProperty());
        const float t = static_cast<float>(h) / static_cast<float>(target->getHeightProperty());
        const auto l = static_cast<float>(left), r = static_cast<float>(right), tp = static_cast<float>(top), b = static_cast<float>(bottom);
        const detail::Vertex quad[] = {{l, tp, 0, 0, 0xffffffffU}, {r, tp, u, 0, 0xffffffffU}, {r, b, u, t, 0xffffffffU}, {l, b, 0, t, 0xffffffffU}};
        const std::uint16_t corners[] = {0, 1, 2, 0, 2, 3};
        device_.DrawUserIndexedPrimitives(PrimitiveType::TriangleList, static_cast<const void*>(quad), 0, 4, corners, 0, 2, layout_);
        effect_.setTextureProperty(nullptr);
    }

    void CnaRenderer::draw(const detail::DrawList& list)
    {
        std::erase_if(textures_, [](const auto& item) { return item.second.source.expired(); });
        std::erase_if(meshes_, [](const auto& item) { return item.second.source.expired(); });
        std::erase_if(pictures_, [](const auto& item) { return item.second.source.expired(); });
        meshRun_ = {};
        if (list.batches.empty())
            return;
        const SavedState saved(device_);
        const Viewport viewport = device_.getViewportProperty();
        const auto bound = device_.GetRenderTargets();
        const bool apart = keepsContent(bound);
        if (apart && !list.pictures.empty())
            preparePictures(list, bound, viewport);
        device_.setBlendStateProperty(BlendState::AlphaBlend);
        device_.setDepthStencilStateProperty(DepthStencilState::None);
        device_.setRasterizerStateProperty(RasterizerState::CullNone);

        // XNA puts pixel centers at whole coordinates, a draw list at halves. Depth 0 .. 1 stays as it is.
        const Matrix toTarget = Matrix::CreateTranslation(-0.5f, -0.5f, 0.0f) *
                                Matrix::CreateOrthographicOffCenter(0.0f, static_cast<float>(viewport.getWidthProperty()), static_cast<float>(viewport.getHeightProperty()), 0.0f,
                                                                    0.0f, -1.0f);
        effect_.setProjectionProperty(toTarget);
        // Views go into a target of their own where the game's target keeps its picture meanwhile (decision 19).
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
            if (batch.mode.mesh >= 0)
            {
                if (space)
                {
                    drawMesh(list, batch, rowMajor(list.views[static_cast<std::size_t>(batch.mode.view)].toDevice) * toTarget, true);
                    device_.setRasterizerStateProperty(scissored);
                    meshRun_ = {}; // the rasterizer is not the mesh's any more
                }
            }
            else
                drawBatch(list, batch, space);
            ++i;
        }
        effect_.setTextureProperty(nullptr);
        spaceEffect_.setTextureProperty(nullptr);
    }
}
