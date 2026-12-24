// SPDX-License-Identifier: MIT
// The texts of the value classes, as JavaFX writes them.
#include "CNAUI/detail/JavaFormat.hpp"
#include "CNAUI/geometry/Bounds.hpp"
#include "CNAUI/geometry/Dimension2D.hpp"
#include "CNAUI/geometry/Insets.hpp"
#include "CNAUI/geometry/Point2D.hpp"
#include "CNAUI/scene/paint/Paint.hpp"
#include "CNAUI/scene/transform/Transform.hpp"

namespace cnaui::geometry
{
    using cnaui::detail::javaText;

    std::string Point2D::toString() const { return "Point2D [x = " + javaText(x_) + ", y = " + javaText(y_) + "]"; }
    std::string Point3D::toString() const { return "Point3D [x = " + javaText(x_) + ", y = " + javaText(y_) + ", z = " + javaText(z_) + "]"; }
    std::string Dimension2D::toString() const { return "Dimension2D [width = " + javaText(width_) + ", height = " + javaText(height_) + "]"; }
    std::string Insets::toString() const
    {
        return "Insets [top=" + javaText(top_) + ", right=" + javaText(right_) + ", bottom=" + javaText(bottom_) + ", left=" + javaText(left_) + "]";
    }
    std::string Bounds::toString() const
    {
        return "BoundingBox [minX:" + javaText(minX_) + ", minY:" + javaText(minY_) + ", minZ:" + javaText(minZ_) + ", width:" + javaText(width_) + ", height:" + javaText(height_) +
               ", depth:" + javaText(depth_) + ", maxX:" + javaText(getMaxX()) + ", maxY:" + javaText(getMaxY()) + ", maxZ:" + javaText(getMaxZ()) + "]";
    }
}

namespace cnaui::scene::paint
{
    using cnaui::detail::javaText;

    namespace
    {
        std::string percent(double part) { return javaText(part * 100) + "%"; }
        /// A place or a length of a gradient: a share of the shape, or pixels.
        std::string length(double value, bool proportional) { return proportional ? percent(value) : javaText(value) + "px"; }
        std::string rest(CycleMethod cycle, const std::vector<Stop>& stops)
        {
            std::string text = cycle == CycleMethod::REFLECT ? "reflect, " : cycle == CycleMethod::REPEAT ? "repeat, " : "";
            for (std::size_t i = 0; i < stops.size(); ++i)
                text += (i > 0 ? ", " : "") + stops[i].toString();
            return text + ")";
        }
    }

    std::string Stop::toString() const { return color.toString() + " " + percent(offset); }
    std::string LinearGradient::toString() const
    {
        return "linear-gradient(from " + length(startX_, proportional_) + " " + length(startY_, proportional_) + " to " + length(endX_, proportional_) + " " + length(endY_, proportional_) + ", " +
               rest(cycle_, stops_);
    }
    std::string RadialGradient::toString() const
    {
        return "radial-gradient(focus-angle " + javaText(focusAngle_) + "deg, focus-distance " + percent(focusDistance_) + " , center " + length(centerX_, proportional_) + " " +
               length(centerY_, proportional_) + ", radius " + length(radius_, proportional_) + ", " + rest(cycle_, stops_);
    }
    std::string Paint::toString() const
    {
        if (const auto* color = asColor())
            return color->toString();
        if (const auto* linear = asLinearGradient())
            return linear->toString();
        if (const auto* radial = asRadialGradient())
            return radial->toString();
        return isNull() ? "null" : "ImagePattern";
    }
}

namespace cnaui::scene::transform
{
    using cnaui::detail::javaText;

    std::string Transform::toString() const
    {
        if (const auto* t = dynamic_cast<const Translate*>(this))
            return "Translate [x=" + javaText(t->getX()) + ", y=" + javaText(t->getY()) + ", z=" + javaText(t->getZ()) + "]";
        if (const auto* s = dynamic_cast<const Scale*>(this))
            return "Scale [x=" + javaText(s->getX()) + ", y=" + javaText(s->getY()) + ", z=" + javaText(s->getZ()) + ", pivotX=" + javaText(s->getPivotX()) +
                   ", pivotY=" + javaText(s->getPivotY()) + ", pivotZ=" + javaText(s->getPivotZ()) + "]";
        if (const auto* r = dynamic_cast<const Rotate*>(this))
            return "Rotate [angle=" + javaText(r->getAngle()) + ", pivotX=" + javaText(r->getPivotX()) + ", pivotY=" + javaText(r->getPivotY()) + ", pivotZ=" + javaText(r->getPivotZ()) +
                   ", axis=" + r->getAxis().toString() + "]";
        if (const auto* h = dynamic_cast<const Shear*>(this))
            return "Shear [x=" + javaText(h->getX()) + ", y=" + javaText(h->getY()) + ", pivotX=" + javaText(h->getPivotX()) + ", pivotY=" + javaText(h->getPivotY()) + "]";
        const Matrix m = toMatrix();
        return "Affine [\n\t" + javaText(m.getMxx()) + ", " + javaText(m.getMxy()) + ", " + javaText(m.getMxz()) + ", " + javaText(m.getTx()) + "\n\t" + javaText(m.getMyx()) + ", " +
               javaText(m.getMyy()) + ", " + javaText(m.getMyz()) + ", " + javaText(m.getTy()) + "\n\t" + javaText(m.getMzx()) + ", " + javaText(m.getMzy()) + ", " + javaText(m.getMzz()) +
               ", " + javaText(m.getTz()) + "\n]";
    }
}
