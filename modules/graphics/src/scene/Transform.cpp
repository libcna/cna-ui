// SPDX-License-Identifier: MIT
#include "CNAUI/scene/transform/Transform.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>
#include <string>

#include "CNAUI/detail/JavaFormat.hpp"

namespace cnaui::scene::transform
{
    Matrix Matrix::rotation(double degrees)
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

    Matrix Matrix::rotation(double degrees, geometry::Point3D axis)
    {
        const geometry::Point3D a = axis.normalize();
        if (a == geometry::Point3D())
            return {};
        if (a == geometry::Point3D(0, 0, 1))
            return rotation(degrees);
        // As JavaFX 21 computes it (tools/javafx-probes/Transform3DLab): the rotation about a unit axis, with the cosine
        // and sine of the angle as they are, also for quarter turns.
        const double radians = degrees * std::numbers::pi / 180.0;
        const double c = std::cos(radians), s = std::sin(radians), t = 1 - c;
        const double x = a.getX(), y = a.getY(), z = a.getZ();
        return {c + x * x * t, x * y * t - z * s, x * z * t + y * s, 0, y * x * t + z * s, c + y * y * t, y * z * t - x * s, 0, z * x * t - y * s, z * y * t + x * s, c + z * z * t, 0};
    }

    geometry::Bounds Matrix::transform(const geometry::Bounds& b) const
    {
        if (b.isEmpty())
            return b;
        if (is2D() && b.getMinZ() == 0 && b.getDepth() == 0)
        {
            const geometry::Point2D corners[] = {transform(geometry::Point2D{b.getMinX(), b.getMinY()}), transform(geometry::Point2D{b.getMaxX(), b.getMinY()}),
                                                 transform(geometry::Point2D{b.getMinX(), b.getMaxY()}), transform(geometry::Point2D{b.getMaxX(), b.getMaxY()})};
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
        const geometry::Point3D first = transform(geometry::Point3D(b.getMinX(), b.getMinY(), b.getMinZ()));
        double x0 = first.getX(), y0 = first.getY(), z0 = first.getZ(), x1 = x0, y1 = y0, z1 = z0;
        for (const double x : {b.getMinX(), b.getMaxX()})
            for (const double y : {b.getMinY(), b.getMaxY()})
                for (const double z : {b.getMinZ(), b.getMaxZ()})
                {
                    const geometry::Point3D p = transform(geometry::Point3D(x, y, z));
                    x0 = std::min(x0, p.getX());
                    y0 = std::min(y0, p.getY());
                    z0 = std::min(z0, p.getZ());
                    x1 = std::max(x1, p.getX());
                    y1 = std::max(y1, p.getY());
                    z1 = std::max(z1, p.getZ());
                }
        return geometry::Bounds::ofCorners(x0, y0, z0, x1, y1, z1);
    }

    Matrix Matrix::createInverse() const
    {
        const double d = determinant();
        if (d == 0.0)
            throw NonInvertibleTransformException("Determinant is 0"); // as JavaFX 21 words it
        if (!std::isfinite(d))
            throw NonInvertibleTransformException("Determinant is " + cnaui::detail::javaText(d));
        if (is2D())
        {
            const double a = myy_ / d, b = -mxy_ / d, c = -myx_ / d, e = mxx_ / d;
            return {a, b, 0.0 - (a * tx_ + b * ty_), c, e, 0.0 - (c * tx_ + e * ty_)}; // 0.0, not -0.0, where nothing is moved
        }
        // The inverse of the linear part by its cofactors, and the translation moved back.
        const double ixx = (myy_ * mzz_ - myz_ * mzy_) / d, ixy = (mxz_ * mzy_ - mxy_ * mzz_) / d, ixz = (mxy_ * myz_ - mxz_ * myy_) / d;
        const double iyx = (myz_ * mzx_ - myx_ * mzz_) / d, iyy = (mxx_ * mzz_ - mxz_ * mzx_) / d, iyz = (mxz_ * myx_ - mxx_ * myz_) / d;
        const double izx = (myx_ * mzy_ - myy_ * mzx_) / d, izy = (mxy_ * mzx_ - mxx_ * mzy_) / d, izz = (mxx_ * myy_ - mxy_ * myx_) / d;
        return {ixx, ixy, ixz, 0.0 - (ixx * tx_ + ixy * ty_ + ixz * tz_), iyx, iyy, iyz, 0.0 - (iyx * tx_ + iyy * ty_ + iyz * tz_),
                izx, izy, izz, 0.0 - (izx * tx_ + izy * ty_ + izz * tz_)};
    }

    // As JavaFX 21 (Transform3DLab): the pivot stays where it is, so the translation is (1 - factor) * pivot, which is
    // -0.0 for a factor above 1 and the pivot 0.
    Matrix Scale::toMatrix() const
    {
        const double x = getX(), y = getY(), z = getZ();
        const Matrix m(x, 0, 0, (1 - x) * getPivotX(), 0, y, 0, (1 - y) * getPivotY(), 0, 0, z, (1 - z) * getPivotZ());
        return m.is2D() ? Matrix(m.getMxx(), 0, m.getTx(), 0, m.getMyy(), m.getTy()) : m;
    }

    Matrix Rotate::toMatrix() const
    {
        const Matrix turn = Matrix::rotation(getAngle(), getAxis());
        if (turn.is2D())
            return Matrix::translation(getPivotX(), getPivotY()) * turn * Matrix::translation(-getPivotX(), -getPivotY());
        return Matrix::translation(getPivotX(), getPivotY(), getPivotZ()) * turn * Matrix::translation(-getPivotX(), -getPivotY(), -getPivotZ());
    }

    std::shared_ptr<Affine> Transform::affine(double mxx, double myx, double mxy, double myy, double tx, double ty) { return std::make_shared<Affine>(mxx, mxy, tx, myx, myy, ty); }
    std::shared_ptr<Affine> Transform::affine(double mxx, double mxy, double mxz, double tx, double myx, double myy, double myz, double ty, double mzx, double mzy, double mzz,
                                              double tz)
    {
        return std::make_shared<Affine>(mxx, mxy, mxz, tx, myx, myy, myz, ty, mzx, mzy, mzz, tz);
    }
    std::shared_ptr<Translate> Transform::translate(double x, double y) { return std::make_shared<Translate>(x, y); }
    std::shared_ptr<Rotate> Transform::rotate(double angle, double pivotX, double pivotY) { return std::make_shared<Rotate>(angle, pivotX, pivotY); }
    std::shared_ptr<Scale> Transform::scale(double x, double y) { return std::make_shared<Scale>(x, y); }
    std::shared_ptr<Scale> Transform::scale(double x, double y, double pivotX, double pivotY) { return std::make_shared<Scale>(x, y, pivotX, pivotY); }
    std::shared_ptr<Shear> Transform::shear(double x, double y) { return std::make_shared<Shear>(x, y); }
    std::shared_ptr<Shear> Transform::shear(double x, double y, double pivotX, double pivotY) { return std::make_shared<Shear>(x, y, pivotX, pivotY); }

    // As in JavaFX, the result is of the kind of this transform where that kind can hold it: two translations give a
    // Translate, two rotations about the same axis and pivot a Rotate. Everything else is an Affine with the same matrix.
    std::shared_ptr<Transform> Transform::createConcatenation(const Transform& other) const
    {
        if (const auto* t = dynamic_cast<const Translate*>(this))
            if (const auto* u = dynamic_cast<const Translate*>(&other))
                return std::make_shared<Translate>(t->getX() + u->getX(), t->getY() + u->getY(), t->getZ() + u->getZ());
        if (const auto* s = dynamic_cast<const Scale*>(this))
            if (const auto* u = dynamic_cast<const Scale*>(&other);
                u != nullptr && s->getPivotX() == u->getPivotX() && s->getPivotY() == u->getPivotY() && s->getPivotZ() == u->getPivotZ())
                return std::make_shared<Scale>(s->getX() * u->getX(), s->getY() * u->getY(), s->getZ() * u->getZ(), s->getPivotX(), s->getPivotY(), s->getPivotZ());
        if (const auto* r = dynamic_cast<const Rotate*>(this))
            if (const auto* u = dynamic_cast<const Rotate*>(&other); u != nullptr && r->getPivotX() == u->getPivotX() && r->getPivotY() == u->getPivotY() &&
                                                                     r->getPivotZ() == u->getPivotZ() && r->getAxis() == u->getAxis())
                return std::make_shared<Rotate>(r->getAngle() + u->getAngle(), r->getPivotX(), r->getPivotY(), r->getPivotZ(), r->getAxis());
        return std::make_shared<Affine>(toMatrix() * other.toMatrix());
    }
    std::shared_ptr<Transform> Transform::createInverse() const
    {
        if (const auto* t = dynamic_cast<const Translate*>(this))
            return std::make_shared<Translate>(0.0 - t->getX(), 0.0 - t->getY(), 0.0 - t->getZ()); // 0.0, not -0.0, as JavaFX 21 has it
        if (const auto* r = dynamic_cast<const Rotate*>(this))
            return std::make_shared<Rotate>(-r->getAngle(), r->getPivotX(), r->getPivotY(), r->getPivotZ(), r->getAxis());
        if (const auto* s = dynamic_cast<const Scale*>(this))
        {
            if (s->getX() == 0 || s->getY() == 0 || s->getZ() == 0)
                throw NonInvertibleTransformException("Zero scale is not invertible");
            return std::make_shared<Scale>(1 / s->getX(), 1 / s->getY(), 1 / s->getZ(), s->getPivotX(), s->getPivotY(), s->getPivotZ());
        }
        return std::make_shared<Affine>(toMatrix().createInverse());
    }
    std::shared_ptr<Transform> Transform::clone() const
    {
        if (const auto* t = dynamic_cast<const Translate*>(this))
            return std::make_shared<Translate>(t->getX(), t->getY(), t->getZ());
        if (const auto* r = dynamic_cast<const Rotate*>(this))
            return std::make_shared<Rotate>(r->getAngle(), r->getPivotX(), r->getPivotY(), r->getPivotZ(), r->getAxis());
        if (const auto* s = dynamic_cast<const Scale*>(this))
            return std::make_shared<Scale>(s->getX(), s->getY(), s->getZ(), s->getPivotX(), s->getPivotY(), s->getPivotZ());
        if (const auto* h = dynamic_cast<const Shear*>(this))
            return std::make_shared<Shear>(h->getX(), h->getY(), h->getPivotX(), h->getPivotY());
        return std::make_shared<Affine>(toMatrix());
    }

    namespace
    {
        /// The matrix of a transform that 2D points may go through: as JavaFX 21, an IllegalStateException otherwise.
        Matrix flat(const Matrix& m, bool several = false)
        {
            if (!m.is2D())
                throw std::logic_error(several ? "Cannot transform 2D points with a 3D transform" : "Cannot transform 2D point with a 3D transform");
            return m;
        }
        geometry::Point2D turn(const Matrix& m, geometry::Point2D p) { return {m.getMxx() * p.getX() + m.getMxy() * p.getY(), m.getMyx() * p.getX() + m.getMyy() * p.getY()}; }
        void convert(const Matrix& m, std::span<const double> source, std::span<double> destination)
        {
            if (source.size() % 2 != 0 || destination.size() < source.size())
                throw std::out_of_range("Transform: the arrays do not fit");
            for (std::size_t i = 0; i < source.size(); i += 2)
            {
                const auto p = m.transform(geometry::Point2D(source[i], source[i + 1]));
                destination[i] = p.getX();
                destination[i + 1] = p.getY();
            }
        }
    }
    geometry::Point2D Transform::transform(geometry::Point2D p) const { return flat(toMatrix()).transform(p); }
    geometry::Point2D Transform::deltaTransform(geometry::Point2D p) const { return turn(flat(toMatrix()), p); }
    geometry::Point2D Transform::inverseTransform(geometry::Point2D p) const { return flat(toMatrix()).createInverse().transform(p); }
    geometry::Point2D Transform::inverseDeltaTransform(geometry::Point2D p) const { return turn(flat(toMatrix()).createInverse(), p); }
    void Transform::transform2DPoints(std::span<const double> source, std::span<double> destination) const { convert(flat(toMatrix(), true), source, destination); }
    void Transform::inverseTransform2DPoints(std::span<const double> source, std::span<double> destination) const
    {
        convert(flat(toMatrix(), true).createInverse(), source, destination);
    }

    namespace
    {
        /// @p count points of @p dimensions coordinates each; the ranges may overlap.
        void convertPart(const Matrix& matrix, int dimensions, std::span<const double> source, int sourceOffset, std::span<double> destination, int destinationOffset, int count)
        {
            const auto length = static_cast<std::size_t>(dimensions) * static_cast<std::size_t>(std::max(count, 0));
            const auto fits = [count, length](std::size_t size, int offset) { return offset >= 0 && count >= 0 && static_cast<std::size_t>(offset) + length <= size; };
            if (!fits(source.size(), sourceOffset) || !fits(destination.size(), destinationOffset))
                throw std::out_of_range("Transform: the points exceed the array");
            const auto from = source.subspan(static_cast<std::size_t>(sourceOffset), length);
            const std::vector<double> copy(from.begin(), from.end());
            auto to = destination.subspan(static_cast<std::size_t>(destinationOffset), length);
            if (dimensions == 2)
                return convert(matrix, copy, to);
            for (std::size_t i = 0; i < copy.size(); i += 3)
            {
                const auto p = matrix.transform(geometry::Point3D(copy[i], copy[i + 1], copy[i + 2]));
                to[i] = p.getX();
                to[i + 1] = p.getY();
                to[i + 2] = p.getZ();
            }
        }
    }
    void Transform::transform2DPoints(std::span<const double> source, int sourceOffset, std::span<double> destination, int destinationOffset, int count) const
    {
        convertPart(flat(toMatrix(), true), 2, source, sourceOffset, destination, destinationOffset, count);
    }
    void Transform::inverseTransform2DPoints(std::span<const double> source, int sourceOffset, std::span<double> destination, int destinationOffset, int count) const
    {
        convertPart(flat(toMatrix(), true).createInverse(), 2, source, sourceOffset, destination, destinationOffset, count);
    }
    void Transform::transform3DPoints(std::span<const double> source, int sourceOffset, std::span<double> destination, int destinationOffset, int count) const
    {
        convertPart(toMatrix(), 3, source, sourceOffset, destination, destinationOffset, count);
    }
    void Transform::inverseTransform3DPoints(std::span<const double> source, int sourceOffset, std::span<double> destination, int destinationOffset, int count) const
    {
        convertPart(toMatrix().createInverse(), 3, source, sourceOffset, destination, destinationOffset, count);
    }

    bool Transform::similarTo(const Transform& other, const geometry::Bounds& range, double maxDelta) const
    {
        // The distance is a convex function of the point, so it is largest in a corner.
        const Matrix a = toMatrix(), b = other.toMatrix();
        for (const double x : {range.getMinX(), range.getMaxX()})
            for (const double y : {range.getMinY(), range.getMaxY()})
                for (const double z : {range.getMinZ(), range.getMaxZ()})
                    if (a.transform(geometry::Point3D(x, y, z)).distance(b.transform(geometry::Point3D(x, y, z))) > maxDelta)
                        return false;
        return true;
    }
    std::vector<double> Transform::toArray(MatrixType type) const
    {
        const Matrix m = toMatrix();
        if (type.is2D() && !m.is2D())
            throw std::invalid_argument("Cannot access 2D matrix for a 3D transform");
        switch (type)
        {
            case MatrixType::MT_2D_2x3: return {m.getMxx(), m.getMxy(), m.getTx(), m.getMyx(), m.getMyy(), m.getTy()};
            case MatrixType::MT_2D_3x3: return {m.getMxx(), m.getMxy(), m.getTx(), m.getMyx(), m.getMyy(), m.getTy(), 0, 0, 1};
            case MatrixType::MT_3D_3x4: return {m.getMxx(), m.getMxy(), m.getMxz(), m.getTx(), m.getMyx(), m.getMyy(), m.getMyz(), m.getTy(), m.getMzx(), m.getMzy(), m.getMzz(), m.getTz()};
            case MatrixType::MT_3D_4x4: break;
        }
        return {m.getMxx(), m.getMxy(), m.getMxz(), m.getTx(), m.getMyx(), m.getMyy(), m.getMyz(), m.getTy(), m.getMzx(), m.getMzy(), m.getMzz(), m.getTz(), 0, 0, 0, 1};
    }
    std::vector<double> Transform::row(MatrixType type, int row) const
    {
        const auto all = toArray(type);
        const int width = type.columns();
        if (row < 0 || row >= static_cast<int>(all.size()) / width)
            throw std::out_of_range("Transform::row");
        return {all.begin() + row * width, all.begin() + (row + 1) * width};
    }
    std::vector<double> Transform::column(MatrixType type, int column) const
    {
        const auto all = toArray(type);
        const int width = type.columns();
        if (column < 0 || column >= width)
            throw std::out_of_range("Transform::column");
        std::vector<double> result;
        for (std::size_t i = static_cast<std::size_t>(column); i < all.size(); i += static_cast<std::size_t>(width))
            result.push_back(all[i]);
        return result;
    }

    double Transform::getElement(MatrixType type, int row, int column) const
    {
        if (row < 0 || row >= type.rows() || column < 0 || column >= type.columns())
            throw std::out_of_range("Transform::getElement");
        if (type.is2D() && !isType2D())
            throw std::invalid_argument("Cannot access 2D matrix of a 3D transform");
        return toArray(type)[static_cast<std::size_t>(row * type.columns() + column)];
    }
    beans::property::ReadOnlyBooleanProperty& Transform::type2DProperty()
    {
        if (!type2D_)
            type2D_ = std::make_unique<beans::property::ReadOnlyBooleanWrapper>(this, "type2D", isType2D());
        return *type2D_;
    }
    beans::property::ReadOnlyBooleanProperty& Transform::identityProperty()
    {
        if (!identity_)
            identity_ = std::make_unique<beans::property::ReadOnlyBooleanWrapper>(this, "identity", isIdentity());
        return *identity_;
    }

    namespace
    {
        std::string typeName(MatrixType type)
        {
            switch (type)
            {
                case MatrixType::MT_2D_2x3: return "MT_2D_2x3";
                case MatrixType::MT_2D_3x3: return "MT_2D_3x3";
                case MatrixType::MT_3D_3x4: return "MT_3D_3x4";
                case MatrixType::MT_3D_4x4: break;
            }
            return "MT_3D_4x4";
        }
        /// The matrix of the elements of @p type, row by row; the last row of a square type must be that of an
        /// affine matrix.
        Matrix ofElements(const std::vector<double>& e, MatrixType type)
        {
            const auto at = [&](int r, int c) { return e[static_cast<std::size_t>(r * type.columns() + c)]; };
            if (type.is2D())
                return {at(0, 0), at(0, 1), at(0, 2), at(1, 0), at(1, 1), at(1, 2)};
            return {at(0, 0), at(0, 1), at(0, 2), at(0, 3), at(1, 0), at(1, 1), at(1, 2), at(1, 3), at(2, 0), at(2, 1), at(2, 2), at(2, 3)};
        }
        /// Whether the row below the affine part, if the type has one, is 0, 0, (0,) 1.
        bool affineLastRow(const std::vector<double>& e, MatrixType type)
        {
            if (type != MatrixType::MT_2D_3x3 && type != MatrixType::MT_3D_4x4)
                return true;
            const int columns = type.columns();
            for (int c = 0; c < columns; ++c)
                if (e[static_cast<std::size_t>((type.rows() - 1) * columns + c)] != (c == columns - 1 ? 1.0 : 0.0))
                    return false;
            return true;
        }
    }

    Matrix Affine::fromArray(std::span<const double> matrix, MatrixType type, int offset)
    {
        const auto count = static_cast<std::size_t>(type.elements());
        if (offset < 0 || static_cast<std::size_t>(offset) + count > matrix.size())
            throw std::out_of_range("Affine: the matrix exceeds the array");
        const std::vector<double> e(matrix.begin() + offset, matrix.begin() + offset + static_cast<std::ptrdiff_t>(count));
        if (!affineLastRow(e, type))
            throw std::invalid_argument("The matrix is not affine");
        return ofElements(e, type);
    }

    void Affine::setElement(MatrixType type, int row, int column, double value)
    {
        if (row < 0 || row >= type.rows() || column < 0 || column >= type.columns())
            throw std::out_of_range("Affine::setElement");
        if (type.is2D() && !isType2D())
            throw std::invalid_argument("Cannot access 2D matrix of a 3D transform");
        auto elements = toArray(type);
        elements[static_cast<std::size_t>(row * type.columns() + column)] = value;
        if (!affineLastRow(elements, type))
            throw std::invalid_argument("Cannot set affine matrix " + typeName(type) + " element [" + std::to_string(row) + ", " + std::to_string(column) + "] to " +
                                        cnaui::detail::javaText(value));
        assign(ofElements(elements, type));
    }

    void Affine::assign(const Matrix& m)
    {
        if (m == toMatrix())
            return;
        assigning_ = true;
        try
        {
            setMxx(m.getMxx());
            setMxy(m.getMxy());
            setMxz(m.getMxz());
            setTx(m.getTx());
            setMyx(m.getMyx());
            setMyy(m.getMyy());
            setMyz(m.getMyz());
            setTy(m.getTy());
            setMzx(m.getMzx());
            setMzy(m.getMzy());
            setMzz(m.getMzz());
            setTz(m.getTz());
        }
        catch (...) // an element is bound
        {
            assigning_ = false;
            throw;
        }
        assigning_ = false;
        transformChanged();
    }
}
