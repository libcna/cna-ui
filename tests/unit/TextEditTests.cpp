// SPDX-License-Identifier: MIT
// What the editing methods of text inputs do, next to JavaFX 21 (~/deps/cnaui-javafx-probes/TextLab.java): after every
// step the text, anchor, caret and selection, and what was reported on the way. Its output stands below.
#include "UiFixture.hpp"

#include <format>
#include <map>
#include <regex>

#include "CNAUI/scene/control/TextArea.hpp"
#include "CNAUI/scene/control/TextField.hpp"
#include "CNAUI/scene/layout/VBox.hpp"

using namespace cnaui::scene::control;

namespace
{
    const char* const JAVAFX = R"fx(
# text field
setText: 'one two  three.four' anchor 0 caret 0 selected '' 0-0 length 19 | text ''->'one two  three.four'
positionCaret(5): 'one two  three.four' anchor 5 caret 5 selected '' 5-5 length 19 | caret 0->5 anchor 0->5
selectRange(2, 6): 'one two  three.four' anchor 2 caret 6 selected 'e tw' 2-6 length 19 | caret 5->6 anchor 5->2 selected ''->'e tw'
selectRange(6, 2): 'one two  three.four' anchor 6 caret 2 selected 'e tw' 2-6 length 19 | caret 6->2 anchor 2->6
selectRange(-3, 99): 'one two  three.four' anchor 0 caret 19 selected 'one two  three.four' 0-19 length 19 | caret 2->19 anchor 6->0 selected 'e tw'->'one two  three.four'
deselect: 'one two  three.four' anchor 19 caret 19 selected '' 19-19 length 19 | anchor 0->19 selected 'one two  three.four'->''
selectAll: 'one two  three.four' anchor 0 caret 19 selected 'one two  three.four' 0-19 length 19 | anchor 19->0 selected ''->'one two  three.four'
positionCaret(99): 'one two  three.four' anchor 19 caret 19 selected '' 19-19 length 19 | anchor 0->19 selected 'one two  three.four'->''
positionCaret(-1): 'one two  three.four' anchor 0 caret 0 selected '' 0-0 length 19 | caret 19->0 anchor 19->0
selectPositionCaret(4): 'one two  three.four' anchor 0 caret 4 selected 'one ' 0-4 length 19 | caret 0->4 selected ''->'one '
extendSelection(7): 'one two  three.four' anchor 0 caret 7 selected 'one two' 0-7 length 19 | caret 4->7 selected 'one '->'one two'
extendSelection(1): 'one two  three.four' anchor 0 caret 1 selected 'o' 0-1 length 19 | caret 7->1 selected 'one two'->'o'
forward: 'one two  three.four' anchor 1 caret 1 selected '' 1-1 length 19 | anchor 0->1 selected 'o'->''
backward: 'one two  three.four' anchor 0 caret 0 selected '' 0-0 length 19 | caret 1->0 anchor 1->0
home: 'one two  three.four' anchor 0 caret 0 selected '' 0-0 length 19
end: 'one two  three.four' anchor 19 caret 19 selected '' 19-19 length 19 | caret 0->19 anchor 0->19
selectHome: 'one two  three.four' anchor 19 caret 0 selected 'one two  three.four' 0-19 length 19 | caret 19->0 selected ''->'one two  three.four'
selectEnd: 'one two  three.four' anchor 19 caret 19 selected '' 19-19 length 19 | caret 0->19 selected 'one two  three.four'->''
positionCaret(3) selectForward: 'one two  three.four' anchor 3 caret 4 selected ' ' 3-4 length 19 | caret 19->3 anchor 19->3 caret 3->4 selected ''->' '
selectForward: 'one two  three.four' anchor 3 caret 5 selected ' t' 3-5 length 19 | caret 4->5 selected ' '->' t'
selectBackward: 'one two  three.four' anchor 3 caret 4 selected ' ' 3-4 length 19 | caret 5->4 selected ' t'->' '
selectBackward: 'one two  three.four' anchor 3 caret 3 selected '' 3-3 length 19 | caret 4->3 selected ' '->''
selectBackward: 'one two  three.four' anchor 3 caret 2 selected 'e' 2-3 length 19 | caret 3->2 selected ''->'e'
forward after a selection: 'one two  three.four' anchor 6 caret 6 selected '' 6-6 length 19 | caret 2->6 anchor 3->2 selected 'e'->'e tw' anchor 2->6 selected 'e tw'->''
backward after a selection: 'one two  three.four' anchor 2 caret 2 selected '' 2-2 length 19 | anchor 6->2 selected ''->'e tw' caret 6->2 selected 'e tw'->''
home nextWord: 'one two  three.four' anchor 4 caret 4 selected '' 4-4 length 19 | caret 2->0 anchor 2->0 caret 0->4 anchor 0->4
nextWord: 'one two  three.four' anchor 9 caret 9 selected '' 9-9 length 19 | caret 4->9 anchor 4->9
nextWord: 'one two  three.four' anchor 19 caret 19 selected '' 19-19 length 19 | caret 9->19 anchor 9->19
nextWord: 'one two  three.four' anchor 19 caret 19 selected '' 19-19 length 19
nextWord: 'one two  three.four' anchor 19 caret 19 selected '' 19-19 length 19
nextWord at the end: 'one two  three.four' anchor 19 caret 19 selected '' 19-19 length 19
previousWord: 'one two  three.four' anchor 9 caret 9 selected '' 9-9 length 19 | caret 19->9 anchor 19->9
previousWord: 'one two  three.four' anchor 4 caret 4 selected '' 4-4 length 19 | caret 9->4 anchor 9->4
previousWord: 'one two  three.four' anchor 0 caret 0 selected '' 0-0 length 19 | caret 4->0 anchor 4->0
previousWord: 'one two  three.four' anchor 0 caret 0 selected '' 0-0 length 19
previousWord: 'one two  three.four' anchor 0 caret 0 selected '' 0-0 length 19
previousWord at the start: 'one two  three.four' anchor 0 caret 0 selected '' 0-0 length 19
endOfNextWord: 'one two  three.four' anchor 3 caret 3 selected '' 3-3 length 19 | caret 0->3 anchor 0->3
endOfNextWord: 'one two  three.four' anchor 7 caret 7 selected '' 7-7 length 19 | caret 3->7 anchor 3->7
endOfNextWord: 'one two  three.four' anchor 14 caret 14 selected '' 14-14 length 19 | caret 7->14 anchor 7->14
endOfNextWord: 'one two  three.four' anchor 19 caret 19 selected '' 19-19 length 19 | caret 14->19 anchor 14->19
endOfNextWord: 'one two  three.four' anchor 19 caret 19 selected '' 19-19 length 19
home selectNextWord: 'one two  three.four' anchor 0 caret 4 selected 'one ' 0-4 length 19 | caret 19->0 anchor 19->0 caret 0->4 selected ''->'one '
selectNextWord: 'one two  three.four' anchor 0 caret 9 selected 'one two  ' 0-9 length 19 | caret 4->9 selected 'one '->'one two  '
selectPreviousWord: 'one two  three.four' anchor 0 caret 4 selected 'one ' 0-4 length 19 | caret 9->4 selected 'one two  '->'one '
selectEndOfNextWord: 'one two  three.four' anchor 0 caret 7 selected 'one two' 0-7 length 19 | caret 4->7 selected 'one '->'one two'
positionCaret(5) insertText: 'one tXwo  three.four' anchor 6 caret 6 selected '' 6-6 length 20 | caret 7->5 anchor 0->5 selected 'one two'->'' text 'one two  three.four'->'one tXwo  three.four' caret 5->6 anchor 5->6
insertText(0): '<<one tXwo  three.four' anchor 2 caret 2 selected '' 2-2 length 22 | text 'one tXwo  three.four'->'<<one tXwo  three.four' caret 6->2 anchor 6->2
insertText at the end: '<<one tXwo  three.four>>' anchor 24 caret 24 selected '' 24-24 length 24 | text '<<one tXwo  three.four'->'<<one tXwo  three.four>>' caret 2->24 anchor 2->24
insertText(99): '<<one tXwo  three.four>>' anchor 24 caret 24 selected '' 24-24 length 24 | !IndexOutOfBoundsException
appendText: '<<one tXwo  three.four>>+app' anchor 28 caret 28 selected '' 28-28 length 28 | text '<<one tXwo  three.four>>'->'<<one tXwo  three.four>>+app' caret 24->28 anchor 24->28
deleteText(0, 2): 'one tXwo  three.four>>+app' anchor 0 caret 0 selected '' 0-0 length 26 | text '<<one tXwo  three.four>>+app'->'one tXwo  three.four>>+app' caret 28->0 anchor 28->0
deleteText(3, 1): 'one tXwo  three.four>>+app' anchor 0 caret 0 selected '' 0-0 length 26 | !IllegalArgumentException
deleteText(5, 99): 'one tXwo  three.four>>+app' anchor 0 caret 0 selected '' 0-0 length 26 | !IndexOutOfBoundsException
setText again: 'one two  three.four' anchor 0 caret 0 selected '' 0-0 length 19 | text 'one tXwo  three.four>>+app'->'one two  three.four'
replaceText(4, 7, TWO): 'one TWO  three.four' anchor 7 caret 7 selected '' 7-7 length 19 | text 'one two  three.four'->'one TWO  three.four' caret 0->7 anchor 0->7
replaceText(0, 0, a): 'aone TWO  three.four' anchor 1 caret 1 selected '' 1-1 length 20 | text 'one TWO  three.four'->'aone TWO  three.four' caret 7->1 anchor 7->1
replaceText(7, 3, x): 'aone TWO  three.four' anchor 1 caret 1 selected '' 1-1 length 20 | !IllegalArgumentException
selectRange(1, 4) replaceSelection: 'a[] TWO  three.four' anchor 3 caret 3 selected '' 3-3 length 19 | caret 1->4 selected ''->'one' text 'aone TWO  three.four'->'a[] TWO  three.four' caret 4->3 anchor 1->3 selected 'one'->''
replaceSelection without one: 'a[]** TWO  three.four' anchor 5 caret 5 selected '' 5-5 length 21 | text 'a[] TWO  three.four'->'a[]** TWO  three.four' caret 3->5 anchor 3->5
selectRange(2, 5) replaceSelection(empty): 'a[ TWO  three.four' anchor 2 caret 2 selected '' 2-2 length 18 | anchor 5->2 selected ''->']**' text 'a[]** TWO  three.four'->'a[ TWO  three.four' caret 5->2 selected ']**'->''
setText keeps: 'short' anchor 0 caret 0 selected '' 0-0 length 5 | caret 2->5 selected ''->' TW' text 'a[ TWO  three.four'->'short' caret 5->0 anchor 2->0 selected ' TW'->''
setText(null): 'null' anchor 0 caret 0 selected '' 0-0 length 0 | text 'short'->'null'
setText(abc def): 'abc def' anchor 0 caret 0 selected '' 0-0 length 7 | text 'null'->'abc def'
end deletePreviousChar: 'abc de' anchor 6 caret 6 selected '' 6-6 length 6 | caret 0->7 anchor 0->7 text 'abc def'->'abc de' caret 7->6 anchor 7->6 true
home deletePreviousChar: 'abc de' anchor 0 caret 0 selected '' 0-0 length 6 | caret 6->0 anchor 6->0 false
deleteNextChar: 'bc de' anchor 0 caret 0 selected '' 0-0 length 5 | text 'abc de'->'bc de' true
end deleteNextChar: 'bc de' anchor 5 caret 5 selected '' 5-5 length 5 | caret 0->5 anchor 0->5 false
selection deletePreviousChar: 'bde' anchor 1 caret 1 selected '' 1-1 length 3 | caret 5->3 anchor 5->1 selected ''->'c ' text 'bc de'->'bde' caret 3->1 selected 'c '->'' true
selection deleteNextChar: 'a def' anchor 1 caret 1 selected '' 1-1 length 5 | text 'bde'->'abc def' caret 1->0 anchor 1->0 caret 0->3 anchor 0->1 selected ''->'bc' text 'abc def'->'a def' caret 3->1 selected 'bc'->'' true
clear: '' anchor 0 caret 0 selected '' 0-0 length 0 | text 'a def'->'' caret 1->0 anchor 1->0
on empty: '' anchor 0 caret 0 selected '' 0-0 length 0 | false false
setText(hello world): 'hello world' anchor 0 caret 0 selected '' 0-0 length 11 | text ''->'hello world'
selectAll copy clear paste: 'hello world' anchor 11 caret 11 selected '' 11-11 length 11 | caret 0->11 selected ''->'hello world' anchor 0->11 selected 'hello world'->'' text 'hello world'->'' caret 11->0 anchor 11->0 text ''->'hello world' caret 0->11 anchor 0->11
selectRange(0, 5) cut: ' world' anchor 0 caret 0 selected '' 0-0 length 6 | caret 11->5 anchor 11->0 selected ''->'hello' text 'hello world'->' world' caret 5->0 selected 'hello'->''
paste at the end: ' worldhello' anchor 11 caret 11 selected '' 11-11 length 11 | caret 0->6 anchor 0->6 text ' world'->' worldhello' caret 6->11 anchor 6->11
paste over a selection: 'hellohello' anchor 5 caret 5 selected '' 5-5 length 10 | caret 11->6 anchor 11->0 selected ''->' world' text ' worldhello'->'hellohello' caret 6->5 anchor 0->5 selected ' world'->''
undo: ' worldhello' anchor 0 caret 6 selected ' world' 0-6 length 11 | text 'hellohello'->' worldhello' caret 5->6 anchor 5->0 selected ''->' world'
undo: ' world' anchor 6 caret 6 selected '' 6-6 length 6 | text ' worldhello'->' world' anchor 0->6 selected ' world'->''
redo: ' worldhello' anchor 11 caret 11 selected '' 11-11 length 11 | text ' world'->' worldhello' caret 6->11 anchor 6->11
can: ' worldhello' anchor 11 caret 11 selected '' 11-11 length 11 | true true
getText(1, 4): ' worldhello' anchor 11 caret 11 selected '' 11-11 length 11 | 'wor'
getText(4, 1): ' worldhello' anchor 11 caret 11 selected '' 11-11 length 11 | '!IllegalArgumentException
getText(0, 99): ' worldhello' anchor 11 caret 11 selected '' 11-11 length 11 | '!IndexOutOfBoundsException
not editable: 'set anyway' anchor 0 caret 0 selected '' 0-0 length 10 | text ' worldhello'->' worldhelloX' caret 11->12 anchor 11->12 text ' worldhelloX'->' worldhelloXY' caret 12->13 anchor 12->13 text ' worldhelloXY'->'set anyway' caret 13->0 anchor 13->0
# text area
setText: 'one two  three.four' anchor 0 caret 0 selected '' 0-0 length 19 | text ''->'one two  three.four'
positionCaret(5): 'one two  three.four' anchor 5 caret 5 selected '' 5-5 length 19 | caret 0->5 anchor 0->5
selectRange(2, 6): 'one two  three.four' anchor 2 caret 6 selected 'e tw' 2-6 length 19 | caret 5->6 anchor 5->2 selected ''->'e tw'
selectRange(6, 2): 'one two  three.four' anchor 6 caret 2 selected 'e tw' 2-6 length 19 | caret 6->2 anchor 2->6
selectRange(-3, 99): 'one two  three.four' anchor 0 caret 19 selected 'one two  three.four' 0-19 length 19 | caret 2->19 anchor 6->0 selected 'e tw'->'one two  three.four'
deselect: 'one two  three.four' anchor 19 caret 19 selected '' 19-19 length 19 | anchor 0->19 selected 'one two  three.four'->''
selectAll: 'one two  three.four' anchor 0 caret 19 selected 'one two  three.four' 0-19 length 19 | anchor 19->0 selected ''->'one two  three.four'
positionCaret(99): 'one two  three.four' anchor 19 caret 19 selected '' 19-19 length 19 | anchor 0->19 selected 'one two  three.four'->''
positionCaret(-1): 'one two  three.four' anchor 0 caret 0 selected '' 0-0 length 19 | caret 19->0 anchor 19->0
selectPositionCaret(4): 'one two  three.four' anchor 0 caret 4 selected 'one ' 0-4 length 19 | caret 0->4 selected ''->'one '
extendSelection(7): 'one two  three.four' anchor 0 caret 7 selected 'one two' 0-7 length 19 | caret 4->7 selected 'one '->'one two'
extendSelection(1): 'one two  three.four' anchor 0 caret 1 selected 'o' 0-1 length 19 | caret 7->1 selected 'one two'->'o'
forward: 'one two  three.four' anchor 1 caret 1 selected '' 1-1 length 19 | anchor 0->1 selected 'o'->''
backward: 'one two  three.four' anchor 0 caret 0 selected '' 0-0 length 19 | caret 1->0 anchor 1->0
home: 'one two  three.four' anchor 0 caret 0 selected '' 0-0 length 19
end: 'one two  three.four' anchor 19 caret 19 selected '' 19-19 length 19 | caret 0->19 anchor 0->19
selectHome: 'one two  three.four' anchor 19 caret 0 selected 'one two  three.four' 0-19 length 19 | caret 19->0 selected ''->'one two  three.four'
selectEnd: 'one two  three.four' anchor 19 caret 19 selected '' 19-19 length 19 | caret 0->19 selected 'one two  three.four'->''
positionCaret(3) selectForward: 'one two  three.four' anchor 3 caret 4 selected ' ' 3-4 length 19 | caret 19->3 anchor 19->3 caret 3->4 selected ''->' '
selectForward: 'one two  three.four' anchor 3 caret 5 selected ' t' 3-5 length 19 | caret 4->5 selected ' '->' t'
selectBackward: 'one two  three.four' anchor 3 caret 4 selected ' ' 3-4 length 19 | caret 5->4 selected ' t'->' '
selectBackward: 'one two  three.four' anchor 3 caret 3 selected '' 3-3 length 19 | caret 4->3 selected ' '->''
selectBackward: 'one two  three.four' anchor 3 caret 2 selected 'e' 2-3 length 19 | caret 3->2 selected ''->'e'
forward after a selection: 'one two  three.four' anchor 6 caret 6 selected '' 6-6 length 19 | caret 2->6 anchor 3->2 selected 'e'->'e tw' anchor 2->6 selected 'e tw'->''
backward after a selection: 'one two  three.four' anchor 2 caret 2 selected '' 2-2 length 19 | anchor 6->2 selected ''->'e tw' caret 6->2 selected 'e tw'->''
home nextWord: 'one two  three.four' anchor 4 caret 4 selected '' 4-4 length 19 | caret 2->0 anchor 2->0 caret 0->4 anchor 0->4
nextWord: 'one two  three.four' anchor 9 caret 9 selected '' 9-9 length 19 | caret 4->9 anchor 4->9
nextWord: 'one two  three.four' anchor 19 caret 19 selected '' 19-19 length 19 | caret 9->19 anchor 9->19
nextWord: 'one two  three.four' anchor 19 caret 19 selected '' 19-19 length 19
nextWord: 'one two  three.four' anchor 19 caret 19 selected '' 19-19 length 19
nextWord at the end: 'one two  three.four' anchor 19 caret 19 selected '' 19-19 length 19
previousWord: 'one two  three.four' anchor 9 caret 9 selected '' 9-9 length 19 | caret 19->9 anchor 19->9
previousWord: 'one two  three.four' anchor 4 caret 4 selected '' 4-4 length 19 | caret 9->4 anchor 9->4
previousWord: 'one two  three.four' anchor 0 caret 0 selected '' 0-0 length 19 | caret 4->0 anchor 4->0
previousWord: 'one two  three.four' anchor 0 caret 0 selected '' 0-0 length 19
previousWord: 'one two  three.four' anchor 0 caret 0 selected '' 0-0 length 19
previousWord at the start: 'one two  three.four' anchor 0 caret 0 selected '' 0-0 length 19
endOfNextWord: 'one two  three.four' anchor 3 caret 3 selected '' 3-3 length 19 | caret 0->3 anchor 0->3
endOfNextWord: 'one two  three.four' anchor 7 caret 7 selected '' 7-7 length 19 | caret 3->7 anchor 3->7
endOfNextWord: 'one two  three.four' anchor 14 caret 14 selected '' 14-14 length 19 | caret 7->14 anchor 7->14
endOfNextWord: 'one two  three.four' anchor 19 caret 19 selected '' 19-19 length 19 | caret 14->19 anchor 14->19
endOfNextWord: 'one two  three.four' anchor 19 caret 19 selected '' 19-19 length 19
home selectNextWord: 'one two  three.four' anchor 0 caret 4 selected 'one ' 0-4 length 19 | caret 19->0 anchor 19->0 caret 0->4 selected ''->'one '
selectNextWord: 'one two  three.four' anchor 0 caret 9 selected 'one two  ' 0-9 length 19 | caret 4->9 selected 'one '->'one two  '
selectPreviousWord: 'one two  three.four' anchor 0 caret 4 selected 'one ' 0-4 length 19 | caret 9->4 selected 'one two  '->'one '
selectEndOfNextWord: 'one two  three.four' anchor 0 caret 7 selected 'one two' 0-7 length 19 | caret 4->7 selected 'one '->'one two'
positionCaret(5) insertText: 'one tXwo  three.four' anchor 6 caret 6 selected '' 6-6 length 20 | caret 7->5 anchor 0->5 selected 'one two'->'' text 'one two  three.four'->'one tXwo  three.four' caret 5->6 anchor 5->6
insertText(0): '<<one tXwo  three.four' anchor 2 caret 2 selected '' 2-2 length 22 | text 'one tXwo  three.four'->'<<one tXwo  three.four' caret 6->2 anchor 6->2
insertText at the end: '<<one tXwo  three.four>>' anchor 24 caret 24 selected '' 24-24 length 24 | text '<<one tXwo  three.four'->'<<one tXwo  three.four>>' caret 2->24 anchor 2->24
insertText(99): '<<one tXwo  three.four>>' anchor 24 caret 24 selected '' 24-24 length 24 | !IndexOutOfBoundsException
appendText: '<<one tXwo  three.four>>+app' anchor 28 caret 28 selected '' 28-28 length 28 | text '<<one tXwo  three.four>>'->'<<one tXwo  three.four>>+app' caret 24->28 anchor 24->28
deleteText(0, 2): 'one tXwo  three.four>>+app' anchor 0 caret 0 selected '' 0-0 length 26 | text '<<one tXwo  three.four>>+app'->'one tXwo  three.four>>+app' caret 28->0 anchor 28->0
deleteText(3, 1): 'one tXwo  three.four>>+app' anchor 0 caret 0 selected '' 0-0 length 26 | !IllegalArgumentException
deleteText(5, 99): 'one tXwo  three.four>>+app' anchor 0 caret 0 selected '' 0-0 length 26 | !IndexOutOfBoundsException
setText again: 'one two  three.four' anchor 0 caret 0 selected '' 0-0 length 19 | text 'one tXwo  three.four>>+app'->'one two  three.four'
replaceText(4, 7, TWO): 'one TWO  three.four' anchor 7 caret 7 selected '' 7-7 length 19 | text 'one two  three.four'->'one TWO  three.four' caret 0->7 anchor 0->7
replaceText(0, 0, a): 'aone TWO  three.four' anchor 1 caret 1 selected '' 1-1 length 20 | text 'one TWO  three.four'->'aone TWO  three.four' caret 7->1 anchor 7->1
replaceText(7, 3, x): 'aone TWO  three.four' anchor 1 caret 1 selected '' 1-1 length 20 | !IllegalArgumentException
selectRange(1, 4) replaceSelection: 'a[] TWO  three.four' anchor 3 caret 3 selected '' 3-3 length 19 | caret 1->4 selected ''->'one' text 'aone TWO  three.four'->'a[] TWO  three.four' caret 4->3 anchor 1->3 selected 'one'->''
replaceSelection without one: 'a[]** TWO  three.four' anchor 5 caret 5 selected '' 5-5 length 21 | text 'a[] TWO  three.four'->'a[]** TWO  three.four' caret 3->5 anchor 3->5
selectRange(2, 5) replaceSelection(empty): 'a[ TWO  three.four' anchor 2 caret 2 selected '' 2-2 length 18 | anchor 5->2 selected ''->']**' text 'a[]** TWO  three.four'->'a[ TWO  three.four' caret 5->2 selected ']**'->''
setText keeps: 'short' anchor 0 caret 0 selected '' 0-0 length 5 | caret 2->5 selected ''->' TW' text 'a[ TWO  three.four'->'short' caret 5->0 anchor 2->0 selected ' TW'->''
setText(null): 'null' anchor 0 caret 0 selected '' 0-0 length 0 | text 'short'->'null'
setText(abc def): 'abc def' anchor 0 caret 0 selected '' 0-0 length 7 | text 'null'->'abc def'
end deletePreviousChar: 'abc de' anchor 6 caret 6 selected '' 6-6 length 6 | caret 0->7 anchor 0->7 text 'abc def'->'abc de' caret 7->6 anchor 7->6 true
home deletePreviousChar: 'abc de' anchor 0 caret 0 selected '' 0-0 length 6 | caret 6->0 anchor 6->0 false
deleteNextChar: 'bc de' anchor 0 caret 0 selected '' 0-0 length 5 | text 'abc de'->'bc de' true
end deleteNextChar: 'bc de' anchor 5 caret 5 selected '' 5-5 length 5 | caret 0->5 anchor 0->5 false
selection deletePreviousChar: 'bde' anchor 1 caret 1 selected '' 1-1 length 3 | caret 5->3 anchor 5->1 selected ''->'c ' text 'bc de'->'bde' caret 3->1 selected 'c '->'' true
selection deleteNextChar: 'a def' anchor 1 caret 1 selected '' 1-1 length 5 | text 'bde'->'abc def' caret 1->0 anchor 1->0 caret 0->3 anchor 0->1 selected ''->'bc' text 'abc def'->'a def' caret 3->1 selected 'bc'->'' true
clear: '' anchor 0 caret 0 selected '' 0-0 length 0 | text 'a def'->'' caret 1->0 anchor 1->0
on empty: '' anchor 0 caret 0 selected '' 0-0 length 0 | false false
setText(hello world): 'hello world' anchor 0 caret 0 selected '' 0-0 length 11 | text ''->'hello world'
selectAll copy clear paste: 'hello world' anchor 11 caret 11 selected '' 11-11 length 11 | caret 0->11 selected ''->'hello world' anchor 0->11 selected 'hello world'->'' text 'hello world'->'' caret 11->0 anchor 11->0 text ''->'hello world' caret 0->11 anchor 0->11
selectRange(0, 5) cut: ' world' anchor 0 caret 0 selected '' 0-0 length 6 | caret 11->5 anchor 11->0 selected ''->'hello' text 'hello world'->' world' caret 5->0 selected 'hello'->''
paste at the end: ' worldhello' anchor 11 caret 11 selected '' 11-11 length 11 | caret 0->6 anchor 0->6 text ' world'->' worldhello' caret 6->11 anchor 6->11
paste over a selection: 'hellohello' anchor 5 caret 5 selected '' 5-5 length 10 | caret 11->6 anchor 11->0 selected ''->' world' text ' worldhello'->'hellohello' caret 6->5 anchor 0->5 selected ' world'->''
undo: ' worldhello' anchor 0 caret 6 selected ' world' 0-6 length 11 | text 'hellohello'->' worldhello' caret 5->6 anchor 5->0 selected ''->' world'
undo: ' world' anchor 6 caret 6 selected '' 6-6 length 6 | text ' worldhello'->' world' anchor 0->6 selected ' world'->''
redo: ' worldhello' anchor 11 caret 11 selected '' 11-11 length 11 | text ' world'->' worldhello' caret 6->11 anchor 6->11
can: ' worldhello' anchor 11 caret 11 selected '' 11-11 length 11 | true true
getText(1, 4): ' worldhello' anchor 11 caret 11 selected '' 11-11 length 11 | 'wor'
getText(4, 1): ' worldhello' anchor 11 caret 11 selected '' 11-11 length 11 | '!IllegalArgumentException
getText(0, 99): ' worldhello' anchor 11 caret 11 selected '' 11-11 length 11 | '!IndexOutOfBoundsException
not editable: 'set anyway' anchor 0 caret 0 selected '' 0-0 length 10 | text ' worldhello'->' worldhelloX' caret 11->12 anchor 11->12 text ' worldhelloX'->' worldhelloXY' caret 12->13 anchor 12->13 text ' worldhelloXY'->'set anyway' caret 13->0 anchor 13->0
# text area, lines
setText: 'first line\nsecond\n\nfourth line' anchor 0 caret 0 selected '' 0-0 length 30 | text 'set anyway'->'first line\nsecond\n\nfourth line'
positionCaret(13): 'first line\nsecond\n\nfourth line' anchor 13 caret 13 selected '' 13-13 length 30 | caret 0->13 anchor 0->13
home: 'first line\nsecond\n\nfourth line' anchor 0 caret 0 selected '' 0-0 length 30 | caret 13->0 anchor 13->0
end: 'first line\nsecond\n\nfourth line' anchor 30 caret 30 selected '' 30-30 length 30 | caret 0->30 anchor 0->30
nextWord over the line end: 'first line\nsecond\n\nfourth line' anchor 10 caret 10 selected '' 10-10 length 30 | caret 30->8 anchor 30->8 caret 8->10 anchor 8->10
nextWord: 'first line\nsecond\n\nfourth line' anchor 11 caret 11 selected '' 11-11 length 30 | caret 10->11 anchor 10->11
nextWord: 'first line\nsecond\n\nfourth line' anchor 17 caret 17 selected '' 17-17 length 30 | caret 11->17 anchor 11->17
previousWord: 'first line\nsecond\n\nfourth line' anchor 11 caret 11 selected '' 11-11 length 30 | caret 17->11 anchor 17->11
selectAll: 'first line\nsecond\n\nfourth line' anchor 0 caret 30 selected 'first line\nsecond\n\nfourth line' 0-30 length 30 | caret 11->30 anchor 11->0 selected ''->'first line\nsecond\n\nfourth line'
paragraphs: 'first line\nsecond\n\nfourth line' anchor 0 caret 30 selected 'first line\nsecond\n\nfourth line' 0-30 length 30 | 4 [first line, second, , fourth line]
appendText with a line: 'first line\nsecond\n\nfourth line\nfifth' anchor 36 caret 36 selected '' 36-36 length 36 | text 'first line\nsecond\n\nfourth line'->'first line\nsecond\n\nfourth line\nfifth' caret 30->36 anchor 0->36 selected 'first line\nsecond\n\nfourth line'->''
paragraphs: 'first line\nsecond\n\nfourth line\nfifth' anchor 36 caret 36 selected '' 36-36 length 36 | 5
field takes no line: 'abc' anchor 0 caret 0 selected '' 0-0 length 3 | text 'set anyway'->'abc'
field insertText with a line: 'axybc' anchor 3 caret 3 selected '' 3-3 length 5 | text 'abc'->'axybc' caret 0->3 anchor 0->3
field paste with a line: 'pq' anchor 2 caret 2 selected '' 2-2 length 2 | text 'first line\nsecond\n\nfourth line\nfifth'->'p\nq' caret 36->0 anchor 36->0 caret 0->3 selected ''->'p\nq' text 'axybc'->'' caret 3->0 anchor 3->0 text ''->'pq' caret 0->2 anchor 0->2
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

    /// A line without the form of its reports: the state as it is; the texts one after the other; of caret, anchor
    /// and selected text where they went in the end; and what the step wrote itself.
    std::string meaning(const std::string& line)
    {
        const auto bar = line.find(" | ");
        if (bar == std::string::npos)
            return line;
        std::string reports = line.substr(bar + 3), result = line.substr(0, bar) + " |";
        static const std::regex quoted(R"((text|selected) '([^']*)'->'([^']*)' ?)"), number(R"((caret|anchor) (-?\d+)->(-?\d+) ?)");
        std::map<std::string, std::pair<std::string, std::string>> net;
        std::string texts;
        for (std::sregex_iterator it(reports.begin(), reports.end(), quoted), end; it != end; ++it)
        {
            if ((*it)[1] == "text")
                texts += " text '" + (*it)[2].str() + "'->'" + (*it)[3].str() + "'";
            else if (!net.contains("selected"))
                net["selected"] = {(*it)[2], (*it)[3]};
            else
                net["selected"].second = (*it)[3];
        }
        for (std::sregex_iterator it(reports.begin(), reports.end(), number), end; it != end; ++it)
        {
            const std::string name = (*it)[1];
            if (!net.contains(name))
                net[name] = {(*it)[2], (*it)[3]};
            else
                net[name].second = (*it)[3];
        }
        result += texts;
        for (const auto& [name, change] : net)
            if (change.first != change.second)
                result += " " + name + " " + change.first + "->" + change.second;
        std::string rest = std::regex_replace(std::regex_replace(reports, quoted, ""), number, "");
        while (!rest.empty() && rest.back() == ' ')
            rest.pop_back();
        return rest.empty() ? result : result + " " + rest;
    }
    std::string plain(std::string text)
    {
        for (std::size_t at = 0; (at = text.find('\n', at)) != std::string::npos; at += 2)
            text.replace(at, 1, "\\n");
        return text;
    }
    std::string truth(bool value) { return value ? "true" : "false"; }
}

class TextLikeJavaFX : public cnaui::test::UiTest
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
    TextInputControl* now = nullptr;
    void watch(TextInputControl& c)
    {
        kept.push_back(c.textProperty().subscribe([out = shared](const std::string& a, const std::string& b) { *out += "text '" + plain(a) + "'->'" + plain(b) + "' "; }));
        kept.push_back(c.caretPositionProperty().subscribe([out = shared](const int& a, const int& b) { *out += std::format("caret {}->{} ", a, b); }));
        kept.push_back(c.anchorProperty().subscribe([out = shared](const int& a, const int& b) { *out += std::format("anchor {}->{} ", a, b); }));
        kept.push_back(c.selectedTextProperty().subscribe([out = shared](const std::string& a, const std::string& b) { *out += "selected '" + plain(a) + "'->'" + plain(b) + "' "; }));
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
            log += "!IllegalArgumentException ";
        }
        while (!log.empty() && log.back() == ' ')
            log.pop_back();
        auto& t = *now;
        std::string key = section + " / " + name;
        for (int n = 2; ours.contains(key); ++n)
            key = section + " / " + name + " (" + std::to_string(n) + ")";
        ours[key] = "'" + plain(t.getText()) + "' anchor " + std::to_string(t.getAnchor()) + " caret " + std::to_string(t.getCaretPosition()) + " selected '" + plain(t.getSelectedText()) + "' " +
                    std::to_string(t.getSelection().getStart()) + "-" + std::to_string(t.getSelection().getEnd()) + " length " + std::to_string(t.getLength()) + (log.empty() ? "" : " | " + log);
        order.push_back(key);
    }
    void script(const std::string& name, TextInputControl& t)
    {
        section = name;
        now = &t;
        step("setText", [&] { t.setText("one two  three.four"); });
        step("positionCaret(5)", [&] { t.positionCaret(5); });
        step("selectRange(2, 6)", [&] { t.selectRange(2, 6); });
        step("selectRange(6, 2)", [&] { t.selectRange(6, 2); });
        step("selectRange(-3, 99)", [&] { t.selectRange(-3, 99); });
        step("deselect", [&] { t.deselect(); });
        step("selectAll", [&] { t.selectAll(); });
        step("positionCaret(99)", [&] { t.positionCaret(99); });
        step("positionCaret(-1)", [&] { t.positionCaret(-1); });
        step("selectPositionCaret(4)", [&] { t.selectPositionCaret(4); });
        step("extendSelection(7)", [&] { t.extendSelection(7); });
        step("extendSelection(1)", [&] { t.extendSelection(1); });
        step("forward", [&] { t.forward(); });
        step("backward", [&] { t.backward(); });
        step("home", [&] { t.home(); });
        step("end", [&] { t.end(); });
        step("selectHome", [&] { t.selectHome(); });
        step("selectEnd", [&] { t.selectEnd(); });
        step("positionCaret(3) selectForward", [&] { t.positionCaret(3); t.selectForward(); });
        step("selectForward", [&] { t.selectForward(); });
        step("selectBackward", [&] { t.selectBackward(); });
        step("selectBackward", [&] { t.selectBackward(); });
        step("selectBackward", [&] { t.selectBackward(); });
        step("forward after a selection", [&] { t.selectRange(2, 6); t.forward(); });
        step("backward after a selection", [&] { t.selectRange(2, 6); t.backward(); });
        step("home nextWord", [&] { t.home(); t.nextWord(); });
        step("nextWord", [&] { t.nextWord(); });
        step("nextWord", [&] { t.nextWord(); });
        step("nextWord", [&] { t.nextWord(); });
        step("nextWord", [&] { t.nextWord(); });
        step("nextWord at the end", [&] { t.nextWord(); });
        step("previousWord", [&] { t.previousWord(); });
        step("previousWord", [&] { t.previousWord(); });
        step("previousWord", [&] { t.previousWord(); });
        step("previousWord", [&] { t.previousWord(); });
        step("previousWord", [&] { t.previousWord(); });
        step("previousWord at the start", [&] { t.previousWord(); });
        step("endOfNextWord", [&] { t.endOfNextWord(); });
        step("endOfNextWord", [&] { t.endOfNextWord(); });
        step("endOfNextWord", [&] { t.endOfNextWord(); });
        step("endOfNextWord", [&] { t.endOfNextWord(); });
        step("endOfNextWord", [&] { t.endOfNextWord(); });
        step("home selectNextWord", [&] { t.home(); t.selectNextWord(); });
        step("selectNextWord", [&] { t.selectNextWord(); });
        step("selectPreviousWord", [&] { t.selectPreviousWord(); });
        step("selectEndOfNextWord", [&] { t.selectEndOfNextWord(); });
        step("positionCaret(5) insertText", [&] { t.positionCaret(5); t.insertText(5, "X"); });
        step("insertText(0)", [&] { t.insertText(0, "<<"); });
        step("insertText at the end", [&] { t.insertText(t.getLength(), ">>"); });
        step("insertText(99)", [&] { t.insertText(99, "!"); });
        step("appendText", [&] { t.appendText("+app"); });
        step("deleteText(0, 2)", [&] { t.deleteText(0, 2); });
        step("deleteText(3, 1)", [&] { t.deleteText(3, 1); });
        step("deleteText(5, 99)", [&] { t.deleteText(5, 99); });
        step("setText again", [&] { t.setText("one two  three.four"); });
        step("replaceText(4, 7, TWO)", [&] { t.replaceText(4, 7, "TWO"); });
        step("replaceText(0, 0, a)", [&] { t.replaceText(0, 0, "a"); });
        step("replaceText(7, 3, x)", [&] { t.replaceText(7, 3, "x"); });
        step("selectRange(1, 4) replaceSelection", [&] { t.selectRange(1, 4); t.replaceSelection("[]"); });
        step("replaceSelection without one", [&] { t.replaceSelection("**"); });
        step("selectRange(2, 5) replaceSelection(empty)", [&] { t.selectRange(2, 5); t.replaceSelection(""); });
        step("setText keeps", [&] { t.selectRange(2, 5); t.setText("short"); });
        step("setText(null)", [&] { t.setText(""); });
        step("setText(abc def)", [&] { t.setText("abc def"); });
        step("end deletePreviousChar", [&] { t.end(); log += truth(t.deletePreviousChar()) + " "; });
        step("home deletePreviousChar", [&] { t.home(); log += truth(t.deletePreviousChar()) + " "; });
        step("deleteNextChar", [&] { log += truth(t.deleteNextChar()) + " "; });
        step("end deleteNextChar", [&] { t.end(); log += truth(t.deleteNextChar()) + " "; });
        step("selection deletePreviousChar", [&] { t.selectRange(1, 3); log += truth(t.deletePreviousChar()) + " "; });
        step("selection deleteNextChar", [&] { t.setText("abc def"); t.selectRange(1, 3); log += truth(t.deleteNextChar()) + " "; });
        step("clear", [&] { t.clear(); });
        step("on empty", [&] { t.forward(); t.backward(); t.nextWord(); t.previousWord(); t.selectAll(); log += truth(t.deletePreviousChar()) + " " + truth(t.deleteNextChar()) + " "; });
        step("setText(hello world)", [&] { t.setText("hello world"); });
        step("selectAll copy clear paste", [&] { t.selectAll(); t.copy(); t.clear(); t.paste(); });
        step("selectRange(0, 5) cut", [&] { t.selectRange(0, 5); t.cut(); });
        step("paste at the end", [&] { t.end(); t.paste(); });
        step("paste over a selection", [&] { t.selectRange(0, 6); t.paste(); });
        step("undo", [&] { t.undo(); });
        step("undo", [&] { t.undo(); });
        step("redo", [&] { t.redo(); });
        step("can", [&] { log += truth(t.isUndoable()) + " " + truth(t.isRedoable()) + " "; });
        step("getText(1, 4)", [&] { log += "\'"; log += t.getText(1, 4) + "\' "; });
        step("getText(4, 1)", [&] { log += "\'"; log += t.getText(4, 1) + "\' "; });
        step("getText(0, 99)", [&] { log += "\'"; log += t.getText(0, 99) + "\' "; });
        step("not editable", [&] { t.setEditable(false); t.appendText("X"); t.replaceSelection("Y"); t.setText("set anyway"); t.setEditable(true); });
    }
    void compare(const std::map<std::string, std::string>& known = {})
    {
        for (const auto& key : order)
        {
            const auto found = javafx().find(key);
            const std::string expected = found != javafx().end() ? meaning(found->second) : "(JavaFX has no such line)";
            if (const auto different = known.find(key); different != known.end())
                EXPECT_EQ(meaning(ours[key]), different->second) << key << ", where JavaFX has: " << expected;
            else
                EXPECT_EQ(meaning(ours[key]), expected) << key << "\n  as reported here: " << ours[key] << "\n  and by JavaFX:    " << (found != javafx().end() ? found->second : "");
        }
        for (const auto& [key, text] : known)
            EXPECT_TRUE(ours.contains(key)) << "no step " << key;
    }
};

TEST_F(TextLikeJavaFX, AField)
{
    auto field = std::make_shared<TextField>();
    show(std::make_shared<cnaui::scene::layout::VBox>(field), 300, 100);
    watch(*field);
    script("text field", *field);
    // There is no text that is "null": an empty one takes its place.
    compare({{"text field / setText(null)", "'' anchor 0 caret 0 selected '' 0-0 length 0 | text 'short'->''"},
             {"text field / setText(abc def)", "'abc def' anchor 0 caret 0 selected '' 0-0 length 7 | text ''->'abc def'"}});
}

TEST_F(TextLikeJavaFX, AnArea)
{
    auto area = std::make_shared<TextArea>();
    auto field = std::make_shared<TextField>();
    show(std::make_shared<cnaui::scene::layout::VBox>(field, area), 300, 300);
    watch(*area);
    script("text area", *area);
    watch(*field);
    section = "text area, lines";
    auto& t = *area;
    step("setText", [&] { t.setText("first line\nsecond\n\nfourth line"); });
    step("positionCaret(13)", [&] { t.positionCaret(13); });
    step("home", [&] { t.home(); });
    step("end", [&] { t.end(); });
    step("nextWord over the line end", [&] {
        t.positionCaret(8);
        t.nextWord();
    });
    step("nextWord", [&] { t.nextWord(); });
    step("nextWord", [&] { t.nextWord(); });
    step("previousWord", [&] { t.previousWord(); });
    step("selectAll", [&] { t.selectAll(); });
    step("appendText with a line", [&] { t.appendText("\nfifth"); });
    EXPECT_EQ(area->getParagraphs().size(), 5U); // JavaFX: 4 before, 5 after
    now = field.get();
    step("field takes no line", [&] { field->setText("a\nb\tc"); });
    step("field insertText with a line", [&] { field->insertText(1, "x\ny"); });
    step("field paste with a line", [&] {
        area->setText("p\nq");
        area->selectAll();
        area->copy();
        field->clear();
        field->paste();
    });
    compare({{"text area / setText(null)", "'' anchor 0 caret 0 selected '' 0-0 length 0 | text 'short'->''"},
             {"text area / setText(abc def)", "'abc def' anchor 0 caret 0 selected '' 0-0 length 7 | text ''->'abc def'"},
             // The field of this test is another one than that of JavaFX's run, with another text before.
             {"text area, lines / field takes no line", "'abc' anchor 0 caret 0 selected '' 0-0 length 3 | text ''->'abc'"}});
}
