// SPDX-License-Identifier: MIT
#pragma once

#include <optional>
#include <vector>

#include "CNAUI/scene/control/Control.hpp"
#include "CNAUI/scene/control/IndexRange.hpp"
#include "CNAUI/scene/control/TextFormatter.hpp"
#include "CNAUI/scene/text/Font.hpp"

namespace cnaui::scene::control
{
    /// Base class of controls in which the user edits text. Positions are byte offsets into the
    /// UTF-8 text and always lie between whole characters.
    class TextInputControl : public Control
    {
    public:
        ~TextInputControl() override;
        CNAUI_PROPERTY(std::string, Text, text)
        CNAUI_PROPERTY(std::string, PromptText, promptText)
        CNAUI_PROPERTY(text::Font, Font, font)
        CNAUI_BOOL_PROPERTY(Editable, editable)
        CNAUI_PROPERTY(std::shared_ptr<TextFormatterBase>, TextFormatter, textFormatter)
        CNAUI_READ_ONLY_PROPERTY(int, Length, length)
        CNAUI_READ_ONLY_PROPERTY(int, CaretPosition, caretPosition)
        /// The end of the selection that stays when the caret moves.
        CNAUI_READ_ONLY_PROPERTY(int, Anchor, anchor)
        CNAUI_READ_ONLY_PROPERTY(IndexRange, Selection, selection)
        CNAUI_READ_ONLY_PROPERTY(std::string, SelectedText, selectedText)
        CNAUI_READ_ONLY_BOOL_PROPERTY(Undoable, undoable)
        CNAUI_READ_ONLY_BOOL_PROPERTY(Redoable, redoable)

        /// @name Changing the text; positions outside of it throw std::out_of_range
        /// @{
        [[nodiscard]] std::string getText(int start, int end) const;
        void appendText(const std::string& text) { insertText(getLength(), text); }
        void insertText(int index, const std::string& text) { replaceText(index, index, text); }
        void deleteText(const IndexRange& range) { deleteText(range.getStart(), range.getEnd()); }
        void deleteText(int start, int end) { replaceText(start, end, {}); }
        void replaceText(const IndexRange& range, const std::string& text) { replaceText(range.getStart(), range.getEnd(), text); }
        void replaceText(int start, int end, const std::string& text);
        void replaceSelection(const std::string& replacement) { replaceText(getSelection(), replacement); }
        void clear();
        /// Without a selection these delete one character. They tell whether anything happened.
        bool deletePreviousChar();
        bool deleteNextChar();
        void undo();
        void redo();
        virtual void cut();
        virtual void copy();
        void paste();
        /// @}

        /// @name Moving the caret
        /// @{
        void positionCaret(int position) { selectRange(position, position); }
        void selectPositionCaret(int position) { selectRange(getAnchor(), position); }
        void selectRange(int anchor, int caretPosition);
        /// Moves the nearer end of the selection to @p position.
        void extendSelection(int position);
        void home() { positionCaret(0); }
        void end() { positionCaret(getLength()); }
        void selectHome() { selectPositionCaret(0); }
        void selectEnd() { selectPositionCaret(getLength()); }
        /// The caret ends up at the end, as after a drag from the first to the last character.
        void selectAll() { selectRange(0, getLength()); }
        void deselect() { positionCaret(getCaretPosition()); }
        void forward();
        void backward();
        void selectForward();
        void selectBackward();
        virtual void nextWord();
        virtual void endOfNextWord();
        virtual void previousWord();
        virtual void selectNextWord();
        virtual void selectEndOfNextWord();
        virtual void selectPreviousWord();
        /// @}

        /// Makes the text the value of the formatter, or the value the text again.
        void commitValue();
        void cancelEdit();

        [[nodiscard]] std::optional<Bounds> textInputArea() const override;
        [[nodiscard]] std::string_view getTypeSelector() const override { return "TextInputControl"; }

        /// TEXT is the accessible text, else the text, else the prompt; adds EDITABLE, CARET_OFFSET, SELECTION_START,
        /// SELECTION_END and FONT; SET_TEXT with a text and SET_TEXT_SELECTION with two places.
        [[nodiscard]] std::any queryAccessibleAttribute(AccessibleAttribute attribute, const std::vector<std::any>& parameters = {}) override;
        void executeAccessibleAction(AccessibleAction action, const std::vector<std::any>& parameters = {}) override;

    protected:
        TextInputControl(const std::string& text, bool multiline);
        /// Words of a password must not be told by the movement of the caret.
        [[nodiscard]] virtual bool isMasked() const { return false; }

    private:
        friend class TextInputSkin;
        friend class TextView;
        struct Edit
        {
            int start;
            std::string removed, inserted;
            bool typed;
        };
        class TextProperty final : public css::OwnedProperty<std::string>
        {
        public:
            TextProperty(TextInputControl& owner, const std::string& text);
            /// What the program sets passes the filter of the formatter, as what is typed does.
            void setValue(std::string value) override;
            void put(std::string value) { OwnedProperty::setValue(std::move(value)); }
            void store(std::string value) { storeValue(std::move(value)); }

        private:
            TextInputControl& owner_;
        };
        [[nodiscard]] std::string normalized(const std::string& text) const;
        void edit(int start, int end, std::string text, bool typed);
        void setTextValue(std::string value);
        void apply(int start, int end, const std::string& text, int anchor, int caret);
        void storeSelection(int anchor, int caret);
        void textChanged();
        void formatterChanged();
        void updateHistoryFlags();
        void typeText(const std::string& text);

        bool multiline_, editing_ = false, committing_ = false; ///< committing_: while a text that was set becomes the value
        TextProperty text_;
        css::OwnedProperty<std::string> promptText_;
        css::StyleableProperty<text::Font> font_;
        css::OwnedProperty<bool> editable_;
        css::OwnedProperty<std::shared_ptr<TextFormatterBase>> textFormatter_;
        std::shared_ptr<TextFormatterBase> usedFormatter_;
        css::StoredProperty<int> length_, caretPosition_, anchor_;
        css::StoredProperty<IndexRange> selection_;
        css::StoredProperty<std::string> selectedText_;
        css::StoredProperty<bool> undoable_, redoable_;
        std::vector<Edit> history_;
        std::size_t historyPosition_ = 0;
        // Colors that JavaFX's skins read from style sheets as well.
        css::StyleableProperty<paint::Paint> textFill_, promptTextFill_, highlightFill_, highlightTextFill_;
        css::StyleableProperty<bool> displayCaret_;
    };
}
