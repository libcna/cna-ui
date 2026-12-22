// SPDX-License-Identifier: MIT
// Numbers, texts and angles were observed on JavaFX 21.0.5 with the locale en_US.
#include <map>

#include <gtest/gtest.h>

#include "CNAUI/beans/property/Properties.hpp"
#include "CNAUI/collections/FXCollections.hpp"
#include "CNAUI/collections/MapChangeListener.hpp"
#include "CNAUI/collections/SetChangeListener.hpp"
#include "CNAUI/collections/transformation/FilteredList.hpp"
#include "CNAUI/collections/transformation/SortedList.hpp"
#include "CNAUI/geometry/Dimension2D.hpp"
#include "CNAUI/geometry/Point3D.hpp"
#include "CNAUI/geometry/Rectangle2D.hpp"
#include "CNAUI/geometry/Side.hpp"
#include "CNAUI/util/Pair.hpp"
#include "CNAUI/util/converter/ByteStringConverter.hpp"
#include "CNAUI/util/converter/CharacterStringConverter.hpp"
#include "CNAUI/util/converter/CurrencyStringConverter.hpp"
#include "CNAUI/util/converter/LocalDateStringConverter.hpp"
#include "CNAUI/util/converter/LocalDateTimeStringConverter.hpp"
#include "CNAUI/util/converter/LocalTimeStringConverter.hpp"
#include "CNAUI/util/converter/PercentageStringConverter.hpp"
#include "CNAUI/util/converter/ShortStringConverter.hpp"

using namespace cnaui;
using namespace cnaui::util::converter;
using namespace std::chrono_literals;

TEST(Converters, NumbersFollowTheirPattern)
{
    const auto text = [](const char* pattern, double value) { return NumberStringConverter(pattern).toString(value); };
    const NumberStringConverter plain;
    EXPECT_EQ(plain.toString(0), "0");
    EXPECT_EQ(plain.toString(1234.5678), "1,234.568");
    EXPECT_EQ(plain.toString(-1234567), "-1,234,567");
    EXPECT_EQ(plain.toString(0.0015), "0.002");
    EXPECT_EQ(plain.toString(-0.0001), "-0");
    EXPECT_EQ(plain.toString(1e15), "1,000,000,000,000,000");
    EXPECT_EQ(plain.toString(NAN), "NaN");
    EXPECT_EQ(plain.toString(HUGE_VAL), "∞");
    EXPECT_EQ(text("0.00", 1234.5678), "1234.57");
    EXPECT_EQ(text("000", 2.5), "002");
    EXPECT_EQ(text("#,##0.00;(#,##0.00)", -1234567), "(1,234,567.00)");
    EXPECT_EQ(text("0.#%", 1234.5678), "123456.8%");
    EXPECT_EQ(text("'n='0 'kg'", -1234567), "-n=1234567 kg");
    EXPECT_EQ(PercentageStringConverter().toString(1234.5678), "123,457%");
    EXPECT_EQ(CurrencyStringConverter().toString(-1234567), "-$1,234,567.00");
    EXPECT_THROW(NumberStringConverter("0'x"), std::invalid_argument);
    EXPECT_THROW(NumberStringConverter("0x0"), std::invalid_argument);
}

TEST(Converters, NumbersAreReadAtTheBeginning)
{
    const NumberStringConverter plain;
    EXPECT_EQ(plain.fromString("1,234.5"), 1234.5);
    EXPECT_EQ(plain.fromString("12abc"), 12);
    EXPECT_EQ(plain.fromString(" 7 "), 7);
    EXPECT_EQ(plain.fromString("-3"), -3);
    EXPECT_EQ(plain.fromString(".5"), 0.5);
    EXPECT_EQ(plain.fromString(""), 0);
    EXPECT_THROW((void)plain.fromString("abc"), std::invalid_argument);
    EXPECT_THROW((void)plain.fromString("+3"), std::invalid_argument);
    EXPECT_DOUBLE_EQ(PercentageStringConverter().fromString("-3%"), -0.03);
    EXPECT_THROW((void)PercentageStringConverter().fromString("7 %"), std::invalid_argument);
    EXPECT_EQ(CurrencyStringConverter().fromString("$1,234.5"), 1234.5);
    EXPECT_THROW((void)CurrencyStringConverter().fromString("12"), std::invalid_argument);
    EXPECT_EQ(ByteStringConverter().fromString("12"), 12);
    EXPECT_EQ(ByteStringConverter().toString(12), "12");
    EXPECT_THROW((void)ByteStringConverter().fromString("300"), std::invalid_argument);
    EXPECT_EQ(ShortStringConverter().fromString("300"), 300);
    EXPECT_EQ(CharacterStringConverter().fromString("300"), '3');
}

TEST(Converters, TimesOfADay)
{
    const LocalTimeStringConverter half("h:mm a"), plain;
    EXPECT_EQ(half.toString(5min), "12:05 AM");
    EXPECT_EQ(LocalTimeStringConverter("hh:mm:ss a").toString(13h + 5min + 9s), "01:05:09 PM");
    EXPECT_EQ(half.fromString("12:05 AM"), 5min);
    EXPECT_EQ(half.fromString("12:05 PM"), 12h + 5min);
    EXPECT_EQ(plain.fromString("23:59"), 23h + 59min);
    EXPECT_THROW((void)plain.fromString("25:05"), std::invalid_argument);
    EXPECT_THROW((void)half.fromString("13:05 AM"), std::invalid_argument);
    const auto moment = std::chrono::local_days(std::chrono::year(2024) / 2 / 3) + 4h + 5min;
    const LocalDateTimeStringConverter iso("yyyy-MM-dd'T'HH:mm");
    EXPECT_EQ(iso.toString(moment), "2024-02-03T04:05");
    EXPECT_EQ(iso.fromString("2024-02-03T04:05"), moment);
    EXPECT_THROW((void)iso.fromString("2024-02-30T04:05"), std::invalid_argument);
    EXPECT_THROW((void)LocalDateStringConverter("Q").fromString("1"), std::invalid_argument);
}

TEST(Geometry, PointsAndVectors)
{
    using namespace geometry;
    EXPECT_DOUBLE_EQ(Point2D(1, 0).angle(0, 1), 90);
    EXPECT_DOUBLE_EQ(Point2D(1, 2).angle(Point2D(4, 2), Point2D(1, 7)), 90);
    EXPECT_EQ(Point2D(1, 2).interpolate({3, 4}, 0.25), Point2D(1.5, 2.5));
    EXPECT_EQ(Point2D(1, 2).interpolate({3, 4}, 7), Point2D(3, 4));
    EXPECT_EQ(Point3D(1, 2, 3).crossProduct({4, 5, 6}), Point3D(-3, 6, -3));
    EXPECT_EQ(Point3D(1, 2, 2).magnitude(), 3);
    EXPECT_NEAR(Point3D(1, 0, 0).angle(Point3D(1, 1, 0)), 45, 1e-9);
    EXPECT_EQ(Point3D().normalize(), Point3D::ZERO);
    EXPECT_EQ(Dimension2D(3, 4).getHeight(), 4);
    EXPECT_FALSE(Rectangle2D::EMPTY.contains(1, 1));
    EXPECT_TRUE(Side::TOP.isHorizontal());
    EXPECT_TRUE(Side::LEFT.isVertical());
    EXPECT_EQ(util::Pair("a", 1), (util::Pair<const char*, int>("a", 1)));
}

TEST(Collections, ArraysReportRanges)
{
    using namespace collections;
    const auto array = FXCollections::observableIntegerArray(1, 2, 3);
    std::string log;
    array->addListener(ArrayChangeListener<int>([&](const ObservableArray<int>& a, bool resized, int from, int to) {
        log += std::to_string(a.size()) + (resized ? "r" : "") + std::to_string(from) + "-" + std::to_string(to) + ";";
    }));
    array->set(1, 9);
    array->addAll({4, 5});
    array->resize(7);
    array->setAll({1, 2});
    array->clear();
    array->clear();
    EXPECT_EQ(log, "31-2;5r3-5;7r5-7;2r0-2;0r0-0;");
    EXPECT_THROW(array->set(0, 1), std::out_of_range);
}

TEST(Collections, ContentIsBoundBothWays)
{
    using namespace collections;
    ObservableList<int> a{1}, b{2, 3};
    auto lists = beans::binding::Bindings::bindContentBidirectional(a, b);
    EXPECT_EQ(a.asVector(), (std::vector{2, 3}));
    a.add(4);
    b.remove(2);
    EXPECT_EQ(b.asVector(), (std::vector{3, 4}));
    EXPECT_EQ(a.asVector(), b.asVector());
    lists.unsubscribe();
    a.clear();
    EXPECT_EQ(b.size(), 2);

    ObservableMap<std::string, int> m{{"x", 1}}, n{{"y", 2}};
    beans::binding::Bindings::bindContentBidirectional(m, n);
    EXPECT_FALSE(m.containsKey("x"));
    m.put("z", 3);
    n.remove("y");
    EXPECT_EQ(*n.get("z"), 3);
    EXPECT_EQ(m.size(), 1);

    ObservableSet<int> s{1}, t{2};
    beans::binding::Bindings::bindContent(s, t);
    t.add(5);
    EXPECT_TRUE(s.contains(5) && s.contains(2) && !s.contains(1));
}

TEST(Collections, SizeOfAListProperty)
{
    using namespace collections;
    beans::property::ReadOnlyListWrapper<int> list(FXCollections::observableArrayList<int>(1, 2));
    int size = -1;
    bool empty = true;
    list.sizeProperty().subscribe([&](const int& now) { size = now; });
    list.emptyProperty().subscribe([&](const bool& now) { empty = now; });
    EXPECT_EQ(size, 2);
    EXPECT_FALSE(empty);
    list->add(3);
    EXPECT_EQ(size, 3);
    list->clear();
    EXPECT_TRUE(empty);
    list.set(FXCollections::observableArrayList<int>(7));
    EXPECT_EQ(size, 1);
    const beans::property::ReadOnlyListProperty<int>& open = list.getReadOnlyProperty();
    EXPECT_EQ(open.get()->get(0), 7);
}

TEST(Collections, IndexesThroughSeveralLists)
{
    using namespace collections;
    const auto source = FXCollections::observableList<int>({5, 2, 8, 1});
    const auto large = std::make_shared<transformation::FilteredList<int>>(source, [](int i) { return i > 1; });
    const transformation::SortedList<int> sorted(large, [](int a, int b) { return a - b; });
    EXPECT_EQ(sorted.asVector(), (std::vector{2, 5, 8}));
    EXPECT_EQ(sorted.getSourceIndexFor(*source, 2), 2);
    EXPECT_EQ(sorted.getSourceIndexFor(*source, 0), 1);
    EXPECT_TRUE(sorted.isInTransformationChain(*source));
    EXPECT_FALSE(sorted.isInTransformationChain(sorted));
    FXCollections::copy(*source, {9, 9});
    EXPECT_EQ(source->asVector(), (std::vector{9, 9, 8, 1}));
    EXPECT_THROW(FXCollections::copy(*source, {1, 2, 3, 4, 5}), std::out_of_range);
    EXPECT_EQ(*FXCollections::observableMap(std::map<int, int>{{1, 2}})->get(1), 2);
    EXPECT_TRUE(FXCollections::emptyObservableList<int>()->isEmpty());
}
