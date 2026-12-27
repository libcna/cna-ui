// SPDX-License-Identifier: MIT
#include <limits>
#include <algorithm>
#include <numeric>
#include <array>
#include <cmath>
#include <format>
#include <numbers>
#include <set>

#include "CNAUI/detail/Patterns.hpp"
#include "CNAUI/detail/text/TextLayout.hpp"
#include "CNAUI/scene/chart/CategoryAxis.hpp"
#include "CNAUI/scene/chart/NumberAxis.hpp"
#include "CNAUI/scene/transform/Rotate.hpp"
#include "CNAUI/scene/transform/Translate.hpp"
#include "Styles.hpp"

namespace cnaui::scene::chart
{
    using geometry::Side;

    namespace
    {
        constexpr double UNKNOWN_LENGTH = 150;

        std::optional<std::pair<text::Font, css::StyleOrigin>> readTickLabelFont(const css::StyleLookup& styles, const text::Font&)
        {
            return css::readFontNamed(styles, "-fx-tick-label-font");
        }
    }

    AxisBase::AxisBase()
        : side_(this, this, "side", "-fx-side", Side::BOTTOM, [this] { sideChanged(); }), label_(this, "label", "",
                                                                                                  [this] {
                                                                                                      labelNode_->setText(getLabel());
                                                                                                      requestAxisLayout();
                                                                                                  }),
          tickMarkVisible_(this, this, "tickMarkVisible", "-fx-tick-mark-visible", true, [this] { requestAxisLayout(); }),
          tickLabelsVisible_(this, this, "tickLabelsVisible", "-fx-tick-labels-visible", true, [this] { requestAxisLayout(); }),
          tickLength_(this, this, "tickLength", "-fx-tick-length", 8.0,
                      [this] {
                          if (getTickLength() < 0) // not below 0, as in JavaFX
                              return setTickLength(0);
                          requestAxisLayout();
                      }), autoRanging_(this, "autoRanging", true, [this] { requestAxisLayout(); }),
          tickLabelFont_(this, this, "tickLabelFont", "-fx-tick-label-font", text::Font(8), css::StyleableProperty<text::Font>::Reader(readTickLabelFont), [this] { requestAxisLayout(); }),
          tickLabelFill_(this, this, "tickLabelFill", "-fx-tick-label-fill", paint::Color::BLACK, [this] { requestAxisLayout(); }),
          tickLabelGap_(this, this, "tickLabelGap", "-fx-tick-label-gap", 3.0, [this] { requestAxisLayout(); }),
          tickLabelRotation_(this, "tickLabelRotation", 0.0, [this] { requestAxisLayout(); }), animated_(this, "animated", true), labelNode_(std::make_shared<control::Label>()),
          marks_(std::make_shared<shape::Path>()), minorMarks_(std::make_shared<shape::Path>())
    {
        control::installStyles();
        getStyleClass().setAll("axis");
        marks_->getStyleClass().add("axis-tick-mark");
        minorMarks_->getStyleClass().add("axis-minor-tick-mark");
        labelNode_->getStyleClass().add("axis-label");
        getChildren().setAll(labelNode_, marks_, minorMarks_);
        sideChanged();
    }

    void AxisBase::requestAxisLayout()
    {
        requestLayout();
        if (changed_)
            changed_();
    }

    void AxisBase::sideChanged()
    {
        using css::PseudoClass;
        for (const auto& [side, name] : {std::pair(Side::TOP, "top"), std::pair(Side::BOTTOM, "bottom"), std::pair(Side::LEFT, "left"), std::pair(Side::RIGHT, "right")})
            pseudoClassStateChanged(PseudoClass::getPseudoClass(name), getSide() == side);
        requestAxisLayout();
    }

    double AxisBase::labelHeight() const { return detail::TextLayout::lineHeight(getTickLabelFont()); }
    double AxisBase::rotationFor(double, double) const { return getTickLabelRotation(); }
    geometry::Point2D AxisBase::rotatedSize(double width, double height, double degrees)
    {
        const double angle = degrees * std::numbers::pi / 180, c = std::abs(std::cos(angle)), s = std::abs(std::sin(angle));
        return {width * c + height * s, width * s + height * c};
    }

    double AxisBase::breadth(double length) const
    {
        length = length > 0 ? length : UNKNOWN_LENGTH;
        // As in JavaFX 21 (tools/javafx-probes/SliderTickLab): the gap counts without labels too, and the sum is not
        // rounded up (8 for marks of 5 alone, 20.57 with labels of 12.57).
        double result = (isTickMarkVisible() && getTickLength() > 0 ? getTickLength() : 0) + getTickLabelGap();
        if (isTickLabelsVisible())
        {
            double width = 0;
            for (const auto& text : labelsFor(length))
                width = std::max(width, detail::TextLayout::measure(text, getTickLabelFont()));
            const auto size = rotatedSize(width, labelHeight(), rotationFor(length, width));
            result += isVertical() ? size.getX() : size.getY();
        }
        return result + (getLabel().empty() ? 0 : labelNode_->prefHeight(-1));
    }
    double AxisBase::computePrefWidth(double height) const { return isVertical() ? breadth(height) : UNKNOWN_LENGTH; }
    double AxisBase::computePrefHeight(double width) const { return isVertical() ? UNKNOWN_LENGTH : breadth(width); }

    std::vector<double> AxisBase::tickPositions() const
    {
        std::vector<double> result;
        for (const auto& tick : ticks_)
            result.push_back(tick.position);
        return result;
    }

    void AxisBase::arrange(double x, double y, double width, double height)
    {
        resizeRelocate(x, y, width, height);
        requestLayout(); // the data may be different although the size is not
        layout();
    }

    void AxisBase::layoutChildren()
    {
        const bool vertical = isVertical();
        const Side side = getSide();
        const double length = axisLength(), across = vertical ? getWidth() : getHeight();
        ticks_ = length > 0 ? updateTicks(length) : std::vector<Tick>();
        // As in JavaFX 21 (tools/javafx-probes/SliderMarksLab, SliderLabelsLab): a tick whose place falls beyond an
        // end of the axis, if only by rounding, has no mark and no label, though it counts where labels are left out.
        const auto onAxis = [length](double position) { return position >= 0 && position <= length; };

        // Distances from the edge that touches the chart, turned into places on the axis.
        const bool reversed = side == Side::TOP || side == Side::LEFT;
        const auto place = [&](double distance) { return reversed ? across - distance : distance; };
        // The marks are paths half a unit off the grid of pixels, so that a mark at a whole place covers one column: a
        // mark reaches from the edge as far as it is long, a minor one from 1 on. The line along the axis is the border
        // of the axis in a chart (SliderMarksLab).
        const auto draw = [&](shape::Path& path, const std::vector<double>& positions, double from, double to) {
            std::vector<std::shared_ptr<shape::PathElement>> elements;
            if (reversed)
                std::swap(from, to);
            for (const double position : positions)
                if (onAxis(position))
                {
                    elements.push_back(vertical ? std::make_shared<shape::MoveTo>(place(from), position) : std::make_shared<shape::MoveTo>(position, place(from)));
                    elements.push_back(vertical ? std::make_shared<shape::LineTo>(place(to), position) : std::make_shared<shape::LineTo>(position, place(to)));
                }
            path.getElements().setAll(elements);
            path.setLayoutX(vertical && reversed ? -0.5 : 0.5);
            path.setLayoutY(!vertical && reversed ? -0.5 : 0.5);
        };
        const double tickLength = isTickMarkVisible() ? getTickLength() : 0;
        draw(*marks_, isTickMarkVisible() ? tickPositions() : std::vector<double>(), 0, tickLength);
        draw(*minorMarks_, isTickMarkVisible() && length > 0 ? minorTickPositions() : std::vector<double>(), 1, minorLength());

        const std::size_t wanted = isTickLabelsVisible() ? ticks_.size() : 0;
        while (texts_.size() > wanted)
        {
            getChildren().remove(texts_.back());
            texts_.pop_back();
        }
        while (texts_.size() < wanted)
        {
            texts_.push_back(std::make_shared<text::Text>());
            texts_.back()->setManaged(false);
            getChildren().add(texts_.back());
        }
        double greatest = 0;
        for (std::size_t i = 0; i < wanted; ++i)
        {
            texts_[i]->setText(ticks_[i].label);
            texts_[i]->setFont(getTickLabelFont());
            texts_[i]->setFill(getTickLabelFill());
            greatest = std::max(greatest, texts_[i]->getLayoutBounds().getWidth());
        }
        const double rotation = rotationFor(length, greatest);
        std::vector<double> sizes(wanted);
        for (std::size_t i = 0; i < wanted; ++i)
        {
            auto& text = *texts_[i];
            text.setTextOrigin(rotation == 0 ? geometry::VPos::BASELINE : geometry::VPos::TOP);
            text.setRotate(rotation);
            const auto box = text.getLayoutBounds();
            const auto size = rotatedSize(box.getWidth(), box.getHeight(), rotation);
            sizes[i] = vertical ? size.getY() : size.getX();
            const double at = ticks_[i].position, distance = tickLength + getTickLabelGap();
            if (rotation == 0) // JavaFX 21 places these on their baseline, not on pixels (SliderLabelsLab)
            {
                const double ascent = -box.getMinY();
                const double x = vertical ? (reversed ? across - distance - box.getWidth() : distance) : at - box.getWidth() / 2;
                const double y = vertical ? at - box.getHeight() / 2 + ascent : (reversed ? across - distance - box.getHeight() : distance) + ascent;
                text.setLayoutX(x);
                text.setLayoutY(y);
            }
            else
            {
                const double middle = distance + (vertical ? size.getX() : size.getY()) / 2;
                const double cx = vertical ? place(middle) : at, cy = vertical ? at : place(middle);
                text.relocate(std::round(cx - box.getWidth() / 2), std::round(cy - box.getHeight() / 2));
            }
        }
        // Which labels are shown, as in JavaFX 21 (SliderLabelsLab, SliderLabels2Lab, SliderLabels3Lab): where all the
        // labels together are longer than the axis, only every n-th from the first, n being one more than the whole
        // number of times the axis goes into as many labels as the widest (rounded); otherwise all, but for the second
        // where it comes within 3 of the first and the last but one where it comes within 3 of the last.
        std::vector<bool> shown(wanted, true);
        const double total = std::accumulate(sizes.begin(), sizes.end(), 0.0), widest = std::round(sizes.empty() ? 0 : *std::ranges::max_element(sizes));
        if (widest > 0 && length < total)
        {
            const auto every = static_cast<std::size_t>(std::floor(static_cast<double>(wanted) * widest / length)) + 1;
            for (std::size_t i = 0; i < wanted; ++i)
                shown[i] = i % every == 0;
        }
        else if (wanted > 2)
        {
            const auto near = [&](std::size_t a, std::size_t b) { return std::abs(ticks_[b].position - ticks_[a].position) - (sizes[a] + sizes[b]) / 2 < 3; };
            if (near(0, 1))
                shown[1] = false;
            if (near(wanted - 2, wanted - 1))
                shown[wanted - 2] = false;
        }
        for (std::size_t i = 0; i < wanted; ++i)
            texts_[i]->setVisible(shown[i] && onAxis(ticks_[i].position));

        // JavaFX 21 (tools/javafx-probes/ChartLayout2Lab): the name spans the whole axis at its far edge; on a vertical axis
        // a translation and a rotation by -90 degrees turn it.
        labelNode_->setVisible(!getLabel().empty());
        if (labelNode_->isVisible())
        {
            const double height = labelNode_->prefHeight(-1);
            if (vertical)
            {
                labelNode_->getTransforms().setAll(std::make_shared<transform::Translate>(0, length), std::make_shared<transform::Rotate>(-90, 0, 0));
                labelNode_->resizeRelocate(side == Side::RIGHT ? across - height : 0, 0, length, height);
            }
            else
            {
                labelNode_->getTransforms().clear();
                labelNode_->resizeRelocate(0, side == Side::BOTTOM ? across - height : 0, length, height);
            }
        }
    }

    // ---- Numbers ------------------------------------------------------------------------------

    namespace
    {
        /// The least of 1, 2.5 and 5 times a power of ten that is not below a value.
        double niceUnit(double atLeast)
        {
            const double power = std::pow(10, std::floor(std::log10(atLeast)));
            for (const double step : {1.0, 2.5, 5.0})
                if (step * power >= atLeast * (1 - 1e-9))
                    return step * power;
            return 10 * power;
        }
        double decimals(double unit)
        {
            int digits = 0;
            for (double value = std::abs(unit); digits < 10 && std::abs(value - std::round(value)) > 1e-6 * std::max(1.0, value); value *= 10)
                ++digits;
            return digits;
        }
    }

    std::any NumberAxis::autoRange(double minValue, double maxValue, double length, double labelSize) const
    {
        if (isForceZeroInRange())
        {
            minValue = std::min(minValue, 0.0);
            maxValue = std::max(maxValue, 0.0);
        }
        // A little air around the data, but not beyond zero.
        const double span = maxValue - minValue, air = 0.01 * (span == 0 ? std::abs(minValue) : span);
        const double low = minValue >= 0 ? std::max(0.0, minValue - air) : minValue - air, high = maxValue <= 0 ? std::min(0.0, maxValue + air) : maxValue + air;
        if (high <= low)
            return Range{low, high, 1};
        // As measured in JavaFX 21 (tools/javafx-probes/AutoRange4Lab, AutoRange8Lab: 98 to 99 of 100 cases alike): the
        // finest unit of 1, 2.5 and 5 times a power of ten that needs at most 20 intervals, for the data with their air at
        // most one for each twice the size of the font of the labels, and whose labels, centred on their marks, fit:
        // between two marks half the first label, 6 and half the largest, (intervals - 1) times.
        (void)labelSize;
        const auto& font = getTickLabelFont();
        const double byFont = std::max(2.0, std::floor(length / (2 * font.getSize()) + 1e-9));
        const double angle = getTickLabelRotation() * std::numbers::pi / 180, lineHeight = detail::TextLayout::lineHeight(font);
        const auto along = [&](const std::string& text) {
            const double width = detail::TextLayout::measure(text, font);
            return isVertical() ? width * std::abs(std::sin(angle)) + lineHeight * std::abs(std::cos(angle)) : width * std::abs(std::cos(angle)) + lineHeight * std::abs(std::sin(angle));
        };
        Range range{low, high, 1};
        for (double unit = niceUnit((high - low) / 20);; unit = niceUnit(unit * 1.01))
        {
            range = Range{std::floor(low / unit + 1e-9) * unit + 0.0, std::ceil(high / unit - 1e-9) * unit + 0.0, unit};
            const double intervals = std::round((range.upper - range.lower) / unit);
            if (intervals > 20 || std::ceil((high - low) / unit - 1e-9) > byFont)
                continue;
            double first = 0, largest = 0;
            for (double i = 0; i <= intervals; ++i)
            {
                const double size = along(format(range.lower + i * unit, unit));
                first = i == 0 ? size : first;
                largest = std::max(largest, size);
            }
            if ((intervals - 1) * (first / 2 + 6 + largest / 2) <= length + 1e-9 || intervals <= 1)
                return range;
        }
    }
    void NumberAxis::setRange(const std::any& range, bool)
    {
        const auto& [lower, upper, unit] = std::any_cast<const Range&>(range);
        setLowerBound(lower);
        setUpperBound(upper);
        setTickUnit(unit);
        setScale(calculateNewScale(axisLength(), lower, upper));
    }
    std::any NumberAxis::getRange() const { return Range{getLowerBound(), getUpperBound(), getTickUnit()}; }

    std::vector<double> NumberAxis::calculateTickValues(double, const std::any& range) const
    {
        const auto& [lower, upper, unit] = std::any_cast<const Range&>(range);
        // JavaFX 21 (tools/javafx-probes/AxisFromLowerLab, AxisEndLab, AxisMinor2Lab): the marks start at the lower bound,
        // also one that is no multiple of the unit (10, 35, 60, ... 185, 200), the unit added again and again (0.2, 0.4,
        // 0.6000000000000001), while below the upper bound, which comes last. A sum that misses the upper bound by a
        // rounding error (2.9999999999999996 of 0.3 to 3 by 0.3) is left out; one that misses it by 1e-12 of a unit of 0.25
        // is not.
        // With a whole unit and a lower bound that is not whole, the marks after the lower bound start at the next whole
        // number: 2.5, 3, 5, 7, 7.5 of 2.5 to 7.5 by 2; with a unit that is not whole they go on from the lower bound: 0.3,
        // 0.55, 0.8, 1.05, 1.1 (tools/javafx-probes/AxisTicksLab).
        std::vector<double> result;
        if (unit > 0 && upper > lower && (upper - lower) / unit <= 2000)
        {
            result.push_back(lower);
            double value = std::floor(unit) == unit && std::floor(lower) != lower ? std::ceil(lower) : lower + unit;
            for (; value < upper && upper - value > unit * 1e-12; value += unit)
                result.push_back(value);
        }
        else
            result.push_back(lower);
        if (upper > lower)
            result.push_back(upper);
        return result;
    }
    std::vector<double> NumberAxis::calculateMinorTickMarks() const
    {
        // JavaFX 21 (tools/javafx-probes/AxisMinorLab, AxisMinor2Lab): from each major mark the minor unit is added again
        // and again while the next major mark is not reached, also in the last stretch to the upper bound. (Where such a sum
        // misses the next major mark by a rounding error, JavaFX sometimes leaves it out: 0.39999999999999997 of 0.2 to 2 by
        // 0.2 with five minor marks a unit, though not with four.)
        std::vector<double> result;
        const double lower = getLowerBound(), upper = getUpperBound(), unit = getTickUnit(), step = unit / std::max(1, getMinorTickCount());
        if (unit <= 0 || upper <= lower || (upper - lower) / step > 10000)
            return result;
        const auto majors = calculateTickValues(axisLength(), getRange());
        for (std::size_t k = 0; k + 1 < majors.size(); ++k)
            for (double value = majors[k] + step; value < majors[k + 1]; value += step)
                result.push_back(value);
        return result;
    }

    std::string NumberAxis::format(double value, double unit) const
    {
        if (getTickLabelFormatter())
            return getTickLabelFormatter()->toString(value);
        // JavaFX 21 (tools/javafx-probes/AxisFormatLab): a range the axis did not find itself has up to three decimals
        // and no zeros at their end ("-5", "-2.5", "0.333", "1,000"); one it found has as many as its unit.
        if (!isAutoRanging())
        {
            static const detail::NumberPattern fixed("#,##0.###");
            return fixed.format(value);
        }
        const int digits = static_cast<int>(decimals(unit));
        std::string text = std::format("{:.{}f}", std::abs(value), digits);
        for (auto at = static_cast<int>(text.find('.') == std::string::npos ? text.size() : text.find('.')) - 3; at > 0; at -= 3)
            text.insert(static_cast<std::size_t>(at), ",");
        const bool zero = text.find_first_not_of("0.,") == std::string::npos;
        return value < 0 && !zero ? "-" + text : text;
    }
    std::string NumberAxis::getTickMarkLabel(const double& value) const { return format(value, getTickUnit()); }
    std::vector<std::string> NumberAxis::labelsFor(double length) const
    {
        const std::any range = isAutoRanging() ? ValueAxis::autoRange(length) : getRange();
        std::vector<std::string> result;
        for (const double value : calculateTickValues(length, range))
            result.push_back(format(value, std::any_cast<const Range&>(range).unit)); // the unit is not set yet
        return result;
    }

    std::string NumberAxis::DefaultFormatter::toString(const double& value) const
    {
        return prefix_ + std::format("{:.{}f}", value, static_cast<int>(decimals(axis_.getTickUnit()))) + suffix_;
    }
    double NumberAxis::DefaultFormatter::fromString(const std::string& text) const
    {
        const std::size_t from = text.starts_with(prefix_) ? prefix_.size() : 0;
        return std::stod(text.substr(from, text.size() - from - (text.ends_with(suffix_) ? suffix_.size() : 0)));
    }

    // ---- Categories ---------------------------------------------------------------------------

    CategoryAxis::CategoryAxis()
        : startMargin_(this, this, "startMargin", "-fx-start-margin", 5.0, [this] { requestAxisLayout(); }), endMargin_(this, this, "endMargin", "-fx-end-margin", 5.0, [this] { requestAxisLayout(); }),
          gapStartAndEnd_(this, this, "gapStartAndEnd", "-fx-gap-start-and-end", true, [this] { requestAxisLayout(); }), categorySpacing_(this, "categorySpacing", 1.0)
    {
        categories_.subscribe([this] {
            if (updating_)
                return;
            own_ = false;
            requestAxisLayout();
        });
    }

    void CategoryAxis::invalidateRange(const std::vector<std::string>& data)
    {
        if (!own_)
            return;
        std::vector<std::string> names;
        std::set<std::string> known;
        for (const auto& name : data)
            if (known.insert(name).second)
                names.push_back(name);
        if (names == categories_.asVector())
            return;
        updating_ = true;
        categories_.setAll(names);
        updating_ = false;
    }

    double CategoryAxis::spacingFor(double length) const
    {
        const double free = length - getStartMargin() - getEndMargin(), count = std::max(1, categories_.size() - (isGapStartAndEnd() ? 0 : 1));
        return std::max(0.0, free / count);
    }
    std::any CategoryAxis::autoRange(double) const { return {}; }
    void CategoryAxis::setRange(const std::any&, bool) {}
    std::vector<std::string> CategoryAxis::calculateTickValues(double, const std::any&) const { return categories_.asVector(); }
    void CategoryAxis::layoutChildren()
    {
        categorySpacing_.store(spacingFor(axisLength()));
        Axis::layoutChildren();
    }

    double CategoryAxis::numericPosition(double value) const
    {
        const double from = getStartMargin() + (value + (isGapStartAndEnd() ? 0.5 : 0)) * getCategorySpacing();
        return isVertical() ? getHeight() - from : from;
    }
    double CategoryAxis::getDisplayPosition(const std::string& value) const { return isValueOnAxis(value) ? numericPosition(toNumericValue(value)) : std::numeric_limits<double>::quiet_NaN(); }
    // There is no zero among categories, as in JavaFX.
    double CategoryAxis::getZeroPosition() const { return std::numeric_limits<double>::quiet_NaN(); }
    std::string CategoryAxis::toRealValue(double value) const { return isNumericOnAxis(value) ? categories_.get(static_cast<int>(value)) : std::string(); }
    std::string CategoryAxis::getValueForDisplay(double displayPosition) const
    {
        const double from = isVertical() ? getHeight() - displayPosition : displayPosition;
        return toRealValue(std::floor((from - getStartMargin()) / std::max(1e-9, getCategorySpacing()) + (isGapStartAndEnd() ? 0 : 0.5)));
    }
    /// Names that are too long for their space are written upwards.
    double CategoryAxis::rotationFor(double length, double labelWidth) const
    {
        return getTickLabelRotation() == 0 && !isVertical() && labelWidth > spacingFor(length) ? 90 : getTickLabelRotation();
    }
}
