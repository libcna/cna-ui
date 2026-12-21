// SPDX-License-Identifier: MIT
#include "CNAUI/scene/transform/Transform.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>

namespace cnaui::scene::transform
{
    Affine Affine::rotation(double degrees)
    {
        // Quarter turns stay exact, so that they keep pixel-aligned edges sharp.
        const double turn = std::remainder(degrees, 360.0);
        if (turn == 0.0)
            return {};
        if (turn == 90.0)
            return {0, -1, 0, 1, 0, 0};
        if (turn == -90.0)
            return {0, 1, 0, -1, 0, 0};
        if (std::abs(turn) == 180.0)
            return {-1, 0, 0, 0, -1, 0};
        const double radians = turn * std::numbers::pi / 180.0;
        const double c = std::cos(radians), s = std::sin(radians);
        return {c, -s, 0, s, c, 0};
    }

    geometry::Bounds Affine::transform(const geometry::Bounds& b) const
    {
        if (b.isEmpty())
            return b;
        const geometry::Point2D corners[] = {transform({b.getMinX(), b.getMinY()}), transform({b.getMaxX(), b.getMinY()}),
                                             transform({b.getMinX(), b.getMaxY()}), transform({b.getMaxX(), b.getMaxY()})};
        double x0 = corners[0].getX(), y0 = corners[0].getY(), x1 = x0, y1 = y0;
        for (const auto& p : corners)
        {
            x0 = std::min(x0, p.getX());
            y0 = std::min(y0, p.getY());
            x1 = std::max(x1, p.getX());
            y1 = std::max(y1, p.getY());
        }
        return geometry::Bounds::ofCorners(x0, y0, x1, y1);
    }

    Affine Affine::createInverse() const
    {
        const double d = determinant();
        if (d == 0.0 || !std::isfinite(d))
            throw std::domain_error("Affine: the matrix is not invertible");
        const double a = myy_ / d, b = -mxy_ / d, c = -myx_ / d, e = mxx_ / d;
        return {a, b, -(a * tx_ + b * ty_), c, e, -(c * tx_ + e * ty_)};
    }

    Affine Scale::toAffine() const
    {
        return Affine::translation(getPivotX(), getPivotY()) * Affine::scaling(getX(), getY()) * Affine::translation(-getPivotX(), -getPivotY());
    }

    Affine Rotate::toAffine() const
    {
        return Affine::translation(getPivotX(), getPivotY()) * Affine::rotation(getAngle()) * Affine::translation(-getPivotX(), -getPivotY());
    }
}
