// SPDX-License-Identifier: MIT
// Expected values marked "JavaFX 21" were observed by running the same steps on OpenJFX 21.0.5.
#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <format>
#include <limits>
#include <stdexcept>
#include <string>
#include <type_traits>

#include "CNAUI/collections/ObservableSet.hpp"
#include "CNAUI/beans/binding/Bindings.hpp"
#include "CNAUI/util/converter/IntegerStringConverter.hpp"
#include "CNAUI/beans/property/Properties.hpp"
#include "CNAUI/collections/ObservableMap.hpp"
#include "CNAUI/detail/JavaFormat.hpp"
#include "CNAUI/detail/ValueText.hpp"
#include "CNAUI/collections/FXCollections.hpp"
#include "CNAUI/util/Duration.hpp"
#include "CNAUI/util/converter/NumberStringConverter.hpp"

using namespace cnaui;
using namespace cnaui::beans;
using namespace cnaui::beans::property;
using cnaui::beans::binding::Bindings;

TEST(Property, InvalidationIsLazy) // JavaFX 21: 1, 2, 2
{
    IntegerProperty a(1);
    int count = 0;
    a.addListener([&](const Observable&) { ++count; });
    a.set(2);
    a.set(3);
    EXPECT_EQ(count, 1);
    EXPECT_EQ(a.get(), 3);
    a.set(4);
    EXPECT_EQ(count, 2);
    a.set(4);
    EXPECT_EQ(count, 2);
}

TEST(Property, ChangeListenerGetsOldAndNewValue)
{
    StringProperty name(nullptr, "name", "a");
    std::vector<std::string> log;
    name.addListener([&](const value::ObservableValue<std::string>& source, const std::string& old, const std::string& now) {
        EXPECT_EQ(&source, &name);
        log.push_back(old + ">" + now);
    });
    name.set("b");
    name.set("b");
    name.set("c");
    EXPECT_EQ(log, (std::vector<std::string>{"a>b", "b>c"}));
}

// JavaFX 21, tools/javafx-probes/NanLab.java (nan-fx.txt): a property that is set compares with != (NaN is set again and
// invalidates again; 0.0 and -0.0 are the same), its change listeners and the collections compare as equals() does
// (two NaN are the same, 0.0 and -0.0 are not). The lines of an ObjectProperty<Double> are left out: JavaFX compares
// its boxes by reference when it is set, values here have no identity.
TEST(Property, FloatingValuesAreComparedAsInJavaFX)
{
    const char* const javafx = R"fx(set NaN
  double invalidated
  double changed 0.0 -> NaN
  float invalidated
  float changed 0.0 -> NaN
set NaN
  double invalidated
  float invalidated
set 0.0
  double invalidated
  double changed NaN -> 0.0
  float invalidated
  float changed NaN -> 0.0
set -0.0
set -0.0
set 0.0
set Infinity
  double invalidated
  double changed 0.0 -> Infinity
  float invalidated
  float changed 0.0 -> Infinity
set Infinity
set NaN twice without reading in between
  double invalidated
  double changed Infinity -> NaN
  double invalidated
list indexOf NaN 0, contains -0.0 false, indexOf -0.0 -1
map put NaN again
map put 0.0, then -0.0
  map a NaN -> 0.0
  map a 0.0 -> -0.0
change listener limits NaN: value NaN, 1 call(s)
)fx";
    std::string log;
    const auto line = [&log](const std::string& text) { log += text + "\n"; };
    DoubleProperty d(0);
    FloatProperty f(0);
    const auto watch = [&line](const std::string& name, auto& property) {
        property.addListener([&line, name](const Observable&) { line("  " + name + " invalidated"); });
        property.addListener([&line, name](const auto&, const auto& a, const auto& b) { line("  " + name + " changed " + detail::javaText(a) + " -> " + detail::javaText(b)); });
    };
    watch("double", d);
    watch("float", f);
    const double nan = std::numeric_limits<double>::quiet_NaN(), infinity = std::numeric_limits<double>::infinity();
    for (const double v : {nan, nan, 0.0, -0.0, -0.0, 0.0, infinity, infinity})
    {
        line("set " + detail::javaText(v));
        d.set(v);
        (void)d.get();
        f.set(static_cast<float>(v));
        (void)f.get();
    }
    line("set NaN twice without reading in between");
    d.set(nan);
    d.set(nan);
    (void)d.get();

    auto list = collections::FXCollections::observableArrayList<double>(nan, 0.0);
    line("list indexOf NaN " + std::to_string(list->indexOf(nan)) + ", contains -0.0 " + (list->contains(-0.0) ? "true" : "false") + ", indexOf -0.0 " +
         std::to_string(list->indexOf(-0.0)));
    collections::ObservableMap<std::string, double> map;
    map.put("a", nan);
    map.addListener([&line](const collections::ObservableMap<std::string, double>::Change& c) { line("  map " + c.getKey() + " " + detail::javaText(c.getValueRemoved()) + " -> " + detail::javaText(c.getValueAdded())); });
    line("map put NaN again");
    map.put("a", nan);
    line("map put 0.0, then -0.0");
    map.put("a", 0.0);
    map.put("a", -0.0);

    // A change listener that limits the value and sets it again ends for NaN. (One that listens to invalidation ends
    // neither in JavaFX nor here, so it is not tried.)
    DoubleProperty limited(0);
    int calls = 0;
    limited.addListener([&](const auto&, const double&, const double& now) {
        ASSERT_LE(++calls, 10) << "does not end";
        limited.set(std::clamp(now, 0.0, 10.0));
    });
    limited.set(nan);
    line("change listener limits NaN: value " + detail::javaText(limited.get()) + ", " + std::to_string(calls) + " call(s)");
    EXPECT_EQ(log, javafx);

    auto replaced = collections::FXCollections::observableArrayList<double>(nan, -0.0, 0.0);
    EXPECT_TRUE(collections::FXCollections::replaceAll(*replaced, nan, 1.0));
    EXPECT_TRUE(collections::FXCollections::replaceAll(*replaced, -0.0, 2.0));
    EXPECT_EQ(replaced->asVector(), (std::vector<double>{1.0, 2.0, 0.0}));
    EXPECT_TRUE(replaced->removeAll(std::vector<double>{0.0}));
    EXPECT_EQ(replaced->asVector(), (std::vector<double>{1.0, 2.0}));
}

TEST(Property, SubscribeVariants)
{
    IntegerProperty a(1);
    int runs = 0, last = 0, delta = 0;
    a.subscribe([&] { ++runs; });
    auto s = a.subscribe([&](int v) { last = v; });
    a.subscribe([&](int o, int n) { delta = n - o; });
    EXPECT_EQ(last, 1);
    a.set(5);
    EXPECT_EQ(runs, 1);
    EXPECT_EQ(last, 5);
    EXPECT_EQ(delta, 4);
    s.unsubscribe();
    s.unsubscribe();
    a.set(6);
    EXPECT_EQ(last, 5);
}

TEST(Property, SubscriptionsAreRaiiOnlyWhenScoped)
{
    IntegerProperty a(0);
    int count = 0;
    {
        util::ScopedSubscription scoped = a.addListener([&](const auto&, const int&, const int&) { ++count; });
        a.set(1);
    }
    a.set(2);
    EXPECT_EQ(count, 1);
    util::Subscription late;
    {
        IntegerProperty shortLived(0);
        late = shortLived.addListener([&](const auto&, const int&, const int&) { ++count; });
        EXPECT_TRUE(late.isActive());
    }
    EXPECT_FALSE(late.isActive());
    late.unsubscribe();
}

TEST(Property, ListenersMayRemoveThemselvesAndOthers)
{
    IntegerProperty a(0);
    std::string log;
    util::Subscription first, second;
    first = a.addListener([&](const auto&, const int&, const int&) {
        log += "1";
        first.unsubscribe();
        second.unsubscribe();
        a.addListener([&](const auto&, const int&, const int&) { log += "3"; });
    });
    second = a.addListener([&](const auto&, const int&, const int&) { log += "2"; });
    a.set(1);
    EXPECT_EQ(log, "1");
    a.set(2);
    EXPECT_EQ(log, "13");
}

TEST(Property, BindFollowsAndRejectsSet) // JavaFX 21: "A bound value cannot be set.", 77 after unbind
{
    IntegerProperty a(1), b(9);
    b.bind(a);
    EXPECT_TRUE(b.isBound());
    EXPECT_EQ(b.get(), 1);
    EXPECT_THROW(b.set(3), std::runtime_error);
    a.set(77);
    b.unbind();
    EXPECT_EQ(b.get(), 77);
    a.set(1);
    EXPECT_EQ(b.get(), 77);
    EXPECT_THROW(b.bind(b), std::invalid_argument);
}

TEST(Property, SourceDestroyedBeforeBoundProperty)
{
    DoubleProperty target;
    {
        DoubleProperty source(1.0);
        target.bind(source);
        source.set(42.0); // not read before the source goes away
    }
    EXPECT_FALSE(target.isBound());
    EXPECT_EQ(target.get(), 42.0);
}

TEST(Property, BoundPropertyDestroyedBeforeSource)
{
    DoubleProperty source(1.0);
    {
        DoubleProperty target;
        target.bind(source);
    }
    source.set(2.0);
    EXPECT_EQ(source.get(), 2.0);
}

TEST(Property, BindConvertsNumbers)
{
    IntegerProperty i(3);
    DoubleProperty d;
    d.bind(i);
    EXPECT_EQ(d.get(), 3.0);
}

TEST(Property, BidirectionalBindingEndedByAListener)
{
    Property<int> a(nullptr, "a", 1), b(nullptr, "b", 1);
    a.bindBidirectional(b);
    const auto end = b.subscribe([&](int now) {
        if (now == 2)
            a.unbindBidirectional(b);
    });
    a.set(2);
    EXPECT_EQ(b.get(), 2);
    a.set(3);
    EXPECT_EQ(b.get(), 2);
}

TEST(Property, BidirectionalBinding) // JavaFX 21: both 6
{
    IntegerProperty a(5), b(6);
    a.bindBidirectional(b);
    EXPECT_EQ(a.get(), 6);
    a.set(7);
    EXPECT_EQ(b.get(), 7);
    b.set(8);
    EXPECT_EQ(a.get(), 8);
    a.unbindBidirectional(b);
    a.set(1);
    EXPECT_EQ(b.get(), 8);
    {
        IntegerProperty c(3);
        a.bindBidirectional(c);
    }
    a.set(4);
    EXPECT_EQ(a.get(), 4);
}

TEST(Bindings, ChainKeepsIntermediatesAlive)
{
    DoubleProperty width(10), height(4), area;
    area.bind(width.multiply(height)->add(1.0));
    EXPECT_EQ(area.get(), 41.0);
    width.set(20);
    EXPECT_EQ(area.get(), 81.0);
}

TEST(Bindings, FreezesWhenDependencyDies)
{
    auto a = std::make_unique<IntegerProperty>(2);
    IntegerProperty b(3);
    auto sum = a->add(b);
    EXPECT_EQ(sum->get(), 5);
    a->set(10);
    a.reset();
    b.set(100);
    EXPECT_EQ(sum->get(), 13);
}

TEST(Bindings, Operators)
{
    IntegerProperty i(7);
    BooleanProperty t(true), f(false);
    StringProperty s("ab");
    EXPECT_EQ(i.divide(2)->get(), 3);
    EXPECT_EQ(i.divide(2.0)->get(), 3.5);
    EXPECT_EQ(i.negate()->get(), -7);
    EXPECT_TRUE(i.greaterThan(6)->get());
    EXPECT_FALSE(i.lessThanOrEqualTo(6)->get());
    EXPECT_TRUE(i.isEqualTo(7)->get());
    EXPECT_FALSE(t.and_(f)->get());
    EXPECT_TRUE(t.or_(f)->get());
    EXPECT_TRUE(f.not_()->get());
    EXPECT_EQ(s.concat("cd")->get(), "abcd");
    EXPECT_EQ(s.length()->get(), 2);
    EXPECT_FALSE(s.isEmpty()->get());
    EXPECT_EQ(i.asString()->get(), "7");
    EXPECT_THROW((void)i.divide(0)->get(), std::domain_error);
    auto text = Bindings::concat("n=", i, ", s=", s, ", half=", i.divide(2.0));
    EXPECT_EQ(text->get(), "n=7, s=ab, half=3.5");
    i.set(8);
    EXPECT_EQ(text->get(), "n=8, s=ab, half=4.0");
    auto choice = Bindings::when(t).then("yes").otherwise("no");
    EXPECT_EQ(choice->get(), "yes");
    t.set(false);
    EXPECT_EQ(choice->get(), "no");
    EXPECT_EQ(Bindings::max(i, IntegerProperty(3))->get(), 8);
}

TEST(Bindings, LazyEvaluation)
{
    IntegerProperty a(1);
    int computed = 0;
    auto b = Bindings::createIntegerBinding([&] { ++computed; return a.get() * 2; }, a);
    EXPECT_EQ(computed, 0);
    EXPECT_EQ(b->get(), 2);
    a.set(2);
    a.set(3);
    EXPECT_EQ(computed, 1);
    EXPECT_EQ(b->get(), 6);
    EXPECT_EQ(computed, 2);
}

TEST(ListProperty, ReportsContentChanges)
{
    ListProperty<int> list(collections::FXCollections::observableArrayList<int>(1, 2));
    int count = 0;
    list.subscribe([&] { ++count; });
    EXPECT_EQ(list.getSize(), 2);
    list->add(3);
    EXPECT_EQ(count, 1);
    auto old = list.get();
    list.set(collections::FXCollections::observableArrayList<int>());
    EXPECT_EQ(count, 2);
    (void)list.get();
    old->add(9);
    EXPECT_EQ(count, 2);
}

TEST(Duration, ParseAndCompare)
{
    using util::Duration;
    EXPECT_EQ(Duration::valueOf("1.5s").toMillis(), 1500);
    EXPECT_EQ(Duration::valueOf("2m"), Duration::minutes(2));
    EXPECT_THROW((void)Duration::valueOf("5"), std::invalid_argument);
    EXPECT_TRUE(Duration::INDEFINITE.isIndefinite());
    EXPECT_EQ(Duration::UNKNOWN, Duration::UNKNOWN);
    EXPECT_EQ(Duration::millis(250).toString(), "250.0 ms"); // as JavaFX writes it
}

TEST(Property, TextAndNumberFollowEachOther) // JavaFX 21
{
    StringProperty text("x");
    IntegerProperty number(5);
    const auto converter = std::make_shared<util::converter::NumberStringConverter>();
    text.bindBidirectional(number, converter);
    EXPECT_EQ(text.get(), "5");
    text.set("12");
    EXPECT_EQ(number.get(), 12);
    number.set(7);
    EXPECT_EQ(text.get(), "7");
    text.set("abc");
    EXPECT_EQ(number.get(), 0);
    EXPECT_EQ(text.get(), "abc");
    text.set("3.7");
    EXPECT_EQ(number.get(), 3);
    EXPECT_EQ(text.get(), "3.7");
    number.set(1234567);
    EXPECT_EQ(text.get(), "1,234,567");
    text.unbindBidirectional(number);
    text.set("9");
    EXPECT_EQ(number.get(), 1234567);

    Bindings::bindBidirectional(text, number, converter);
    number.unbindBidirectional(text);
    number.set(1);
    EXPECT_EQ(text.get(), "1,234,567");
    EXPECT_THROW(text.bindBidirectional(number, std::shared_ptr<util::converter::NumberStringConverter>()), std::invalid_argument);
}

TEST(Property, ConversionEndsWithEitherProperty)
{
    const auto converter = std::make_shared<util::converter::NumberStringConverter>();
    StringProperty text;
    {
        DoubleProperty number(2.5);
        text.bindBidirectional(number, converter);
        EXPECT_EQ(text.get(), "2.5");
    }
    text.set("4");
    DoubleProperty number(1);
    {
        StringProperty other;
        other.bindBidirectional(number, converter);
    }
    number.set(3);
    EXPECT_EQ(text.get(), "4");
}

TEST(Bindings, EqualWithTolerance) // JavaFX 21
{
    DoubleProperty x(1), y(1.05);
    EXPECT_TRUE(Bindings::equal(x, y, 0.1)->get());
    EXPECT_FALSE(Bindings::equal(x, y, 0.01)->get());
    EXPECT_FALSE(Bindings::notEqual(x, 1.5, 0.5)->get());
    const auto near = Bindings::equal(x, 3, 0.5);
    EXPECT_FALSE(near->get());
    x.set(2.75);
    EXPECT_TRUE(near->get());
    StringProperty name("a");
    EXPECT_TRUE(Bindings::equal(name, "a")->get());
    EXPECT_TRUE(Bindings::notEqual(name, std::string("b"))->get());
}

TEST(Bindings, ExpressionsOfExpressions)
{
    StringProperty name, email("x");
    const auto incomplete = name.isEmpty()->or_(email.isEmpty());
    EXPECT_TRUE(incomplete->get());
    name.set("n");
    EXPECT_FALSE(incomplete->get());
    EXPECT_TRUE(Bindings::and_(name.isNotEmpty(), email.isNotEmpty())->get());
    EXPECT_FALSE(Bindings::not_(name.isNotEmpty())->get());
    EXPECT_FALSE(name.isNotEmpty()->and_(email.isEmpty())->get());

    ObjectProperty<std::shared_ptr<int>> selected;
    const auto none = selected.isNull();
    EXPECT_TRUE(none->get());
    selected.set(std::make_shared<int>(1));
    EXPECT_FALSE(none->get());
    EXPECT_TRUE(selected.isNotNull()->get());
    EXPECT_TRUE(StringProperty().isNull()->get());
}

TEST(Bindings, WhenWithObservablesAndFormats)
{
    StringProperty name("n"), fallback("none");
    ObjectProperty<std::shared_ptr<int>> selected;
    const auto text = Bindings::when(selected.isNull()).then(fallback).otherwise(name.concat("!"));
    EXPECT_EQ(text->get(), "none");
    fallback.set("nothing");
    EXPECT_EQ(text->get(), "nothing");
    selected.set(std::make_shared<int>(1));
    EXPECT_EQ(text->get(), "n!");
    name.set("m");
    EXPECT_EQ(text->get(), "m!");
    IntegerProperty count(3);
    EXPECT_EQ(Bindings::when(count.greaterThan(2)).then("many").otherwise("few")->concat(count.asString(" (%d)"))->get(), "many (3)");
    EXPECT_EQ(Bindings::when(count.greaterThan(5)).then(1).otherwise(count)->get(), 3);
}

TEST(JavaFormat, AsStringFormatOfJava) // every result is that of String.format(Locale.US, ...) in a JDK 21
{
    using cnaui::detail::FormatArgument;
    using cnaui::detail::javaFormat;
    const auto f = [](const char* pattern, std::vector<FormatArgument> arguments = {}) { return javaFormat(pattern, arguments); };
    EXPECT_EQ(f("%.0f px", {2.5}), "3 px");
    EXPECT_EQ(f("%.0f", {3.5}), "4");
    EXPECT_EQ(f("%.0f", {-2.5}), "-3");
    EXPECT_EQ(f("%.1f", {0.25}), "0.3");
    EXPECT_EQ(f("%.1f", {0.35}), "0.4");
    EXPECT_EQ(f("%.2f", {3.14159}), "3.14");
    EXPECT_EQ(f("%f", {1.5}), "1.500000");
    EXPECT_EQ(f("%d shapes", {3LL}), "3 shapes");
    EXPECT_EQ(f("%5d|", {42LL}), "   42|");
    EXPECT_EQ(f("%-5d|", {42LL}), "42   |");
    EXPECT_EQ(f("%05d", {42LL}), "00042");
    EXPECT_EQ(f("%,d", {1234567LL}), "1,234,567");
    EXPECT_EQ(f("%,.2f", {1234567.891}), "1,234,567.89");
    EXPECT_EQ(f("%+d", {5LL}), "+5");
    EXPECT_EQ(f("% d", {5LL}), " 5");
    EXPECT_EQ(f("%s", {3.0}), "3.0");
    EXPECT_EQ(f("%s", {3LL}), "3");
    EXPECT_EQ(f("%s", {true}), "true");
    EXPECT_EQ(f("%10s|", {std::string("ab")}), "        ab|");
    EXPECT_EQ(f("%-10s|", {std::string("ab")}), "ab        |");
    EXPECT_EQ(f("%.2s", {std::string("abcdef")}), "ab");
    EXPECT_EQ(f("%S", {std::string("abc")}), "ABC");
    EXPECT_EQ(f("%x", {255LL}), "ff");
    EXPECT_EQ(f("%X", {255LL}), "FF");
    EXPECT_EQ(f("%08x", {255LL}), "000000ff");
    EXPECT_EQ(f("%o", {8LL}), "10");
    EXPECT_EQ(f("%e", {12.3456}), "1.234560e+01");
    EXPECT_EQ(f("%.2e", {12.3456}), "1.23e+01");
    EXPECT_EQ(f("%E", {12.3456}), "1.234560E+01");
    EXPECT_EQ(f("%g", {12.3456}), "12.3456");
    EXPECT_EQ(f("%b", {true}), "true");
    EXPECT_EQ(f("%b", {std::string("x")}), "true");
    EXPECT_EQ(f("%c", {std::string("x")}), "x");
    EXPECT_EQ(f("%c", {65LL}), "A");
    EXPECT_EQ(f("%%"), "%");
    EXPECT_EQ(f("a%nb"), "a\nb");
    EXPECT_EQ(f("%1$s %1$s %2$d", {std::string("a"), 7LL}), "a a 7");
    EXPECT_EQ(f("%2$s %1$s", {std::string("a"), std::string("b")}), "b a");
    EXPECT_EQ(f("%10.3f|", {3.14159}), "     3.142|");
    EXPECT_EQ(f("%-10.3f|", {3.14159}), "3.142     |");
    EXPECT_EQ(f("%d%%", {50LL}), "50%");
    EXPECT_EQ(f("%.3f", {2.0005}), "2.001");
    EXPECT_EQ(f("%.0f", {0.5}), "1");
    EXPECT_EQ(f("%.0f", {1.5}), "2");
    EXPECT_EQ(f("%(d", {-5LL}), "(5)");
    EXPECT_EQ(f("%s", {1.0e10}), "1.0E10");
    EXPECT_EQ(f("%d", {-7LL}), "-7");
    EXPECT_EQ(f("%5.1f|", {-2.25}), " -2.3|");
    EXPECT_EQ(f("%.0f", {-0.2}), "-0");
    EXPECT_THROW((void)f("%s %s", {std::string("a")}), std::invalid_argument);
    EXPECT_EQ(cnaui::detail::javaText(0.1F), "0.1");
    EXPECT_EQ(cnaui::detail::javaText(0.001), "0.001");
    EXPECT_EQ(cnaui::detail::javaText(1234567.0), "1234567.0");
    EXPECT_EQ(cnaui::detail::javaText(1.0e7), "1.0E7");
    EXPECT_EQ(cnaui::detail::javaText(0.00012), "1.2E-4");

    DoubleProperty width(2.5);
    IntegerProperty count(3);
    const auto text = Bindings::format("%.0f px, %d of %s", width, count, "many");
    EXPECT_EQ(text->get(), "3 px, 3 of many");
    width.set(7);
    EXPECT_EQ(text->get(), "7 px, 3 of many");
    EXPECT_EQ(Bindings::format("{} of {}", count, 5)->get(), "3 of 5");
    EXPECT_EQ(width.asString()->get(), "7.0");
    EXPECT_EQ(width.asString("%.1f")->get(), "7.0");
    EXPECT_THROW((void)Bindings::format("%d %d", count), std::invalid_argument);
}

// JavaFX 21, tools/javafx-probes/BindingsConstantLab.java (bindingsconstant-fx.txt): Bindings.add, subtract, multiply,
// divide, max and min take a constant on either side, and the result is of the wider kind.
namespace
{
    template <typename T>
    std::string kindOf()
    {
        if constexpr (std::is_same_v<T, int>)
            return "IntegerBinding";
        else if constexpr (std::is_same_v<T, long long>)
            return "LongBinding";
        else if constexpr (std::is_same_v<T, float>)
            return "FloatBinding";
        else
            return "DoubleBinding";
    }
    template <typename B>
    std::string described(const std::string& what, const B& binding)
    {
        using T = std::decay_t<decltype(binding->get())>;
        const auto value = binding->get();
        const std::string text = std::is_integral_v<T> ? std::to_string(value) : cnaui::detail::javaText(static_cast<double>(value));
        return what + " = " + text + " (" + kindOf<T>() + ")\n";
    }
}

TEST(Bindings, ConstantsOnEitherSideLikeJavaFX)
{
    using cnaui::beans::binding::Bindings;
    cnaui::beans::property::IntegerProperty i(7);
    cnaui::beans::property::LongProperty l(7);
    cnaui::beans::property::FloatProperty f(7.5f);
    cnaui::beans::property::DoubleProperty d(7.5);
    std::string shown;
    shown += described("add(i, 2)", Bindings::add(i, 2));
    shown += described("add(2, i)", Bindings::add(2, i));
    shown += described("add(i, 2L)", Bindings::add(i, 2LL));
    shown += described("add(i, 2.5f)", Bindings::add(i, 2.5f));
    shown += described("add(i, 2.5)", Bindings::add(i, 2.5));
    shown += described("add(l, 2)", Bindings::add(l, 2));
    shown += described("add(f, 2)", Bindings::add(f, 2));
    shown += described("add(f, 2L)", Bindings::add(f, 2LL));
    shown += described("add(d, 2f)", Bindings::add(d, 2.0f));
    shown += described("subtract(i, 2)", Bindings::subtract(i, 2));
    shown += described("subtract(2, i)", Bindings::subtract(2, i));
    shown += described("multiply(d, 2)", Bindings::multiply(d, 2));
    shown += described("multiply(3.0, i)", Bindings::multiply(3.0, i));
    shown += described("divide(i, 2)", Bindings::divide(i, 2));
    shown += described("divide(20, i)", Bindings::divide(20, i));
    shown += described("divide(i, 2.0)", Bindings::divide(i, 2.0));
    shown += described("divide(l, 2)", Bindings::divide(l, 2));
    shown += described("max(i, 9)", Bindings::max(i, 9));
    shown += described("max(9.5, i)", Bindings::max(9.5, i));
    shown += described("min(i, 3L)", Bindings::min(i, 3LL));
    shown += described("min(3f, d)", Bindings::min(3.0f, d));
    EXPECT_EQ(shown, R"(add(i, 2) = 9 (IntegerBinding)
add(2, i) = 9 (IntegerBinding)
add(i, 2L) = 9 (LongBinding)
add(i, 2.5f) = 9.5 (FloatBinding)
add(i, 2.5) = 9.5 (DoubleBinding)
add(l, 2) = 9 (LongBinding)
add(f, 2) = 9.5 (FloatBinding)
add(f, 2L) = 9.5 (FloatBinding)
add(d, 2f) = 9.5 (DoubleBinding)
subtract(i, 2) = 5 (IntegerBinding)
subtract(2, i) = -5 (IntegerBinding)
multiply(d, 2) = 15.0 (DoubleBinding)
multiply(3.0, i) = 21.0 (DoubleBinding)
divide(i, 2) = 3 (IntegerBinding)
divide(20, i) = 2 (IntegerBinding)
divide(i, 2.0) = 3.5 (DoubleBinding)
divide(l, 2) = 3 (LongBinding)
max(i, 9) = 9 (IntegerBinding)
max(9.5, i) = 9.5 (DoubleBinding)
min(i, 3L) = 3 (LongBinding)
min(3f, d) = 3.0 (DoubleBinding)
)");
    // JavaFX throws ArithmeticException when the value of an integer division by zero is asked for; CNAUI throws
    // std::domain_error then (differences.md). A division of decimals gives Infinity.
    const auto byZero = Bindings::divide(i, 0);
    EXPECT_THROW((void)byZero->get(), std::domain_error);
    EXPECT_TRUE(std::isinf(Bindings::divide(d, 0)->get()));
    // A binding follows its observable; an expression's result can stand on either side as well.
    const auto sum = Bindings::add(i, 2);
    i.set(10);
    EXPECT_EQ(sum->get(), 12);
    EXPECT_DOUBLE_EQ(Bindings::multiply(Bindings::multiply(d, d), 2.0)->get(), 112.5);
    EXPECT_EQ(Bindings::subtract(100, Bindings::add(i, i))->get(), 80);
}

// JavaFX 21, tools/javafx-probes/PropertyTextLab.java (propertytext-fx.txt): what toString() of a property or binding
// tells. JavaFX writes the bean's toString(); here a bean is an address and is written as one, and a string property
// holds an empty string where JavaFX holds null.
TEST(PropertyText, LikeJavaFX)
{
    using namespace cnaui::beans;
    using namespace cnaui::beans::property;
    struct Bean
    {
        [[nodiscard]] std::string toString() const { return "TheBean"; }
    } bean;
    const std::string theBean = std::format("bean: {}", static_cast<const void*>(&bean));
    EXPECT_EQ(SimpleIntegerProperty(10).toString(), "IntegerProperty [value: 10]");
    EXPECT_EQ(SimpleIntegerProperty(&bean, "count", 10).toString(), "IntegerProperty [" + theBean + ", name: count, value: 10]");
    EXPECT_EQ(SimpleIntegerProperty(nullptr, "count", 10).toString(), "IntegerProperty [name: count, value: 10]");
    EXPECT_EQ(SimpleIntegerProperty(&bean, "", 10).toString(), "IntegerProperty [" + theBean + ", value: 10]");
    EXPECT_EQ(SimpleDoubleProperty(1.5).toString(), "DoubleProperty [value: 1.5]");
    EXPECT_EQ(SimpleDoubleProperty(100).toString(), "DoubleProperty [value: 100.0]");
    EXPECT_EQ(SimpleFloatProperty(2.25f).toString(), "FloatProperty [value: 2.25]");
    EXPECT_EQ(SimpleLongProperty(7).toString(), "LongProperty [value: 7]");
    EXPECT_EQ(SimpleBooleanProperty(true).toString(), "BooleanProperty [value: true]");
    EXPECT_EQ(SimpleStringProperty("text").toString(), "StringProperty [value: text]");
    EXPECT_EQ(SimpleStringProperty().toString(), "StringProperty [value: ]"); // JavaFX: value: null
    EXPECT_EQ(SimpleObjectProperty<Bean>(bean).toString(), "ObjectProperty [value: TheBean]");
    EXPECT_EQ(SimpleObjectProperty<std::shared_ptr<Bean>>().toString(), "ObjectProperty [value: null]");
    EXPECT_EQ(SimpleListProperty<std::string>(cnaui::collections::FXCollections::observableArrayList<std::string>("a", "b")).toString(), "ListProperty [value: [a, b]]");
    EXPECT_EQ(SimpleListProperty<std::string>().toString(), "ListProperty [value: null]");
    EXPECT_EQ(SimpleSetProperty<std::string>(cnaui::collections::FXCollections::observableSet<std::string>("a")).toString(), "SetProperty [value: [a]]");
    EXPECT_EQ((SimpleMapProperty<std::string, int>(cnaui::collections::FXCollections::observableHashMap<std::string, int>()).toString()), "MapProperty [value: {}]");
    SimpleIntegerProperty source(3), bound(&bean, "bound", 1);
    bound.bind(source);
    EXPECT_EQ(bound.toString(), "IntegerProperty [" + theBean + ", name: bound, bound, invalid]");
    source.set(4);
    EXPECT_EQ(bound.toString(), "IntegerProperty [" + theBean + ", name: bound, bound, invalid]");
    (void)bound.get();
    EXPECT_EQ(bound.toString(), "IntegerProperty [" + theBean + ", name: bound, bound, value: 4]");
    ReadOnlyIntegerWrapper wrapper(&bean, "wrapped", 5);
    EXPECT_EQ(wrapper.toString(), "IntegerProperty [" + theBean + ", name: wrapped, value: 5]");
    EXPECT_EQ(wrapper.getReadOnlyProperty().toString(), "ReadOnlyIntegerProperty [" + theBean + ", name: wrapped, value: 5]");
    ReadOnlyStringWrapper text("w");
    EXPECT_EQ(text.getReadOnlyProperty().toString(), "ReadOnlyStringProperty [value: w]");
    SimpleIntegerProperty one(1);
    const auto sum = one.add(2);
    EXPECT_EQ(sum->toString(), "IntegerBinding [invalid]");
    EXPECT_EQ(one.asString()->toString(), "StringBinding [invalid]");
    (void)sum->get();
    EXPECT_EQ(sum->toString(), "IntegerBinding [value: 3]");
}

// JavaFX 21, tools/javafx-probes/CollectionPropertyLab.java (collectionproperty-fx.txt): what the listeners of a
// ListProperty, SetProperty and MapProperty hear. A change of the content is a change of the value with the same
// collection as old and new one, and it is passed on; another collection is a change of all its elements.
TEST(CollectionProperties, ListenersHearLikeJavaFX)
{
    using namespace cnaui::beans::property;
    using cnaui::collections::FXCollections;
    using cnaui::detail::valueText;
    std::string log;
    const auto p = [&](const std::string& line) { log += line + "\n"; };
    SimpleListProperty<std::string> lp(FXCollections::observableArrayList<std::string>("a"));
    lp.addListener(InvalidationListener([&](const Observable&) { p("  invalidated"); }));
    lp.addListener(cnaui::beans::value::ChangeListener<std::shared_ptr<cnaui::collections::ObservableList<std::string>>>([&](const auto&, const auto& a, const auto& b) {
        p("  changed old " + valueText(a) + " new " + valueText(b) + " same " + (a == b ? "true" : "false"));
    }));
    lp.addListener([&](cnaui::collections::ListChangeListener<std::string>::Change& c) {
        while (c.next())
            p(std::format("  list change from {} to {} removed {} added {} replaced {}", c.getFrom(), c.getTo(), valueText(c.getRemoved()),
                          c.wasAdded() ? valueText(c.getAddedSubList()) : "[]", c.wasReplaced() ? "true" : "false"));
    });
    p("add b");
    lp->add("b");
    p("set [x, y]");
    auto other = FXCollections::observableArrayList<std::string>("x", "y");
    lp.set(other);
    p("set the same list");
    lp.set(other);
    p("set an equal list");
    lp.set(FXCollections::observableArrayList<std::string>("x", "y"));
    p("set null");
    lp.set(nullptr);
    p("set [z]");
    lp.set(FXCollections::observableArrayList<std::string>("z"));
    p("set empty");
    lp.set(FXCollections::observableArrayList<std::string>());
    p("old list changed");
    other->add("w");

    SimpleSetProperty<std::string> sp(FXCollections::observableSet<std::string>("a"));
    sp.addListener(cnaui::beans::value::ChangeListener<std::shared_ptr<cnaui::collections::ObservableSet<std::string>>>([&](const auto&, const auto& a, const auto& b) { p("  set changed old " + valueText(a) + " new " + valueText(b)); }));
    sp.addListener([&](const cnaui::collections::ObservableSet<std::string>::Change& c) {
        p("  set change " + (c.wasAdded() ? "added " + *c.getElementAdded() : "") + (c.wasRemoved() ? "removed " + *c.getElementRemoved() : ""));
    });
    p("set add b");
    sp->add("b");
    p("set set [x]");
    sp.set(FXCollections::observableSet<std::string>("x"));
    p("set set null");
    sp.set(nullptr);

    SimpleMapProperty<std::string, int> mp(FXCollections::observableHashMap<std::string, int>());
    mp->put("a", 1);
    mp.addListener(cnaui::beans::value::ChangeListener<std::shared_ptr<cnaui::collections::ObservableMap<std::string, int>>>([&](const auto&, const auto& a, const auto& b) { p("  map changed old " + valueText(a) + " new " + valueText(b)); }));
    mp.addListener([&](const cnaui::collections::ObservableMap<std::string, int>::Change& c) {
        p("  map change key " + c.getKey() + (c.wasRemoved() ? " removed " + std::to_string(c.getValueRemoved()) : "") + (c.wasAdded() ? " added " + std::to_string(c.getValueAdded()) : ""));
    });
    p("map put b");
    mp->put("b", 2);
    auto m2 = FXCollections::observableHashMap<std::string, int>();
    m2->put("x", 9);
    p("map set {x=9}");
    mp.set(m2);
    // collectionproperty-fx.txt without the part about bindings and "list is the property"
    EXPECT_EQ(log, R"(add b
  invalidated
  changed old [a, b] new [a, b] same true
  list change from 1 to 2 removed [] added [b] replaced false
set [x, y]
  invalidated
  changed old [a, b] new [x, y] same false
  list change from 0 to 2 removed [a, b] added [x, y] replaced true
set the same list
set an equal list
  invalidated
  changed old [x, y] new [x, y] same false
  list change from 0 to 2 removed [x, y] added [x, y] replaced true
set null
  invalidated
  changed old [x, y] new null same false
  list change from 0 to 0 removed [x, y] added [] replaced false
set [z]
  invalidated
  changed old null new [z] same false
  list change from 0 to 1 removed [] added [z] replaced false
set empty
  invalidated
  changed old [z] new [] same false
  list change from 0 to 0 removed [z] added [] replaced false
old list changed
set add b
  set changed old [a, b] new [a, b]
  set change added b
set set [x]
  set changed old [a, b] new [x]
  set change removed a
  set change removed b
  set change added x
set set null
  set changed old [x] new null
  set change removed x
map put b
  map changed old {a=1, b=2} new {a=1, b=2}
  map change key b added 2
map set {x=9}
  map changed old {a=1, b=2} new {x=9}
  map change key a removed 1
  map change key b removed 2
  map change key x added 9
)");
}

// valueAt() and asString() of collection properties, as the examples of Learn JavaFX 17 show them in JavaFX 21
// (BindingToListElements, MapBindingTest, ListBindingTest): the binding follows the collection that the property holds.
TEST(CollectionProperties, ValueAtAndTextLikeJavaFX)
{
    using namespace cnaui::beans::property;
    using cnaui::collections::FXCollections;
    using cnaui::detail::valueText;
    SimpleListProperty<std::string> lp(FXCollections::observableArrayList<std::string>());
    const auto last = lp.valueAt(lp.sizeProperty().subtract(1));
    const auto first = lp.valueAt(0);
    std::string seen;
    const auto look = [&] { seen += "List:" + valueText(lp.get()) + ", Last Value: " + valueText(last->get()) + ", first " + valueText(first->get()) + "\n"; };
    look();
    lp->add("John");
    look();
    lp->addAll("Donna", "Geshan");
    look();
    lp->remove("Geshan");
    look();
    lp.set(FXCollections::observableArrayList<std::string>("Other"));
    look();
    lp->clear();
    look();
    EXPECT_EQ(seen, R"(List:[], Last Value: null, first null
List:[John], Last Value: John, first John
List:[John, Donna, Geshan], Last Value: Geshan, first John
List:[John, Donna], Last Value: Donna, first John
List:[Other], Last Value: Other, first Other
List:[], Last Value: null, first null
)");
    SimpleMapProperty<std::string, double> mp(FXCollections::observableHashMap<std::string, double>());
    const auto ken = mp.valueAt("Ken");
    SimpleStringProperty initStr("Size: "), desc;
    desc.bind(initStr.concat(mp.sizeProperty())->concat(", Map: ")->concat(mp.asString())->concat(", Ken Salary: ")->concat(*ken));
    EXPECT_EQ(desc.get(), "Size: 0, Map: {}, Ken Salary: null");
    mp->put("Ken", 7890.90);
    mp->put("Jim", 9800.80);
    EXPECT_EQ(desc.get(), "Size: 2, Map: {Jim=9800.8, Ken=7890.9}, Ken Salary: 7890.9"); // JavaFX: in the order of a HashMap
    auto other = FXCollections::observableHashMap<std::string, double>();
    mp.set(other);
    EXPECT_EQ(desc.get(), "Size: 0, Map: {}, Ken Salary: null");
    other->put("Ken", 7500.90);
    EXPECT_EQ(desc.get(), "Size: 1, Map: {Ken=7500.9}, Ken Salary: 7500.9");
}

namespace
{
    /// A binding of one's own, as Ensemble8's String Binding sample makes one (tools/javafx-probes/BindingSubclassLab.java).
    class OwnBinding final : public binding::StringBinding
    {
    public:
        OwnBinding(const StringProperty& source, const StringProperty& other) : source_(source) { bind(source, other); }
        void forget(const StringProperty& p) { unbind(p); }
        mutable int computed = 0;
        int invalidating = 0;
        [[nodiscard]] std::string state() const
        {
            return std::format("computed {} invalidating {} valid {} {}", computed, invalidating, isValid(), toString());
        }

    protected:
        [[nodiscard]] std::string computeValue() const override
        {
            ++computed;
            return "<" + source_.get() + ">";
        }
        void onInvalidating() override { ++invalidating; }

    private:
        const StringProperty& source_;
    };
}

// A subclass of StringBinding computes when asked and out of date, hears of its dependencies through bind(), calls
// onInvalidating() as JavaFX does; unbind() stops all listening and dispose() does nothing for it, as measured.
TEST(Property, ABindingOfOnesOwnBehavesLikeJavaFX)
{
    SimpleStringProperty a("a"), b("x");
    auto own = std::make_shared<OwnBinding>(a, b);
    std::string heard;
    std::vector<std::string> log{"new: " + own->state()};
    // the value first, then the state: the operands of + have no order of their own
    const auto got = [&log](const std::shared_ptr<OwnBinding>& binding) {
        const std::string value = binding->get();
        log.push_back("get " + value + ": " + binding->state());
    };
    own->addListener(InvalidationListener([&](const Observable&) { heard += "invalidated "; }));
    log.push_back("after listener: " + own->state());
    got(own);
    a.set("b");
    log.push_back("a=b: " + own->state() + " heard " + heard);
    a.set("c");
    log.push_back("a=c while invalid: " + own->state() + " heard " + heard);
    got(own);
    b.set("y");
    log.push_back("b=y: " + own->state() + " heard " + heard);
    got(own);
    own->forget(a);
    a.set("d");
    log.push_back("unbind a, a=d: " + own->state() + " heard " + heard);
    got(own);
    b.set("w");
    log.push_back("after unbind a, b=w: " + own->state() + " heard " + heard);
    got(own);
    SimpleStringProperty c("c"), d("d");
    auto second = std::make_shared<OwnBinding>(c, d);
    (void)second->get();
    second->dispose();
    d.set("e");
    log.push_back("second: dispose, d=e: " + second->state());
    own->dispose();
    b.set("z");
    log.push_back("dispose, b=z: " + own->state() + " heard " + heard);
    got(own);
    own->invalidate();
    log.push_back("invalidate(): " + own->state() + " heard " + heard);
    own->invalidate();
    log.push_back("invalidate() again: " + own->state() + " heard " + heard);
    SimpleStringProperty target;
    target.bind(own);
    const std::string bound = target.get();
    log.push_back("bound property: " + bound + " " + own->state());
    // JavaFX 21 (BindingSubclassLab-fx.txt; its first line also prints the empty getDependencies(), which CNAUI has not)
    const std::vector<std::string> javafx{
        "new: computed 0 invalidating 0 valid false StringBinding [invalid]",
        "after listener: computed 1 invalidating 0 valid true StringBinding [value: <a>]",
        "get <a>: computed 1 invalidating 0 valid true StringBinding [value: <a>]",
        "a=b: computed 1 invalidating 1 valid false StringBinding [invalid] heard invalidated ",
        "a=c while invalid: computed 1 invalidating 1 valid false StringBinding [invalid] heard invalidated ",
        "get <c>: computed 2 invalidating 1 valid true StringBinding [value: <c>]",
        "b=y: computed 2 invalidating 2 valid false StringBinding [invalid] heard invalidated invalidated ",
        "get <c>: computed 3 invalidating 2 valid true StringBinding [value: <c>]",
        "unbind a, a=d: computed 3 invalidating 2 valid true StringBinding [value: <c>] heard invalidated invalidated ",
        "get <c>: computed 3 invalidating 2 valid true StringBinding [value: <c>]",
        "after unbind a, b=w: computed 3 invalidating 2 valid true StringBinding [value: <c>] heard invalidated invalidated ",
        "get <c>: computed 3 invalidating 2 valid true StringBinding [value: <c>]",
        "second: dispose, d=e: computed 1 invalidating 1 valid false StringBinding [invalid]",
        "dispose, b=z: computed 3 invalidating 2 valid true StringBinding [value: <c>] heard invalidated invalidated ",
        "get <c>: computed 3 invalidating 2 valid true StringBinding [value: <c>]",
        "invalidate(): computed 3 invalidating 3 valid false StringBinding [invalid] heard invalidated invalidated invalidated ",
        "invalidate() again: computed 3 invalidating 3 valid false StringBinding [invalid] heard invalidated invalidated invalidated ",
        "bound property: <d> computed 4 invalidating 3 valid true StringBinding [value: <d>]"};
    EXPECT_EQ(log, javafx);
}

namespace
{
    struct SelectAddress
    {
        cnaui::beans::property::SimpleStringProperty street{"Main"};
        cnaui::beans::property::SimpleDoubleProperty number{7};
        cnaui::beans::property::SimpleBooleanProperty valid{true};
        cnaui::beans::property::SimpleStringProperty& streetProperty() { return street; }
        cnaui::beans::property::SimpleDoubleProperty& numberProperty() { return number; }
        cnaui::beans::property::SimpleBooleanProperty& validProperty() { return valid; }
    };
    struct SelectPerson
    {
        cnaui::beans::property::SimpleObjectProperty<std::shared_ptr<SelectAddress>> address{std::make_shared<SelectAddress>()};
        cnaui::beans::property::SimpleObjectProperty<std::shared_ptr<SelectAddress>>& addressProperty() { return address; }
    };
}

// JavaFX 21, tools/javafx-probes/SelectLab-fx.txt: a select binding follows every link of a.b.c; where a link holds nothing it
// has the default value (JavaFX: null, 0, false; selectString null, here an empty text); a link that left is no longer followed.
TEST(Property, SelectFollowsAChainLikeJavaFX)
{
    using cnaui::beans::binding::Bindings;
    cnaui::beans::property::SimpleObjectProperty<std::shared_ptr<SelectPerson>> person{std::make_shared<SelectPerson>()};
    auto street = Bindings::select(person, &SelectPerson::addressProperty, &SelectAddress::streetProperty);
    auto streetString = Bindings::selectString(person, &SelectPerson::addressProperty, &SelectAddress::streetProperty);
    auto number = Bindings::selectDouble(person, &SelectPerson::addressProperty, &SelectAddress::numberProperty);
    auto valid = Bindings::selectBoolean(person, &SelectPerson::addressProperty, &SelectAddress::validProperty);
    static_assert(std::is_same_v<std::decay_t<decltype(street->get())>, std::string>);
    int invalidations = 0;
    auto counting = streetString->subscribe([&invalidations] { ++invalidations; });
    const auto show = [&] {
        return std::format("select {} | string '{}' | double {} | boolean {} | invalidations {}", street->get(), streetString->get(), number->get(), valid->get(), invalidations);
    };
    EXPECT_EQ(show(), "select Main | string 'Main' | double 7 | boolean true | invalidations 0");
    person.get()->address.get()->street.set("Side");
    EXPECT_EQ(show(), "select Side | string 'Side' | double 7 | boolean true | invalidations 1");
    auto other = std::make_shared<SelectAddress>();
    other->street.set("Other");
    person.get()->address.set(other);
    EXPECT_EQ(show(), "select Other | string 'Other' | double 7 | boolean true | invalidations 2");
    person.get()->address.set(nullptr);
    EXPECT_EQ(show(), "select  | string '' | double 0 | boolean false | invalidations 3");
    person.set(nullptr);
    EXPECT_EQ(show(), "select  | string '' | double 0 | boolean false | invalidations 4");
    person.set(std::make_shared<SelectPerson>());
    EXPECT_EQ(show(), "select Main | string 'Main' | double 7 | boolean true | invalidations 5");
    other->street.set("Gone"); // no longer a link
    EXPECT_EQ(show(), "select Main | string 'Main' | double 7 | boolean true | invalidations 5");
    // from an object rather than an observable
    auto fixed = std::make_shared<SelectPerson>();
    auto fromObject = Bindings::select(fixed, &SelectPerson::addressProperty, &SelectAddress::streetProperty);
    EXPECT_EQ(fromObject->get(), "Main");
    fixed->address.get()->street.set("Elsewhere");
    EXPECT_EQ(fromObject->get(), "Elsewhere");
}

// JavaFX 21, tools/javafx-probes/UnbindLab-fx.txt: a binding of one's own that unbinds one of its dependencies stops hearing that one
// only; one bound twice to the same property and unbound once still hears it.
TEST(Property, UnbindStopsOnlyTheGivenDependenciesLikeJavaFX)
{
    using namespace cnaui::beans;
    class Sum : public binding::DoubleBinding
    {
    public:
        Sum(const property::DoubleProperty& a, const property::DoubleProperty& b) : a_(a), b_(b) { bind(a, b); }
        void drop() { unbind(a_); }

    protected:
        double computeValue() const override { return a_.get() + b_.get(); }

    private:
        const property::DoubleProperty& a_;
        const property::DoubleProperty& b_;
    };
    property::SimpleDoubleProperty a(1), b(10);
    auto sum = std::make_shared<Sum>(a, b);
    EXPECT_EQ(sum->get(), 11);
    sum->drop();
    a.set(2);
    EXPECT_TRUE(sum->isValid());
    EXPECT_EQ(sum->get(), 11);
    b.set(20);
    EXPECT_FALSE(sum->isValid());
    EXPECT_EQ(sum->get(), 22);
    a.set(3);
    EXPECT_TRUE(sum->isValid());

    class Twice : public binding::DoubleBinding
    {
    public:
        explicit Twice(const property::DoubleProperty& c) : c_(c) { bind(c, c); }
        void drop() { unbind(c_); }

    protected:
        double computeValue() const override { return c_.get(); }

    private:
        const property::DoubleProperty& c_;
    };
    property::SimpleDoubleProperty c(1);
    auto twice = std::make_shared<Twice>(c);
    (void)twice->get();
    twice->drop();
    c.set(2);
    EXPECT_FALSE(twice->isValid());
    EXPECT_EQ(twice->get(), 2);
}

// JavaFX 21, tools/javafx-probes/ListPropertyLab-fx.txt: what a ListProperty reports, and in which order, when its list changes, when a
// list is put in its place, when it is cleared and when it holds no list.
TEST(Property, AListPropertyReportsLikeJavaFX)
{
    using namespace cnaui::beans;
    using Strings = cnaui::collections::ObservableList<std::string>;
    property::SimpleListProperty<std::string> p(cnaui::collections::FXCollections::observableArrayList<std::string>("apple", "pear"));
    std::string log;
    const auto text = [](const std::shared_ptr<Strings>& list) {
        if (!list)
            return std::string("null");
        std::string all = "[";
        for (int i = 0; i < list->size(); ++i)
            all += (i ? ", " : "") + list->get(i);
        return all + "]";
    };
    const auto items = [](const auto& range) {
        std::string all = "[";
        bool first = true;
        for (const auto& item : range)
        {
            all += (first ? "" : ", ") + std::string(item);
            first = false;
        }
        return all + "]";
    };
    p.addListener([&](Strings::Change& c) {
        while (c.next())
            log += "change: added " + items(c.getAddedSubList()) + " removed " + items(c.getRemoved()) + " from " + std::to_string(c.getFrom()) + " to " + std::to_string(c.getTo()) +
                   (c.wasPermutated() ? " permutated" : "") + (c.wasReplaced() ? " replaced" : "") + "\n";
    });
    p.addListener([&](const value::ObservableValue<std::shared_ptr<Strings>>&, const std::shared_ptr<Strings>& was, const std::shared_ptr<Strings>& now) {
        log += "value changed: " + text(was) + " -> " + text(now) + "\n";
    });
    p.sizeProperty().addListener([&](const value::ObservableValue<int>&, int was, int now) { log += std::format("size {} -> {}\n", was, now); });
    p.emptyProperty().addListener([&](const value::ObservableValue<bool>&, bool was, bool now) { log += std::format("empty {} -> {}\n", was, now); });
    p.getValue()->add("plum");
    p.set(cnaui::collections::FXCollections::observableArrayList<std::string>("cherry", "fig", "kiwi"));
    p.getValue()->clear();
    p.set(nullptr);
    log += std::format("size {} empty {}\n", p.sizeProperty().get(), p.emptyProperty().get());
    p.set(cnaui::collections::FXCollections::observableArrayList<std::string>("x"));
    EXPECT_EQ(log, "size 2 -> 3\n"
                   "value changed: [apple, pear, plum] -> [apple, pear, plum]\n"
                   "change: added [plum] removed [] from 2 to 3\n"
                   "value changed: [apple, pear, plum] -> [cherry, fig, kiwi]\n"
                   "change: added [cherry, fig, kiwi] removed [apple, pear, plum] from 0 to 3 replaced\n"
                   "size 3 -> 0\n"
                   "empty false -> true\n"
                   "value changed: [] -> []\n"
                   "change: added [] removed [cherry, fig, kiwi] from 0 to 0\n"
                   "value changed: [] -> null\n"
                   "change: added [] removed [] from 0 to 0\n"
                   "size 0 empty true\n"
                   "size 0 -> 1\n"
                   "empty true -> false\n"
                   "value changed: null -> [x]\n"
                   "change: added [x] removed [] from 0 to 1\n");
}

// JavaFX 21, tools/javafx-probes/ListPropertyNullLab-fx.txt: another list or null in the place of a list is reported as one change of
// all the items, even when both are empty; the same list again and null after null are not reported.
TEST(Property, AListInThePlaceOfAnotherLikeJavaFX)
{
    using Strings = cnaui::collections::ObservableList<std::string>;
    using cnaui::collections::FXCollections;
    const auto items = [](const auto& range) {
        std::string all = "[";
        bool first = true;
        for (const auto& item : range)
        {
            all += (first ? "" : ", ") + std::string(item);
            first = false;
        }
        return all + "]";
    };
    const auto run = [&](const std::shared_ptr<Strings>& first, const std::shared_ptr<Strings>& second) {
        cnaui::beans::property::SimpleListProperty<std::string> p(first);
        std::string log;
        p.addListener([&](Strings::Change& c) {
            while (c.next())
                log += " [added " + items(c.getAddedSubList()) + " removed " + items(c.getRemoved()) + std::format(" from {} to {}", c.getFrom(), c.getTo()) + (c.wasReplaced() ? " replaced" : "") + "]";
        });
        p.addListener([&](const cnaui::beans::value::ObservableValue<std::shared_ptr<Strings>>&, const auto&, const auto&) { log += " value"; });
        p.set(second);
        return log.empty() ? std::string(" nothing") : log;
    };
    const auto list = [](auto... texts) { return FXCollections::observableArrayList<std::string>(std::string(texts)...); };
    EXPECT_EQ(run(list("a", "b"), nullptr), " value [added [] removed [a, b] from 0 to 0]");
    EXPECT_EQ(run(list(), nullptr), " value [added [] removed [] from 0 to 0]");
    EXPECT_EQ(run(nullptr, list()), " value [added [] removed [] from 0 to 0]");
    EXPECT_EQ(run(nullptr, list("x")), " value [added [x] removed [] from 0 to 1]");
    EXPECT_EQ(run(nullptr, nullptr), " nothing");
    EXPECT_EQ(run(list(), list()), " value [added [] removed [] from 0 to 0]");
    const auto same = list("a");
    EXPECT_EQ(run(same, same), " nothing");
    EXPECT_EQ(run(list("a", "b"), list("c")), " value [added [c] removed [a, b] from 0 to 1 replaced]");
    EXPECT_EQ(run(list("a"), list("b", "c")), " value [added [b, c] removed [a] from 0 to 2 replaced]");
    EXPECT_EQ(run(list("a", "b"), list()), " value [added [] removed [a, b] from 0 to 0]");
}

// JavaFX 21, tools/javafx-probes/BidiConverterLab-fx.txt: a text property bound both ways to a number through a converter. Text the
// converter cannot read sets the number to its default (null for JavaFX's Integer, 0 for an int here) and leaves the text; JavaFX
// also logs the exception. Text with spaces around a number is read. Steps with JavaFX's null Integer are left out.
TEST(BidirectionalLikeJavaFX, ThroughAConverterLikeJavaFX)
{
    using cnaui::beans::property::SimpleIntegerProperty;
    using cnaui::beans::property::SimpleStringProperty;
    SimpleStringProperty text("start");
    SimpleIntegerProperty number(7);
    std::string events, log;
    auto t = text.subscribe([&](const std::string& a, const std::string& b) { events += " text " + a + "->" + b; });
    auto n = number.subscribe([&](const int& a, const int& b) { events += std::format(" number {}->{}", a, b); });
    const auto s = [&](const std::string& what, const std::function<void()>& action) {
        events.clear();
        action();
        log += std::format("{} -> text {}, number {}, events{}\n", what, text.get(), number.get(), events);
    };
    auto converter = std::make_shared<cnaui::util::converter::IntegerStringConverter>();
    s("bind text to number", [&] { cnaui::beans::binding::Bindings::bindBidirectional(text, number, converter); });
    s("number = 42", [&] { number.set(42); });
    s("text = 13", [&] { text.set("13"); });
    s("text = abc", [&] { text.set("abc"); });
    s("number = 5", [&] { number.set(5); });
    s("text = \" 8 \"", [&] { text.set(" 8 "); });
    s("unbind, number = 99", [&] { cnaui::beans::binding::Bindings::unbindBidirectional(text, number); number.set(99); });
    s("text = 1 after unbinding", [&] { text.set("1"); });
    EXPECT_EQ(log, R"(bind text to number -> text 7, number 7, events text start->7
number = 42 -> text 42, number 42, events text 7->42 number 7->42
text = 13 -> text 13, number 13, events number 42->13 text 42->13
text = abc -> text abc, number 0, events number 13->0 text 13->abc
number = 5 -> text 5, number 5, events text abc->5 number 0->5
text = " 8 " -> text  8 , number 8, events number 5->8 text 5-> 8 
unbind, number = 99 -> text  8 , number 99, events number 8->99
text = 1 after unbinding -> text 1, number 99, events text  8 ->1
)");
    cnaui::beans::property::SimpleDoubleProperty d(1234.5);
    SimpleStringProperty t2("x");
    cnaui::beans::binding::Bindings::bindBidirectional(t2, d, std::make_shared<cnaui::util::converter::NumberStringConverter>());
    EXPECT_EQ(t2.get(), "1,234.5");
    t2.set("2,500.75");
    EXPECT_EQ(d.get(), 2500.75);
    t2.set("nope");
    EXPECT_EQ(t2.get(), "nope");
    EXPECT_EQ(d.get(), 0.0);
}

// JavaFX 21, tools/javafx-probes/LazyBindingLab-fx.txt: how often a binding of one's own computes its value and reports invalidation
// and change, unobserved, with an invalidation listener and with a change listener. dispose() of such a binding does nothing.
TEST(LazyBindingLikeJavaFX, ComputesWhenAskedLikeJavaFX)
{
    using cnaui::beans::property::SimpleIntegerProperty;
    SimpleIntegerProperty a(1);
    static int computes = 0;
    class Half : public cnaui::beans::binding::IntegerBinding
    {
    public:
        explicit Half(const SimpleIntegerProperty& a) : a_(a) { bind(a); }

    protected:
        [[nodiscard]] int computeValue() const override
        {
            ++computes;
            return a_.get() / 2;
        }

    private:
        const SimpleIntegerProperty& a_;
    };
    auto b = std::make_shared<Half>(a);
    std::string events, log;
    const auto s = [&](const std::string& what, const std::function<void()>& action) {
        computes = 0;
        events.clear();
        action();
        log += std::format("{} -> computes {}, valid {}, events{}\n", what, computes, b->isValid(), events);
    };
    cnaui::util::Subscription changes;
    s("made", [] {});
    s("get()", [&] { (void)b->get(); });
    s("get() again", [&] { (void)b->get(); });
    s("a = 2, not observed", [&] { a.set(2); });
    s("a = 3, still invalid", [&] { a.set(3); });
    s("get()", [&] { (void)b->get(); });
    auto inv = b->addListener(cnaui::beans::InvalidationListener([&](const cnaui::beans::Observable&) { events += " inv"; }));
    s("invalidation listener added", [] {});
    s("a = 4", [&] { a.set(4); });
    s("a = 5, not read in between", [&] { a.set(5); });
    s("get()", [&] { (void)b->get(); });
    s("a = 6", [&] { a.set(6); });
    s("change listener added", [&] { changes = b->addListener(cnaui::beans::value::ChangeListener<int>([&](const auto&, const int& x, const int& y) { events += std::format(" change {}->{}", x, y); })); });
    s("a = 7, same half", [&] { a.set(7); });
    s("a = 8", [&] { a.set(8); });
    s("a = 9, same half", [&] { a.set(9); });
    s("change listener removed, a = 10", [&] { changes.unsubscribe(); a.set(10); });
    s("a = 11", [&] { a.set(11); });
    s("invalidate()", [&] { b->invalidate(); });
    s("get()", [&] { (void)b->get(); });
    s("dispose(), a = 12", [&] { b->dispose(); a.set(12); });
    s("get()", [&] { (void)b->get(); });
    EXPECT_EQ(log, R"(made -> computes 0, valid false, events
get() -> computes 1, valid true, events
get() again -> computes 0, valid true, events
a = 2, not observed -> computes 0, valid false, events
a = 3, still invalid -> computes 0, valid false, events
get() -> computes 1, valid true, events
invalidation listener added -> computes 0, valid true, events
a = 4 -> computes 0, valid false, events inv
a = 5, not read in between -> computes 0, valid false, events
get() -> computes 1, valid true, events
a = 6 -> computes 0, valid false, events inv
change listener added -> computes 1, valid true, events
a = 7, same half -> computes 1, valid true, events inv
a = 8 -> computes 1, valid true, events inv change 3->4
a = 9, same half -> computes 1, valid true, events inv
change listener removed, a = 10 -> computes 0, valid false, events inv
a = 11 -> computes 0, valid false, events
invalidate() -> computes 0, valid false, events
get() -> computes 1, valid true, events
dispose(), a = 12 -> computes 0, valid false, events inv
get() -> computes 1, valid true, events
)");
}

// JavaFX 21, tools/javafx-probes/MapSetLab-fx.txt: the change and invalidation reports of an observable map and set for put, remove,
// clear and the bulk operations of sets: one report per element, none for what changes nothing.
TEST(MapAndSetLikeJavaFX, ReportsLikeJavaFX)
{
    using cnaui::collections::ObservableMap;
    using cnaui::collections::ObservableSet;
    std::string log, all;
    ObservableMap<std::string, int> m;
    auto mi = m.addListener(cnaui::beans::InvalidationListener([&](const cnaui::beans::Observable&) { log += " inv"; }));
    auto mc = m.addListener([&](const ObservableMap<std::string, int>::Change& c) {
        log += " [" + c.getKey();
        if (c.wasRemoved())
            log += " -" + std::to_string(c.getValueRemoved());
        if (c.wasAdded())
            log += " +" + std::to_string(c.getValueAdded());
        log += "]";
    });
    const auto text = [](const std::optional<int>& v) { return v ? std::to_string(*v) : std::string("null"); };
    const auto mapStep = [&](const std::string& what, const std::function<std::string()>& action) {
        log.clear();
        const std::string returned = action();
        std::string now;
        for (const auto& [k, v] : m)
            now += (now.empty() ? "" : ", ") + k + "=" + std::to_string(v);
        all += "map " + what + " -> returns " + returned + ", now {" + now + "}, events" + log + "\n";
    };
    mapStep("put(a, 1)", [&] { return text(m.put("a", 1)); });
    mapStep("put(a, 1) again", [&] { return text(m.put("a", 1)); });
    mapStep("put(a, 2)", [&] { return text(m.put("a", 2)); });
    mapStep("put(b, 3), put(c, 4)", [&] { m.put("b", 3); m.put("c", 4); return std::string(); });
    mapStep("remove(z), missing", [&] { return text(m.remove("z")); });
    mapStep("remove(b)", [&] { return text(m.remove("b")); });
    mapStep("clear()", [&] { m.clear(); return std::string(); });
    mapStep("clear() empty", [&] { m.clear(); return std::string(); });
    ObservableSet<std::string> s;
    auto si = s.addListener(cnaui::beans::InvalidationListener([&](const cnaui::beans::Observable&) { log += " inv"; }));
    auto sc = s.addListener([&](const ObservableSet<std::string>::Change& c) { log += c.wasAdded() ? " +" + *c.getElementAdded() : " -" + *c.getElementRemoved(); });
    const auto setStep = [&](const std::string& what, const std::function<std::string()>& action) {
        log.clear();
        const std::string returned = action();
        std::string now;
        for (const auto& e : s)
            now += (now.empty() ? "" : ", ") + e;
        all += "set " + what + " -> returns " + returned + ", now [" + now + "], events" + log + "\n";
    };
    const auto b = [](bool v) { return std::string(v ? "true" : "false"); };
    using V = std::vector<std::string>;
    setStep("add(a)", [&] { return b(s.add("a")); });
    setStep("add(a) again", [&] { return b(s.add("a")); });
    setStep("addAll(a, b, c)", [&] { return b(s.addAll(V{"a", "b", "c"})); });
    setStep("remove(z), missing", [&] { return b(s.remove("z")); });
    setStep("removeAll(b, z)", [&] { return b(s.removeAll(V{"b", "z"})); });
    setStep("addAll(d, e), retainAll(a, d)", [&] { s.addAll(V{"d", "e"}); return b(s.retainAll(V{"a", "d"})); });
    setStep("retainAll(a, d) again", [&] { return b(s.retainAll(V{"a", "d"})); });
    setStep("clear()", [&] { s.clear(); return std::string(); });
    EXPECT_EQ(all, R"(map put(a, 1) -> returns null, now {a=1}, events inv [a +1]
map put(a, 1) again -> returns 1, now {a=1}, events
map put(a, 2) -> returns 1, now {a=2}, events inv [a -1 +2]
map put(b, 3), put(c, 4) -> returns , now {a=2, b=3, c=4}, events inv [b +3] inv [c +4]
map remove(z), missing -> returns null, now {a=2, b=3, c=4}, events
map remove(b) -> returns 3, now {a=2, c=4}, events inv [b -3]
map clear() -> returns , now {}, events inv [a -2] inv [c -4]
map clear() empty -> returns , now {}, events
set add(a) -> returns true, now [a], events inv +a
set add(a) again -> returns false, now [a], events
set addAll(a, b, c) -> returns true, now [a, b, c], events inv +b inv +c
set remove(z), missing -> returns false, now [a, b, c], events
set removeAll(b, z) -> returns true, now [a, c], events inv -b
set addAll(d, e), retainAll(a, d) -> returns true, now [a, d], events inv +d inv +e inv -c inv -e
set retainAll(a, d) again -> returns false, now [a, d], events
set clear() -> returns , now [], events inv -a inv -d
)");
}

// Review: a binding whose last value throws does not end the program when a dependency is destroyed; the error is kept and thrown
// when the value is asked for.
TEST(ReviewOfBindings, ABindingThatThrowsSurvivesItsDependencies)
{
    using cnaui::beans::binding::Bindings;
    cnaui::beans::binding::BindingPtr<int> quotient;
    {
        cnaui::beans::property::SimpleIntegerProperty numerator(1), denominator(0);
        quotient = Bindings::divide(numerator, denominator);
    }
    EXPECT_THROW((void)quotient->get(), std::domain_error);
    EXPECT_THROW((void)quotient->get(), std::domain_error);
}

// Review: a property whose binding throws tries again at the next read, as in JavaFX, rather than giving its old value.
TEST(ReviewOfBindings, APropertyReadsAgainAfterItsBindingThrew)
{
    using cnaui::beans::binding::Bindings;
    cnaui::beans::property::SimpleIntegerProperty numerator(1), denominator(0), result(99);
    result.bind(Bindings::divide(numerator, denominator));
    EXPECT_THROW((void)result.get(), std::domain_error);
    EXPECT_THROW((void)result.get(), std::domain_error);
    denominator.set(1);
    EXPECT_EQ(result.get(), 1);
}

// Review: integer arithmetic of bindings wraps around as Java's does, with no undefined behaviour.
TEST(ReviewOfBindings, IntegerArithmeticWrapsAroundLikeJava)
{
    using cnaui::beans::binding::Bindings;
    constexpr int MAX = std::numeric_limits<int>::max(), MIN = std::numeric_limits<int>::min();
    cnaui::beans::property::SimpleIntegerProperty big(MAX), least(MIN), minusOne(-1);
    EXPECT_EQ(Bindings::add(big, 1)->get(), MIN);
    EXPECT_EQ(Bindings::add(1, big)->get(), MIN);
    EXPECT_EQ(Bindings::subtract(least, 1)->get(), MAX);
    EXPECT_EQ(Bindings::multiply(big, 2)->get(), -2);
    EXPECT_EQ(Bindings::multiply(big, big)->get(), 1);
    EXPECT_EQ(Bindings::divide(least, minusOne)->get(), MIN);
    EXPECT_EQ(Bindings::divide(least, -1)->get(), MIN);
    EXPECT_EQ(Bindings::negate(least)->get(), MIN);
    EXPECT_EQ(big.add(1)->get(), MIN);
    EXPECT_EQ(least.subtract(1)->get(), MAX);
    EXPECT_EQ(big.multiply(3)->get(), static_cast<int>(static_cast<unsigned>(MAX) * 3U));
    cnaui::beans::property::SimpleLongProperty longest(std::numeric_limits<long long>::max());
    EXPECT_EQ(Bindings::add(longest, 1LL)->get(), std::numeric_limits<long long>::min());
    EXPECT_EQ(Bindings::add(1.5, big)->get(), MAX + 1.5);
}
