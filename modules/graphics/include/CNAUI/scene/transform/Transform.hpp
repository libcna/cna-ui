// SPDX-License-Identifier: MIT
#pragma once

#include <memory>

#include "CNAUI/beans/property/Properties.hpp"
#include "CNAUI/geometry/Bounds.hpp"

namespace cnaui::scene::transform
{
    /// A 2D affine matrix: x' = mxx x + mxy y + tx, y' = myx x + myy y + ty. An immutable value.
    class Affine
    {
    public:
        constexpr Affine() = default;
        constexpr Affine(double mxx, double mxy, double tx, double myx, double myy, double ty)
            : mxx_(mxx), mxy_(mxy), tx_(tx), myx_(myx), myy_(myy), ty_(ty)
        {
        }
        [[nodiscard]] static constexpr Affine translation(double x, double y) { return {1, 0, x, 0, 1, y}; }
        [[nodiscard]] static constexpr Affine scaling(double x, double y) { return {x, 0, 0, 0, y, 0}; }
        [[nodiscard]] static Affine rotation(double degrees);

        [[nodiscard]] constexpr double getMxx() const { return mxx_; }
        [[nodiscard]] constexpr double getMxy() const { return mxy_; }
        [[nodiscard]] constexpr double getTx() const { return tx_; }
        [[nodiscard]] constexpr double getMyx() const { return myx_; }
        [[nodiscard]] constexpr double getMyy() const { return myy_; }
        [[nodiscard]] constexpr double getTy() const { return ty_; }
        [[nodiscard]] constexpr double determinant() const { return mxx_ * myy_ - mxy_ * myx_; }
        [[nodiscard]] constexpr bool isIdentity() const { return *this == Affine(); }
        [[nodiscard]] constexpr bool isTranslation() const { return mxx_ == 1 && myy_ == 1 && mxy_ == 0 && myx_ == 0; }
        /// Whether axis-aligned rectangles stay axis-aligned rectangles without mirroring.
        [[nodiscard]] constexpr bool isAxisAligned() const { return mxy_ == 0 && myx_ == 0 && mxx_ > 0 && myy_ > 0; }

        /// This matrix applied after @p inner: `(outer * inner)(p) == outer(inner(p))`.
        [[nodiscard]] constexpr Affine operator*(const Affine& inner) const
        {
            return {mxx_ * inner.mxx_ + mxy_ * inner.myx_, mxx_ * inner.mxy_ + mxy_ * inner.myy_, mxx_ * inner.tx_ + mxy_ * inner.ty_ + tx_,
                    myx_ * inner.mxx_ + myy_ * inner.myx_, myx_ * inner.mxy_ + myy_ * inner.myy_, myx_ * inner.tx_ + myy_ * inner.ty_ + ty_};
        }
        [[nodiscard]] constexpr geometry::Point2D transform(geometry::Point2D p) const
        {
            return {mxx_ * p.getX() + mxy_ * p.getY() + tx_, myx_ * p.getX() + myy_ * p.getY() + ty_};
        }
        /// The box around the transformed corners of @p bounds.
        [[nodiscard]] geometry::Bounds transform(const geometry::Bounds& bounds) const;
        /// Throws std::domain_error when the matrix is singular.
        [[nodiscard]] Affine createInverse() const;
        friend constexpr bool operator==(const Affine&, const Affine&) = default;

    private:
        double mxx_ = 1, mxy_ = 0, tx_ = 0, myx_ = 0, myy_ = 1, ty_ = 0;
    };

    /// Base class of the adjustable transforms in Node::getTransforms(). Invalidated when any of
    /// its properties changes.
    class Transform : public beans::Observable
    {
    public:
        [[nodiscard]] virtual Affine toAffine() const = 0;

    protected:
        /// A property of a transform; reports its changes as changes of the transform.
        class Value final : public beans::property::DoubleProperty
        {
        public:
            Value(Transform& owner, std::string_view name, double value) : Property(&owner, name, value), owner_(owner) {}

        protected:
            void invalidated() override
            {
                (void)get();
                owner_.fireInvalidation();
            }

        private:
            Transform& owner_;
        };
    };

#define CNAUI_TRANSFORM_VALUE(Name, field)                                             \
    [[nodiscard]] beans::property::DoubleProperty& field##Property() { return field##_; } \
    [[nodiscard]] double get##Name() const { return field##_.get(); }                  \
    void set##Name(double value) { field##_.set(value); }

    class Translate final : public Transform
    {
    public:
        explicit Translate(double x = 0, double y = 0) : x_(*this, "x", x), y_(*this, "y", y) {}
        CNAUI_TRANSFORM_VALUE(X, x)
        CNAUI_TRANSFORM_VALUE(Y, y)
        [[nodiscard]] Affine toAffine() const override { return Affine::translation(getX(), getY()); }

    private:
        Value x_, y_;
    };

    class Scale final : public Transform
    {
    public:
        explicit Scale(double x = 1, double y = 1, double pivotX = 0, double pivotY = 0)
            : x_(*this, "x", x), y_(*this, "y", y), pivotX_(*this, "pivotX", pivotX), pivotY_(*this, "pivotY", pivotY)
        {
        }
        CNAUI_TRANSFORM_VALUE(X, x)
        CNAUI_TRANSFORM_VALUE(Y, y)
        CNAUI_TRANSFORM_VALUE(PivotX, pivotX)
        CNAUI_TRANSFORM_VALUE(PivotY, pivotY)
        [[nodiscard]] Affine toAffine() const override;

    private:
        Value x_, y_, pivotX_, pivotY_;
    };

    class Rotate final : public Transform
    {
    public:
        explicit Rotate(double angle = 0, double pivotX = 0, double pivotY = 0)
            : angle_(*this, "angle", angle), pivotX_(*this, "pivotX", pivotX), pivotY_(*this, "pivotY", pivotY)
        {
        }
        /// Degrees, clockwise on screen.
        CNAUI_TRANSFORM_VALUE(Angle, angle)
        CNAUI_TRANSFORM_VALUE(PivotX, pivotX)
        CNAUI_TRANSFORM_VALUE(PivotY, pivotY)
        [[nodiscard]] Affine toAffine() const override;

    private:
        Value angle_, pivotX_, pivotY_;
    };

    class Shear final : public Transform
    {
    public:
        explicit Shear(double x = 0, double y = 0) : x_(*this, "x", x), y_(*this, "y", y) {}
        CNAUI_TRANSFORM_VALUE(X, x)
        CNAUI_TRANSFORM_VALUE(Y, y)
        [[nodiscard]] Affine toAffine() const override { return {1, getX(), 0, getY(), 1, 0}; }

    private:
        Value x_, y_;
    };
#undef CNAUI_TRANSFORM_VALUE
}
