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

    /// An affine matrix in space: x' = mxx x + mxy y + mxz z + tx, and so on for y' and z'. A matrix made with six
    /// numbers is flat (the z row is that of the identity). An immutable value, not part of JavaFX; Affine is the
    /// adjustable transform.
    class Matrix
    {
    public:
        constexpr Matrix() = default;
        constexpr Matrix(double mxx, double mxy, double tx, double myx, double myy, double ty)
            : mxx_(mxx), mxy_(mxy), tx_(tx), myx_(myx), myy_(myy), ty_(ty)
        {
        }
        constexpr Matrix(double mxx, double mxy, double mxz, double tx, double myx, double myy, double myz, double ty, double mzx, double mzy, double mzz, double tz)
            : mxx_(mxx), mxy_(mxy), mxz_(mxz), tx_(tx), myx_(myx), myy_(myy), myz_(myz), ty_(ty), mzx_(mzx), mzy_(mzy), mzz_(mzz), tz_(tz)
        {
        }
        [[nodiscard]] static constexpr Matrix translation(double x, double y) { return {1, 0, x, 0, 1, y}; }
        [[nodiscard]] static constexpr Matrix translation(double x, double y, double z) { return {1, 0, 0, x, 0, 1, 0, y, 0, 0, 1, z}; }
        [[nodiscard]] static constexpr Matrix scaling(double x, double y) { return {x, 0, 0, 0, y, 0}; }
        [[nodiscard]] static constexpr Matrix scaling(double x, double y, double z) { return {x, 0, 0, 0, 0, y, 0, 0, 0, 0, z, 0}; }
        /// About the z axis; quarter turns are exact.
        [[nodiscard]] static Matrix rotation(double degrees);
        /// About an axis through the origin, as JavaFX 21 computes it; no rotation for an axis without length.
        [[nodiscard]] static Matrix rotation(double degrees, geometry::Point3D axis);
        [[nodiscard]] constexpr double getMxx() const { return mxx_; }
        [[nodiscard]] constexpr double getMxy() const { return mxy_; }
        [[nodiscard]] constexpr double getMxz() const { return mxz_; }
        [[nodiscard]] constexpr double getTx() const { return tx_; }
        [[nodiscard]] constexpr double getMyx() const { return myx_; }
        [[nodiscard]] constexpr double getMyy() const { return myy_; }
        [[nodiscard]] constexpr double getMyz() const { return myz_; }
        [[nodiscard]] constexpr double getTy() const { return ty_; }
        [[nodiscard]] constexpr double getMzx() const { return mzx_; }
        [[nodiscard]] constexpr double getMzy() const { return mzy_; }
        [[nodiscard]] constexpr double getMzz() const { return mzz_; }
        [[nodiscard]] constexpr double getTz() const { return tz_; }
        /// Whether the matrix maps the plane z = 0 to itself as a 2D matrix does: z stays as it is.
        [[nodiscard]] constexpr bool is2D() const { return mxz_ == 0 && myz_ == 0 && mzx_ == 0 && mzy_ == 0 && mzz_ == 1 && tz_ == 0; }
        [[nodiscard]] constexpr double determinant() const
        {
            if (is2D())
                return mxx_ * myy_ - mxy_ * myx_;
            return mxx_ * (myy_ * mzz_ - myz_ * mzy_) - mxy_ * (myx_ * mzz_ - myz_ * mzx_) + mxz_ * (myx_ * mzy_ - myy_ * mzx_);
        }
        [[nodiscard]] constexpr bool isIdentity() const { return *this == Matrix(); }
        [[nodiscard]] constexpr bool isTranslation() const
        {
            return mxx_ == 1 && myy_ == 1 && mzz_ == 1 && mxy_ == 0 && myx_ == 0 && mxz_ == 0 && myz_ == 0 && mzx_ == 0 && mzy_ == 0;
        }
        /// Whether axis-aligned rectangles stay axis-aligned rectangles without mirroring.
        [[nodiscard]] constexpr bool isAxisAligned() const { return mxy_ == 0 && myx_ == 0 && mxx_ > 0 && myy_ > 0 && is2D(); }
        /// This matrix applied after @p inner: `(outer * inner)(p) == outer(inner(p))`.
        [[nodiscard]] constexpr Matrix operator*(const Matrix& inner) const
        {
            if (is2D() && inner.is2D())
                return {mxx_ * inner.mxx_ + mxy_ * inner.myx_, mxx_ * inner.mxy_ + mxy_ * inner.myy_, mxx_ * inner.tx_ + mxy_ * inner.ty_ + tx_,
                        myx_ * inner.mxx_ + myy_ * inner.myx_, myx_ * inner.mxy_ + myy_ * inner.myy_, myx_ * inner.tx_ + myy_ * inner.ty_ + ty_};
            return {mxx_ * inner.mxx_ + mxy_ * inner.myx_ + mxz_ * inner.mzx_,
                    mxx_ * inner.mxy_ + mxy_ * inner.myy_ + mxz_ * inner.mzy_,
                    mxx_ * inner.mxz_ + mxy_ * inner.myz_ + mxz_ * inner.mzz_,
                    mxx_ * inner.tx_ + mxy_ * inner.ty_ + mxz_ * inner.tz_ + tx_,
                    myx_ * inner.mxx_ + myy_ * inner.myx_ + myz_ * inner.mzx_,
                    myx_ * inner.mxy_ + myy_ * inner.myy_ + myz_ * inner.mzy_,
                    myx_ * inner.mxz_ + myy_ * inner.myz_ + myz_ * inner.mzz_,
                    myx_ * inner.tx_ + myy_ * inner.ty_ + myz_ * inner.tz_ + ty_,
                    mzx_ * inner.mxx_ + mzy_ * inner.myx_ + mzz_ * inner.mzx_,
                    mzx_ * inner.mxy_ + mzy_ * inner.myy_ + mzz_ * inner.mzy_,
                    mzx_ * inner.mxz_ + mzy_ * inner.myz_ + mzz_ * inner.mzz_,
                    mzx_ * inner.tx_ + mzy_ * inner.ty_ + mzz_ * inner.tz_ + tz_};
        }
        /// A point of the plane z = 0, of which x and y are kept.
        [[nodiscard]] constexpr geometry::Point2D transform(geometry::Point2D p) const
        {
            return {mxx_ * p.getX() + mxy_ * p.getY() + tx_, myx_ * p.getX() + myy_ * p.getY() + ty_};
        }
        [[nodiscard]] constexpr geometry::Point3D transform(geometry::Point3D p) const
        {
            return {mxx_ * p.getX() + mxy_ * p.getY() + mxz_ * p.getZ() + tx_, myx_ * p.getX() + myy_ * p.getY() + myz_ * p.getZ() + ty_,
                    mzx_ * p.getX() + mzy_ * p.getY() + mzz_ * p.getZ() + tz_};
        }
        /// Without the translation.
        [[nodiscard]] constexpr geometry::Point3D deltaTransform(geometry::Point3D p) const
        {
            return {mxx_ * p.getX() + mxy_ * p.getY() + mxz_ * p.getZ(), myx_ * p.getX() + myy_ * p.getY() + myz_ * p.getZ(), mzx_ * p.getX() + mzy_ * p.getY() + mzz_ * p.getZ()};
        }
        /// The box around the transformed corners of @p bounds.
        [[nodiscard]] geometry::Bounds transform(const geometry::Bounds& bounds) const;
        /// Throws NonInvertibleTransformException when the matrix is singular.
        [[nodiscard]] Matrix createInverse() const;
        friend constexpr bool operator==(const Matrix&, const Matrix&) = default;

    private:
        double mxx_ = 1, mxy_ = 0, mxz_ = 0, tx_ = 0, myx_ = 0, myy_ = 1, myz_ = 0, ty_ = 0, mzx_ = 0, mzy_ = 0, mzz_ = 1, tz_ = 0;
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
        [[nodiscard]] static std::shared_ptr<class Affine> affine(double mxx, double mxy, double mxz, double tx, double myx, double myy, double myz, double ty, double mzx, double mzy,
                                                                  double mzz, double tz);
        [[nodiscard]] static std::shared_ptr<class Translate> translate(double x, double y);
        [[nodiscard]] static std::shared_ptr<class Rotate> rotate(double angle, double pivotX, double pivotY);
        [[nodiscard]] static std::shared_ptr<class Scale> scale(double x, double y);
        [[nodiscard]] static std::shared_ptr<class Scale> scale(double x, double y, double pivotX, double pivotY);
        [[nodiscard]] static std::shared_ptr<class Shear> shear(double x, double y);
        [[nodiscard]] static std::shared_ptr<class Shear> shear(double x, double y, double pivotX, double pivotY);

        /// As JavaFX writes it: "Translate [x=1.0, y=2.0, z=0.0]", "Rotate [angle=30.0, pivotX=5.0, ...]"; an Affine
        /// has its matrix in four lines.
        [[nodiscard]] std::string toString() const;

        /// The current value. Not part of JavaFX.
        [[nodiscard]] virtual Matrix toMatrix() const = 0;
        [[nodiscard]] double getMxx() const { return toMatrix().getMxx(); }
        [[nodiscard]] double getMxy() const { return toMatrix().getMxy(); }
        [[nodiscard]] double getMxz() const { return toMatrix().getMxz(); }
        [[nodiscard]] double getTx() const { return toMatrix().getTx(); }
        [[nodiscard]] double getMyx() const { return toMatrix().getMyx(); }
        [[nodiscard]] double getMyy() const { return toMatrix().getMyy(); }
        [[nodiscard]] double getMyz() const { return toMatrix().getMyz(); }
        [[nodiscard]] double getTy() const { return toMatrix().getTy(); }
        [[nodiscard]] double getMzx() const { return toMatrix().getMzx(); }
        [[nodiscard]] double getMzy() const { return toMatrix().getMzy(); }
        [[nodiscard]] double getMzz() const { return toMatrix().getMzz(); }
        [[nodiscard]] double getTz() const { return toMatrix().getTz(); }
        [[nodiscard]] double determinant() const { return toMatrix().determinant(); }
        /// Whether z stays as it is, so that the transform works in the plane.
        [[nodiscard]] bool isType2D() const { return toMatrix().is2D(); }
        [[nodiscard]] bool isIdentity() const { return toMatrix().isIdentity(); }
        [[nodiscard]] beans::property::ReadOnlyBooleanProperty& type2DProperty();
        [[nodiscard]] beans::property::ReadOnlyBooleanProperty& identityProperty();
        [[nodiscard]] double getElement(MatrixType type, int row, int column) const;
        /// Whether no point of @p range ends up further than @p maxDelta from where the other puts it.
        [[nodiscard]] bool similarTo(const Transform& transform, const geometry::Bounds& range, double maxDelta) const;
        /// The 2D types throw std::invalid_argument for a transform that is not 2D, as JavaFX's IllegalArgumentException.
        [[nodiscard]] std::vector<double> toArray(MatrixType type) const;
        [[nodiscard]] std::vector<double> row(MatrixType type, int row) const;
        [[nodiscard]] std::vector<double> column(MatrixType type, int column) const;

        /// This transform applied after @p transform.
        [[nodiscard]] std::shared_ptr<Transform> createConcatenation(const Transform& transform) const;
        [[nodiscard]] std::shared_ptr<Transform> createInverse() const;
        [[nodiscard]] std::shared_ptr<Transform> clone() const;
        /// The operations on 2D points throw std::logic_error for a transform that is not 2D, as JavaFX's
        /// IllegalStateException; the inverse ones throw NonInvertibleTransformException when there is no inverse.
        [[nodiscard]] geometry::Point2D transform(geometry::Point2D p) const;
        [[nodiscard]] geometry::Point2D transform(double x, double y) const { return transform(geometry::Point2D(x, y)); }
        [[nodiscard]] geometry::Point3D transform(geometry::Point3D p) const { return toMatrix().transform(p); }
        [[nodiscard]] geometry::Point3D transform(double x, double y, double z) const { return transform(geometry::Point3D(x, y, z)); }
        [[nodiscard]] geometry::Bounds transform(const geometry::Bounds& bounds) const { return toMatrix().transform(bounds); }
        /// Transforms a vector: the translation does not count.
        [[nodiscard]] geometry::Point2D deltaTransform(geometry::Point2D p) const;
        [[nodiscard]] geometry::Point2D deltaTransform(double x, double y) const { return deltaTransform(geometry::Point2D(x, y)); }
        [[nodiscard]] geometry::Point3D deltaTransform(geometry::Point3D p) const { return toMatrix().deltaTransform(p); }
        [[nodiscard]] geometry::Point3D deltaTransform(double x, double y, double z) const { return deltaTransform(geometry::Point3D(x, y, z)); }
        [[nodiscard]] geometry::Point2D inverseTransform(geometry::Point2D p) const;
        [[nodiscard]] geometry::Point2D inverseTransform(double x, double y) const { return inverseTransform(geometry::Point2D(x, y)); }
        [[nodiscard]] geometry::Point3D inverseTransform(geometry::Point3D p) const { return toMatrix().createInverse().transform(p); }
        [[nodiscard]] geometry::Point3D inverseTransform(double x, double y, double z) const { return inverseTransform(geometry::Point3D(x, y, z)); }
        [[nodiscard]] geometry::Bounds inverseTransform(const geometry::Bounds& bounds) const { return toMatrix().createInverse().transform(bounds); }
        [[nodiscard]] geometry::Point2D inverseDeltaTransform(geometry::Point2D p) const;
        [[nodiscard]] geometry::Point2D inverseDeltaTransform(double x, double y) const { return inverseDeltaTransform(geometry::Point2D(x, y)); }
        [[nodiscard]] geometry::Point3D inverseDeltaTransform(geometry::Point3D p) const { return toMatrix().createInverse().deltaTransform(p); }
        [[nodiscard]] geometry::Point3D inverseDeltaTransform(double x, double y, double z) const { return inverseDeltaTransform(geometry::Point3D(x, y, z)); }
        /// Transforms points given as x, y pairs. Both spans may be the same memory.
        void transform2DPoints(std::span<const double> source, std::span<double> destination) const;
        void inverseTransform2DPoints(std::span<const double> source, std::span<double> destination) const;
        /// @p count points, beginning at the given indexes of the arrays. The ranges may overlap.
        /// @{
        void transform2DPoints(std::span<const double> source, int sourceOffset, std::span<double> destination, int destinationOffset, int count) const;
        void inverseTransform2DPoints(std::span<const double> source, int sourceOffset, std::span<double> destination, int destinationOffset, int count) const;
        void transform3DPoints(std::span<const double> source, int sourceOffset, std::span<double> destination, int destinationOffset, int count) const;
        void inverseTransform3DPoints(std::span<const double> source, int sourceOffset, std::span<double> destination, int destinationOffset, int count) const;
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
            if (type2D_)
                type2D_->set(isType2D());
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
        explicit Translate(double x = 0, double y = 0, double z = 0) : x_(*this, "x", x), y_(*this, "y", y), z_(*this, "z", z) {}
        CNAUI_TRANSFORM_VALUE(X, x)
        CNAUI_TRANSFORM_VALUE(Y, y)
        CNAUI_TRANSFORM_VALUE(Z, z)
        [[nodiscard]] Matrix toMatrix() const override { return getZ() == 0 ? Matrix::translation(getX(), getY()) : Matrix::translation(getX(), getY(), getZ()); }

    private:
        Value x_, y_, z_;
    };

    class Scale final : public Transform
    {
    public:
        Scale() : Scale(1, 1) {}
        Scale(double x, double y) : Scale(x, y, 1, 0, 0, 0) {}
        Scale(double x, double y, double pivotX, double pivotY) : Scale(x, y, 1, pivotX, pivotY, 0) {}
        Scale(double x, double y, double z) : Scale(x, y, z, 0, 0, 0) {}
        Scale(double x, double y, double z, double pivotX, double pivotY, double pivotZ)
            : x_(*this, "x", x), y_(*this, "y", y), z_(*this, "z", z), pivotX_(*this, "pivotX", pivotX), pivotY_(*this, "pivotY", pivotY), pivotZ_(*this, "pivotZ", pivotZ)
        {
        }
        CNAUI_TRANSFORM_VALUE(X, x)
        CNAUI_TRANSFORM_VALUE(Y, y)
        CNAUI_TRANSFORM_VALUE(Z, z)
        CNAUI_TRANSFORM_VALUE(PivotX, pivotX)
        CNAUI_TRANSFORM_VALUE(PivotY, pivotY)
        CNAUI_TRANSFORM_VALUE(PivotZ, pivotZ)
        [[nodiscard]] Matrix toMatrix() const override;

    private:
        Value x_, y_, z_, pivotX_, pivotY_, pivotZ_;
    };

    class Rotate final : public Transform
    {
    public:
        static const geometry::Point3D X_AXIS, Y_AXIS, Z_AXIS;
        Rotate() : Rotate(0) {}
        explicit Rotate(double angle) : Rotate(angle, 0, 0, 0, Z_AXIS) {}
        Rotate(double angle, geometry::Point3D axis) : Rotate(angle, 0, 0, 0, axis) {}
        Rotate(double angle, double pivotX, double pivotY) : Rotate(angle, pivotX, pivotY, 0, Z_AXIS) {}
        Rotate(double angle, double pivotX, double pivotY, double pivotZ) : Rotate(angle, pivotX, pivotY, pivotZ, Z_AXIS) {}
        Rotate(double angle, double pivotX, double pivotY, double pivotZ, geometry::Point3D axis)
            : angle_(*this, "angle", angle), pivotX_(*this, "pivotX", pivotX), pivotY_(*this, "pivotY", pivotY), pivotZ_(*this, "pivotZ", pivotZ), axis_(*this, axis)
        {
        }
        CNAUI_TRANSFORM_VALUE(Angle, angle)
        CNAUI_TRANSFORM_VALUE(PivotX, pivotX)
        CNAUI_TRANSFORM_VALUE(PivotY, pivotY)
        CNAUI_TRANSFORM_VALUE(PivotZ, pivotZ)
        [[nodiscard]] beans::property::ObjectProperty<geometry::Point3D>& axisProperty() { return axis_; }
        [[nodiscard]] geometry::Point3D getAxis() const { return axis_.get(); }
        void setAxis(geometry::Point3D axis) { axis_.set(axis); }
        [[nodiscard]] Matrix toMatrix() const override;

    private:
        class Axis final : public beans::property::ObjectProperty<geometry::Point3D>
        {
        public:
            Axis(Rotate& owner, geometry::Point3D axis) : Property(&owner, "axis", axis), owner_(owner) {}

        protected:
            void invalidated() override
            {
                (void)get();
                owner_.transformChanged();
            }

        private:
            Rotate& owner_;
        };
        Value angle_, pivotX_, pivotY_, pivotZ_;
        Axis axis_;
    };
    inline const geometry::Point3D Rotate::X_AXIS{1, 0, 0}, Rotate::Y_AXIS{0, 1, 0}, Rotate::Z_AXIS{0, 0, 1};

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
        Affine(double mxx, double mxy, double mxz, double tx, double myx, double myy, double myz, double ty, double mzx, double mzy, double mzz, double tz)
            : Affine(Matrix(mxx, mxy, mxz, tx, myx, myy, myz, ty, mzx, mzy, mzz, tz))
        {
        }
        /// The elements of a matrix of @p type from @p offset on; throws std::invalid_argument for a 4×4 matrix whose
        /// last row is not that of an affine one, and std::out_of_range when the array is too short.
        Affine(std::span<const double> matrix, MatrixType type, int offset) : Affine(fromArray(matrix, type, offset)) {}
        explicit Affine(const Transform& transform) : Affine(transform.toMatrix()) {}
        Affine(const Affine& other) : Affine(other.toMatrix()) {}
        explicit Affine(const Matrix& m)
            : mxx_(*this, "mxx", m.getMxx()), mxy_(*this, "mxy", m.getMxy()), mxz_(*this, "mxz", m.getMxz()), tx_(*this, "tx", m.getTx()), myx_(*this, "myx", m.getMyx()),
              myy_(*this, "myy", m.getMyy()), myz_(*this, "myz", m.getMyz()), ty_(*this, "ty", m.getTy()), mzx_(*this, "mzx", m.getMzx()), mzy_(*this, "mzy", m.getMzy()),
              mzz_(*this, "mzz", m.getMzz()), tz_(*this, "tz", m.getTz())
        {
        }
        CNAUI_TRANSFORM_VALUE(Mxx, mxx)
        CNAUI_TRANSFORM_VALUE(Mxy, mxy)
        CNAUI_TRANSFORM_VALUE(Mxz, mxz)
        CNAUI_TRANSFORM_VALUE(Tx, tx)
        CNAUI_TRANSFORM_VALUE(Myx, myx)
        CNAUI_TRANSFORM_VALUE(Myy, myy)
        CNAUI_TRANSFORM_VALUE(Myz, myz)
        CNAUI_TRANSFORM_VALUE(Ty, ty)
        CNAUI_TRANSFORM_VALUE(Mzx, mzx)
        CNAUI_TRANSFORM_VALUE(Mzy, mzy)
        CNAUI_TRANSFORM_VALUE(Mzz, mzz)
        CNAUI_TRANSFORM_VALUE(Tz, tz)
        [[nodiscard]] Matrix toMatrix() const override
        {
            return {getMxx(), getMxy(), getMxz(), getTx(), getMyx(), getMyy(), getMyz(), getTy(), getMzx(), getMzy(), getMzz(), getTz()};
        }

        /// Throws std::invalid_argument for a 2D type of a transform that is not 2D, and for a value that an affine
        /// matrix cannot have (in the last row of a 4×4 matrix, or out of the plane in a 2D type).
        void setElement(MatrixType type, int row, int column, double value);
        void setToTransform(const Transform& transform) { assign(transform.toMatrix()); }
        void setToTransform(double mxx, double mxy, double tx, double myx, double myy, double ty) { assign({mxx, mxy, tx, myx, myy, ty}); }
        void setToTransform(double mxx, double mxy, double mxz, double tx, double myx, double myy, double myz, double ty, double mzx, double mzy, double mzz, double tz)
        {
            assign({mxx, mxy, mxz, tx, myx, myy, myz, ty, mzx, mzy, mzz, tz});
        }
        void setToTransform(std::span<const double> matrix, MatrixType type, int offset) { assign(fromArray(matrix, type, offset)); }
        void setToIdentity() { assign({}); }
        /// Throws NonInvertibleTransformException and changes nothing when there is no inverse.
        void invert() { assign(toMatrix().createInverse()); }

        /// Lets @p transform happen before this one.
        void append(const Transform& transform) { append(transform.toMatrix()); }
        void append(double mxx, double mxy, double tx, double myx, double myy, double ty) { append(Matrix(mxx, mxy, tx, myx, myy, ty)); }
        void append(double mxx, double mxy, double mxz, double tx, double myx, double myy, double myz, double ty, double mzx, double mzy, double mzz, double tz)
        {
            append(Matrix(mxx, mxy, mxz, tx, myx, myy, myz, ty, mzx, mzy, mzz, tz));
        }
        void append(std::span<const double> matrix, MatrixType type, int offset) { append(fromArray(matrix, type, offset)); }
        /// Lets @p transform happen after this one.
        void prepend(const Transform& transform) { prepend(transform.toMatrix()); }
        void prepend(double mxx, double mxy, double tx, double myx, double myy, double ty) { prepend(Matrix(mxx, mxy, tx, myx, myy, ty)); }
        void prepend(double mxx, double mxy, double mxz, double tx, double myx, double myy, double myz, double ty, double mzx, double mzy, double mzz, double tz)
        {
            prepend(Matrix(mxx, mxy, mxz, tx, myx, myy, myz, ty, mzx, mzy, mzz, tz));
        }
        void prepend(std::span<const double> matrix, MatrixType type, int offset) { prepend(fromArray(matrix, type, offset)); }
        void appendTranslation(double x, double y) { append(Matrix::translation(x, y)); }
        void appendTranslation(double x, double y, double z) { append(Matrix::translation(x, y, z)); }
        void prependTranslation(double x, double y) { prepend(Matrix::translation(x, y)); }
        void prependTranslation(double x, double y, double z) { prepend(Matrix::translation(x, y, z)); }
        void appendScale(double x, double y, double pivotX = 0, double pivotY = 0) { append(Scale(x, y, pivotX, pivotY)); }
        void appendScale(double x, double y, geometry::Point2D pivot) { appendScale(x, y, pivot.getX(), pivot.getY()); }
        void appendScale(double x, double y, double z) { append(Scale(x, y, z)); }
        void appendScale(double x, double y, double z, double pivotX, double pivotY, double pivotZ) { append(Scale(x, y, z, pivotX, pivotY, pivotZ)); }
        void appendScale(double x, double y, double z, geometry::Point3D pivot) { appendScale(x, y, z, pivot.getX(), pivot.getY(), pivot.getZ()); }
        void prependScale(double x, double y, double pivotX = 0, double pivotY = 0) { prepend(Scale(x, y, pivotX, pivotY)); }
        void prependScale(double x, double y, geometry::Point2D pivot) { prependScale(x, y, pivot.getX(), pivot.getY()); }
        void prependScale(double x, double y, double z) { prepend(Scale(x, y, z)); }
        void prependScale(double x, double y, double z, double pivotX, double pivotY, double pivotZ) { prepend(Scale(x, y, z, pivotX, pivotY, pivotZ)); }
        void prependScale(double x, double y, double z, geometry::Point3D pivot) { prependScale(x, y, z, pivot.getX(), pivot.getY(), pivot.getZ()); }
        void appendShear(double x, double y, double pivotX = 0, double pivotY = 0) { append(Shear(x, y, pivotX, pivotY)); }
        void appendShear(double x, double y, geometry::Point2D pivot) { appendShear(x, y, pivot.getX(), pivot.getY()); }
        void prependShear(double x, double y, double pivotX = 0, double pivotY = 0) { prepend(Shear(x, y, pivotX, pivotY)); }
        void prependShear(double x, double y, geometry::Point2D pivot) { prependShear(x, y, pivot.getX(), pivot.getY()); }
        void appendRotation(double angle, double pivotX = 0, double pivotY = 0) { append(Rotate(angle, pivotX, pivotY)); }
        void appendRotation(double angle, geometry::Point2D pivot) { appendRotation(angle, pivot.getX(), pivot.getY()); }
        void appendRotation(double angle, double pivotX, double pivotY, double pivotZ, double axisX, double axisY, double axisZ)
        {
            append(Rotate(angle, pivotX, pivotY, pivotZ, geometry::Point3D(axisX, axisY, axisZ)));
        }
        void appendRotation(double angle, double pivotX, double pivotY, double pivotZ, geometry::Point3D axis) { append(Rotate(angle, pivotX, pivotY, pivotZ, axis)); }
        void appendRotation(double angle, geometry::Point3D pivot, geometry::Point3D axis) { appendRotation(angle, pivot.getX(), pivot.getY(), pivot.getZ(), axis); }
        void prependRotation(double angle, double pivotX = 0, double pivotY = 0) { prepend(Rotate(angle, pivotX, pivotY)); }
        void prependRotation(double angle, geometry::Point2D pivot) { prependRotation(angle, pivot.getX(), pivot.getY()); }
        void prependRotation(double angle, double pivotX, double pivotY, double pivotZ, double axisX, double axisY, double axisZ)
        {
            prepend(Rotate(angle, pivotX, pivotY, pivotZ, geometry::Point3D(axisX, axisY, axisZ)));
        }
        void prependRotation(double angle, double pivotX, double pivotY, double pivotZ, geometry::Point3D axis) { prepend(Rotate(angle, pivotX, pivotY, pivotZ, axis)); }
        void prependRotation(double angle, geometry::Point3D pivot, geometry::Point3D axis) { prependRotation(angle, pivot.getX(), pivot.getY(), pivot.getZ(), axis); }

    protected:
        void transformChanged() override
        {
            if (!assigning_)
                Transform::transformChanged();
        }

    private:
        [[nodiscard]] static Matrix fromArray(std::span<const double> matrix, MatrixType type, int offset);
        void append(const Matrix& m) { assign(toMatrix() * m); }
        void prepend(const Matrix& m) { assign(m * toMatrix()); }
        void assign(const Matrix& m);
        Value mxx_, mxy_, mxz_, tx_, myx_, myy_, myz_, ty_, mzx_, mzy_, mzz_, tz_;
        bool assigning_ = false;
    };
#undef CNAUI_TRANSFORM_VALUE
}
