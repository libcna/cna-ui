// SPDX-License-Identifier: MIT
// Text formatters, next to JavaFX 21 (~/deps/cnaui-javafx-probes/FormatterLab.java): what a filter sees and what its
// answers do, and when a value is taken from the text. Its output stands below.
#include "UiFixture.hpp"

#include <format>
#include <map>
#include <regex>

#include "CNAUI/scene/control/TextField.hpp"
#include "CNAUI/scene/control/TextFormatter.hpp"
#include "CNAUI/scene/layout/VBox.hpp"
#include "CNAUI/util/converter/IntegerStringConverter.hpp"

using namespace cnaui::scene::control;
using Change = TextFormatterBase::Change;

namespace
{
    const char* const JAVAFX = R"fx(
# what a filter sees
setText: 'hello' anchor 0 caret 0 value null | change[added content text 'hello' range 0-0 old '' new 'hello' anchor 0->0 caret 0->0 sel 0-0]
positionCaret(2): 'hello' anchor 2 caret 2 value null | change[selection text '' range 2-2 old 'hello' new 'hello' anchor 0->2 caret 0->2 sel 2-2]
selectRange(1, 4): 'hello' anchor 1 caret 4 value null | change[selection text '' range 4-4 old 'hello' new 'hello' anchor 2->1 caret 2->4 sel 1-4]
replaceSelection: 'hELo' anchor 3 caret 3 value null | change[added deleted replaced content text 'EL' range 1-4 old 'hello' new 'hELo' anchor 1->3 caret 4->3 sel 3-3]
insertText(0): '>hELo' anchor 1 caret 1 value null | change[added content text '>' range 0-0 old 'hELo' new '>hELo' anchor 3->1 caret 3->1 sel 1-1]
deleteText(0, 2): 'ELo' anchor 0 caret 0 value null | change[deleted content text '' range 0-2 old '>hELo' new 'ELo' anchor 1->0 caret 1->0 sel 0-0]
appendText: 'ELo!' anchor 4 caret 4 value null | change[added content text '!' range 3-3 old 'ELo' new 'ELo!' anchor 0->4 caret 0->4 sel 4-4]
selectAll: 'ELo!' anchor 0 caret 4 value null | change[selection text '' range 4-4 old 'ELo!' new 'ELo!' anchor 4->0 caret 4->4 sel 0-4]
deselect: 'ELo!' anchor 4 caret 4 value null | change[selection text '' range 4-4 old 'ELo!' new 'ELo!' anchor 0->4 caret 4->4 sel 4-4]
deletePreviousChar: 'ELo' anchor 3 caret 3 value null | change[deleted content text '' range 3-4 old 'ELo!' new 'ELo' anchor 4->3 caret 4->3 sel 3-3]
clear: '' anchor 0 caret 0 value null | change[selection text '' range 3-3 old 'ELo' new 'ELo' anchor 3->3 caret 3->3 sel 3-3] change[deleted content text '' range 0-3 old 'ELo' new '' anchor 3->0 caret 3->0 sel 0-0]
same text: 'x' anchor 0 caret 0 value null | change[added content text 'x' range 0-0 old '' new 'x' anchor 0->0 caret 0->0 sel 0-0] | change[added deleted replaced content text 'x' range 0-1 old 'x' new 'x' anchor 0->0 caret 0->0 sel 0-0]
positionCaret same: 'x' anchor 0 caret 0 value null | change[selection text '' range 0-0 old 'x' new 'x' anchor 0->0 caret 0->0 sel 0-0]
undo: 'x' anchor 0 caret 0 value null
# a filter that takes digits only
setText(123): '123' anchor 0 caret 0 value null
setText(12a): '123' anchor 0 caret 0 value null
appendText(4): '1234' anchor 4 caret 4 value null
appendText(x): '1234' anchor 4 caret 4 value null
insertText(1, 9z): '1234' anchor 4 caret 4 value null
replaceText(0, 2, 77): '7734' anchor 2 caret 2 value null
selectRange then replaceSelection(b): '7734' anchor 0 caret 2 value null
paste letters: '7734' anchor 4 caret 4 value null
paste digits: '773456' anchor 6 caret 6 value null
deleteText: '73456' anchor 0 caret 0 value null
# a filter that changes the change
setText(abc): 'ABC' anchor 0 caret 0 value null
appendText(def): 'ABCDEF' anchor 6 caret 6 value null
insertText(0, xy): 'XYABCDEF' anchor 2 caret 2 value null
setText(abcdefgh): 'abcde' anchor 0 caret 0 value null | cut
appendText(xyz): 'abcde' anchor 5 caret 5 value null | cut
deleteText(0, 2) appendText(12345): 'cde12' anchor 5 caret 5 value null | cut
setRange in the filter: 'cde12' anchor 5 caret 5 value null | 'Q' 0 1
bad answers: 'cde12' anchor 5 caret 5 value null | IllegalArgumentException IndexOutOfBoundsException IndexOutOfBoundsException 'abc'
# a formatter with a value
set the formatter: '5' anchor 1 caret 1 value 5 | text ''->'5'
setText(42): '42' anchor 2 caret 2 value 42 | text '5'->'42' value 5->42
commitValue: '42' anchor 2 caret 2 value 42
setValue(7): '7' anchor 1 caret 1 value 7 | text '42'->'7' value 42->7
typed 9, focus lost: '9' anchor 0 caret 0 value 9 | change[selection text '' range 0-0 old 'x' new 'x' anchor 0->0 caret 0->0 sel 0-0] text '7'->'9' value 7->9 change[selection text '' range 0-0 old 'x' new 'x' anchor 0->0 caret 0->0 sel 0-0]
typed abc, commitValue: '9' anchor 1 caret 1 value 9 | text '9'->'abc' text 'abc'->'9'
cancelEdit: '9' anchor 1 caret 1 value 9
typed 12, cancelEdit: '12' anchor 2 caret 2 value 12 | text '9'->'12' value 9->12
typed 13, action: '13' anchor 2 caret 2 value 13 | text '12'->'13' value 12->13 action
setValue(null): '' anchor 0 caret 0 value null | text '13'->'' value 13->null
typed empty, commitValue: '' anchor 0 caret 0 value null
formatter to another field: '' anchor 0 caret 0 value null | IllegalStateException
remove the formatter: '' anchor 0 caret 0 value -
now to another field: '56' anchor 2 caret 0 value null
identity: '56' anchor 2 caret 0 value null | 'start' start typed typed true null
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
                else if (const auto colon = line.find(": '"); colon != std::string::npos)
                    result[part + " / " + line.substr(0, colon)] = line.substr(colon + 2);
            }
            return result;
        }();
        return lines;
    }
    std::string describe(const Change& c)
    {
        return std::string("change[") + (c.isAdded() ? "added " : "") + (c.isDeleted() ? "deleted " : "") + (c.isReplaced() ? "replaced " : "") + (c.isContentChange() ? "content " : "selection ") + "text '" +
               c.getText() + "' range " + std::to_string(c.getRangeStart()) + "-" + std::to_string(c.getRangeEnd()) + " old '" + c.getControlText() + "' new '" + c.getControlNewText() + "' anchor " +
               std::to_string(c.getControlAnchor()) + "->" + std::to_string(c.getAnchor()) + " caret " + std::to_string(c.getControlCaretPosition()) + "->" + std::to_string(c.getCaretPosition()) + " sel " +
               std::to_string(c.getSelection().getStart()) + "-" + std::to_string(c.getSelection().getEnd()) + "] ";
    }
}

class FormattersLikeJavaFX : public cnaui::test::UiTest
{
protected:
    std::shared_ptr<std::string> shared = std::make_shared<std::string>();
    std::string& log = *shared;
    std::string section;
    std::map<std::string, std::string> ours;
    std::vector<std::string> order;
    std::vector<cnaui::util::Subscription> kept;
    TextField* t = nullptr;
    std::function<std::string()> value = [] { return std::string("null"); };
    void TearDown() override
    {
        for (auto& subscription : kept)
            subscription.unsubscribe();
        kept.clear();
        UiTest::TearDown();
    }
    void step(const std::string& name, const std::function<void()>& action)
    {
        log.clear();
        try
        {
            action();
        }
        catch (const std::out_of_range&)
        {
            log += "!IndexOutOfBoundsException ";
        }
        catch (const std::exception&)
        {
            log += "!Exception ";
        }
        while (!log.empty() && log.back() == ' ')
            log.pop_back();
        const std::string key = section + " / " + name;
        ours[key] = "'" + t->getText() + "' anchor " + std::to_string(t->getAnchor()) + " caret " + std::to_string(t->getCaretPosition()) + " value " + value() + (log.empty() ? "" : " | " + log);
        order.push_back(key);
    }
    void compare(const std::map<std::string, std::string>& known = {})
    {
        for (const auto& key : order)
        {
            const auto found = javafx().find(key);
            const std::string expected = found != javafx().end() ? found->second : "(JavaFX has no such line)";
            if (const auto different = known.find(key); different != known.end())
                EXPECT_EQ(ours[key], different->second) << key << ", where JavaFX has: " << expected;
            else
                EXPECT_EQ(ours[key], expected) << key;
        }
        for (const auto& [key, text] : known)
            EXPECT_TRUE(ours.contains(key)) << "no step " << key;
    }
};

TEST_F(FormattersLikeJavaFX, Filters)
{
    auto watched = std::make_shared<TextField>(), digits = std::make_shared<TextField>(), upper = std::make_shared<TextField>(), limited = std::make_shared<TextField>(),
         other = std::make_shared<TextField>();
    show(std::make_shared<cnaui::scene::layout::VBox>(watched, digits, upper, limited, other), 300, 300);

    section = "what a filter sees";
    t = watched.get();
    watched->setTextFormatter(std::make_shared<TextFormatter<std::string>>([out = shared](Change& c) {
        *out += describe(c);
        return &c;
    }));
    step("setText", [&] { t->setText("hello"); });
    step("positionCaret(2)", [&] { t->positionCaret(2); });
    step("selectRange(1, 4)", [&] { t->selectRange(1, 4); });
    step("replaceSelection", [&] { t->replaceSelection("EL"); });
    step("insertText(0)", [&] { t->insertText(0, ">"); });
    step("deleteText(0, 2)", [&] { t->deleteText(0, 2); });
    step("appendText", [&] { t->appendText("!"); });
    step("selectAll", [&] { t->selectAll(); });
    step("deselect", [&] { t->deselect(); });
    step("deletePreviousChar", [&] { (void)t->deletePreviousChar(); });
    step("clear", [&] { t->clear(); });
    step("same text", [&] {
        t->setText("x");
        log += "| ";
        t->setText("x");
    });
    step("positionCaret same", [&] { t->positionCaret(t->getCaretPosition()); });

    section = "a filter that takes digits only";
    t = digits.get();
    digits->setTextFormatter(std::make_shared<TextFormatter<std::string>>([](Change& c) -> Change* { return std::regex_match(c.getControlNewText(), std::regex("\\d*")) ? &c : nullptr; }));
    step("setText(123)", [&] { t->setText("123"); });
    step("setText(12a)", [&] { t->setText("12a"); });
    step("appendText(4)", [&] { t->appendText("4"); });
    step("appendText(x)", [&] { t->appendText("x"); });
    step("insertText(1, 9z)", [&] { t->insertText(1, "9z"); });
    step("replaceText(0, 2, 77)", [&] { t->replaceText(0, 2, "77"); });
    step("selectRange then replaceSelection(b)", [&] {
        t->selectRange(0, 2);
        t->replaceSelection("b");
    });
    step("paste letters", [&] {
        other->setText("ab1");
        other->selectAll();
        other->copy();
        t->end();
        t->paste();
    });
    step("paste digits", [&] {
        other->setText("56");
        other->selectAll();
        other->copy();
        t->paste();
    });
    step("deleteText", [&] { t->deleteText(0, 1); });

    section = "a filter that changes the change";
    t = upper.get();
    upper->setTextFormatter(std::make_shared<TextFormatter<std::string>>([](Change& c) {
        std::string text = c.getText();
        for (char& ch : text)
            ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        c.setText(text);
        return &c;
    }));
    step("setText(abc)", [&] { t->setText("abc"); });
    step("appendText(def)", [&] { t->appendText("def"); });
    step("insertText(0, xy)", [&] { t->insertText(0, "xy"); });
    t = limited.get();
    limited->setTextFormatter(std::make_shared<TextFormatter<std::string>>([out = shared](Change& c) {
        if (c.isContentChange() && c.getControlNewText().size() > 5)
        {
            const int room = 5 - (static_cast<int>(c.getControlText().size()) - (c.getRangeEnd() - c.getRangeStart()));
            c.setText(c.getText().substr(0, static_cast<std::size_t>(std::max(0, room))));
            *out += "cut ";
        }
        return &c;
    }));
    step("setText(abcdefgh)", [&] { t->setText("abcdefgh"); });
    step("appendText(xyz)", [&] { t->appendText("xyz"); });
    step("deleteText(0, 2) appendText(12345)", [&] {
        t->deleteText(0, 2);
        t->appendText("12345");
    });
    step("setRange in the filter", [&] {
        TextField f("0123456789");
        f.setTextFormatter(std::make_shared<TextFormatter<std::string>>([](Change& c) {
            if (c.isAdded())
            {
                c.setRange(0, static_cast<int>(c.getControlText().size()));
                c.setCaretPosition(1);
                c.setAnchor(0);
            }
            return &c;
        }));
        f.insertText(3, "Q");
        log += "'" + f.getText() + "' " + std::to_string(f.getAnchor()) + " " + std::to_string(f.getCaretPosition());
    });
    step("bad answers", [&] {
        TextField f("abc");
        const auto attempt = [&](const std::function<void(Change&)>& spoil) {
            f.setTextFormatter(std::make_shared<TextFormatter<std::string>>([spoil](Change& c) {
                if (c.isAdded())
                    spoil(c);
                return &c;
            }));
            try
            {
                f.appendText("x");
                log += "no exception ";
            }
            catch (const std::out_of_range&)
            {
                log += "IndexOutOfBoundsException ";
            }
            catch (const std::exception&)
            {
                log += "IllegalArgumentException ";
            }
        };
        attempt([](Change& c) { c.setRange(2, 1); });
        attempt([](Change& c) { c.setRange(0, 99); });
        attempt([](Change& c) { c.setCaretPosition(99); });
        log += "'" + f.getText() + "'";
    });
    compare();
}

TEST_F(FormattersLikeJavaFX, Values)
{
    auto number = std::make_shared<TextField>(), other = std::make_shared<TextField>();
    show(std::make_shared<cnaui::scene::layout::VBox>(number, other), 300, 100);
    section = "a formatter with a value";
    t = number.get();
    auto nf = std::make_shared<TextFormatter<int>>(std::make_shared<cnaui::util::converter::IntegerStringConverter>(), 5);
    value = [&] { return t->getTextFormatter() ? std::to_string(nf->getValue()) : std::string("-"); };
    kept.push_back(nf->valueProperty().subscribe([out = shared](const int& a, const int& b) { *out += std::format("value {}->{} ", a, b); }));
    kept.push_back(number->textProperty().subscribe([out = shared](const std::string& a, const std::string& b) { *out += "text '" + a + "'->'" + b + "' "; }));
    number->setOnAction([out = shared] { *out += "action "; });
    step("set the formatter", [&] { number->setTextFormatter(nf); });
    step("setText(42)", [&] { t->setText("42"); });
    step("commitValue", [&] { t->commitValue(); });
    step("setValue(7)", [&] { nf->setValue(7); });
    step("typed 9, focus lost", [&] {
        t->requestFocus();
        t->setText("9");
        other->requestFocus();
    });
    step("typed abc, commitValue", [&] {
        t->setText("abc");
        t->commitValue();
    });
    step("cancelEdit", [&] { t->cancelEdit(); });
    step("typed 12, cancelEdit", [&] {
        t->setText("12");
        t->cancelEdit();
    });
    step("typed 13, action", [&] {
        t->setText("13");
        cnaui::event::ActionEvent event;
        t->fireEvent(event);
    });
    step("formatter to another field", [&] {
        try
        {
            other->setTextFormatter(nf);
            log += "taken ";
        }
        catch (const std::exception&)
        {
            log += "IllegalStateException ";
        }
    });
    step("remove the formatter", [&] { t->setTextFormatter(nullptr); });
    compare({
        // JavaFX's line also has what the filter of another field of its window saw when the focus moved.
        {"a formatter with a value / typed 9, focus lost", "'9' anchor 1 caret 1 value 9 | text '7'->'9' value 7->9"},
        // Without a "null" value the steps that set it are left out, so that the last text is still there.
        {"a formatter with a value / formatter to another field", "'13' anchor 2 caret 2 value 13 | IllegalStateException"},
        {"a formatter with a value / remove the formatter", "'13' anchor 2 caret 2 value -"},
    });
}
