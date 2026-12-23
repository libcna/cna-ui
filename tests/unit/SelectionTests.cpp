// SPDX-License-Identifier: MIT
// What selection models report, step by step, next to what JavaFX 21 reports for the same steps
// (~/deps/cnaui-javafx-probes/SelectionLab.java). Its output stands below.
#include "UiFixture.hpp"

#include <format>
#include <map>
#include <regex>
#include <set>
#include <sstream>

#include "CNAUI/collections/FXCollections.hpp"
#include "CNAUI/scene/control/ChoiceBox.hpp"
#include "CNAUI/scene/control/ComboBox.hpp"
#include "CNAUI/scene/control/ListView.hpp"
#include "CNAUI/scene/control/RadioButton.hpp"
#include "CNAUI/scene/control/TabPane.hpp"
#include "CNAUI/scene/control/ToggleButton.hpp"
#include "CNAUI/scene/control/ToggleGroup.hpp"
#include "CNAUI/scene/layout/VBox.hpp"

using namespace cnaui::scene::control;
using cnaui::collections::FXCollections;
using cnaui::collections::ObservableList;

namespace
{
    const char* const JAVAFX = R"fx(
# list, single
select(1): focus 0->1 items add[0,1)[b]; indices add[0,1)[1]; item null->b index -1->1
select(1) again: nothing
select(3): focus 1->3 items add[0,1)[d]; indices add[0,1)[3]; item b->d index 1->3
select(c): items rem@0[d]; indices rem@0[3]; focus 3->2 items add[0,1)[c]; indices add[0,1)[2]; item d->c index 3->2
select(nothing): item c->null index 2->-1 item null->zzz
state: index -1 item zzz indices [2] items [c] focus 2
select(-1): items rem@0[c]; indices rem@0[2]; focus 2->-1
select(9): nothing
selectNext: focus -1->0 items add[0,1)[a]; indices add[0,1)[0]; item zzz->a index -1->0
selectPrevious: items rem@0[a]; indices rem@0[0];
selectFirst: items add[0,1)[a]; indices add[0,1)[0];
selectPrevious at 0: items rem@0[a]; indices rem@0[0];
selectLast: focus 0->4 items add[0,1)[e]; indices add[0,1)[4]; item a->e index 0->4
selectNext at end: items rem@0[e]; indices rem@0[4];
clearAndSelect(2): focus 4->2 item e->c index 4->2 items add[0,1)[c]; indices add[0,1)[2];
clearSelection(1): nothing
clearSelection(2): items rem@0[c]; indices rem@0[2]; item c->null index 2->-1 focus 2->-1
selectIndices(1,3): items add[0,1)[d]; indices add[0,1)[3]; focus -1->3 item null->d index -1->3
selectAll: nothing
selectRange(1,3): items rem@0[d]; indices rem@0[3]; items add[0,1)[c]; indices add[0,1)[2]; focus 3->2 item d->c index 3->2
clearSelection: items rem@0[c]; indices rem@0[2]; item c->null index 2->-1 focus 2->-1
state: index -1 item null indices [] items [] focus -1
# list, multiple
select(1): focus -1->1 items add[0,1)[b]; indices add[0,1)[1]; item null->b index -1->1
select(3): focus 1->3 items add[1,2)[d]; indices add[1,2)[3]; item b->d index 1->3
select(1) again: focus 3->1 item d->b index 3->1
state: index 1 item b indices [1, 3] items [b, d] focus 1
selectIndices(0,2,4): items add[0,1)[a];add[2,3)[c];add[4,5)[e]; indices add[0,1)[0];add[2,3)[2];add[4,5)[4]; item b->e index 1->4 focus 1->4
clearSelection(2): items rem@2[c]; indices rem@2[2];
clearSelection(4): items rem@3[e]; indices rem@3[4];
state: index 4 item e indices [0, 1, 3] items [a, b, d] focus 4
clearAndSelect(2): focus 4->2 item e->c index 4->2 items repl[0,1)-[a, b, d]+[c]; indices repl[0,1)-[0, 1, 3]+[2];
selectRange(0,3): items add[0,2)[a, b]; indices add[0,2)[0, 1];
selectRange(4,1): items add[3,5)[d, e]; indices add[3,5)[3, 4];
state: index 2 item c indices [0, 1, 2, 3, 4] items [a, b, c, d, e] focus 2
selectAll: items rem@0[a, b, c, d, e]; indices rem@0[0, 1, 2, 3, 4]; item c->null index 2->-1 focus 2->-1 items add[0,5)[a, b, c, d, e]; indices add[0,5)[0, 1, 2, 3, 4]; item null->c index -1->2 focus -1->2
selectAll again: items rem@0[a, b, c, d, e]; indices rem@0[0, 1, 2, 3, 4]; item c->null index 2->-1 focus 2->-1 items add[0,5)[a, b, c, d, e]; indices add[0,5)[0, 1, 2, 3, 4]; item null->c index -1->2 focus -1->2
clearSelection: items rem@0[a, b, c, d, e]; indices rem@0[0, 1, 2, 3, 4]; item c->null index 2->-1 focus 2->-1
selectIndices(3,1,1,9,-1): items add[0,2)[b, d]; indices add[0,2)[1, 3]; item null->b index -1->1 focus -1->1
state: index 1 item b indices [1, 3] items [b, d] focus 1
selectNext: focus 1->2 items add[1,2)[c]; indices add[1,2)[2]; item b->c index 1->2
selectPrevious: focus 2->1 item c->b index 2->1
selectFirst: focus 1->0 items add[0,1)[a]; indices add[0,1)[0]; item b->a index 1->0
selectLast: focus 0->4 items add[4,5)[e]; indices add[4,5)[4]; item a->e index 0->4
state: index 4 item e indices [0, 1, 2, 3, 4] items [a, b, c, d, e] focus 4
mode SINGLE: items rem@0[a, b, c, d, e]; indices rem@0[0, 1, 2, 3, 4]; item e->null index 4->-1 focus 4->-1 focus -1->4 items add[0,1)[e]; indices add[0,1)[4]; item null->e index -1->4
state: index 4 item e indices [4] items [e] focus 4
mode MULTIPLE: nothing
# list, items change (multiple, 1 and 3 selected)
prepare: items rem@0[e]; indices rem@0[4]; item e->null index 4->-1 focus 4->-1 items add[0,2)[b, d]; indices add[0,2)[1, 3]; item null->d index -1->3 focus -1->3
add at 0: index 3->4 indices add[0,1)[2];add[1,2)[4];rem@0[1, 3]; focus 3->4
state: index 4 item d indices [2, 4] items [b, d] focus 4
add at end: nothing
remove before: index 4->3 indices add[0,1)[1];add[1,2)[3];rem@0[2, 4]; focus 4->3
remove selected b: index 3->2 items rem@0[d]; indices add[0,1)[2];rem@0[1, 3]; focus 3->2
state: index 2 item d indices [2] items [d] focus 2
remove last selected: focus 2->1 items add[0,1)[c]; indices add[0,1)[1]; item d->c index 2->1
state: index 1 item c indices [1] items [c] focus 1
select(1): nothing
set(1): items add[0,1)[C]; indices add[0,1)[1]; item c->C
state: index 1 item C indices [1] items [C] focus 1
sort reversed: items rem@0[C]; indices rem@0[1]; item C->null index 1->-1 focus 1->-1 focus -1->3 items add[0,1)[C]; indices add[0,1)[3]; item null->C index -1->3
state: index 3 item C indices [3] items [C] focus 3
setAll: items rem@0[C]; indices rem@0[3]; item C->null index 3->-1 focus 3->-1 focus -1->0
state: index -1 item null indices [] items [] focus 0
select(2): focus 0->2 items add[0,1)[r]; indices add[0,1)[2]; item null->r index -1->2
clear: items rem@0[r]; indices rem@0[2]; item r->null index 2->-1 focus 2->-1
state: index -1 item null indices [] items [] focus -1
setItems: focus -1->0
select(1): focus 0->1 items add[0,1)[l]; indices add[0,1)[1]; item null->l index -1->1
setItems again: items rem@0[l]; indices rem@0[1]; item l->null index 1->-1 focus 1->-1 focus -1->1 items add[0,1)[l]; indices add[0,1)[1]; item null->l index -1->1
state: index 1 item l indices [1] items [l] focus 1
# focus model
focus(2): focus 1->2
focus(9): focus 2->-1
focusNext: focus -1->0
focus(0) focusPrevious: nothing
select(1): focus 0->1
focus(-1): focus 1->-1
state: index 1 item l indices [1] items [l] focus -1 focused item null isFocused(1) false
# combo box
select(1): value null->b item null->b index -1->1
setValue(c): item b->c index 1->2 value b->c
setValue(zzz): index 2->-1 item c->zzz value c->zzz
state: index -1 item zzz value zzz
select(0): value zzz->a item zzz->a index -1->0
remove a: value a->null item a->null index 0->-1
state: index -1 item null value null
select(1): value null->c item null->c index -1->1
add at 0: index 1->2
state: index 2 item c value c
clearSelection: value c->null item c->null index 2->-1
setValue(b): item null->b index -1->1 value null->b
setValue(null): index 1->-1 item b->null value b->null
selectLast: value null->c item null->c index -1->2
setAll: nothing
state: index 2 item c value c
# choice box
select(1): index -1->1 action value null->b item null->b
setValue(c): action index 1->2 item b->c value b->c
setValue(zzz): action item c->zzz index 2->-1 value c->zzz
state: index -1 item zzz value zzz
select(0): index -1->0 action value zzz->a item zzz->a
remove a: index 0->-1
state: index -1 item a value a
select(1) add at 0: index -1->1 action value a->c item a->c index 1->2
state: index 2 item c value c
setAll: index 2->-1
state: index -1 item c value c
# tab pane
state: index 0 item one
select(2): one event one unselected index 0->2 item one->three three event three selected
select(t1): three event three unselected index 2->0 item three->one one event one selected
remove selected t1: one event one unselected item one->two two event two selected
state: index 0 item two
select(1) remove first: two event two unselected index 0->1 item two->three three event three selected index 1->0
state: index 0 item three
add at 0: index 0->1
state: index 1 item three
remove last selected: three event three unselected index 1->0 item three->one one event one selected
state: index 0 item one
clear: one event one unselected index 0->-1 item one->null
state: index -1 item null
add to empty: index -1->0 item null->two two event two selected
state: index 0 item two
# toggle group
r1 selected before the group: r1 on
join the group: toggle null->r1
r2.setSelected(true): r1 off toggle r1->r2 r2 on
selectToggle(b3): r2 off toggle r2->b3 b3 on
b3.setSelected(false): toggle b3->null b3 off
r1.fire: toggle null->r1 r1 on r1 action
r1.fire again: nothing
b3.fire: r1 off toggle r1->b3 b3 on b3 action
b3.fire again: toggle b3->null b3 off b3 action
r2 on, leaves the group: toggle null->r2 r2 on toggle r2->null
state: toggle null r1 false r2 true b3 false toggles 2
selectToggle(null): toggle null->r1 r1 on toggle r1->null r1 off
selected toggle joins: toggle null->r1 r1 on r1 off toggle r1->n now n r1 false
)fx";

    /// More steps, with the controls in a scene (SelectionLab2.java). A listener also tells what the other value is
    /// at that moment, in parentheses.
    const char* const JAVAFX2 = R"fx(
# list in the middle, single
select(2): focus 0->2 items add[0,1)[c]; indices add[0,1)[2]; (index now -1) item null->c (index now 2) index -1->2 (item now c)
selectNext: items rem@0[c]; indices rem@0[2]; (index now 2) focus 2->3 items add[0,1)[d]; indices add[0,1)[3]; (index now 2) item c->d (index now 3) index 2->3 (item now d)
selectPrevious: items rem@0[d]; indices rem@0[3]; (index now 3) focus 3->2 items add[0,1)[c]; indices add[0,1)[2]; (index now 3) item d->c (index now 2) index 3->2 (item now c)
selectPrevious: items rem@0[c]; indices rem@0[2]; (index now 2) focus 2->1 items add[0,1)[b]; indices add[0,1)[1]; (index now 2) item c->b (index now 1) index 2->1 (item now b)
clearSelection: items rem@0[b]; indices rem@0[1]; (index now 1) item b->null (index now -1) index 1->-1 (item now null) focus 1->-1
selectPrevious from nothing: focus -1->4 items add[0,1)[e]; indices add[0,1)[4]; (index now -1) item null->e (index now 4) index -1->4 (item now e)
state: index 4 item e indices [4] items [e] focus 4
select(2): focus 4->2 items add[0,1)[c]; indices add[0,1)[2]; (index now 4) item e->c (index now 2) index 4->2 (item now c)
setItems other content: items rem@0[c]; indices rem@0[2]; (index now 2) item c->null (index now -1) index 2->-1 (item now null) focus 2->-1 focus -1->0
state: index -1 item null indices [] items [] focus 0
setItems shorter: focus 0->-1 focus -1->0
state: index -1 item null indices [] items [] focus 0
select(1) then setItems(null): focus 0->1 items add[0,1)[q]; indices add[0,1)[1]; (index now -1) item null->q (index now 1) index -1->1 (item now q) items rem@0[q]; indices rem@0[1]; (index now 1) item q->null (index now -1) index 1->-1 (item now null) focus 1->-1
state: index -1 item null indices [] items [] focus -1
setItems back: focus -1->0
state: index -1 item null indices [] items [] focus 0
# list in the middle, multiple
selectIndices(1,2,3): items add[0,3)[b, c, d]; indices add[0,3)[1, 2, 3]; (index now -1) item null->d (index now 3) index -1->3 (item now d) focus 0->3
selectPrevious: focus 3->2 item d->c (index now 2) index 3->2 (item now c)
selectNext: focus 2->3 item c->d (index now 3) index 2->3 (item now d)
clearSelection(3): items rem@2[d]; indices rem@2[3]; (index now 3)
state: index 3 item d indices [1, 2] items [b, c] focus 3
clearSelection(1): items rem@0[b]; indices rem@0[1]; (index now 3)
state: index 3 item d indices [2] items [c] focus 3
select(c): nothing
select(e): focus 3->4 items add[1,2)[e]; indices add[1,2)[4]; (index now 3) item d->e (index now 4) index 3->4 (item now e)
state: index 4 item e indices [2, 4] items [c, e] focus 4
add in the middle: index 4->5 (item now e) items repl[0,1)-[c]+[c]; indices add[1,2)[5];rem@0[4]; (index now 5) focus 4->5
state: index 5 item e indices [2, 5] items [c, e] focus 5
remove c: index 5->4 (item now e) items rem@0[e]; indices add[0,1)[4];rem@0[2, 5]; (index now 4) focus 5->4
state: index 4 item e indices [4] items [e] focus 4
setItems other content: items rem@0[e]; indices rem@0[4]; (index now 4) item e->null (index now -1) index 4->-1 (item now null) focus 4->-1 focus -1->0
state: index -1 item null indices [] items [] focus 0
# combo box in a scene
select(1): action(value b index 1) value null->b (index now 1) item null->b index -1->1 (value now b)
setValue(c): item b->c index 1->2 (value now c) action(value c index 2) value b->c (index now 2)
setValue(c) again: nothing
setValue(zzz): index 2->-1 (value now zzz) item c->zzz action(value zzz index -1) value c->zzz (index now -1)
select(b): action(value b index 1) value zzz->b (index now 1) item zzz->b index -1->1 (value now b)
clearSelection: action(value null index -1) value b->null (index now -1) item b->null index 1->-1 (value now null)
select(2), items replaced with c in them: action(value c index 2) value null->c (index now 2) item null->c index -1->2 (value now c) index 2->-1 (value now null) item c->null action(value null index -1) value c->null (index now -1) action(value c index 0) value null->c (index now 0) item null->c index -1->0 (value now c)
state: index 0 item c value c
items replaced without it: item c->null index 0->-1 (value now c)
state: index -1 item null value c
select(0) then setItems: action(value m index 0) value c->m (index now 0) item null->m index -1->0 (value now m) action(value null index -1) value m->null (index now -1) item m->null index 0->-1 (value now null) action(value m index 0) value null->m (index now 0) item null->m index -1->0 (value now m)
state: index 0 item m value m
remove the selected: action(value null index -1) value m->null (index now -1) item m->null index 0->-1 (value now null)
state: index -1 item null value null
select(0) then clear: action(value k index 0) value null->k (index now 0) item null->k index -1->0 (value now k) action(value null index -1) value k->null (index now -1) item k->null index 0->-1 (value now null)
state: index -1 item null value null
# editable combo box
select(1): text ''->'b' action value null->b index -1->1
setValue(free): index 1->-1 text 'b'->'free' action value b->free
editor text: text 'free'->'typed'
state: value free text typed index -1
commitValue: action value free->typed
state: value typed text typed index -1
cancelEdit after typing: text 'typed'->'again' text 'again'->'typed'
state: value typed text typed
# choice box in a scene
select(1): index -1->1 action(value b) value null->b item null->b
setValue(c): action(value c) index 1->2 item b->c value b->c
setValue(c) again: nothing
clearSelection: index 2->-1 action(value null) value c->null item c->null
setValue(null): action(value a) index -1->0 item null->a value null->a action(value null) index 0->-1 item a->null value a->null
state: index -1 item null value null
)fx";

    /// The lines of JavaFX by section and name; a name that comes twice in a section gets " (2)".
    const std::map<std::string, std::string>& javafx()
    {
        static const auto lines = [] {
            std::map<std::string, std::string> result;
            const std::string all = std::string(JAVAFX) + "\n" + JAVAFX2;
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

    std::string text(const std::string& value) { return value.empty() ? "null" : value; }
    std::string text(int value) { return std::to_string(value); }
    template <typename T>
    std::string listed(const std::vector<T>& values)
    {
        std::string result = "[";
        for (const auto& value : values)
            result += (result.size() > 1 ? ", " : "") + text(value);
        return result + "]";
    }
    template <typename T>
    std::string listed(const ObservableList<T>& values)
    {
        return listed(values.asVector());
    }
    template <typename T>
    std::string change(typename ObservableList<T>::Change& c)
    {
        std::string s;
        while (c.next())
        {
            if (c.wasPermutated())
                s += std::format("perm[{},{})", c.getFrom(), c.getTo());
            else if (c.wasReplaced())
                s += std::format("repl[{},{})-", c.getFrom(), c.getTo()) + listed(c.getRemoved()) + "+" + listed(c.getAddedSubList());
            else if (c.wasRemoved())
                s += std::format("rem@{}", c.getFrom()) + listed(c.getRemoved());
            else if (c.wasAdded())
                s += std::format("add[{},{})", c.getFrom(), c.getTo()) + listed(c.getAddedSubList());
            else
                s += "upd";
            s += ";";
        }
        return s;
    }

    /// What a step reported, without the form of it: the changes of single values in their order; of each list
    /// what left it and what came in the end, however many reports that took; and where the focus went. A line
    /// of states stays as it is.
    std::string meaning(const std::string& reported, bool inOrder = true)
    {
        if ((reported.starts_with("index ") || reported.starts_with("toggle ") || reported.starts_with("value ")) && reported.find("->") == std::string::npos)
            return reported;
        // What a listener saw of the other value, and what an action found, are not reports.
        const std::string line = std::regex_replace(std::regex_replace(reported, std::regex(R"( \((index|item|value) now [^)]*\))"), ""), std::regex(R"(action\([^)]*\))"), "action");
        std::string focusFrom, focusTo;
        std::vector<std::string> simple;
        std::map<std::string, std::pair<std::multiset<std::string>, std::multiset<std::string>>> lists; // removed, added
        const auto elements = [](const std::string& text, std::size_t& at) { // "[a, b]" from at
            std::vector<std::string> result;
            const auto end = text.find(']', at);
            std::string inside = text.substr(at + 1, end - at - 1);
            at = end + 1;
            for (std::size_t from = 0; from < inside.size();)
            {
                auto comma = inside.find(", ", from);
                if (comma == std::string::npos)
                    comma = inside.size();
                result.push_back(inside.substr(from, comma - from));
                from = comma + 2;
            }
            return result;
        };
        std::istringstream in(line);
        std::string word;
        while (in >> word)
        {
            if (word == "nothing")
                continue;
            if (word == "items" || word == "indices")
            {
                std::string changes;
                in >> std::ws;
                std::getline(in, changes, ' '); // up to the blank after the last ';' ...
                while (!changes.empty() && changes.back() != ';')
                {
                    std::string more;
                    if (!std::getline(in, more, ' '))
                        break;
                    changes += " " + more; // ... but lists have blanks in them
                }
                auto& [removed, added] = lists[word];
                for (std::size_t at = 0; at < changes.size();)
                {
                    const auto end = changes.find(';', at);
                    const std::string one = changes.substr(at, end - at);
                    at = end + 1;
                    std::size_t bracket = one.find('[', one.starts_with("rem@") ? 0 : one.find(')'));
                    if (one.starts_with("rem@"))
                        for (const auto& e : elements(one, bracket))
                            removed.insert(e);
                    else if (one.starts_with("add["))
                        for (const auto& e : elements(one, bracket))
                            added.insert(e);
                    else if (one.starts_with("repl["))
                    {
                        for (const auto& e : elements(one, bracket))
                            removed.insert(e);
                        bracket = one.find('[', bracket);
                        for (const auto& e : elements(one, bracket))
                            added.insert(e);
                    }
                }
                continue;
            }
            if (word == "action") // alone; the other reports are pairs
            {
                simple.push_back("action");
                continue;
            }
            std::string change;
            in >> change;
            if (word == "focus")
            {
                const auto arrow = change.find("->");
                if (focusFrom.empty())
                    focusFrom = change.substr(0, arrow);
                focusTo = change.substr(arrow + 2);
                continue;
            }
            simple.push_back(word + " " + change);
        }
        if (!inOrder)
            std::ranges::sort(simple);
        std::string result;
        for (const auto& one : simple)
            result += one + ", ";
        for (auto& [name, both] : lists)
        {
            auto& [removed, added] = both;
            for (auto it = removed.begin(); it != removed.end();) // what left and came back did not change
                if (const auto back = added.find(*it); back != added.end())
                {
                    added.erase(back);
                    it = removed.erase(it);
                }
                else
                    ++it;
            if (removed.empty() && added.empty())
                continue;
            result += name + " -" + listed(std::vector<std::string>(removed.begin(), removed.end())) + " +" + listed(std::vector<std::string>(added.begin(), added.end())) + ", ";
        }
        if (focusFrom != focusTo)
            result += "focus " + focusFrom + "->" + focusTo;
        return result.empty() ? "nothing" : result;
    }

    /// Runs steps and keeps what was reported during each, under the names of JavaFX's lines.
    struct Steps
    {
        std::shared_ptr<std::string> log = std::make_shared<std::string>();
        std::string section;
        std::map<std::string, std::string> ours;
        std::vector<std::string> order;
        void put(const std::string& name, const std::string& value)
        {
            std::string key = section + " / " + name;
            for (int n = 2; ours.contains(key); ++n)
                key = section + " / " + name + " (" + std::to_string(n) + ")";
            ours[key] = value;
            order.push_back(key);
        }
        void step(const std::string& name, const std::function<void()>& action)
        {
            log->clear();
            try
            {
                action();
            }
            catch (const std::exception&)
            {
                *log += "!Exception ";
            }
            while (!log->empty() && log->back() == ' ')
                log->pop_back();
            put(name, log->empty() ? "nothing" : *log);
        }
        void state(const std::string& value) { put("state", value); }
    };
}

class SelectionLikeJavaFX : public cnaui::test::UiTest
{
protected:
    Steps steps;
    std::vector<cnaui::util::Subscription> kept;
    /// Every step means the same as in JavaFX, but for those of @p known, which are named with the reason.
    void compare(const std::map<std::string, std::string>& known = {}, bool inOrder = true)
    {
        for (const auto& key : steps.order)
        {
            const auto found = javafx().find(key);
            const std::string expected = found != javafx().end() ? meaning(found->second, inOrder) : "(JavaFX has no such line)";
            if (const auto different = known.find(key); different != known.end())
                EXPECT_EQ(meaning(steps.ours[key], inOrder), different->second) << key << ", where JavaFX has: " << expected;
            else
                EXPECT_EQ(meaning(steps.ours[key], inOrder), expected) << key << "\n  as reported here: " << steps.ours[key] << "\n  and by JavaFX:    " << (found != javafx().end() ? found->second : "");
        }
        for (const auto& [key, text] : known)
            EXPECT_TRUE(steps.ours.contains(key)) << "no step " << key;
    }
};

TEST_F(SelectionLikeJavaFX, AList)
{
    auto list = std::make_shared<ListView<std::string>>(FXCollections::observableArrayList<std::string>("a", "b", "c", "d", "e"));
    show(std::make_shared<cnaui::scene::layout::VBox>(list), 200, 300);
    auto& m = *list->getSelectionModel();
    auto& f = *list->getFocusModel();
    const auto log = steps.log;
    kept.push_back(m.selectedIndexProperty().subscribe([log](const int& a, const int& b) { *log += std::format("index {}->{} ", a, b); }));
    kept.push_back(m.selectedItemProperty().subscribe([log](const std::string& a, const std::string& b) { *log += "item " + text(a) + "->" + text(b) + " "; }));
    kept.push_back(m.getSelectedIndices().addListener([log](ObservableList<int>::Change& c) { *log += "indices " + change<int>(c) + " "; }));
    kept.push_back(m.getSelectedItems().addListener([log](ObservableList<std::string>::Change& c) { *log += "items " + change<std::string>(c) + " "; }));
    kept.push_back(f.focusedIndexProperty().subscribe([log](const int& a, const int& b) { *log += std::format("focus {}->{} ", a, b); }));
    const auto state = [&] {
        steps.state("index " + std::to_string(m.getSelectedIndex()) + " item " + text(m.getSelectedItem()) + " indices " + listed(m.getSelectedIndices()) + " items " + listed(m.getSelectedItems()) +
                    " focus " + std::to_string(f.getFocusedIndex()));
    };
    auto& items = list->getItems();

    steps.section = "list, single";
    steps.step("select(1)", [&] { m.select(1); });
    steps.step("select(1) again", [&] { m.select(1); });
    steps.step("select(3)", [&] { m.select(3); });
    steps.step("select(c)", [&] { m.select(std::string("c")); });
    steps.step("select(nothing)", [&] { m.select(std::string("zzz")); });
    state();
    steps.step("select(-1)", [&] { m.select(-1); });
    steps.step("select(9)", [&] { m.select(9); });
    steps.step("selectNext", [&] { m.selectNext(); });
    steps.step("selectPrevious", [&] { m.selectPrevious(); });
    steps.step("selectFirst", [&] { m.selectFirst(); });
    steps.step("selectPrevious at 0", [&] { m.selectPrevious(); });
    steps.step("selectLast", [&] { m.selectLast(); });
    steps.step("selectNext at end", [&] { m.selectNext(); });
    steps.step("clearAndSelect(2)", [&] { m.clearAndSelect(2); });
    steps.step("clearSelection(1)", [&] { m.clearSelection(1); });
    steps.step("clearSelection(2)", [&] { m.clearSelection(2); });
    steps.step("selectIndices(1,3)", [&] { m.selectIndices({1, 3}); });
    steps.step("selectAll", [&] { m.selectAll(); });
    steps.step("selectRange(1,3)", [&] { m.selectRange(1, 3); });
    steps.step("clearSelection", [&] { m.clearSelection(); });
    state();

    steps.section = "list, multiple";
    m.setSelectionMode(SelectionMode::MULTIPLE);
    steps.step("select(1)", [&] { m.select(1); });
    steps.step("select(3)", [&] { m.select(3); });
    steps.step("select(1) again", [&] { m.select(1); });
    state();
    steps.step("selectIndices(0,2,4)", [&] { m.selectIndices({0, 2, 4}); });
    steps.step("clearSelection(2)", [&] { m.clearSelection(2); });
    steps.step("clearSelection(4)", [&] { m.clearSelection(4); });
    state();
    steps.step("clearAndSelect(2)", [&] { m.clearAndSelect(2); });
    steps.step("selectRange(0,3)", [&] { m.selectRange(0, 3); });
    steps.step("selectRange(4,1)", [&] { m.selectRange(4, 1); });
    state();
    steps.step("selectAll", [&] { m.selectAll(); });
    steps.step("selectAll again", [&] { m.selectAll(); });
    steps.step("clearSelection", [&] { m.clearSelection(); });
    steps.step("selectIndices(3,1,1,9,-1)", [&] { m.selectIndices({3, 1, 1, 9, -1}); });
    state();
    steps.step("selectNext", [&] { m.selectNext(); });
    steps.step("selectPrevious", [&] { m.selectPrevious(); });
    steps.step("selectFirst", [&] { m.selectFirst(); });
    steps.step("selectLast", [&] { m.selectLast(); });
    state();
    steps.step("mode SINGLE", [&] { m.setSelectionMode(SelectionMode::SINGLE); });
    state();
    steps.step("mode MULTIPLE", [&] { m.setSelectionMode(SelectionMode::MULTIPLE); });

    steps.section = "list, items change (multiple, 1 and 3 selected)";
    steps.step("prepare", [&] {
        m.clearSelection();
        m.selectIndices({1, 3});
    });
    steps.step("add at 0", [&] { items.add(0, "x"); });
    state();
    steps.step("add at end", [&] { items.add("y"); });
    steps.step("remove before", [&] { items.removeAt(0); });
    steps.step("remove selected b", [&] { items.remove(std::string("b")); });
    state();
    steps.step("remove last selected", [&] { items.remove(std::string("d")); });
    state();
    steps.step("select(1)", [&] { m.select(1); });
    steps.step("set(1)", [&] { items.set(1, "C"); });
    state();
    steps.step("sort reversed", [&] { items.sort([](const std::string& a, const std::string& b) { return a > b; }); });
    state();
    steps.step("setAll", [&] { items.setAll({"p", "q", "r"}); });
    state();
    steps.step("select(2)", [&] { m.select(2); });
    steps.step("clear", [&] { items.clear(); });
    state();
    steps.step("setItems", [&] { list->setItems(FXCollections::observableArrayList<std::string>("k", "l", "m")); });
    steps.step("select(1)", [&] { m.select(1); });
    steps.step("setItems again", [&] { list->setItems(FXCollections::observableArrayList<std::string>("k", "l", "m")); });
    state();

    steps.section = "focus model";
    steps.step("focus(2)", [&] { f.focus(2); });
    steps.step("focus(9)", [&] { f.focus(9); });
    steps.step("focusNext", [&] { f.focusNext(); });
    steps.step("focus(0) focusPrevious", [&] {
        f.focus(0);
        f.focusPrevious();
    });
    steps.step("select(1)", [&] { m.select(1); });
    steps.step("focus(-1)", [&] { f.focus(-1); });
    steps.state("index " + std::to_string(m.getSelectedIndex()) + " item " + text(m.getSelectedItem()) + " indices " + listed(m.getSelectedIndices()) + " items " + listed(m.getSelectedItems()) +
                " focus " + std::to_string(f.getFocusedIndex()) + " focused item " + text(f.getFocusedItem()) + " isFocused(1) " + (f.isFocused(1) ? "true" : "false"));
    // Where JavaFX does something that nobody would ask for, CNAUI does what the call says; these are the steps:
    compare({
        // In a single selection JavaFX tells of the row that comes, not of the one that goes.
        {"list, single / select(3)", "item b->d, index 1->3, indices -[1] +[3], items -[b] +[d], focus 1->3"},
        {"list, single / selectLast", "item a->e, index 0->4, indices -[0] +[4], items -[a] +[e], focus 0->4"},
        {"list, single / clearAndSelect(2)", "item e->c, index 4->2, indices -[4] +[2], items -[e] +[c], focus 4->2"},
        {"list, items change (multiple, 1 and 3 selected) / remove last selected", "item d->c, index 2->1, indices -[2] +[1], items -[d] +[c], focus 2->1"},
        // An item that the list has not: JavaFX goes over "no item", and keeps the item when the index is cleared later.
        {"list, single / select(nothing)", "item c->zzz, index 2->-1, "},
        {"list, single / select(-1)", "item zzz->null, indices -[2] +[], items -[c] +[], focus 2->-1"},
        {"list, single / selectNext", "item null->a, index -1->0, indices -[] +[0], items -[] +[a], focus -1->0"},
        // At the first and the last row JavaFX empties the lists of a single selection and leaves index and item.
        {"list, single / selectPrevious", "nothing"},
        {"list, single / selectFirst", "nothing"},
        {"list, single / selectPrevious at 0", "nothing"},
        {"list, single / selectNext at end", "nothing"},
        // JavaFX takes everything away and puts it back.
        {"list, multiple / selectAll", "nothing"},
        {"list, multiple / selectAll again", "nothing"},
        {"list, multiple / mode SINGLE", "indices -[0, 1, 2, 3] +[], items -[a, b, c, d] +[], "},
        {"list, items change (multiple, 1 and 3 selected) / sort reversed", "index 1->3, indices -[1] +[3], focus 1->3"},
        // JavaFX names an item that stays as the removed one, and an index that stays as an added one.
        {"list, items change (multiple, 1 and 3 selected) / remove selected b", "index 3->2, indices -[1, 3] +[2], items -[b] +[], focus 3->2"},
        {"list, items change (multiple, 1 and 3 selected) / set(1)", "item c->C, items -[c] +[C], "},
        // A new list with the same items: JavaFX selects the row again; here a new list has no selection.
        {"list, items change (multiple, 1 and 3 selected) / setItems again", "item l->null, index 1->-1, indices -[1] +[], items -[l] +[], focus 1->0"},
        {"list, items change (multiple, 1 and 3 selected) / state (8)", "index -1 item null indices [] items [] focus 0"},
        {"focus model / focus(2)", "focus 0->2"},
        {"focus model / select(1)", "item null->l, index -1->1, indices -[] +[1], items -[] +[l], focus 0->1"},
    });
}

// In a scene, where a combo box tells of its actions. The reports of one step are compared without their order: JavaFX
// has its own for every control (the index before the item here, after it there), and what matters is kept apart
// below: whoever is told finds the whole new state.
TEST_F(SelectionLikeJavaFX, ComboBoxAndChoiceBox)
{
    const auto log = steps.log;
    auto combo = std::make_shared<ComboBox<std::string>>(FXCollections::observableArrayList<std::string>("a", "b", "c"));
    auto choice = std::make_shared<ChoiceBox<std::string>>(FXCollections::observableArrayList<std::string>("a", "b", "c"));
    show(std::make_shared<cnaui::scene::layout::VBox>(combo, choice), 200, 200);
    {
        steps.section = "combo box in a scene";
        auto& m = *combo->getSelectionModel();
        kept.push_back(m.selectedIndexProperty().subscribe([&, log](const int& a, const int& b) {
            *log += std::format("index {}->{} ", a, b);
            EXPECT_EQ(m.getSelectedIndex(), b);
            EXPECT_EQ(m.getSelectedItem(), b >= 0 ? combo->getItems().get(b) : m.getSelectedItem());
        }));
        kept.push_back(m.selectedItemProperty().subscribe([&, log](const std::string& a, const std::string& b) {
            *log += "item " + text(a) + "->" + text(b) + " ";
            EXPECT_EQ(m.getSelectedItem(), b);
            EXPECT_EQ(m.getSelectedIndex(), combo->getItems().indexOf(b)); // the index is the new one already
        }));
        kept.push_back(combo->valueProperty().subscribe([log](const std::string& a, const std::string& b) { *log += "value " + text(a) + "->" + text(b) + " "; }));
        std::string actions;
        combo->setOnAction([&, log] {
            *log += "action ";
            actions += "(value " + text(combo->getValue()) + " index " + std::to_string(m.getSelectedIndex()) + ") ";
        });
        const auto state = [&] { steps.state("index " + std::to_string(m.getSelectedIndex()) + " item " + text(m.getSelectedItem()) + " value " + text(combo->getValue())); };
        steps.step("select(1)", [&] { m.select(1); });
        steps.step("setValue(c)", [&] { combo->setValue("c"); });
        steps.step("setValue(c) again", [&] { combo->setValue("c"); });
        steps.step("setValue(zzz)", [&] { combo->setValue("zzz"); });
        steps.step("select(b)", [&] { m.select(std::string("b")); });
        steps.step("clearSelection", [&] { m.clearSelection(); });
        EXPECT_EQ(actions, "(value b index 1) (value c index 2) (value zzz index -1) (value b index 1) (value null index -1) "); // what an action finds, as in JavaFX
        steps.step("select(2), items replaced with c in them", [&] {
            m.select(2);
            combo->getItems().setAll({"c", "d"});
        });
        state();
        steps.step("items replaced without it", [&] { combo->getItems().setAll({"m", "n"}); });
        state();
        steps.step("select(0) then setItems", [&] {
            m.select(0);
            combo->setItems(FXCollections::observableArrayList<std::string>("m", "k"));
        });
        state();
        steps.step("remove the selected", [&] { combo->getItems().remove(std::string("m")); });
        state();
        steps.step("select(0) then clear", [&] {
            m.select(0);
            combo->getItems().clear();
        });
        state();
    }
    {
        steps.section = "choice box in a scene";
        auto& m = *choice->getSelectionModel();
        kept.push_back(m.selectedIndexProperty().subscribe([log](const int& a, const int& b) { *log += std::format("index {}->{} ", a, b); }));
        kept.push_back(m.selectedItemProperty().subscribe([log](const std::string& a, const std::string& b) { *log += "item " + text(a) + "->" + text(b) + " "; }));
        kept.push_back(choice->valueProperty().subscribe([log](const std::string& a, const std::string& b) { *log += "value " + text(a) + "->" + text(b) + " "; }));
        std::string actions;
        choice->setOnAction([&, log] {
            *log += "action ";
            actions += "(value " + text(choice->getValue()) + ") ";
        });
        steps.step("select(1)", [&] { m.select(1); });
        steps.step("setValue(c)", [&] { choice->setValue("c"); });
        steps.step("setValue(c) again", [&] { choice->setValue("c"); });
        steps.step("clearSelection", [&] { m.clearSelection(); });
        steps.step("setValue(null)", [&] {
            choice->setValue("a");
            choice->setValue("");
        });
        EXPECT_EQ(actions, "(value b) (value c) (value null) (value a) (value null) ");
        steps.state("index " + std::to_string(m.getSelectedIndex()) + " item " + text(m.getSelectedItem()) + " value " + text(choice->getValue()));
    }
    // With other items that have the value among them JavaFX clears the selection and selects again; here it stays.
    compare({{"combo box in a scene / select(2), items replaced with c in them", "action, index -1->2, index 2->0, item null->c, value null->c, "},
             {"combo box in a scene / select(0) then setItems", "action, index -1->0, item null->m, value c->m, "}},
            false);
}

// Steps in the middle of a list, where JavaFX has none of the oddities of its ends.
TEST_F(SelectionLikeJavaFX, AListInTheMiddle)
{
    auto list = std::make_shared<ListView<std::string>>(FXCollections::observableArrayList<std::string>("a", "b", "c", "d", "e"));
    show(std::make_shared<cnaui::scene::layout::VBox>(list), 200, 300);
    auto& m = *list->getSelectionModel();
    const auto log = steps.log;
    // Whoever is told finds the whole new state, as in JavaFX.
    kept.push_back(m.selectedIndexProperty().subscribe([&, log](const int& a, const int& b) {
        *log += std::format("index {}->{} ", a, b);
        EXPECT_EQ(m.getSelectedIndex(), b);
        if (b >= 0)
        {
            EXPECT_EQ(m.getSelectedItem(), list->getItems().get(b));
        }
    }));
    kept.push_back(m.selectedItemProperty().subscribe([&, log](const std::string& a, const std::string& b) {
        *log += "item " + text(a) + "->" + text(b) + " ";
        EXPECT_EQ(m.getSelectedItem(), b);
        if (m.getSelectedIndex() >= 0)
        {
            EXPECT_EQ(list->getItems().get(m.getSelectedIndex()), b);
        }
        else
        {
            EXPECT_TRUE(b.empty());
        }
    }));
    kept.push_back(m.getSelectedIndices().addListener([log](ObservableList<int>::Change& c) { *log += "indices " + change<int>(c) + " "; }));
    kept.push_back(m.getSelectedItems().addListener([log](ObservableList<std::string>::Change& c) { *log += "items " + change<std::string>(c) + " "; }));
    kept.push_back(list->getFocusModel()->focusedIndexProperty().subscribe([log](const int& a, const int& b) { *log += std::format("focus {}->{} ", a, b); }));
    const auto state = [&] {
        steps.state("index " + std::to_string(m.getSelectedIndex()) + " item " + text(m.getSelectedItem()) + " indices " + listed(m.getSelectedIndices()) + " items " + listed(m.getSelectedItems()) +
                    " focus " + std::to_string(list->getFocusModel()->getFocusedIndex()));
    };
    steps.section = "list in the middle, single";
    steps.step("select(2)", [&] { m.select(2); });
    steps.step("selectNext", [&] { m.selectNext(); });
    steps.step("selectPrevious", [&] { m.selectPrevious(); });
    steps.step("selectPrevious", [&] { m.selectPrevious(); });
    steps.step("clearSelection", [&] { m.clearSelection(); });
    steps.step("selectPrevious from nothing", [&] { m.selectPrevious(); });
    state();
    steps.step("select(2)", [&] { m.select(2); });
    steps.step("setItems other content", [&] { list->setItems(FXCollections::observableArrayList<std::string>("x", "y", "z", "w")); });
    state();
    steps.step("setItems shorter", [&] { list->setItems(FXCollections::observableArrayList<std::string>("p", "q")); });
    state();
    list->setItems(FXCollections::observableArrayList<std::string>("a", "b", "c", "d", "e"));

    steps.section = "list in the middle, multiple";
    m.setSelectionMode(SelectionMode::MULTIPLE);
    steps.step("selectIndices(1,2,3)", [&] { m.selectIndices({1, 2, 3}); });
    steps.step("selectPrevious", [&] { m.selectPrevious(); });
    steps.step("selectNext", [&] { m.selectNext(); });
    steps.step("clearSelection(3)", [&] { m.clearSelection(3); });
    state();
    steps.step("clearSelection(1)", [&] { m.clearSelection(1); });
    state();
    steps.step("select(c)", [&] { m.select(std::string("c")); });
    steps.step("select(e)", [&] { m.select(std::string("e")); });
    state();
    steps.step("add in the middle", [&] { list->getItems().add(3, "X"); });
    state();
    steps.step("remove c", [&] { list->getItems().remove(std::string("c")); });
    state();
    steps.step("setItems other content", [&] { list->setItems(FXCollections::observableArrayList<std::string>("x", "y", "z", "w", "v")); });
    state();
    compare({
        {"list in the middle, single / select(2) (2)", "item e->c, index 4->2, indices -[4] +[2], items -[e] +[c], focus 4->2"}, // JavaFX does not tell of the row that goes
        {"list in the middle, multiple / remove c", "index 5->4, indices -[2, 5] +[4], items -[c] +[], focus 5->4"},              // JavaFX names e as the removed item
    });
}

TEST_F(SelectionLikeJavaFX, Tabs)
{
    const auto log = steps.log;
    {
        steps.section = "tab pane";
        const auto t1 = std::make_shared<Tab>("one"), t2 = std::make_shared<Tab>("two"), t3 = std::make_shared<Tab>("three");
        auto tabs = std::make_shared<TabPane>();
        tabs->getTabs().addAll(t1, t2, t3);
        auto& m = *tabs->getSelectionModel();
        const auto name = [](const std::shared_ptr<Tab>& tab) { return tab ? tab->getText() : std::string("null"); };
        kept.push_back(m.selectedIndexProperty().subscribe([log](const int& a, const int& b) { *log += std::format("index {}->{} ", a, b); }));
        kept.push_back(m.selectedItemProperty().subscribe([log, name](const std::shared_ptr<Tab>& a, const std::shared_ptr<Tab>& b) { *log += "item " + name(a) + "->" + name(b) + " "; }));
        for (const auto& t : {t1, t2, t3})
        {
            kept.push_back(t->selectedProperty().subscribe([log, raw = t.get()](const bool&, const bool& now) { *log += raw->getText() + (now ? " selected " : " unselected "); }));
            t->setOnSelectionChanged([log, raw = t.get()](cnaui::event::Event&) { *log += raw->getText() + " event "; });
            t->setOnClosed([log, raw = t.get()](cnaui::event::Event&) { *log += raw->getText() + " closed "; });
        }
        const auto state = [&] { steps.state("index " + std::to_string(m.getSelectedIndex()) + " item " + name(m.getSelectedItem())); };
        state();
        steps.step("select(2)", [&] { m.select(2); });
        steps.step("select(t1)", [&] { m.select(t1); });
        steps.step("remove selected t1", [&] { tabs->getTabs().remove(t1); });
        state();
        steps.step("select(1) remove first", [&] {
            m.select(1);
            tabs->getTabs().removeAt(0);
        });
        state();
        steps.step("add at 0", [&] { tabs->getTabs().add(0, t1); });
        state();
        steps.step("remove last selected", [&] { tabs->getTabs().remove(t3); });
        state();
        steps.step("clear", [&] { tabs->getTabs().clear(); });
        state();
        steps.step("add to empty", [&] { tabs->getTabs().addAll(t2, t3); });
        state();
    }
    // Without the order inside a step: here both tabs know of the change before either tells of it; JavaFX lets
    // the old one tell first, then index and item, then the new one.
    compare({}, false);
}

TEST_F(SelectionLikeJavaFX, Toggles)
{
    const auto log = steps.log;
    {
        steps.section = "toggle group";
        const auto group = std::make_shared<ToggleGroup>();
        const auto r1 = std::make_shared<RadioButton>("r1"), r2 = std::make_shared<RadioButton>("r2");
        const auto b3 = std::make_shared<ToggleButton>("b3");
        const auto name = [](Toggle* toggle) { return toggle != nullptr ? dynamic_cast<Labeled*>(toggle)->getText() : std::string("null"); };
        kept.push_back(group->selectedToggleProperty().subscribe([log, name](Toggle* const& a, Toggle* const& b) { *log += "toggle " + name(a) + "->" + name(b) + " "; }));
        for (const std::shared_ptr<ToggleButton>& t : {std::static_pointer_cast<ToggleButton>(r1), std::static_pointer_cast<ToggleButton>(r2), b3})
        {
            kept.push_back(t->selectedProperty().subscribe([log, raw = t.get()](const bool&, const bool& now) { *log += raw->getText() + (now ? " on " : " off "); }));
            t->setOnAction([log, raw = t.get()] { *log += raw->getText() + " action "; });
        }
        steps.step("r1 selected before the group", [&] { r1->setSelected(true); });
        steps.step("join the group", [&] {
            r1->setToggleGroup(group);
            r2->setToggleGroup(group);
            b3->setToggleGroup(group);
        });
        steps.step("r2.setSelected(true)", [&] { r2->setSelected(true); });
        steps.step("selectToggle(b3)", [&] { group->selectToggle(b3.get()); });
        steps.step("b3.setSelected(false)", [&] { b3->setSelected(false); });
        steps.step("r1.fire", [&] { r1->fire(); });
        steps.step("r1.fire again", [&] { r1->fire(); });
        steps.step("b3.fire", [&] { b3->fire(); });
        steps.step("b3.fire again", [&] { b3->fire(); });
        steps.step("r2 on, leaves the group", [&] {
            r2->setSelected(true);
            r2->setToggleGroup(nullptr);
        });
        steps.state("toggle " + name(group->getSelectedToggle()) + " r1 " + (r1->isSelected() ? "true" : "false") + " r2 " + (r2->isSelected() ? "true" : "false") + " b3 " +
                    (b3->isSelected() ? "true" : "false") + " toggles " + std::to_string(group->getToggles().size()));
        steps.step("selectToggle(null)", [&] {
            group->selectToggle(r1.get());
            group->selectToggle(nullptr);
        });
        const auto n = std::make_shared<ToggleButton>("n");
        steps.step("selected toggle joins", [&] {
            n->setSelected(true);
            group->selectToggle(r1.get());
            n->setToggleGroup(group);
            *log += "now " + name(group->getSelectedToggle()) + " r1 " + (r1->isSelected() ? "true" : "false") + " ";
        });
        n->setToggleGroup(nullptr);
    }
    compare();
}
