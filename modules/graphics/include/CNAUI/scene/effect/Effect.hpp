// SPDX-License-Identifier: MIT
#pragma once

#include <algorithm>
#include <cstdint>
#include <limits>
#include <memory>
#include <vector>

#include "CNAUI/css/StyleableProperty.hpp"
#include "CNAUI/detail/PropertyMacros.hpp"
#include "CNAUI/geometry/Bounds.hpp"

namespace cnaui::detail
{
    struct Raster;
    struct EffectContext;
}

namespace cnaui::scene::effect
{
    /// Changes the picture of a node. One effect may belong to several nodes, and be the input of others.
    class Effect
    {
    public:
        virtual ~Effect() = default;
        Effect(const Effect&) = delete;
        Effect& operator=(const Effect&) = delete;

        /// @internal For nodes and the renderer. @{
        /// What the effect covers for a node with these bounds.
        [[nodiscard]] virtual geometry::Bounds boundsFor(const geometry::Bounds& content) const = 0;
        [[nodiscard]] virtual detail::Raster apply(const detail::EffectContext& context, const detail::Raster& source) const = 0;
        /// How far away a pixel of the content can have an influence.
        [[nodiscard]] virtual double reach() const { return 0; }
        /// Different after each change, and for each effect.
        [[nodiscard]] const beans::property::ReadOnlyProperty<std::uint64_t>& stampProperty() const { return stamp_; }
        [[nodiscard]] beans::property::ReadOnlyProperty<std::uint64_t>& stampProperty() { return stamp_; }
        /// @}

    protected:
        /// The effect that provides the pixels, or nullptr for those of the node.
        class Input : public css::OwnedProperty<std::shared_ptr<Effect>>
        {
        public:
            Input(Effect& owner, std::string_view name, std::shared_ptr<Effect> initial = nullptr);
            [[nodiscard]] geometry::Bounds bounds(const geometry::Bounds& content) const { return get() ? get()->boundsFor(content) : content; }
            [[nodiscard]] detail::Raster pixels(const detail::EffectContext& context, const detail::Raster& source) const;
            [[nodiscard]] double reach() const { return get() ? get()->reach() : 0; }

        private:
            void replaced(Effect& owner);
            util::ScopedSubscription watch_;
        };
        static constexpr double EVERYWHERE = std::numeric_limits<double>::infinity();
        Effect();
        void changed();

    private:
        css::StoredProperty<std::uint64_t> stamp_;
        std::vector<const Input*> inputs_;
    };
}
