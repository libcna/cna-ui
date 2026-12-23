// SPDX-License-Identifier: MIT
#include "CNAUI/scene/transform/Transform.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>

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

    geometry::Bounds Matrix::transform(const geometry::Bounds& b) const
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

    Matrix Matrix::createInverse() const
    {
        const double d = determinant();
        if (d == 0.0 || !std::isfinite(d))
            throw NonInvertibleTransformException("The matrix is not invertible");
        const double a = myy_ / d, b = -mxy_ / d, c = -myx_ / d, e = mxx_ / d;
        return {a, b, 0.0 - (a * tx_ + b * ty_), c, e, 0.0 - (c * tx_ + e * ty_)}; // 0.0, not -0.0, where nothing is moved
    }

    Matrix Scale::toMatrix() const
    {
        return Matrix::translation(getPivotX(), getPivotY()) * Matrix::scaling(getX(), getY()) * Matrix::translation(-getPivotX(), -getPivotY());
    }

    Matrix Rotate::toMatrix() const
    {
        return Matrix::translation(getPivotX(), getPivotY()) * Matrix::rotation(getAngle()) * Matrix::translation(-getPivotX(), -getPivotY());
    }

    std::shared_ptr<Affine> Transform::affine(double mxx, double myx, double mxy, double myy, double tx, double ty) { return std::make_shared<Affine>(mxx, mxy, tx, myx, myy, ty); }
    std::shared_ptr<Translate> Transform::translate(double x, double y) { return std::make_shared<Translate>(x, y); }
    std::shared_ptr<Rotate> Transform::rotate(double angle, double pivotX, double pivotY) { return std::make_shared<Rotate>(angle, pivotX, pivotY); }
    std::shared_ptr<Scale> Transform::scale(double x, double y) { return std::make_shared<Scale>(x, y); }
    std::shared_ptr<Scale> Transform::scale(double x, double y, double pivotX, double pivotY) { return std::make_shared<Scale>(x, y, pivotX, pivotY); }
    std::shared_ptr<Shear> Transform::shear(double x, double y) { return std::make_shared<Shear>(x, y); }
    std::shared_ptr<Shear> Transform::shear(double x, double y, double pivotX, double pivotY) { return std::make_shared<Shear>(x, y, pivotX, pivotY); }

    // As in JavaFX, the result is of the kind of this transform where that kind can hold it: two translations give a
    // Translate, the inverse of a Rotate is a Rotate. Everything else is an Affine with the same matrix.
    std::shared_ptr<Transform> Transform::createConcatenation(const Transform& other) const
    {
        if (const auto* t = dynamic_cast<const Translate*>(this))
            if (const auto* u = dynamic_cast<const Translate*>(&other))
                return std::make_shared<Translate>(t->getX() + u->getX(), t->getY() + u->getY());
        if (const auto* s = dynamic_cast<const Scale*>(this))
            if (const auto* u = dynamic_cast<const Scale*>(&other); u != nullptr && s->getPivotX() == u->getPivotX() && s->getPivotY() == u->getPivotY())
                return std::make_shared<Scale>(s->getX() * u->getX(), s->getY() * u->getY(), s->getPivotX(), s->getPivotY());
        if (const auto* r = dynamic_cast<const Rotate*>(this))
            if (const auto* u = dynamic_cast<const Rotate*>(&other); u != nullptr && r->getPivotX() == u->getPivotX() && r->getPivotY() == u->getPivotY())
                return std::make_shared<Rotate>(r->getAngle() + u->getAngle(), r->getPivotX(), r->getPivotY());
        return std::make_shared<Affine>(toMatrix() * other.toMatrix());
    }
    std::shared_ptr<Transform> Transform::createInverse() const
    {
        if (const auto* t = dynamic_cast<const Translate*>(this))
            return std::make_shared<Translate>(-t->getX(), -t->getY());
        if (const auto* r = dynamic_cast<const Rotate*>(this))
            return std::make_shared<Rotate>(-r->getAngle(), r->getPivotX(), r->getPivotY());
        if (const auto* s = dynamic_cast<const Scale*>(this); s != nullptr && s->getX() != 0 && s->getY() != 0)
            return std::make_shared<Scale>(1 / s->getX(), 1 / s->getY(), s->getPivotX(), s->getPivotY());
        return std::make_shared<Affine>(toMatrix().createInverse());
    }
    std::shared_ptr<Transform> Transform::clone() const
    {
        if (const auto* t = dynamic_cast<const Translate*>(this))
            return std::make_shared<Translate>(t->getX(), t->getY());
        if (const auto* r = dynamic_cast<const Rotate*>(this))
            return std::make_shared<Rotate>(r->getAngle(), r->getPivotX(), r->getPivotY());
        if (const auto* s = dynamic_cast<const Scale*>(this))
            return std::make_shared<Scale>(s->getX(), s->getY(), s->getPivotX(), s->getPivotY());
        if (const auto* h = dynamic_cast<const Shear*>(this))
            return std::make_shared<Shear>(h->getX(), h->getY(), h->getPivotX(), h->getPivotY());
        return std::make_shared<Affine>(toMatrix());
    }

    namespace
    {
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
    geometry::Point2D Transform::deltaTransform(geometry::Point2D p) const { return turn(toMatrix(), p); }
    geometry::Point2D Transform::inverseDeltaTransform(geometry::Point2D p) const { return turn(toMatrix().createInverse(), p); }
    void Transform::transform2DPoints(std::span<const double> source, std::span<double> destination) const { convert(toMatrix(), source, destination); }
    void Transform::inverseTransform2DPoints(std::span<const double> source, std::span<double> destination) const { convert(toMatrix().createInverse(), source, destination); }

    namespace
    {
        void convertPart(const Matrix& matrix, std::span<const double> source, int sourceOffset, std::span<double> destination, int destinationOffset, int count)
        {
            const auto fits = [count](std::size_t size, int offset) { return offset >= 0 && count >= 0 && static_cast<std::size_t>(offset) + 2 * static_cast<std::size_t>(count) <= size; };
            if (!fits(source.size(), sourceOffset) || !fits(destination.size(), destinationOffset))
                throw std::out_of_range("Transform: the points exceed the array");
            const auto from = source.subspan(static_cast<std::size_t>(sourceOffset), 2 * static_cast<std::size_t>(count));
            const std::vector<double> copy(from.begin(), from.end());
            convert(matrix, copy, destination.subspan(static_cast<std::size_t>(destinationOffset), copy.size()));
        }
    }
    void Transform::transform2DPoints(std::span<const double> source, int sourceOffset, std::span<double> destination, int destinationOffset, int count) const
    {
        convertPart(toMatrix(), source, sourceOffset, destination, destinationOffset, count);
    }
    void Transform::inverseTransform2DPoints(std::span<const double> source, int sourceOffset, std::span<double> destination, int destinationOffset, int count) const
    {
        convertPart(toMatrix().createInverse(), source, sourceOffset, destination, destinationOffset, count);
    }

    bool Transform::similarTo(const Transform& other, const geometry::Bounds& range, double maxDelta) const
    {
        // The distance is a convex function of the point, so it is largest in a corner.
        const Matrix a = toMatrix(), b = other.toMatrix();
        for (const double x : {range.getMinX(), range.getMaxX()})
            for (const double y : {range.getMinY(), range.getMaxY()})
                if (a.transform(geometry::Point2D(x, y)).distance(b.transform(geometry::Point2D(x, y))) > maxDelta)
                    return false;
        return true;
    }
    std::vector<double> Transform::toArray(MatrixType type) const
    {
        const Matrix m = toMatrix();
        switch (type)
        {
            case MatrixType::MT_2D_2x3: return {m.getMxx(), m.getMxy(), m.getTx(), m.getMyx(), m.getMyy(), m.getTy()};
            case MatrixType::MT_2D_3x3: return {m.getMxx(), m.getMxy(), m.getTx(), m.getMyx(), m.getMyy(), m.getTy(), 0, 0, 1};
            case MatrixType::MT_3D_3x4: return {m.getMxx(), m.getMxy(), 0, m.getTx(), m.getMyx(), m.getMyy(), 0, m.getTy(), 0, 0, 1, 0};
            case MatrixType::MT_3D_4x4: break;
        }
        return {m.getMxx(), m.getMxy(), 0, m.getTx(), m.getMyx(), m.getMyy(), 0, m.getTy(), 0, 0, 1, 0, 0, 0, 0, 1};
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
        return toArray(type)[static_cast<std::size_t>(row * type.columns() + column)];
    }
    beans::property::ReadOnlyBooleanProperty& Transform::type2DProperty()
    {
        if (!type2D_)
            type2D_ = std::make_unique<beans::property::ReadOnlyBooleanWrapper>(this, "type2D", true);
        return *type2D_;
    }
    beans::property::ReadOnlyBooleanProperty& Transform::identityProperty()
    {
        if (!identity_)
            identity_ = std::make_unique<beans::property::ReadOnlyBooleanWrapper>(this, "identity", isIdentity());
        return *identity_;
    }

    void Affine::setElement(MatrixType type, int row, int column, double value)
    {
        auto elements = toArray(type);
        if (row < 0 || row >= type.rows() || column < 0 || column >= type.columns())
            throw std::out_of_range("Affine::setElement");
        elements[static_cast<std::size_t>(row * type.columns() + column)] = value;
        const auto at = [&](int r, int c) { return elements[static_cast<std::size_t>(r * type.columns() + c)]; };
        const int last = type.columns() - 1; // the column of the translation
        const Matrix m(at(0, 0), at(0, 1), at(0, last), at(1, 0), at(1, 1), at(1, last));
        if (Affine(m).toArray(type) != elements)
            throw std::invalid_argument("The element cannot have this value in a two-dimensional transform");
        assign(m);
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
            setTx(m.getTx());
            setMyx(m.getMyx());
            setMyy(m.getMyy());
            setTy(m.getTy());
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
