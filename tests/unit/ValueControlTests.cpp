// SPDX-License-Identifier: MIT
// Controls that hold a value, next to JavaFX 21 (tools/javafx-probes/ValueControlLab.java): what their methods
// and limits do, step by step. Its output stands below.
#include "UiFixture.hpp"

#include <cmath>
#include <format>
#include <map>
#include <regex>

#include "CNAUI/collections/FXCollections.hpp"
#include "CNAUI/detail/JavaFormat.hpp"
#include "CNAUI/scene/control/Pagination.hpp"
#include "CNAUI/scene/control/ProgressBar.hpp"
#include "CNAUI/scene/control/ProgressIndicator.hpp"
#include "CNAUI/scene/control/ScrollBar.hpp"
#include "CNAUI/scene/control/Slider.hpp"
#include "CNAUI/scene/control/Spinner.hpp"
#include "CNAUI/scene/layout/HBox.hpp"
#include "CNAUI/scene/layout/VBox.hpp"

using namespace cnaui::scene::control;
using cnaui::collections::FXCollections;
using cnaui::detail::javaText;

namespace
{
    const char* const JAVAFX = R"fx(
# integer spinner
initial: value 5 text '5' min 0 max 10 step 1 wrap false
increment: value 6 text '6' min 0 max 10 step 1 wrap false | text '5'->'6' value 5->6
increment(3): value 9 text '9' min 0 max 10 step 1 wrap false | text '6'->'9' value 6->9
increment(5) over the end: value 10 text '10' min 0 max 10 step 1 wrap false | text '9'->'10' value 9->10
decrement(20): value 0 text '0' min 0 max 10 step 1 wrap false | text '10'->'0' value 10->0
decrement at the start: value 0 text '0' min 0 max 10 step 1 wrap false
setValue(7): value 7 text '7' min 0 max 10 step 1 wrap false | text '0'->'7' value 0->7
setValue(99): value 10 text '10' min 0 max 10 step 1 wrap false | text '7'->'99' value 7->99 text '99'->'10' value 99->10
setValue(-5): value 0 text '0' min 0 max 10 step 1 wrap false | text '10'->'-5' value 10->-5 text '-5'->'0' value -5->0
setValue(null): value null text '' min 0 max 10 step 1 wrap false | text '0'->'' value 0->null
setValue(3) setMax(2): value 2 text '2' min 0 max 2 step 1 wrap false | text ''->'3' value null->3 text '3'->'2' value 3->2
setMin(5) above max: value 2 text '2' min 2 max 2 step 1 wrap false
setMax(20): value 2 text '2' min 2 max 20 step 1 wrap false
setMin(-3) setValue(-3): value -3 text '-3' min -3 max 20 step 1 wrap false | text '2'->'-3' value 2->-3
wrap, decrement: value 20 text '20' min -3 max 20 step 1 wrap true | text '-3'->'20' value -3->20
wrap, increment(3): value 2 text '2' min -3 max 20 step 1 wrap true | text '20'->'2' value 20->2
wrap, increment(50): value 11 text '11' min -3 max 20 step 1 wrap true | text '2'->'11' value 2->11
wrap, decrement(25): value 10 text '10' min -3 max 20 step 1 wrap true | text '11'->'10' value 11->10
setValue(10): value 10 text '10' min -3 max 20 step 1 wrap true
step 4, increment: value 14 text '14' min -3 max 20 step 4 wrap false | text '10'->'14' value 10->14
increment(0): value 14 text '14' min -3 max 20 step 4 wrap false
increment(-2): value 6 text '6' min -3 max 20 step 4 wrap false | text '14'->'6' value 14->6
editable, typed 12, commit: value 12 text '12' min -3 max 20 step 4 wrap false | text '6'->'12' value 6->12
typed 99, commit: value 20 text '20' min -3 max 20 step 4 wrap false | text '12'->'99' value 12->99 text '99'->'20' value 99->20
typed abc, commit: value 20 text 'abc' min -3 max 20 step 4 wrap false | text '20'->'abc' !NumberFormatException
typed empty, commit: value null text '' min -3 max 20 step 4 wrap false | text 'abc'->'' value 20->null
typed 7, cancelEdit: value null text '' min -3 max 20 step 4 wrap false | text ''->'7' text '7'->''
typed 8, increment: value 12 text '12' min -3 max 20 step 4 wrap false | text ''->'8' value null->8 text '8'->'12' value 8->12
setMax(-10) below min: value -3 text '-3' min -3 max -3 step 4 wrap false | text '12'->'-3' value 12->-3
setMin(-20) setMax(30): value -3 text '-3' min -20 max 30 step 4 wrap false
wrap from 1 to 12: value 1 text '1' min 1 max 12 step 1 wrap true | text '-3'->'1' value -3->1 text '1'->'12' value 1->12 text '12'->'0' value 12->0 text '0'->'1' value 0->1
wrap back: value 12 text '12' min 1 max 12 step 1 wrap true | text '1'->'12' value 1->12
wrap by 30: value 5 text '5' min 1 max 12 step 1 wrap true | text '12'->'5' value 12->5
no factory: value 5 text '5' | 5 !IllegalStateException
# stepped and double spinner
initial: value 4
increment: value 7
increment: value 10
increment: value 10
decrement(2): value 4
initial: value 0.5 text '0.5'
increment: value 0.6 text '0.6'
increment(3): value 0.9 text '0.9'
increment(3): value 1.0 text '1'
decrement(7): value 0.3 text '0.3'
decrement(9): value 0.0 text '0'
setValue(0.123456): value 0.123456 text '0.12'
step 0.25, increment: value 0.373456 text '0.37'
wrap, increment(3): value 0.0 text '0'
wrap, decrement: value 1.0 text '1'
setMax(0.5): value 0.5 text '0.5'
setMin(0.8) above max: value 0.5 text '0.5' min 0.5 max 0.5
setMax(0.1) below min: value 0.5 text '0.5' min 0.5 max 0.5
converter: value 0.5 text '0.5' | 1234.57|0.1|3|2.5|
# list spinner
initial: value a text 'a'
increment: value b text 'b'
increment(5): value c text 'c'
decrement(9): value a text 'a'
wrap, decrement: value c text 'c'
wrap, increment(4): value a text 'a'
setValue(zzz): value a text 'a'
increment after a stranger: value a text 'a'
remove the value: value c text 'c'
items replaced: value y text 'y'
items empty: value null text ''
increment on empty: value null text '' | !RuntimeException
# slider
initial: value 50.0 min 0.0 max 100.0 | 10.0 25.0 3 false false HORIZONTAL
setValue(150): value 100.0 min 0.0 max 100.0 | value 50.0->100.0
setValue(-20): value 0.0 min 0.0 max 100.0 | value 100.0->0.0
setValue(30) increment: value 40.0 min 0.0 max 100.0 | value 0.0->30.0 value 30.0->40.0
decrement: value 30.0 min 0.0 max 100.0 | value 40.0->30.0
block 25, increment: value 55.0 min 0.0 max 100.0 | value 30.0->55.0
increment: value 80.0 min 0.0 max 100.0 | value 55.0->80.0
increment: value 100.0 min 0.0 max 100.0 | value 80.0->100.0
adjustValue(33.3): value 33.3 min 0.0 max 100.0 | value 100.0->33.3
adjustValue(500): value 100.0 min 0.0 max 100.0 | value 33.3->100.0
snap, adjustValue(33.3): value 31.25 min 0.0 max 100.0 | value 100.0->31.25
snap, minor 4, adjustValue(33.3): value 35.0 min 0.0 max 100.0 | value 31.25->35.0
snap, setValue(41): value 41.0 min 0.0 max 100.0 | value 35.0->41.0
snap, increment: value 65.0 min 0.0 max 100.0 | value 41.0->65.0
setMax(40): value 40.0 min 0.0 max 40.0 | value 65.0->90.0 value 90.0->40.0
setMin(60) above max: value 60.0 min 60.0 max 60.0 | value 40.0->60.0
setMax(10) below min: value 10.0 min 10.0 max 10.0 | value 60.0->10.0
setMin(200) setMax(100): value 100.0 min 100.0 max 100.0 | value 10.0->200.0 value 200.0->100.0
valueChanging: value 55.0 min 0.0 max 100.0 | value 100.0->55.0
# scroll bar
initial: value 0.0 min 0.0 max 100.0 | 1.0 10.0 0.0 HORIZONTAL
setValue(150): value 150.0 min 0.0 max 100.0 | value 0.0->150.0
setValue(-5): value -5.0 min 0.0 max 100.0 | value 150.0->-5.0
setValue(50) increment: value 51.0 min 0.0 max 100.0 | value -5.0->50.0 value 50.0->51.0
decrement: value 50.0 min 0.0 max 100.0 | value 51.0->50.0
adjustValue(0.9): value 60.0 min 0.0 max 100.0 | value 50.0->60.0
adjustValue(0.9): value 70.0 min 0.0 max 100.0 | value 60.0->70.0
adjustValue(0.1): value 60.0 min 0.0 max 100.0 | value 70.0->60.0
adjustValue(0.55): value 50.0 min 0.0 max 100.0 | value 60.0->50.0
58, adjustValue(0.55): value 48.0 min 0.0 max 100.0 | value 50.0->58.0 value 58.0->48.0
52, adjustValue(0.55): value 62.0 min 0.0 max 100.0 | value 48.0->52.0 value 52.0->62.0
55, adjustValue(0.55): value 65.0 min 0.0 max 100.0 | value 62.0->55.0 value 55.0->65.0
95, adjustValue(1): value 100.0 min 0.0 max 100.0 | value 65.0->95.0 value 95.0->100.0
3, adjustValue(0): value 0.0 min 0.0 max 100.0 | value 100.0->3.0 value 3.0->0.0
block 30, 50, adjustValue(0.6): value 80.0 min 0.0 max 100.0 | value 0.0->50.0 value 50.0->80.0
setValue(98) increment(2): value 100.0 min 0.0 max 100.0 | value 80.0->98.0 value 98.0->99.0 value 99.0->100.0
setMax(50): value 100.0 min 0.0 max 50.0
# pagination
initial: page 2 count 5 max 10
setCurrentPageIndex(9): page 4 count 5 max 10 | page 2->4
setCurrentPageIndex(-1): page 0 count 5 max 10 | page 4->0
page 3, count 2: page 0 count 2 max 10 | page 0->3 page 3->0
count 0: page 0 count 2 max 10
count indeterminate: page 1000 count 2147483647 max 10 | page 0->1000
max indicators 0: page 0 count 2147483647 max 10 | page 1000->0
max indicators 3: page 0 count 2147483647 max 3
page 7, max indicators 5: page 0 count 2147483647 max 5 | page 0->7 page 7->0
page 7, count 20: page 0 count 20 max 5 | page 0->7 page 7->0
count 8 keeps page 7?: page 0 count 8 max 5 | page 0->7 page 7->0
count 7: page 0 count 7 max 5
count -3: page 0 count 7 max 5
max indicators -1: page 0 count 7 max 5 | page 0->4 page 4->0
# progress
initial: bar -1.0 true indicator 0.25 false
0.5: bar 0.5 false indicator 0.5 false
2.5: bar 2.5 false indicator 2.5 false
-0.5: bar -0.5 true indicator -0.5 true
0: bar 0.0 false indicator 0.0 false
NaN: bar NaN false indicator NaN false
)fx";

    const std::map<std::string, std::string>& javafx()
    {
        static const auto lines = [] {
            std::map<std::string, std::string> result;
            const std::string all = JAVAFX;
            std::string part;
            for (std::size_t from = 0; from < all.size();)
            {
                auto to = all.find('\n', from);
                if (to == std::string::npos)
                    to = all.size();
                const std::string line = all.substr(from, to - from);
                from = to + 1;
                if (line.starts_with("# "))
                    part = line.substr(2);
                else if (const auto colon = line.find(": "); colon != std::string::npos)
                {
                    std::string key = part + " / " + line.substr(0, colon);
                    for (int n = 2; result.contains(key); ++n)
                        key = part + " / " + line.substr(0, colon) + " (" + std::to_string(n) + ")";
                    result[key] = line.substr(colon + 2);
                }
            }
            return result;
        }();
        return lines;
    }
    /// The state as it is; of what was reported, where each value went in the end, and what the step wrote itself.
    std::string meaning(const std::string& line)
    {
        const auto bar = line.find(" | ");
        if (bar == std::string::npos)
            return line;
        const std::string reports = line.substr(bar + 3);
        std::string result = line.substr(0, bar) + " |";
        static const std::regex change(R"((value|page|text) ('[^']*'|\S+)->('[^']*'|\S+) ?)");
        std::map<std::string, std::pair<std::string, std::string>> net;
        for (std::sregex_iterator it(reports.begin(), reports.end(), change), end; it != end; ++it)
        {
            const std::string name = (*it)[1];
            if (!net.contains(name))
                net[name] = {(*it)[2], (*it)[3]};
            else
                net[name].second = (*it)[3];
        }
        for (const auto& [name, both] : net)
            if (both.first != both.second)
                result += " " + name + " " + both.first + "->" + both.second;
        std::string rest = std::regex_replace(reports, change, "");
        while (!rest.empty() && rest.back() == ' ')
            rest.pop_back();
        return rest.empty() ? result : result + " " + rest;
    }
    std::string truth(bool value) { return value ? "true" : "false"; }
}

class ValueControlsLikeJavaFX : public cnaui::test::UiTest
{
protected:
    /// What the listeners write: shared with them, because the scene still tells them of changes when it ends, after
    /// the members of this class are gone.
    std::shared_ptr<std::string> shared = std::make_shared<std::string>();
    std::string& log = *shared;
    std::string section;
    std::map<std::string, std::string> ours;
    std::vector<std::string> order;
    std::vector<cnaui::util::Subscription> kept;
    /// The listeners of a test end with it: the scene still changes things when it goes, after the test's variables.
    void TearDown() override
    {
        for (auto& subscription : kept)
            subscription.unsubscribe();
        kept.clear();
        UiTest::TearDown();
    }
    void step(const std::string& name, const std::function<void()>& action, const std::function<std::string()>& state)
    {
        log.clear();
        try
        {
            action();
        }
        catch (const std::exception&)
        {
            log += "!Exception ";
        }
        while (!log.empty() && log.back() == ' ')
            log.pop_back();
        std::string key = section + " / " + name;
        for (int n = 2; ours.contains(key); ++n)
            key = section + " / " + name + " (" + std::to_string(n) + ")";
        ours[key] = state() + (log.empty() ? "" : " | " + log);
        order.push_back(key);
    }
    void compare(const std::map<std::string, std::string>& known = {})
    {
        for (const auto& key : order)
        {
            const auto found = javafx().find(key);
            std::string expected = found != javafx().end() ? meaning(found->second) : "(JavaFX has no such line)";
            expected = std::regex_replace(expected, std::regex(R"(!\w+Exception)"), "!Exception");
            if (const auto different = known.find(key); different != known.end())
                EXPECT_EQ(meaning(ours[key]), different->second) << key << ", where JavaFX has: " << expected;
            else
                EXPECT_EQ(meaning(ours[key]), expected) << key << "\n  as reported here: " << ours[key] << "\n  and by JavaFX:    " << (found != javafx().end() ? found->second : "");
        }
        for (const auto& [key, text] : known)
            EXPECT_TRUE(ours.contains(key)) << "no step " << key;
    }
};

TEST_F(ValueControlsLikeJavaFX, Spinners)
{
    auto ints = std::make_shared<Spinner<int>>(0, 10, 5);
    auto stepped = std::make_shared<Spinner<int>>(0, 10, 4, 3);
    auto doubles = std::make_shared<Spinner<double>>(0.0, 1.0, 0.5, 0.1);
    auto words = std::make_shared<Spinner<std::string>>(FXCollections::observableArrayList<std::string>("a", "b", "c"));
    show(std::make_shared<cnaui::scene::layout::VBox>(ints, stepped, doubles, words), 300, 300);

    section = "integer spinner";
    auto f = std::dynamic_pointer_cast<IntegerSpinnerValueFactory>(ints->getValueFactory());
    ASSERT_TRUE(f);
    kept.push_back(ints->valueProperty().subscribe([out = shared](const int& a, const int& b) { *out += std::format("value {}->{} ", a, b); }));
    kept.push_back(ints->getEditor()->textProperty().subscribe([out = shared](const std::string& a, const std::string& b) { *out += "text '" + a + "'->'" + b + "' "; }));
    const auto is = [&] {
        return std::format("value {} text '{}' min {} max {} step {} wrap {}", ints->getValue(), ints->getEditor()->getText(), f->getMin(), f->getMax(), f->getAmountToStepBy(), truth(f->isWrapAround()));
    };
    step("initial", [] {}, is);
    step("increment", [&] { ints->increment(); }, is);
    step("increment(3)", [&] { ints->increment(3); }, is);
    step("increment(5) over the end", [&] { ints->increment(5); }, is);
    step("decrement(20)", [&] { ints->decrement(20); }, is);
    step("decrement at the start", [&] { ints->decrement(); }, is);
    step("setValue(7)", [&] { f->setValue(7); }, is);
    step("setValue(99)", [&] { f->setValue(99); }, is);
    step("setValue(-5)", [&] { f->setValue(-5); }, is);
    step("setValue(3) setMax(2)", [&] {
        f->setValue(3);
        f->setMax(2);
    }, is);
    step("setMin(5) above max", [&] { f->setMin(5); }, is);
    step("setMax(20)", [&] { f->setMax(20); }, is);
    step("setMin(-3) setValue(-3)", [&] {
        f->setMin(-3);
        f->setValue(-3);
    }, is);
    step("wrap, decrement", [&] {
        f->setWrapAround(true);
        ints->decrement();
    }, is);
    step("wrap, increment(3)", [&] { ints->increment(3); }, is);
    step("wrap, increment(50)", [&] { ints->increment(50); }, is);
    step("wrap, decrement(25)", [&] { ints->decrement(25); }, is);
    step("setValue(10)", [&] { f->setValue(10); }, is);
    step("step 4, increment", [&] {
        f->setWrapAround(false);
        f->setAmountToStepBy(4);
        ints->increment();
    }, is);
    step("increment(0)", [&] { ints->increment(0); }, is);
    step("increment(-2)", [&] { ints->increment(-2); }, is);
    step("editable, typed 12, commit", [&] {
        ints->setEditable(true);
        ints->getEditor()->setText("12");
        ints->commitValue();
    }, is);
    step("typed 99, commit", [&] {
        ints->getEditor()->setText("99");
        ints->commitValue();
    }, is);
    step("typed abc, commit", [&] {
        ints->getEditor()->setText("abc");
        ints->commitValue();
    }, is);

    step("setMax(-10) below min", [&] { f->setMax(-10); }, is);
    step("setMin(-20) setMax(30)", [&] {
        f->setMin(-20);
        f->setMax(30);
    }, is);
    step("wrap from 1 to 12", [&] {
        f->setMin(1);
        f->setMax(12);
        f->setAmountToStepBy(1);
        f->setWrapAround(true);
        f->setValue(12);
        ints->increment();
    }, is);
    step("wrap back", [&] { ints->decrement(); }, is);
    step("wrap by 30", [&] { ints->increment(30); }, is);

    section = "stepped and double spinner";
    const auto ss = [&] { return std::format("value {}", stepped->getValue()); };
    step("initial", [] {}, ss);
    step("increment", [&] { stepped->increment(); }, ss);
    step("increment", [&] { stepped->increment(); }, ss);
    step("increment", [&] { stepped->increment(); }, ss);
    step("decrement(2)", [&] { stepped->decrement(2); }, ss);
    auto df = std::dynamic_pointer_cast<DoubleSpinnerValueFactory>(doubles->getValueFactory());
    ASSERT_TRUE(df);
    const auto ds = [&] { return "value " + javaText(doubles->getValue()) + " text '" + doubles->getEditor()->getText() + "'"; };
    step("initial", [] {}, ds);
    step("increment", [&] { doubles->increment(); }, ds);
    step("increment(3)", [&] { doubles->increment(3); }, ds);
    step("increment(3)", [&] { doubles->increment(3); }, ds);
    step("decrement(7)", [&] { doubles->decrement(7); }, ds);
    step("decrement(9)", [&] { doubles->decrement(9); }, ds);
    step("setValue(0.123456)", [&] { df->setValue(0.123456); }, ds);
    step("step 0.25, increment", [&] {
        df->setAmountToStepBy(0.25);
        doubles->increment();
    }, ds);
    step("wrap, increment(3)", [&] {
        df->setWrapAround(true);
        doubles->increment(3);
    }, ds);
    step("wrap, decrement", [&] { doubles->decrement(); }, ds);
    step("setMax(0.5)", [&] { df->setMax(0.5); }, ds);
    const auto limits = [&] { return ds() + " min " + javaText(df->getMin()) + " max " + javaText(df->getMax()); };
    step("setMin(0.8) above max", [&] { df->setMin(0.8); }, limits);
    step("setMax(0.1) below min", [&] { df->setMax(0.1); }, limits);
    step("converter", [&] {
        const auto& c = df->getConverter();
        log += c->toString(1234.5678) + "|" + c->toString(0.1) + "|" + c->toString(3.0) + "|" + javaText(c->fromString("2.5")) + "|";
    }, ds);

    section = "list spinner";
    auto lf = std::dynamic_pointer_cast<ListSpinnerValueFactory<std::string>>(words->getValueFactory());
    ASSERT_TRUE(lf);
    const auto ws = [&] { return "value " + (words->getValue().empty() ? std::string("null") : words->getValue()) + " text '" + words->getEditor()->getText() + "'"; };
    step("initial", [] {}, ws);
    step("increment", [&] { words->increment(); }, ws);
    step("increment(5)", [&] { words->increment(5); }, ws);
    step("decrement(9)", [&] { words->decrement(9); }, ws);
    step("wrap, decrement", [&] {
        lf->setWrapAround(true);
        words->decrement();
    }, ws);
    step("wrap, increment(4)", [&] { words->increment(4); }, ws);
    step("setValue(zzz)", [&] { lf->setValue("zzz"); }, ws);
    step("increment after a stranger", [&] { words->increment(); }, ws);
    step("remove the value", [&] {
        lf->setValue("b");
        lf->getItems()->remove(std::string("b"));
    }, ws);
    step("items replaced", [&] { lf->setItems(FXCollections::observableArrayList<std::string>("x", "y")); }, ws);
    step("items empty", [&] { lf->getItems()->clear(); }, ws);
    compare({
        // Without a "null" value the steps that set it are left out, so that the value before is another one here.
        {"integer spinner / setValue(3) setMax(2)", "value 2 text '2' min 0 max 2 step 1 wrap false | text '0'->'2' value 0->2"},
        {"integer spinner / setMax(-10) below min", "value -3 text '-3' min -3 max -3 step 4 wrap false | text 'abc'->'-3' value 20->-3"},
        // Around the ends the values go on in a circle here. JavaFX does so for a range that starts at 0; for another
        // one it comes out at other numbers: from 20 by 3 in -3..20 at 2, from 12 by 30 in 1..12 at 5.
        {"integer spinner / wrap, increment(3)", "value -1 text '-1' min -3 max 20 step 1 wrap true | text '20'->'-1' value 20->-1"},
        {"integer spinner / wrap, increment(50)", "value 1 text '1' min -3 max 20 step 1 wrap true | text '-1'->'1' value -1->1"},
        {"integer spinner / wrap, decrement(25)", "value 0 text '0' min -3 max 20 step 1 wrap true | text '1'->'0' value 1->0"},
        {"integer spinner / setValue(10)", "value 10 text '10' min -3 max 20 step 1 wrap true | text '0'->'10' value 0->10"},
        {"integer spinner / wrap by 30", "value 6 text '6' min 1 max 12 step 1 wrap true | text '12'->'6' value 12->6"},
        // After a value that was not taken JavaFX does not step once.
        {"list spinner / increment after a stranger", "value b text 'b'"},
    });
}

TEST_F(ValueControlsLikeJavaFX, SliderScrollBarPaginationAndProgress)
{
    auto slider = std::make_shared<Slider>(0, 100, 50);
    auto bar = std::make_shared<ScrollBar>();
    auto pages = std::make_shared<Pagination>(5, 2);
    auto progress = std::make_shared<ProgressBar>();
    auto indicator = std::make_shared<ProgressIndicator>(0.25);
    show(std::make_shared<cnaui::scene::layout::VBox>(slider, bar, pages, progress, indicator), 300, 400);
    const auto orientation = [](cnaui::geometry::Orientation o) { return o == cnaui::geometry::Orientation::HORIZONTAL ? "HORIZONTAL" : "VERTICAL"; };

    section = "slider";
    kept.push_back(slider->valueProperty().subscribe([out = shared](const double& a, const double& b) { *out += "value " + javaText(a) + "->" + javaText(b) + " "; }));
    const auto sl = [&] { return "value " + javaText(slider->getValue()) + " min " + javaText(slider->getMin()) + " max " + javaText(slider->getMax()); };
    step("initial", [&] {
        log += javaText(slider->getBlockIncrement()) + " " + javaText(slider->getMajorTickUnit()) + " " + std::to_string(slider->getMinorTickCount()) + " " + truth(slider->isSnapToTicks()) + " " +
               truth(slider->isShowTickMarks()) + " " + orientation(slider->getOrientation());
    }, sl);
    step("setValue(150)", [&] { slider->setValue(150); }, sl);
    step("setValue(-20)", [&] { slider->setValue(-20); }, sl);
    step("setValue(30) increment", [&] {
        slider->setValue(30);
        slider->increment();
    }, sl);
    step("decrement", [&] { slider->decrement(); }, sl);
    step("block 25, increment", [&] {
        slider->setBlockIncrement(25);
        slider->increment();
    }, sl);
    step("increment", [&] { slider->increment(); }, sl);
    step("increment", [&] { slider->increment(); }, sl);
    step("adjustValue(33.3)", [&] { slider->adjustValue(33.3); }, sl);
    step("adjustValue(500)", [&] { slider->adjustValue(500); }, sl);
    step("snap, adjustValue(33.3)", [&] {
        slider->setSnapToTicks(true);
        slider->adjustValue(33.3);
    }, sl);
    step("snap, minor 4, adjustValue(33.3)", [&] {
        slider->setMinorTickCount(4);
        slider->adjustValue(33.3);
    }, sl);
    step("snap, setValue(41)", [&] { slider->setValue(41); }, sl);
    step("snap, increment", [&] { slider->increment(); }, sl);
    step("setMax(40)", [&] {
        slider->setSnapToTicks(false);
        slider->setValue(90);
        slider->setMax(40);
    }, sl);
    step("setMin(60) above max", [&] { slider->setMin(60); }, sl);
    step("setMax(10) below min", [&] { slider->setMax(10); }, sl);
    step("setMin(200) setMax(100)", [&] {
        slider->setMin(200);
        slider->setMax(100);
    }, sl);
    step("valueChanging", [&] {
        slider->setMin(0);
        slider->setMax(100);
        slider->setValueChanging(true);
        slider->setValue(55);
        slider->setValueChanging(false);
    }, sl);

    section = "scroll bar";
    kept.push_back(bar->valueProperty().subscribe([out = shared](const double& a, const double& b) { *out += "value " + javaText(a) + "->" + javaText(b) + " "; }));
    const auto bs = [&] { return "value " + javaText(bar->getValue()) + " min " + javaText(bar->getMin()) + " max " + javaText(bar->getMax()); };
    step("initial", [&] { log += javaText(bar->getUnitIncrement()) + " " + javaText(bar->getBlockIncrement()) + " " + javaText(bar->getVisibleAmount()) + " " + orientation(bar->getOrientation()); }, bs);
    step("setValue(150)", [&] { bar->setValue(150); }, bs);
    step("setValue(-5)", [&] { bar->setValue(-5); }, bs);
    step("setValue(50) increment", [&] {
        bar->setValue(50);
        bar->increment();
    }, bs);
    step("decrement", [&] { bar->decrement(); }, bs);
    step("adjustValue(0.9)", [&] { bar->adjustValue(0.9); }, bs);
    step("adjustValue(0.9)", [&] { bar->adjustValue(0.9); }, bs);
    step("adjustValue(0.1)", [&] { bar->adjustValue(0.1); }, bs);
    step("adjustValue(0.55)", [&] { bar->adjustValue(0.55); }, bs);
    const auto from = [&](double value, double position) {
        bar->setValue(value);
        bar->adjustValue(position);
    };
    step("58, adjustValue(0.55)", [&] { from(58, 0.55); }, bs);
    step("52, adjustValue(0.55)", [&] { from(52, 0.55); }, bs);
    step("55, adjustValue(0.55)", [&] { from(55, 0.55); }, bs);
    step("95, adjustValue(1)", [&] { from(95, 1); }, bs);
    step("3, adjustValue(0)", [&] { from(3, 0); }, bs);
    step("block 30, 50, adjustValue(0.6)", [&] {
        bar->setBlockIncrement(30);
        from(50, 0.6);
        bar->setBlockIncrement(10);
    }, bs);
    step("setValue(98) increment(2)", [&] {
        bar->setValue(98);
        bar->increment();
        bar->increment();
        bar->increment();
    }, bs);
    step("setMax(50)", [&] { bar->setMax(50); }, bs);

    section = "pagination";
    kept.push_back(pages->currentPageIndexProperty().subscribe([out = shared](const int& a, const int& b) { *out += std::format("page {}->{} ", a, b); }));
    const auto ps = [&] { return std::format("page {} count {} max {}", pages->getCurrentPageIndex(), pages->getPageCount(), pages->getMaxPageIndicatorCount()); };
    step("initial", [] {}, ps);
    step("setCurrentPageIndex(9)", [&] { pages->setCurrentPageIndex(9); }, ps);
    step("setCurrentPageIndex(-1)", [&] { pages->setCurrentPageIndex(-1); }, ps);
    step("page 3, count 2", [&] {
        pages->setCurrentPageIndex(3);
        pages->setPageCount(2);
    }, ps);
    step("count 0", [&] { pages->setPageCount(0); }, ps);
    step("count indeterminate", [&] {
        pages->setPageCount(Pagination::INDETERMINATE);
        pages->setCurrentPageIndex(1000);
    }, ps);
    step("max indicators 0", [&] { pages->setMaxPageIndicatorCount(0); }, ps);
    step("max indicators 3", [&] { pages->setMaxPageIndicatorCount(3); }, ps);
    step("page 7, max indicators 5", [&] {
        pages->setCurrentPageIndex(7);
        pages->setMaxPageIndicatorCount(5);
    }, ps);
    step("page 7, count 20", [&] {
        pages->setCurrentPageIndex(7);
        pages->setPageCount(20);
    }, ps);
    step("count 8 keeps page 7?", [&] {
        pages->setCurrentPageIndex(7);
        pages->setPageCount(8);
    }, ps);
    step("count 7", [&] { pages->setPageCount(7); }, ps);
    step("count -3", [&] { pages->setPageCount(-3); }, ps);
    step("max indicators -1", [&] {
        pages->setCurrentPageIndex(4);
        pages->setMaxPageIndicatorCount(-1);
    }, ps);

    section = "progress";
    const auto gs = [&] {
        return "bar " + javaText(progress->getProgress()) + " " + truth(progress->isIndeterminate()) + " indicator " + javaText(indicator->getProgress()) + " " + truth(indicator->isIndeterminate());
    };
    step("initial", [] {}, gs);
    step("0.5", [&] {
        progress->setProgress(0.5);
        indicator->setProgress(0.5);
    }, gs);
    step("2.5", [&] {
        progress->setProgress(2.5);
        indicator->setProgress(2.5);
    }, gs);
    step("-0.5", [&] {
        progress->setProgress(-0.5);
        indicator->setProgress(-0.5);
    }, gs);
    step("0", [&] {
        progress->setProgress(0);
        indicator->setProgress(0);
    }, gs);
    step("NaN", [&] {
        progress->setProgress(std::nan(""));
        indicator->setProgress(std::nan(""));
    }, gs);
    // A new scroll bar shows 15 of its 100, as the documentation of JavaFX says; a shown one of JavaFX tells 0.
    compare({{"scroll bar / initial", "value 0.0 min 0.0 max 100.0 | 1.0 10.0 15.0 HORIZONTAL"}});
}

namespace
{
    class SlidersLikeJavaFX : public cnaui::test::UiTest
    {
    };
}

// tools/javafx-probes/SliderTickLab and SliderPlaceLab: the marks and numbers are a NumberAxis, the first child while
// they are shown; the thumb has its size rounded up and stands on the middle of the track, not on pixels along it.
TEST_F(SlidersLikeJavaFX, PartsStandWhereJavaFXPutsThem)
{
    using cnaui::geometry::Orientation;
    struct Case
    {
        const char* name;
        bool ticks;
        Orientation orientation;
        double along, across, value;
        const char* style;
        std::string expected;
    };
    const Case cases[] = {
        {"ticks", true, Orientation::HORIZONTAL, 300, -1, 0, nullptr, "300x38 | axis 8,13 284x20.57 | track 4,4 290x7 | thumb 0,0 16x16"},
        {"ticks high 60", true, Orientation::HORIZONTAL, 200, 60, 0, nullptr, "200x60 | axis 8,24 184x20.57 | track 4,15 190x7 | thumb 0,10 16x16"},
        {"ticks high 41", true, Orientation::HORIZONTAL, 200, 41, 0, nullptr, "200x41 | axis 8,14 184x20.57 | track 4,5 190x7 | thumb 0,1 16x16"},
        {"padding", true, Orientation::HORIZONTAL, 200, -1, 0, "-fx-padding: 5 10 5 10", "200x48 | axis 18,18 164x20.57 | track 14,9 170x7 | thumb 10,4 16x16"},
        {"value 1.5", true, Orientation::HORIZONTAL, 200, -1, 1.5, nullptr, "200x38 | axis 8,13 184x20.57 | track 4,4 190x7 | thumb 2.76,0 16x16"},
        {"plain high 40", false, Orientation::HORIZONTAL, 200, 40, 0, nullptr, "200x40 | track 4,16 190x7 | thumb 0,12 16x16"},
        {"vertical wide 80", true, Orientation::VERTICAL, 200, 80, 0, nullptr, "80x200 | axis 30,8 28.61x184 | track 21,4 7x190 | thumb 16,184 16x16"},
        {"vertical 33.3", true, Orientation::VERTICAL, 200, -1, 33.3, nullptr, "46x200 | axis 13,8 28.61x184 | track 4,4 7x190 | thumb 0,122.73 16x16"},
    };
    auto horizontal = std::make_shared<cnaui::scene::layout::VBox>(5.0);
    auto row = std::make_shared<cnaui::scene::layout::HBox>(5.0);
    std::vector<std::shared_ptr<Slider>> sliders;
    for (const auto& c : cases)
    {
        auto s = std::make_shared<Slider>(0, 100, c.value);
        s->setOrientation(c.orientation);
        s->setShowTickMarks(c.ticks);
        s->setShowTickLabels(c.ticks);
        const bool across = c.across > 0, flat = c.orientation == Orientation::HORIZONTAL;
        (flat ? s->setPrefWidth(c.along) : s->setPrefHeight(c.along));
        if (flat) // the box of the lab was as wide as they ask for
            s->setMaxWidth(c.along);
        if (across)
        {
            (flat ? s->setMinHeight(c.across) : s->setMinWidth(c.across));
            (flat ? s->setPrefHeight(c.across) : s->setPrefWidth(c.across));
            (flat ? s->setMaxHeight(c.across) : s->setMaxWidth(c.across));
        }
        if (c.style)
            s->setStyle(c.style);
        if (flat)
            horizontal->getChildren().add(s);
        else
            row->getChildren().add(s);
        sliders.push_back(s);
    }
    auto root = std::make_shared<cnaui::scene::layout::VBox>();
    root->getChildren().addAll(horizontal, row);
    show(root, 600, 900);
    const auto text = [](double v) { return std::format("{}", std::round(v * 100) / 100); };
    for (std::size_t i = 0; i < std::size(cases); ++i)
    {
        const auto& s = *sliders[i];
        std::string seen = text(s.getWidth()) + "x" + text(s.getHeight());
        for (const auto& part : s.getChildrenUnmodifiable())
        {
            const auto b = part->getLayoutBounds();
            seen += " | " + part->getStyleClass().get(0) + " " + text(part->getLayoutX()) + "," + text(part->getLayoutY()) + " " + text(b.getWidth()) + "x" + text(b.getHeight());
        }
        EXPECT_EQ(seen, cases[i].expected) << cases[i].name;
    }
    // A vertical slider may be as narrow as its thumb (SliderTickLab).
    EXPECT_NEAR(sliders.back()->minWidth(-1), 15.2, 1e-9);
    EXPECT_NEAR(sliders.back()->prefWidth(-1), 45.81386871337891, 1e-4);
}

// JavaFX 21, tools/javafx-probes/SpinnerFactoryLab-fx.txt: the steps of the three value factories, wrapping around, the clamping of
// values set from outside and of a minimum above the maximum, the text of the double factory, and a list factory refusing a value
// that is not one of its items.
TEST(ValueControls, SpinnerValueFactoriesLikeJavaFX)
{
    using namespace cnaui::scene::control;
    IntegerSpinnerValueFactory i(0, 10, 8, 3);
    std::vector<int> ints{i.getValue()};
    i.increment(1);
    ints.push_back(i.getValue());
    i.increment(1);
    ints.push_back(i.getValue());
    i.decrement(5);
    ints.push_back(i.getValue());
    i.setWrapAround(true);
    for (const auto& [from, steps] : {std::pair{8, 1}, {1, -1}, {10, 2}})
    {
        i.setValue(from);
        steps > 0 ? i.increment(steps) : i.decrement(-steps);
        ints.push_back(i.getValue());
    }
    i.setValue(20);
    ints.push_back(i.getValue());
    i.setValue(-5);
    ints.push_back(i.getValue());
    i.setMax(5);
    ints.push_back(i.getValue());
    EXPECT_EQ(ints, (std::vector<int>{8, 10, 10, 0, 0, 9, 5, 10, 0, 0}));
    i.setValue(4);
    i.setMin(6);
    EXPECT_EQ(std::format("{} {} {}", i.getMin(), i.getMax(), i.getValue()), "5 5 5");

    DoubleSpinnerValueFactory d(0, 1, 0.5, 0.1);
    d.increment(3);
    EXPECT_DOUBLE_EQ(d.getValue(), 0.8);
    EXPECT_EQ(d.getConverter()->toString(d.getValue()), "0.8");
    d.increment(5);
    EXPECT_EQ(d.getValue(), 1.0);
    EXPECT_EQ(d.getConverter()->toString(d.getValue()), "1");
    d.setValue(0.123456);
    EXPECT_EQ(d.getConverter()->toString(d.getValue()), "0.12");
    EXPECT_EQ(d.getConverter()->fromString("0.75"), 0.75);
    d.setWrapAround(true);
    d.setValue(0.95);
    d.increment(1);
    EXPECT_EQ(d.getValue(), 0.0);
    d.setValue(0.05);
    d.decrement(1);
    EXPECT_EQ(d.getValue(), 1.0);

    ListSpinnerValueFactory<std::string> l(cnaui::collections::FXCollections::observableArrayList<std::string>("a", "b", "c", "d"));
    std::vector<std::string> seen{l.getValue()};
    l.increment(2);
    seen.push_back(l.getValue());
    l.increment(5);
    seen.push_back(l.getValue());
    l.setWrapAround(true);
    l.increment(1);
    seen.push_back(l.getValue());
    l.decrement(1);
    seen.push_back(l.getValue());
    l.setValue("zz");
    seen.push_back(l.getValue());
    l.getItems()->remove(std::string("a"));
    seen.push_back(l.getValue());
    EXPECT_EQ(seen, (std::vector<std::string>{"a", "c", "d", "a", "d", "d", "b"}));
}

// JavaFX 21, tools/javafx-probes/SpinnerListLab-fx.txt: when the items of a ListSpinnerValueFactory change, the value becomes the item at
// its index, the first one when that index is gone, and none without items.
TEST(ValueControls, AListSpinnerKeepsItsIndexLikeJavaFX)
{
    using Items = std::shared_ptr<cnaui::collections::ObservableList<std::string>>;
    const auto run = [](const std::string& start, const std::function<void(const Items&)>& change) {
        auto items = FXCollections::observableArrayList<std::string>("a", "b", "c", "d");
        ListSpinnerValueFactory<std::string> factory(items);
        factory.setValue(start);
        change(items);
        return factory.getValue();
    };
    EXPECT_EQ(run("c", [](const Items& i) { i->remove(std::string("a")); }), "d");
    EXPECT_EQ(run("d", [](const Items& i) { i->remove(std::string("a")); }), "b");
    EXPECT_EQ(run("a", [](const Items& i) { i->remove(std::string("a")); }), "b");
    EXPECT_EQ(run("c", [](const Items& i) { i->remove(std::string("d")); }), "c");
    EXPECT_EQ(run("c", [](const Items& i) { i->remove(std::string("c")); }), "d");
    EXPECT_EQ(run("d", [](const Items& i) { i->remove(std::string("d")); }), "a");
    EXPECT_EQ(run("c", [](const Items& i) { i->add("x"); }), "c");
    EXPECT_EQ(run("c", [](const Items& i) { i->add(0, "z"); }), "b");
    EXPECT_EQ(run("c", [](const Items& i) { i->set(1, "q"); }), "c");
    EXPECT_EQ(run("c", [](const Items& i) { i->set(2, "q"); }), "q");
    EXPECT_EQ(run("c", [](const Items& i) { i->setAll(std::vector<std::string>{"p", "q"}); }), "p");
    EXPECT_EQ(run("b", [](const Items& i) { i->setAll(std::vector<std::string>{"p", "q", "c", "r", "s"}); }), "q");
    EXPECT_EQ(run("d", [](const Items& i) { i->setAll(std::vector<std::string>{"p", "q"}); }), "p");
    EXPECT_EQ(run("c", [](const Items& i) { i->clear(); }), "");
    EXPECT_EQ(run("c", [](const Items& i) { i->clear(); i->addAll(std::vector<std::string>{"p", "q"}); }), "p");
    EXPECT_EQ(run("b", [](const Items& i) { FXCollections::reverse(*i); }), "c");
    auto items = FXCollections::observableArrayList<std::string>("a", "b", "c", "d");
    ListSpinnerValueFactory<std::string> factory(items);
    factory.setValue("c");
    factory.setItems(FXCollections::observableArrayList<std::string>("x", "c", "y"));
    EXPECT_EQ(factory.getValue(), "y");
    factory.setItems(FXCollections::observableArrayList<std::string>("m", "n"));
    EXPECT_EQ(factory.getValue(), "m");
    factory.setItems(FXCollections::observableArrayList<std::string>());
    EXPECT_EQ(factory.getValue(), "");
}
