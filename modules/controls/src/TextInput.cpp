// SPDX-License-Identifier: MIT
#include <algorithm>
#include <stdexcept>

#include "CNAUI/detail/AccessibleValues.hpp"
#include "CNAUI/detail/text/Unicode.hpp"
#include "CNAUI/scene/control/PasswordField.hpp"
#include "CNAUI/scene/control/TextArea.hpp"
#include "CNAUI/scene/input/Clipboard.hpp"

namespace cnaui::scene::control
{
    // ---- TextFormatter ------------------------------------------------------------------------

    void TextFormatterBase::Change::setRange(int start, int end)
    {
        const int length = control_.getLength();
        if (start > end) // the two kinds of errors of JavaFX
            throw std::invalid_argument("TextFormatter: the range ends before it starts");
        if (start < 0 || end > length)
            throw std::out_of_range("TextFormatter: no such range");
        start_ = start;
        end_ = end;
    }
    void TextFormatterBase::Change::setAnchor(int anchor)
    {
        if (anchor < 0 || anchor > static_cast<int>(getControlNewText().size()))
            throw std::out_of_range("TextFormatter: the anchor is outside of the text");
        anchor_ = anchor;
    }
    void TextFormatterBase::Change::setCaretPosition(int caret)
    {
        if (caret < 0 || caret > static_cast<int>(getControlNewText().size()))
            throw std::out_of_range("TextFormatter: the caret is outside of the text");
        caret_ = caret;
    }
    int TextFormatterBase::Change::getControlCaretPosition() const { return control_.getCaretPosition(); }
    int TextFormatterBase::Change::getControlAnchor() const { return control_.getAnchor(); }
    const std::string& TextFormatterBase::Change::getControlText() const { return control_.getText(); }
    std::string TextFormatterBase::Change::getControlNewText() const
    {
        std::string text = control_.getText();
        return text.replace(static_cast<std::size_t>(start_), static_cast<std::size_t>(end_ - start_), text_);
    }

    // ---- TextInputControl ---------------------------------------------------------------------

    TextInputControl::TextProperty::TextProperty(TextInputControl& owner, const std::string& text)
        : OwnedProperty(&owner, "text", owner.normalized(text), [&owner] { owner.textChanged(); }), owner_(owner)
    {
    }

    void TextInputControl::TextProperty::setValue(std::string value) { owner_.setTextValue(std::move(value)); }

    void TextInputControl::setTextValue(std::string value)
    {
        value = normalized(value);
        if (text_.isBound())
            return text_.put(std::move(value));
        if (const auto formatter = getTextFormatter(); formatter && formatter->getFilter())
        {
            // The whole text is replaced, with the caret at its start afterwards.
            TextFormatterBase::Change change(*this, 0, getLength(), std::move(value), 0, 0);
            if (formatter->getFilter()(change) == nullptr)
                return;
            value = getText();
            value.replace(static_cast<std::size_t>(change.getRangeStart()), static_cast<std::size_t>(change.getRangeEnd() - change.getRangeStart()), normalized(change.getText()));
        }
        text_.put(std::move(value));
        // A text that the program sets is the value at once, as in JavaFX; one that has no value gives way to the last
        // value. The caret stands behind it then.
        if (usedFormatter_ && usedFormatter_->hasValue() && !committing_)
        {
            committing_ = true;
            commitValue();
            committing_ = false;
            storeSelection(getLength(), getLength());
        }
    }

    TextInputControl::TextInputControl(const std::string& text, bool multiline)
        : multiline_(multiline), text_(*this, text), promptText_(this, "promptText", ""),
          font_(this, this, "font", "-fx-font", text::Font(), css::StyleableProperty<text::Font>::Reader(css::readFont), [this] { requestLayout(); }), editable_(this, "editable", true,
                                                                                                                                                              [this] {
                                                                                                                                                                  pseudoClassStateChanged(css::PseudoClass::getPseudoClass("readonly"), !isEditable());
                                                                                                                                                              }),
          textFormatter_(this, "textFormatter", nullptr, [this] { formatterChanged(); }), length_(this, "length", static_cast<int>(text_.get().size())), caretPosition_(this, "caretPosition", 0),
          anchor_(this, "anchor", 0), selection_(this, "selection", IndexRange()), selectedText_(this, "selectedText", ""), undoable_(this, "undoable", false), redoable_(this, "redoable", false),
          textFill_(this, this, "textFill", "-fx-text-fill", paint::Color::BLACK, [this] { requestLayout(); }),
          promptTextFill_(this, this, "promptTextFill", "-fx-prompt-text-fill", paint::Color::GRAY, [this] { requestLayout(); }),
          highlightFill_(this, this, "highlightFill", "-fx-highlight-fill", paint::Color::DODGERBLUE, [this] { requestLayout(); }),
          highlightTextFill_(this, this, "highlightTextFill", "-fx-highlight-text-fill", paint::Color::WHITE, [this] { requestLayout(); }),
          displayCaret_(this, this, "displayCaret", "-fx-display-caret", true, [this] { requestLayout(); })
    {
        getStyleClass().add("text-input");
        css::setInitial(focusTraversableProperty(), true);
        css::setInitial(cursorProperty(), Cursor::TEXT);
    }

    TextInputControl::~TextInputControl()
    {
        if (usedFormatter_)
        {
            usedFormatter_->valueChanged_ = nullptr;
            usedFormatter_->control_ = nullptr;
        }
    }

    std::string TextInputControl::normalized(const std::string& text) const
    {
        std::string result;
        result.reserve(text.size());
        for (const char c : text)
            if (static_cast<unsigned char>(c) >= 0x20 ? c != 0x7F : multiline_ && (c == '\n' || c == '\t'))
                result += c;
        return result;
    }

    void TextInputControl::updateHistoryFlags()
    {
        undoable_.store(historyPosition_ > 0);
        redoable_.store(historyPosition_ < history_.size());
    }

    /// The text was replaced by the program or by a binding.
    void TextInputControl::textChanged()
    {
        length_.store(static_cast<int>(text_.get().size()));
        if (editing_)
            return;
        history_.clear();
        historyPosition_ = 0;
        updateHistoryFlags();
        storeSelection(0, 0);
        requestLayout();
    }

    void TextInputControl::storeSelection(int anchor, int caret)
    {
        const auto range = IndexRange::normalize(anchor, caret);
        anchor_.store(anchor);
        caretPosition_.store(caret);
        selection_.store(range);
        selectedText_.store(text_.get().substr(static_cast<std::size_t>(range.getStart()), static_cast<std::size_t>(range.getLength())));
        requestLayout();
    }

    void TextInputControl::apply(int start, int end, const std::string& text, int anchor, int caret)
    {
        std::string now = text_.get();
        now.replace(static_cast<std::size_t>(start), static_cast<std::size_t>(end - start), text);
        const int length = static_cast<int>(now.size());
        // Listeners of the text must not see a caret behind its end.
        if (getCaretPosition() > length || getAnchor() > length)
            storeSelection(std::min(getAnchor(), length), std::min(getCaretPosition(), length));
        editing_ = true;
        try
        {
            text_.store(std::move(now));
        }
        catch (...)
        {
            editing_ = false;
            throw;
        }
        editing_ = false;
        const auto at = [&](int position) { return detail::graphemeBoundary(text_.get(), std::clamp(position, 0, static_cast<int>(text_.get().size()))); };
        storeSelection(at(anchor), at(caret));
        requestLayout();
    }

    void TextInputControl::edit(int start, int end, std::string text, bool typed)
    {
        if (start > end) // the two kinds of errors of JavaFX: IllegalArgumentException and IndexOutOfBoundsException
            throw std::invalid_argument("TextInputControl: the range ends before it starts");
        if (start < 0 || end > getLength())
            throw std::out_of_range("TextInputControl: no such range");
        if (text_.isBound())
            return;
        text = normalized(text);
        const int after = start + static_cast<int>(text.size());
        TextFormatterBase::Change change(*this, start, end, std::move(text), after, after);
        if (const auto formatter = getTextFormatter(); formatter && formatter->getFilter())
        {
            if (formatter->getFilter()(change) == nullptr)
                return;
            change.setText(normalized(change.getText()));
        }
        Edit done{change.getRangeStart(), getText(change.getRangeStart(), change.getRangeEnd()), change.getText(), typed};
        if (done.removed.empty() && done.inserted.empty())
        {
            selectRange(change.getAnchor(), change.getCaretPosition());
            return;
        }
        history_.resize(historyPosition_);
        const auto isBlank = [](const std::string& s, std::size_t i) { return s[i] == ' ' || s[i] == '\n' || s[i] == '\t'; };
        // What is typed in one go is undone word by word.
        if (typed && !history_.empty() && done.removed.empty() && history_.back().typed && history_.back().start + static_cast<int>(history_.back().inserted.size()) == done.start &&
            !(isBlank(done.inserted, 0) && !history_.back().inserted.empty() && !isBlank(history_.back().inserted, history_.back().inserted.size() - 1)))
            history_.back().inserted += done.inserted;
        else
            history_.push_back(done);
        historyPosition_ = history_.size();
        apply(done.start, done.start + static_cast<int>(done.removed.size()), done.inserted, change.getAnchor(), change.getCaretPosition());
        updateHistoryFlags();
    }

    void TextInputControl::replaceText(int start, int end, const std::string& text) { edit(start, end, text, false); }
    void TextInputControl::typeText(const std::string& text) { edit(getSelection().getStart(), getSelection().getEnd(), text, true); }

    void TextInputControl::undo()
    {
        if (historyPosition_ == 0 || text_.isBound())
            return;
        const Edit edit = history_[--historyPosition_];
        apply(edit.start, edit.start + static_cast<int>(edit.inserted.size()), edit.removed, edit.start, edit.start + static_cast<int>(edit.removed.size()));
        updateHistoryFlags();
    }
    void TextInputControl::redo()
    {
        if (historyPosition_ == history_.size() || text_.isBound())
            return;
        const Edit edit = history_[historyPosition_++];
        const int after = edit.start + static_cast<int>(edit.inserted.size());
        apply(edit.start, edit.start + static_cast<int>(edit.removed.size()), edit.inserted, after, after);
        updateHistoryFlags();
    }

    std::string TextInputControl::getText(int start, int end) const
    {
        if (start > end)
            throw std::invalid_argument("TextInputControl: the range ends before it starts");
        if (start < 0 || end > getLength())
            throw std::out_of_range("TextInputControl: no such range");
        return text_.get().substr(static_cast<std::size_t>(start), static_cast<std::size_t>(end - start));
    }

    void TextInputControl::clear()
    {
        deselect();
        if (!text_.isBound())
            setText({});
    }

    void TextInputControl::selectRange(int anchor, int caretPosition)
    {
        const auto at = [&](int position) { return detail::graphemeBoundary(getText(), std::clamp(position, 0, getLength())); };
        anchor = at(anchor);
        caretPosition = at(caretPosition);
        if (const auto formatter = getTextFormatter(); formatter && formatter->getFilter())
        {
            TextFormatterBase::Change change(*this, caretPosition, caretPosition, {}, anchor, caretPosition); // nothing changes at the new place
            if (formatter->getFilter()(change) == nullptr)
                return;
            anchor = at(change.getAnchor());
            caretPosition = at(change.getCaretPosition());
        }
        storeSelection(anchor, caretPosition);
    }

    void TextInputControl::extendSelection(int position)
    {
        const auto s = getSelection();
        if (position < s.getStart())
            selectRange(s.getEnd(), position);
        else
            selectRange(s.getStart(), position);
    }

    void TextInputControl::forward()
    {
        const auto s = getSelection();
        positionCaret(s.getLength() > 0 ? s.getEnd() : detail::nextGrapheme(getText(), getCaretPosition()));
    }
    void TextInputControl::backward()
    {
        const auto s = getSelection();
        positionCaret(s.getLength() > 0 ? s.getStart() : detail::previousGrapheme(getText(), getCaretPosition()));
    }
    void TextInputControl::selectForward() { selectPositionCaret(detail::nextGrapheme(getText(), getCaretPosition())); }
    void TextInputControl::selectBackward() { selectPositionCaret(detail::previousGrapheme(getText(), getCaretPosition())); }

    // Where the caret goes by words, as JavaFX moves it on Linux and Windows: a word is what stands between blanks,
    // so "three.four" is one; the end of a line is a stop of its own. The end of a word is where letters or digits end.
    namespace
    {
        using cnaui::detail::decodeAt;
        bool blank(std::string_view text, int at)
        {
            const char32_t c = decodeAt(text, at).value;
            return c != '\n' && cnaui::detail::isSpace(c);
        }
        bool inWord(std::string_view text, int at)
        {
            const char32_t c = decodeAt(text, at).value;
            return c != '\n' && !cnaui::detail::isSpace(c);
        }
        int startOfNextWord(std::string_view text, int at)
        {
            const int size = static_cast<int>(text.size());
            if (at < size && text[static_cast<std::size_t>(at)] == '\n')
                ++at;
            else
                while (at < size && inWord(text, at))
                    at = cnaui::detail::nextGrapheme(text, at);
            while (at < size && blank(text, at))
                at = cnaui::detail::nextGrapheme(text, at);
            return at;
        }
        int startOfPreviousWord(std::string_view text, int at)
        {
            const auto before = [&] { return cnaui::detail::previousGrapheme(text, at); };
            while (at > 0 && blank(text, before()))
                at = before();
            if (at > 0 && text[static_cast<std::size_t>(at - 1)] == '\n')
                return at - 1;
            while (at > 0 && inWord(text, before()))
                at = before();
            return at;
        }
        int endOfTheNextWord(std::string_view text, int at)
        {
            const int size = static_cast<int>(text.size());
            const auto letter = [&](int i) { return cnaui::detail::isWordCharacter(decodeAt(text, i).value); };
            while (at < size && !letter(at))
                at = cnaui::detail::nextGrapheme(text, at);
            while (at < size && letter(at))
                at = cnaui::detail::nextGrapheme(text, at);
            return at;
        }
    }

    void TextInputControl::nextWord() { positionCaret(isMasked() ? getLength() : startOfNextWord(getText(), getCaretPosition())); }
    void TextInputControl::endOfNextWord() { positionCaret(isMasked() ? getLength() : endOfTheNextWord(getText(), getCaretPosition())); }
    void TextInputControl::previousWord() { positionCaret(isMasked() ? 0 : startOfPreviousWord(getText(), getCaretPosition())); }
    void TextInputControl::selectNextWord() { selectPositionCaret(isMasked() ? getLength() : startOfNextWord(getText(), getCaretPosition())); }
    void TextInputControl::selectEndOfNextWord() { selectPositionCaret(isMasked() ? getLength() : endOfTheNextWord(getText(), getCaretPosition())); }
    void TextInputControl::selectPreviousWord() { selectPositionCaret(isMasked() ? 0 : startOfPreviousWord(getText(), getCaretPosition())); }

    bool TextInputControl::deletePreviousChar()
    {
        if (!isEditable() || isDisabled())
            return false;
        const std::string before = getText();
        if (getSelection().getLength() > 0)
            replaceSelection({});
        else if (const int caret = getCaretPosition(); caret > 0)
            deleteText(detail::previousGrapheme(getText(), caret), caret);
        return getText() != before;
    }
    bool TextInputControl::deleteNextChar()
    {
        if (!isEditable() || isDisabled())
            return false;
        const std::string before = getText();
        if (getSelection().getLength() > 0)
            replaceSelection({});
        else if (const int caret = getCaretPosition(); caret < getLength())
            deleteText(caret, detail::nextGrapheme(getText(), caret));
        return getText() != before;
    }

    void TextInputControl::copy()
    {
        if (!getSelectedText().empty())
            input::Clipboard::getSystemClipboard().setContent(input::ClipboardContent().putString(getSelectedText()));
    }
    void TextInputControl::cut()
    {
        copy();
        if (getSelection().getLength() > 0)
            replaceSelection({});
    }
    void TextInputControl::paste()
    {
        if (const auto& clipboard = input::Clipboard::getSystemClipboard(); clipboard.hasString())
            replaceSelection(clipboard.getString());
    }

    void TextInputControl::formatterChanged()
    {
        const auto next = getTextFormatter();
        if (next == usedFormatter_)
            return;
        if (next && next->control_ != nullptr)
            throw std::logic_error("A TextFormatter can be used by one control only.");
        if (usedFormatter_)
        {
            usedFormatter_->valueChanged_ = nullptr;
            usedFormatter_->control_ = nullptr;
        }
        usedFormatter_ = next;
        if (next)
        {
            next->control_ = this;
            next->valueChanged_ = [this] { cancelEdit(); };
            cancelEdit();
        }
    }
    void TextInputControl::cancelEdit()
    {
        if (usedFormatter_ && usedFormatter_->hasValue())
            if (const auto text = usedFormatter_->valueText(); text != getText())
                replaceText(0, getLength(), text);
    }
    void TextInputControl::commitValue()
    {
        if (!usedFormatter_ || !usedFormatter_->hasValue())
            return;
        try
        {
            usedFormatter_->parse(getText());
        }
        catch (const std::exception&)
        {
            // Text without a value: the last value stays and is shown again.
        }
        cancelEdit();
    }

    // ---- The controls -------------------------------------------------------------------------

    TextField::TextField(const std::string& text)
        : TextInputControl(text, false), prefColumnCount_(this, this, "prefColumnCount", "-fx-pref-column-count", DEFAULT_PREF_COLUMN_COUNT,
                                                         [this] {
                                                             if (getPrefColumnCount() < 0) // as in JavaFX
                                                                 throw std::invalid_argument("value cannot be negative.");
                                                             requestLayout();
                                                         }),
          alignment_(this, this, "alignment", "-fx-alignment", geometry::Pos::CENTER_LEFT, [this] { requestLayout(); })
    {
        getStyleClass().add("text-field");
        setAccessibleRole(AccessibleRole::TEXT_FIELD);
    }

    PasswordField::PasswordField() { getStyleClass().add("password-field"); setAccessibleRole(AccessibleRole::PASSWORD_FIELD); }

    TextArea::TextArea(const std::string& text)
        : TextInputControl(text, true), prefColumnCount_(this, this, "prefColumnCount", "-fx-pref-column-count", DEFAULT_PREF_COLUMN_COUNT,
                                                         [this] {
                                                             if (getPrefColumnCount() < 0) // as in JavaFX
                                                                 throw std::invalid_argument("value cannot be negative.");
                                                             requestLayout();
                                                         }),
          prefRowCount_(this, this, "prefRowCount", "-fx-pref-row-count", DEFAULT_PREF_ROW_COUNT,
                        [this] {
                            if (getPrefRowCount() < 0) // as in JavaFX
                                throw std::invalid_argument("value cannot be negative.");
                            requestLayout();
                        }),
          wrapText_(this, this, "wrapText", "-fx-wrap-text", false, [this] { requestLayout(); })
    {
        getStyleClass().add("text-area");
        setAccessibleRole(AccessibleRole::TEXT_AREA);
    }
    std::vector<std::string> TextArea::getParagraphs() const
    {
        std::vector<std::string> result;
        const auto& text = getText();
        for (std::size_t start = 0;;)
        {
            const auto end = text.find('\n', start);
            result.push_back(text.substr(start, end - start));
            if (end == std::string::npos)
                return result;
            start = end + 1;
        }
    }

    std::any TextInputControl::queryAccessibleAttribute(AccessibleAttribute attribute, const std::vector<std::any>& parameters)
    {
        switch (attribute)
        {
        case AccessibleAttribute::TEXT: return cnaui::detail::accessibleText(!getAccessibleText().empty() ? getAccessibleText() : !getText().empty() ? getText() : getPromptText());
        case AccessibleAttribute::EDITABLE: return isEditable();
        case AccessibleAttribute::CARET_OFFSET: return getCaretPosition();
        case AccessibleAttribute::SELECTION_START: return getSelection().getStart();
        case AccessibleAttribute::SELECTION_END: return getSelection().getEnd();
        case AccessibleAttribute::FONT: return getFont();
        default: return Control::queryAccessibleAttribute(attribute, parameters);
        }
    }
    void TextInputControl::executeAccessibleAction(AccessibleAction action, const std::vector<std::any>& parameters)
    {
        if (action == AccessibleAction::SET_TEXT)
        {
            if (const auto text = cnaui::detail::accessibleString(parameters))
                setText(*text);
        }
        else if (action == AccessibleAction::SET_TEXT_SELECTION)
        {
            const auto start = cnaui::detail::accessibleNumber(parameters, 0), end = cnaui::detail::accessibleNumber(parameters, 1);
            if (start && end)
                selectRange(static_cast<int>(*start), static_cast<int>(*end));
        }
        else
            Control::executeAccessibleAction(action, parameters);
    }
    std::any PasswordField::queryAccessibleAttribute(AccessibleAttribute attribute, const std::vector<std::any>& parameters)
    {
        return attribute == AccessibleAttribute::TEXT ? std::any() : TextField::queryAccessibleAttribute(attribute, parameters);
    }
}
