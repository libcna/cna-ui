// SPDX-License-Identifier: MIT
#pragma once

#include <functional>

#include "CNAUI/scene/control/Skin.hpp"

namespace cnaui::detail
{
    /// The part of PublicSkin that does not depend on the class of the control.
    class SkinWithParts
    {
    public:
        virtual ~SkinWithParts() = default;
        [[nodiscard]] scene::control::Skin& parts() const { return *parts_; }

    protected:
        explicit SkinWithParts(scene::control::SkinPtr parts) : parts_(std::move(parts)) {}
        void consume(bool consumed) { parts_->consumeMouseEvents(consumed); }

    private:
        scene::control::SkinPtr parts_;
    };

    /// @return the skin as a T, also if it is inside a PublicSkin.
    template <typename T>
    [[nodiscard]] T* skinAs(const scene::control::SkinPtr& skin)
    {
        if (auto* outer = dynamic_cast<SkinWithParts*>(skin.get()))
            return dynamic_cast<T*>(&outer->parts());
        return dynamic_cast<T*>(skin.get());
    }

    /// Base class of the skins that an application can derive from: everything is done by an internal skin,
    /// whose class stays out of the headers. Overridden functions call those of this class for the usual behaviour.
    template <typename C>
    class PublicSkin : public scene::control::SkinBase<C>, public SkinWithParts
    {
        using Base = scene::control::SkinBase<C>;

    public:
        void dispose() override
        {
            parts().dispose();
            Base::dispose();
        }
        void install() override { parts().install(); }
        [[nodiscard]] double computeMinWidth(double h, double t, double r, double b, double l) const override { return parts().computeMinWidth(h, t, r, b, l); }
        [[nodiscard]] double computeMinHeight(double w, double t, double r, double b, double l) const override { return parts().computeMinHeight(w, t, r, b, l); }
        [[nodiscard]] double computePrefWidth(double h, double t, double r, double b, double l) const override { return parts().computePrefWidth(h, t, r, b, l); }
        [[nodiscard]] double computePrefHeight(double w, double t, double r, double b, double l) const override { return parts().computePrefHeight(w, t, r, b, l); }
        [[nodiscard]] double computeMaxWidth(double h, double t, double r, double b, double l) const override { return parts().computeMaxWidth(h, t, r, b, l); }
        [[nodiscard]] double computeMaxHeight(double w, double t, double r, double b, double l) const override { return parts().computeMaxHeight(w, t, r, b, l); }
        [[nodiscard]] double computeBaselineOffset(double t, double r, double b, double l) const override { return parts().computeBaselineOffset(t, r, b, l); }
        void layoutChildren(double x, double y, double w, double h) override { parts().layoutChildren(x, y, w, h); }

    protected:
        /// @param make the internal skin, called when the nodes of the previous skin are gone.
        PublicSkin(C& control, const std::function<scene::control::SkinPtr()>& make) : Base(control), SkinWithParts(make()) {}
        void consumeMouseEvents(bool consumed) { this->consume(consumed); }
    };
}
