// SPDX-License-Identifier: MIT
#pragma once

#include <memory>
#include <span>
#include <stdexcept>
#include <vector>

#include "CNAUI/beans/property/Properties.hpp"
#include "CNAUI/detail/EnumClass.hpp"
#include "CNAUI/event/EventTarget.hpp"
#include "CNAUI/geometry/Bounds.hpp"

namespace cnaui::scene::transform
{
    /// A matrix that cannot be inverted was to be inverted.
    class NonInvertibleTransformException : public std::domain_error
    {
    public:
        using std::domain_error::domain_error;
    };

    /// Which elements Transform::toArray() returns, row by row.
    class MatrixType
    {
    public:
        enum class Value { MT_2D_2x3, MT_2D_3x3, MT_3D_3x4, MT_3D_4x4 };
        CNAUI_ENUM_CLASS(MatrixType)
        static const MatrixType MT_2D_2x3, MT_2D_3x3, MT_3D_3x4, MT_3D_4x4;
        [[nodiscard]] constexpr int rows() const { return value_ == Value::MT_2D_2x3 ? 2 : value_ == Value::MT_3D_4x4 ? 4 : 3; }
        [[nodiscard]] constexpr int columns() const { return is2D() ? 3 : 4; }
        [[nodiscard]] constexpr int elements() const { return rows() * columns(); }
        [[nodiscard]] constexpr bool is2D() const { return value_ == Value::MT_2D_2x3 || value_ == Value::MT_2D_3x3; }
    };
    inline constexpr MatrixType MatrixType::MT_2D_2x3{Value::MT_2D_2x3}, MatrixType::MT_2D_3x3{Value::MT_2D_3x3}, MatrixType::MT_3D_3x4{Value::MT_3D_3x4}, MatrixType::MT_3D_4x4{Value::MT_3D_4x4};

    /// A 2D affine matrix: x' = mxx x + mxy y + tx, y' = myx x + myy y + ty. An immutable value, not
    /// part of JavaFX; Affine is the adjustable transform.
    class Matrix
    {
    public:
        constexpr Matrix() = default;
        constexpr Matrix(double mxx, double mxy, double tx, double myx, double myy, double ty)
            : mxx_(mxx), mxy_(mxy), tx_(tx), myx_(myx), myy_(myy), ty_(ty)
        {
        }
        [[nodiscard]] static constexpr Matrix translation(double x, double y) { return {1, 0, x, 0, 1, y}; }
        [[nodiscard]] static constexpr Matrix scaling(double x, double y) { return {x, 0, 0, 0, y, 0}; }
        [[nodiscard]] static Matrix rotation(double degrees);

        [[nodiscard]] constexpr double getMxx() const { return mxx_; }
        [[nodiscard]] constexpr double getMxy() const { return mxy_; }
        [[nodiscard]] constexpr double getTx() const { return tx_; }
        [[nodiscard]] constexpr double getMyx() const { return myx_; }
        [[nodiscard]] constexpr double getMyy() const { return myy_; }
        [[nodiscard]] constexpr double getTy() const { return ty_; }
        [[nodiscard]] constexpr double determinant() const { return mxx_ * myy_ - mxy_ * myx_; }
        [[nodiscard]] constexpr bool isIdentity() const { return *this == Matrix(); }
        [[nodiscard]] constexpr bool isTranslation() const { return mxx_ == 1 && myy_ == 1 && mxy_ == 0 && myx_ == 0; }
        /// Whether axis-aligned rectangles stay axis-aligned rectangles without mirroring.
        [[nodiscard]] constexpr bool isAxisAligned() const { return mxy_ == 0 && myx_ == 0 && mxx_ > 0 && myy_ > 0; }

        /// This matrix applied after @p inner: `(outer * inner)(p) == outer(inner(p))`.
        [[nodiscard]] constexpr Matrix operator*(const Matrix& inner) const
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
        /// Throws NonInvertibleTransformException when the matrix is singular.
        [[nodiscard]] Matrix createInverse() const;
        friend constexpr bool operator==(const Matrix&, const Matrix&) = default;

    private:
        double mxx_ = 1, mxy_ = 0, tx_ = 0, myx_ = 0, myy_ = 1, ty_ = 0;
    };

    class Transform;

    /// Sent to a transform after it changed.
    class TransformChangedEvent : public event::Event
    {
    public:
        static const event::EventType<TransformChangedEvent> TRANSFORM_CHANGED;
        static const event::EventType<TransformChangedEvent>& ANY; ///< the same type
        TransformChangedEvent() : Event(TRANSFORM_CHANGED) {}
        template <typename Source, typename Target>
        TransformChangedEvent(Source&& source, Target&& target) : Event(source, target, TRANSFORM_CHANGED)
        {
        }
    };
    inline constexpr event::EventType<TransformChangedEvent> TransformChangedEvent::TRANSFORM_CHANGED{event::Event::ANY, "TRANSFORM_CHANGED"};
    inline constexpr const event::EventType<TransformChangedEvent>& TransformChangedEvent::ANY = TransformChangedEvent::TRANSFORM_CHANGED;

    /// Base class of the adjustable transforms in Node::getTransforms(). Invalidated when any of
    /// its properties changes.
    class Transform : public beans::Observable, public event::EventTarget
    {
    public:
        [[nodiscard]] static std::shared_ptr<class Affine> affine(double mxx, double myx, double mxy, double myy, double tx, double ty);
        [[nodiscard]] static std::shared_ptr<class Translate> translate(double x, double y);
        [[nodiscard]] static std::shared_ptr<class Rotate> rotate(double angle, double pivotX, double pivotY);
        [[nodiscard]] static std::shared_ptr<class Scale> scale(double x, double y);
        [[nodiscard]] static std::shared_ptr<class Scale> scale(double x, double y, double pivotX, double pivotY);
        [[nodiscard]] static std::shared_ptr<class Shear> shear(double x, double y);
        [[nodiscard]] static std::shared_ptr<class Shear> shear(double x, double y, double pivotX, double pivotY);

        /// As JavaFX writes it: "Translate [x=1.0, y=2.0, z=0.0]", "Rotate [angle=30.0, pivotX=5.0, ...]"; an Affine
        /// has its matrix in four lines. The third dimension is always there, with the values of a flat transform.
        [[nodiscard]] std::string toString() const;

        /// The current value. Not part of JavaFX.
        [[nodiscard]] virtual Matrix toMatrix() const = 0;
        [[nodiscard]] double getMxx() const { return toMatrix().getMxx(); }
        [[nodiscard]] double getMxy() const { return toMatrix().getMxy(); }
        [[nodiscard]] double getTx() const { return toMatrix().getTx(); }
        [[nodiscard]] double getMyx() const { return toMatrix().getMyx(); }
        [[nodiscard]] double getMyy() const { return toMatrix().getMyy(); }
        [[nodiscard]] double getTy() const { return toMatrix().getTy(); }
        [[nodiscard]] double determinant() const { return toMatrix().determinant(); }
        [[nodiscard]] bool isType2D() const { return true; }
        [[nodiscard]] bool isIdentity() const { return toMatrix().isIdentity(); }
        /// Always true, because there are no other transforms.
        [[nodiscard]] beans::property::ReadOnlyBooleanProperty& type2DProperty();
        [[nodiscard]] beans::property::ReadOnlyBooleanProperty& identityProperty();
        [[nodiscard]] double getElement(MatrixType type, int row, int column) const;
        /// Whether no point of @p range ends up further than @p maxDelta from where the other puts it.
        [[nodiscard]] bool similarTo(const Transform& transform, const geometry::Bounds& range, double maxDelta) const;
        [[nodiscard]] std::vector<double> toArray(MatrixType type) const;
        [[nodiscard]] std::vector<double> row(MatrixType type, int row) const;
        [[nodiscard]] std::vector<double> column(MatrixType type, int column) const;

        /// This transform applied after @p transform.
        [[nodiscard]] std::shared_ptr<Transform> createConcatenation(const Transform& transform) const;
        [[nodiscard]] std::shared_ptr<Transform> createInverse() const;
        [[nodiscard]] std::shared_ptr<Transform> clone() const;
        [[nodiscard]] geometry::Point2D transform(geometry::Point2D p) const { return toMatrix().transform(p); }
        [[nodiscard]] geometry::Point2D transform(double x, double y) const { return transform(geometry::Point2D(x, y)); }
        [[nodiscard]] geometry::Bounds transform(const geometry::Bounds& bounds) const { return toMatrix().transform(bounds); }
        /// Transforms a vector: the translation does not count.
        [[nodiscard]] geometry::Point2D deltaTransform(geometry::Point2D p) const;
        [[nodiscard]] geometry::Point2D deltaTransform(double x, double y) const { return deltaTransform(geometry::Point2D(x, y)); }
        [[nodiscard]] geometry::Point2D inverseTransform(geometry::Point2D p) const { return toMatrix().createInverse().transform(p); }
        [[nodiscard]] geometry::Point2D inverseTransform(double x, double y) const { return inverseTransform(geometry::Point2D(x, y)); }
        [[nodiscard]] geometry::Bounds inverseTransform(const geometry::Bounds& bounds) const { return toMatrix().createInverse().transform(bounds); }
        [[nodiscard]] geometry::Point2D inverseDeltaTransform(geometry::Point2D p) const;
        [[nodiscard]] geometry::Point2D inverseDeltaTransform(double x, double y) const { return inverseDeltaTransform(geometry::Point2D(x, y)); }
        /// Transforms points given as x, y pairs. Both spans may be the same memory.
        void transform2DPoints(std::span<const double> source, std::span<double> destination) const;
        void inverseTransform2DPoints(std::span<const double> source, std::span<double> destination) const;
        /// @p count points, beginning at the given indexes of the arrays. The ranges may overlap.
        /// @{
        void transform2DPoints(std::span<const double> source, int sourceOffset, std::span<double> destination, int destinationOffset, int count) const;
        void inverseTransform2DPoints(std::span<const double> source, int sourceOffset, std::span<double> destination, int destinationOffset, int count) const;
        /// @}

        [[nodiscard]] beans::property::Property<event::EventHandler<TransformChangedEvent>>& onTransformChangedProperty()
        {
            return eventHandlerProperty(TransformChangedEvent::TRANSFORM_CHANGED, "onTransformChanged");
        }
        [[nodiscard]] event::EventHandler<TransformChangedEvent> getOnTransformChanged() const { return getEventHandler(TransformChangedEvent::TRANSFORM_CHANGED); }
        void setOnTransformChanged(event::EventHandler<TransformChangedEvent> handler) { onTransformChangedProperty().set(std::move(handler)); }
        void buildEventDispatchChain(event::EventDispatchChain& chain) override { chain.prepend(*this, nullptr); }

    protected:
        virtual void transformChanged()
        {
            if (identity_)
                identity_->set(isIdentity());
            fireInvalidation();
            TransformChangedEvent event;
            fireEvent(event);
        }
        /// A property of a transform; reports its changes as changes of the transform.
        class Value final : public beans::property::DoubleProperty
        {
        public:
            Value(Transform& owner, std::string_view name, double value) : Property(&owner, name, value), owner_(owner) {}

        protected:
            void invalidated() override
            {
                (void)get();
                owner_.transformChanged();
            }

        private:
            Transform& owner_;
        };

    private:
        std::unique_ptr<beans::property::ReadOnlyBooleanWrapper> type2D_, identity_; ///< made when asked for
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
        [[nodiscard]] Matrix toMatrix() const override { return Matrix::translation(getX(), getY()); }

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
        [[nodiscard]] Matrix toMatrix() const override;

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
        [[nodiscard]] Matrix toMatrix() const override;

    private:
        Value angle_, pivotX_, pivotY_;
    };

    class Shear final : public Transform
    {
    public:
        explicit Shear(double x = 0, double y = 0, double pivotX = 0, double pivotY = 0)
            : x_(*this, "x", x), y_(*this, "y", y), pivotX_(*this, "pivotX", pivotX), pivotY_(*this, "pivotY", pivotY)
        {
        }
        CNAUI_TRANSFORM_VALUE(X, x)
        CNAUI_TRANSFORM_VALUE(Y, y)
        CNAUI_TRANSFORM_VALUE(PivotX, pivotX)
        CNAUI_TRANSFORM_VALUE(PivotY, pivotY)
        [[nodiscard]] Matrix toMatrix() const override { return {1, getX(), -getX() * getPivotY(), getY(), 1, -getY() * getPivotX()}; }

    private:
        Value x_, y_, pivotX_, pivotY_;
    };

    /// A transform with freely adjustable elements. Each operation reports one change.
    class Affine final : public Transform
    {
    public:
        Affine() : Affine(Matrix()) {}
        Affine(double mxx, double mxy, double tx, double myx, double myy, double ty) : Affine(Matrix(mxx, mxy, tx, myx, myy, ty)) {}
        explicit Affine(const Transform& transform) : Affine(transform.toMatrix()) {}
        Affine(const Affine& other) : Affine(other.toMatrix()) {}
        explicit Affine(const Matrix& m)
            : mxx_(*this, "mxx", m.getMxx()), mxy_(*this, "mxy", m.getMxy()), tx_(*this, "tx", m.getTx()), myx_(*this, "myx", m.getMyx()), myy_(*this, "myy", m.getMyy()), ty_(*this, "ty", m.getTy())
        {
        }
        CNAUI_TRANSFORM_VALUE(Mxx, mxx)
        CNAUI_TRANSFORM_VALUE(Mxy, mxy)
        CNAUI_TRANSFORM_VALUE(Tx, tx)
        CNAUI_TRANSFORM_VALUE(Myx, myx)
        CNAUI_TRANSFORM_VALUE(Myy, myy)
        CNAUI_TRANSFORM_VALUE(Ty, ty)
        [[nodiscard]] Matrix toMatrix() const override { return {getMxx(), getMxy(), getTx(), getMyx(), getMyy(), getTy()}; }

        /// Throws std::invalid_argument for a value that a two-dimensional transform cannot have.
        void setElement(MatrixType type, int row, int column, double value);
        void setToTransform(const Transform& transform) { assign(transform.toMatrix()); }
        void setToTransform(double mxx, double mxy, double tx, double myx, double myy, double ty) { assign({mxx, mxy, tx, myx, myy, ty}); }
        void setToIdentity() { assign({}); }
        /// Throws NonInvertibleTransformException and changes nothing when there is no inverse.
        void invert() { assign(toMatrix().createInverse()); }

        /// Lets @p transform happen before this one.
        void append(const Transform& transform) { append(transform.toMatrix()); }
        void append(double mxx, double mxy, double tx, double myx, double myy, double ty) { append(Matrix(mxx, mxy, tx, myx, myy, ty)); }
        /// Lets @p transform happen after this one.
        void prepend(const Transform& transform) { prepend(transform.toMatrix()); }
        void prepend(double mxx, double mxy, double tx, double myx, double myy, double ty) { prepend(Matrix(mxx, mxy, tx, myx, myy, ty)); }
        void appendTranslation(double x, double y) { append(Matrix::translation(x, y)); }
        void prependTranslation(double x, double y) { prepend(Matrix::translation(x, y)); }
        void appendScale(double x, double y, double pivotX = 0, double pivotY = 0) { append(Scale(x, y, pivotX, pivotY)); }
        void appendScale(double x, double y, geometry::Point2D pivot) { appendScale(x, y, pivot.getX(), pivot.getY()); }
        void prependScale(double x, double y, double pivotX = 0, double pivotY = 0) { prepend(Scale(x, y, pivotX, pivotY)); }
        void prependScale(double x, double y, geometry::Point2D pivot) { prependScale(x, y, pivot.getX(), pivot.getY()); }
        void appendShear(double x, double y, double pivotX = 0, double pivotY = 0) { append(Shear(x, y, pivotX, pivotY)); }
        void appendShear(double x, double y, geometry::Point2D pivot) { appendShear(x, y, pivot.getX(), pivot.getY()); }
        void prependShear(double x, double y, double pivotX = 0, double pivotY = 0) { prepend(Shear(x, y, pivotX, pivotY)); }
        void prependShear(double x, double y, geometry::Point2D pivot) { prependShear(x, y, pivot.getX(), pivot.getY()); }
        void appendRotation(double angle, double pivotX = 0, double pivotY = 0) { append(Rotate(angle, pivotX, pivotY)); }
        void appendRotation(double angle, geometry::Point2D pivot) { appendRotation(angle, pivot.getX(), pivot.getY()); }
        void prependRotation(double angle, double pivotX = 0, double pivotY = 0) { prepend(Rotate(angle, pivotX, pivotY)); }
        void prependRotation(double angle, geometry::Point2D pivot) { prependRotation(angle, pivot.getX(), pivot.getY()); }

    protected:
        void transformChanged() override
        {
            if (!assigning_)
                Transform::transformChanged();
        }

    private:
        void append(const Matrix& m) { assign(toMatrix() * m); }
        void prepend(const Matrix& m) { assign(m * toMatrix()); }
        void assign(const Matrix& m);
        Value mxx_, mxy_, tx_, myx_, myy_, ty_;
        bool assigning_ = false;
    };
#undef CNAUI_TRANSFORM_VALUE
}
