// SPDX-License-Identifier: MIT
#include <algorithm>
#include <cmath>

#include "CNAUI/detail/Orientation.hpp"
#include "CNAUI/detail/UiThread.hpp"
#include "CNAUI/detail/text/TextLayout.hpp"
#include "CNAUI/detail/text/Unicode.hpp"
#include "CNAUI/scene/Scene.hpp"
#include "CNAUI/scene/control/ContextMenu.hpp"
#include "CNAUI/scene/input/Clipboard.hpp"
#include "CNAUI/scene/control/PasswordField.hpp"
#include "CNAUI/scene/control/SeparatorMenuItem.hpp"
#include "CNAUI/scene/control/ScrollBar.hpp"
#include "CNAUI/scene/control/ScrollPane.hpp"
#include "CNAUI/scene/control/Skin.hpp"
#include "CNAUI/scene/control/TextArea.hpp"
#include "CNAUI/scene/layout/Pane.hpp"
#include "CNAUI/scene/control/skin/TextFieldSkin.hpp"
#include "CNAUI/scene/control/skin/TextAreaSkin.hpp"

namespace cnaui::scene::control
{
    using detail::TextLayout;
    using geometry::Bounds;
    using geometry::HPos;
    using geometry::Point2D;
    using input::KeyCode;
    using input::KeyEvent;
    using input::MouseButton;
    using input::MouseEvent;

    struct Selected
    {
        int start = 0, length = 0;
        friend bool operator==(const Selected&, const Selected&) = default;
    };

    /// Shows the text of a control with selection, caret and the text being composed.
    ///
    /// What is shown differs from the control's text for passwords and during a composition;
    /// toShown() and fromShown() translate positions.
    class TextView final : public layout::Region
    {
    public:
        explicit TextView(TextInputControl& control) : control_(control)
        {
            getStyleClass().add("content");
            setMouseTransparent(true);
        }
        /// Text is not mirrored, only its alignment is.
        [[nodiscard]] bool usesMirroring() const override { return false; }
        /// A box of this node as the parent sees it, relative to the start of this node.
        [[nodiscard]] Bounds fromStart(const Bounds& b) const
        {
            const auto outer = localToParent(b);
            return {outer.getMinX() - getLayoutX(), outer.getMinY() - getLayoutY(), outer.getWidth(), outer.getHeight()};
        }
        std::string composed;
        int composedCaret = 0;
        Selected composedSelection; ///< the part that the input method is working on
        bool caretVisible = false;

        [[nodiscard]] bool wraps() const
        {
            const auto* area = dynamic_cast<const TextArea*>(&control_);
            return area != nullptr && area->isWrapText();
        }
        [[nodiscard]] std::optional<geometry::Orientation> getContentBias() const override { return wraps() ? std::optional(geometry::Orientation::HORIZONTAL) : std::nullopt; }

        [[nodiscard]] const TextLayout& arranged() const { return arranged(wraps() ? std::max(1.0, innerWidth() - CARET) : 0); }
        [[nodiscard]] const TextLayout& arranged(double width) const
        {
            std::string text = shownText();
            if (!layout_ || layout_->text() != text || layoutFont_ != control_.getFont() || layoutWidth_ != width || layoutMirrored_ != detail::isRightToLeft(*this))
            {
                TextLayout::Options options;
                options.wrappingWidth = width;
                layoutMirrored_ = detail::isRightToLeft(*this);
                options.alignment = layoutMirrored_ ? text::TextAlignment::RIGHT : text::TextAlignment::LEFT;
                layoutFont_ = control_.getFont();
                layoutWidth_ = width;
                layout_.emplace(text, layoutFont_, options);
            }
            return *layout_;
        }

        [[nodiscard]] int toShown(int position) const
        {
            int result = position;
            if (control_.isMasked())
            {
                int count = 0;
                for (int at = 0; at < position; at = detail::nextGrapheme(control_.getText(), at))
                    ++count;
                result = count * DOT_LENGTH;
            }
            return !composed.empty() && position > control_.getCaretPosition() ? result + static_cast<int>(composed.size()) : result;
        }
        [[nodiscard]] int fromShown(int position) const
        {
            if (!composed.empty())
            {
                const int start = toShown(control_.getCaretPosition());
                if (position > start)
                    position = std::max(start, position - static_cast<int>(composed.size()));
            }
            if (!control_.isMasked())
                return position;
            int at = 0;
            for (int count = position / DOT_LENGTH; count > 0; --count)
                at = detail::nextGrapheme(control_.getText(), at);
            return at;
        }
        [[nodiscard]] int shownCaret() const { return toShown(control_.getCaretPosition()) + (composed.empty() ? 0 : composedCaret); }

        /// Position in the text at a point of this node.
        [[nodiscard]] int positionAt(Point2D p) const
        {
            const auto at = textOrigin();
            return fromShown(arranged().hitTest(p.getX() - at.getX(), p.getY() - at.getY()).insertion);
        }
        [[nodiscard]] text::HitInfo hitAt(Point2D p) const
        {
            const auto at = textOrigin();
            const auto hit = arranged().hitTest(p.getX() - at.getX(), p.getY() - at.getY());
            return {fromShown(hit.index), fromShown(hit.insertion)};
        }
        /// Box of the character at a position of the text.
        [[nodiscard]] Bounds characterBox(int index) const
        {
            const auto at = textOrigin();
            const int start = toShown(index), end = index < control_.getLength() ? toShown(detail::nextGrapheme(control_.getText(), index)) : start;
            const auto boxes = arranged().range(start, end);
            const auto box = boxes.empty() ? arranged().caret(start) : boxes.front();
            return {at.getX() + box.getMinX(), at.getY() + box.getMinY(), box.getWidth(), box.getHeight()};
        }
        /// Box of the caret in this node.
        [[nodiscard]] Bounds caretBox() const
        {
            const auto box = arranged().caret(shownCaret());
            const auto at = textOrigin();
            return {at.getX() + box.getMinX(), at.getY() + box.getMinY(), CARET, box.getHeight()};
        }
        [[nodiscard]] Point2D textOrigin() const { return originOf(arranged()); }
        [[nodiscard]] Point2D originOf(const TextLayout& shown) const
        {
            const auto* field = dynamic_cast<const TextField*>(&control_);
            double x = 0;
            const bool mirrored = detail::isRightToLeft(*this);
            if (field != nullptr || (mirrored && !wraps()))
            {
                const double free = innerWidth() - CARET - shown.width();
                auto pos = field != nullptr ? field->getAlignment().getHpos() : HPos::LEFT;
                if (mirrored && pos != HPos::CENTER)
                    pos = pos == HPos::LEFT ? HPos::RIGHT : HPos::LEFT;
                x = free <= 0 || pos == HPos::LEFT ? 0 : pos == HPos::RIGHT ? free : std::floor(free / 2);
            }
            return {snappedLeftInset() + x, snappedTopInset()};
        }
        using Region::requestRepaint;
        static constexpr double CARET = 1;

    protected:
        [[nodiscard]] double computePrefWidth(double) const override { return snappedLeftInset() + std::ceil(arranged(0).width()) + CARET + snappedRightInset(); }
        [[nodiscard]] double computePrefHeight(double width) const override
        {
            const double inner = width - snappedLeftInset() - snappedRightInset() - CARET;
            return snappedTopInset() + arranged(wraps() && width > 0 ? std::max(1.0, inner) : 0).height() + snappedBottomInset();
        }
        [[nodiscard]] double computeMinWidth(double) const override { return CARET; }
        [[nodiscard]] double computeMinHeight(double width) const override { return computePrefHeight(width); }

        void paint(detail::Painter& painter) const override
        {
            Region::paint(painter);
            const auto& text = arranged();
            const auto origin = textOrigin();
            const double x = origin.getX(), y = origin.getY();
            if (text.text().empty() && !control_.getPromptText().empty())
            {
                const auto& prompt = control_.promptTextFill_.get();
                if (const auto* color = prompt.asColor(); color == nullptr || color->getOpacity() > 0)
                {
                    TextLayout::Options options;
                    options.wrappingWidth = layoutWidth_;
                    options.alignment = layoutMirrored_ ? text::TextAlignment::RIGHT : text::TextAlignment::LEFT;
                    const TextLayout hint(control_.getPromptText(), control_.getFont(), options);
                    hint.paint(painter, originOf(hint).getX(), y, prompt);
                }
            }
            const auto selection = control_.getSelection();
            const bool selected = selection.getLength() > 0 && composed.empty() && !control_.isDisabled();
            std::vector<Bounds> boxes;
            if (selected)
                for (const auto& box : text.range(toShown(selection.getStart()), toShown(selection.getEnd())))
                    boxes.emplace_back(x + box.getMinX(), y + box.getMinY(), box.getWidth(), box.getHeight());
            text.paint(painter, x, y, control_.textFill_.get());
            for (const auto& box : boxes)
            {
                painter.fillRect(box, control_.highlightFill_.get());
                detail::Painter::Scope scope(painter);
                painter.clip(box);
                text.paint(painter, x, y, control_.highlightTextFill_.get());
            }
            if (!composed.empty())
            {
                const int start = toShown(control_.getCaretPosition());
                for (const auto& box : text.range(start, start + static_cast<int>(composed.size())))
                    painter.fillRect(Bounds(x + box.getMinX(), y + box.getMaxY() - 1, box.getWidth(), 1), control_.textFill_.get());
                if (composedSelection.length > 0) // a thicker line, as input methods do it
                    for (const auto& box : text.range(start + composedSelection.start, start + composedSelection.start + composedSelection.length))
                        painter.fillRect(Bounds(x + box.getMinX(), y + box.getMaxY() - 2, box.getWidth(), 2), control_.textFill_.get());
            }
            if (caretVisible)
                painter.fillRect(caretBox(), control_.textFill_.get());
        }

    private:
        static constexpr const char* DOT = "\u25CF";
        static constexpr int DOT_LENGTH = 3;
        [[nodiscard]] std::string shownText() const
        {
            std::string text = control_.getText();
            int caret = control_.getCaretPosition();
            if (control_.isMasked())
            {
                std::string dots;
                int caretDots = 0;
                for (int at = 0; at < static_cast<int>(text.size()); at = detail::nextGrapheme(text, at))
                {
                    dots += DOT;
                    caretDots += at < caret ? DOT_LENGTH : 0;
                }
                text = std::move(dots);
                caret = caretDots;
            }
            return composed.empty() ? text : text.insert(static_cast<std::size_t>(caret), composed);
        }
        TextInputControl& control_;
        mutable std::optional<TextLayout> layout_;
        mutable text::Font layoutFont_;
        mutable double layoutWidth_ = 0;
        mutable bool layoutMirrored_ = false;
    };

    /// What fields and areas have in common: keys, mouse, caret.
    class TextInputSkin : public SkinBase<TextInputControl>
    {
    public:
        // For the public skins, in coordinates of the control.
        [[nodiscard]] text::HitInfo hitAt(double x, double y) const { return view_->hitAt(view_->sceneToLocal(getSkinnable().localToScene(Point2D(x, y)))); }
        [[nodiscard]] Bounds inControl(const Bounds& box) const { return getSkinnable().sceneToLocal(view_->localToScene(box)); }
        [[nodiscard]] Bounds characterBounds(int index) const { return inControl(view_->characterBox(std::clamp(index, 0, getSkinnable().getLength()))); }
        [[nodiscard]] Bounds caretBounds() const { return inControl(view_->caretBox()); }
        void positionCaret(const text::HitInfo& hit, bool select) { select ? getSkinnable().selectPositionCaret(hit.getInsertionIndex()) : getSkinnable().positionCaret(hit.getInsertionIndex()); }

        explicit TextInputSkin(TextInputControl& control) : SkinBase(control), view_(std::make_shared<TextView>(control))
        {
            auto& c = control;
            consumeMouseEvents(true);
            for (auto* property : {&c.textProperty(), &c.promptTextProperty()})
                registerChangeListener(*property, [this] { changed(); });
            registerChangeListener(c.fontProperty(), [this] { changed(); });
            registerChangeListener(c.caretPositionProperty(), [this] {
                if (!moving_)
                    column_.reset();
                changed();
            });
            registerChangeListener(c.anchorProperty(), [this] { changed(); });
            registerChangeListener(c.focusedProperty(), [this, &c] {
                if (!c.isFocused())
                {
                    compose({}, 0);
                    c.commitValue();
                }
                changed();
            });
            keep(c.addEventHandler(MouseEvent::MOUSE_PRESSED, [this, &c](MouseEvent& event) {
                if (!c.isFocused())
                    c.requestFocus();
                if (event.getButton() == MouseButton::SECONDARY && c.getSelection().getLength() > 0)
                    return;
                const int at = positionAt(event);
                if (event.getButton() == MouseButton::PRIMARY && event.getClickCount() == 2 && !c.isMasked())
                    selectWord(at);
                else if (event.getButton() == MouseButton::PRIMARY && event.getClickCount() >= 2)
                    selectLine(at);
                else if (event.isShiftDown())
                    c.extendSelection(at);
                else
                    c.positionCaret(at);
            }));
            keep(c.addEventHandler(MouseEvent::MOUSE_DRAGGED, [this, &c](MouseEvent& event) {
                if (event.isPrimaryButtonDown() && !event.isStillSincePress())
                    c.selectPositionCaret(positionAt(event));
            }));
            keep(c.addEventHandler(input::ContextMenuEvent::CONTEXT_MENU_REQUESTED, [this, &c](input::ContextMenuEvent& event) {
                if (c.getContextMenu()) // set by the application
                    return;
                showMenu(event);
                event.consume();
            }));
            keep(c.addEventHandler(KeyEvent::KEY_PRESSED, [this](KeyEvent& event) {
                if (keyPressed(event))
                    event.consume();
            }));
            keep(c.addEventHandler(KeyEvent::KEY_TYPED, [this, &c](KeyEvent& event) {
                if ((event.isControlDown() && !event.isAltDown()) || event.isMetaDown())
                    return;
                compose({}, 0);
                if (c.isEditable() && !event.getCharacter().empty())
                {
                    c.typeText(event.getCharacter());
                    event.consume();
                }
            }));
            keep(c.addEventHandler(input::InputMethodEvent::INPUT_METHOD_TEXT_CHANGED, [this, &c](input::InputMethodEvent& event) {
                if (!c.isEditable())
                    return;
                if (!event.getComposed().empty() && c.getSelection().getLength() > 0)
                    c.replaceSelection({});
                std::string composed;
                Selected selected;
                for (const auto& run : event.getComposed())
                {
                    if (run.getHighlight() == input::InputMethodHighlight::SELECTED_RAW || run.getHighlight() == input::InputMethodHighlight::SELECTED_CONVERTED)
                        selected = {static_cast<int>(composed.size()), static_cast<int>(run.getText().size())};
                    composed += run.getText();
                }
                compose(composed, event.getCaretPosition(), selected);
                event.consume();
            }));
        }

        /// The caret in the coordinates of the control.
        [[nodiscard]] Bounds caretArea() const { return control().sceneToLocal(view_->localToScene(view_->caretBox())); }

    protected:
        [[nodiscard]] TextInputControl& input() const { return getSkinnable(); }
        virtual void showCaret() = 0;
        virtual bool keyPressedHere(KeyEvent& event) = 0;
        [[nodiscard]] double columnWidth() const { return TextLayout::measure("W", input().getFont()); }
        [[nodiscard]] double lineHeight() const { return TextLayout::lineHeight(input().getFont()); }
        void move(int position, bool select) { select ? input().selectPositionCaret(position) : input().positionCaret(position); }

        /// Moves by lines and stays in the column where the movement began.
        void moveVertically(double by, bool select)
        {
            const auto box = view_->caretBox();
            const double x = column_.value_or(box.getMinX());
            const auto& lines = view_->arranged().lines();
            const double top = view_->textOrigin().getY();
            const double y = box.getCenterY() + by;
            const int at = y < top ? 0 : y >= top + lines.back().y + lines.back().height ? input().getLength() : view_->positionAt({x, y});
            moving_ = true;
            move(at, select);
            moving_ = false;
            column_ = x;
        }
        [[nodiscard]] const TextLayout::Line& caretLine() const
        {
            const auto& text = view_->arranged();
            return text.lines()[static_cast<std::size_t>(text.lineOf(view_->shownCaret()))];
        }

        std::shared_ptr<TextView> view_;

    private:
        void showMenu(const input::ContextMenuEvent& event)
        {
            auto& c = getSkinnable();
            c.requestFocus();
            menu_ = std::make_shared<ContextMenu>();
            const auto add = [&](const char* text, bool enabled, void (*action)(TextInputControl&)) {
                auto item = std::make_shared<MenuItem>(text);
                item->setDisable(!enabled);
                item->setOnAction([&c, action] { action(c); });
                menu_->getItems().add(item);
            };
            const bool selected = c.getSelection().getLength() > 0, editable = c.isEditable(), secret = dynamic_cast<PasswordField*>(&c) != nullptr;
            if (editable)
            {
                add("Undo", c.isUndoable(), [](TextInputControl& t) { t.undo(); });
                add("Redo", c.isRedoable(), [](TextInputControl& t) { t.redo(); });
                add("Cut", selected && !secret, [](TextInputControl& t) { t.cut(); });
            }
            add("Copy", selected && !secret, [](TextInputControl& t) { t.copy(); });
            if (editable)
            {
                add("Paste", input::Clipboard::getSystemClipboard().hasString(), [](TextInputControl& t) { t.paste(); });
                add("Delete", selected, [](TextInputControl& t) { t.deleteText(t.getSelection()); });
            }
            menu_->getItems().add(std::make_shared<SeparatorMenuItem>());
            add("Select All", c.getLength() > 0, [](TextInputControl& t) { t.selectAll(); });
            menu_->show(c, event.getScreenX(), event.getScreenY());
        }
        std::shared_ptr<ContextMenu> menu_;
        [[nodiscard]] int positionAt(const MouseEvent& event) const { return view_->positionAt(view_->sceneToLocal(Point2D(event.getSceneX(), event.getSceneY()), true)); }
        void selectWord(int at)
        {
            auto& c = input();
            const auto& text = c.getText();
            const auto kind = [&](int i) { return detail::isWordCharacter(detail::decodeAt(text, i).value); };
            if (at >= c.getLength())
                at = detail::previousGrapheme(text, c.getLength());
            if (c.getLength() == 0)
                return;
            const bool word = kind(at);
            int start = at, end = at;
            while (start > 0 && text[static_cast<std::size_t>(start - 1)] != '\n' && kind(detail::previousGrapheme(text, start)) == word)
                start = detail::previousGrapheme(text, start);
            while (end < c.getLength() && text[static_cast<std::size_t>(end)] != '\n' && kind(end) == word)
                end = detail::nextGrapheme(text, end);
            c.selectRange(start, end);
        }
        void selectLine(int at)
        {
            const auto& text = input().getText();
            const auto start = at == 0 ? std::string::npos : text.rfind('\n', static_cast<std::size_t>(at - 1));
            const auto end = text.find('\n', static_cast<std::size_t>(at));
            input().selectRange(start == std::string::npos ? 0 : static_cast<int>(start) + 1, end == std::string::npos ? input().getLength() : static_cast<int>(end));
        }
        void compose(const std::string& text, int caret, Selected selected = {})
        {
            if (view_->composed == text && view_->composedCaret == caret && view_->composedSelection == selected)
                return;
            view_->composed = text;
            view_->composedSelection = selected;
            view_->composedCaret = std::clamp(caret, 0, static_cast<int>(text.size()));
            changed();
        }
        void changed()
        {
            view_->requestLayout();
            view_->requestRepaint();
            control().requestLayout();
            blink(true);
        }
        void blink(bool visible)
        {
            const auto& c = input();
            const bool active = c.isFocused() && !c.isDisabled() && c.displayCaret_.get();
            view_->caretVisible = active && visible && (c.getSelection().getLength() == 0 || !view_->composed.empty());
            view_->requestRepaint();
            blinking_ = active ? util::ScopedSubscription(detail::UiThread::instance().schedule(std::chrono::milliseconds(500), [this, visible] { blink(!visible); })) : util::ScopedSubscription();
        }

        bool keyPressed(KeyEvent& event)
        {
            auto& c = input();
            const KeyCode code = event.getCode();
            const bool shift = event.isShiftDown(), shortcut = event.isShortcutDown(), editable = c.isEditable();
            if (event.isAltDown())
                return false;
            if (shortcut)
                switch (code)
                {
                case KeyCode::A: c.selectAll(); return true;
                case KeyCode::C:
                case KeyCode::INSERT: c.copy(); return true;
                case KeyCode::X:
                    if (editable)
                        c.cut();
                    return true;
                case KeyCode::V:
                    if (editable)
                        c.paste();
                    return true;
                case KeyCode::Z:
                    if (editable)
                        shift ? c.redo() : c.undo();
                    return true;
                case KeyCode::Y:
#if defined(_WIN32)
                    if (editable)
                        c.redo();
                    return true;
#else
                    return false; // as in JavaFX: redo is Ctrl+Y on Windows only, elsewhere Shift with the key of undo
#endif
                case KeyCode::LEFT: shift ? c.selectPreviousWord() : c.previousWord(); return true;
                case KeyCode::RIGHT: shift ? c.selectEndOfNextWord() : c.endOfNextWord(); return true;
                case KeyCode::HOME: move(0, shift); return true;
                case KeyCode::END: move(c.getLength(), shift); return true;
                case KeyCode::BACK_SPACE:
                case KeyCode::DELETE:
                    if (editable && c.getSelection().getLength() == 0)
                    {
                        const int from = c.getCaretPosition();
                        const bool back = code == KeyCode::BACK_SPACE;
                        back ? c.previousWord() : c.endOfNextWord(); // the caret tells how far a word reaches
                        const int to = c.getCaretPosition();
                        c.deleteText(std::min(from, to), std::max(from, to));
                    }
                    else if (editable)
                        c.replaceSelection({});
                    return true;
                default: return keyPressedHere(event);
                }
            switch (code)
            {
            case KeyCode::LEFT: shift ? c.selectBackward() : c.backward(); return true;
            case KeyCode::RIGHT: shift ? c.selectForward() : c.forward(); return true;
            case KeyCode::BACK_SPACE: (void)c.deletePreviousChar(); return true;
            case KeyCode::DELETE:
                if (shift && editable)
                    c.cut();
                else
                    (void)c.deleteNextChar();
                return true;
            case KeyCode::INSERT:
                if (shift && editable)
                    c.paste();
                return shift;
            // The characters come as KEY_TYPED. Shortcuts of the scene must not take them.
            case KeyCode::SPACE: return true;
            default: return keyPressedHere(event);
            }
        }

        std::optional<double> column_;
        bool moving_ = false;
        util::ScopedSubscription blinking_;
    };

    std::optional<Bounds> TextInputControl::textInputArea() const
    {
        const auto* skin = detail::skinAs<TextInputSkin>(getSkin());
        return skin && isEditable() ? std::optional(skin->caretArea()) : std::nullopt;
    }

    namespace
    {
        class TextFieldSkin final : public TextInputSkin
        {
        public:
            explicit TextFieldSkin(TextField& field) : TextInputSkin(field), frame_(std::make_shared<Frame>()), clip_(std::make_shared<layout::Region>())
            {
                frame_->getChildren().add(view_);
                frame_->setClip(clip_);
                frame_->setMouseTransparent(true);
                getChildren().setAll(frame_);
                registerChangeListener(field.focusedProperty(), [&field] {
                    if (field.isFocused())
                        field.selectRange(field.getLength(), 0); // a click moves the caret afterwards
                    else
                        field.deselect();
                });
            }
            [[nodiscard]] double computePrefWidth(double, double, double right, double, double left) const override
            {
                return left + field().getPrefColumnCount() * columnWidth() + right; // not rounded, as in JavaFX: 170.25 for 12 columns
            }
            [[nodiscard]] double computePrefHeight(double, double top, double, double bottom, double) const override { return top + TextLayout::controlLine(input().getFont()).height + bottom; } // whole pixels, as in JavaFX
            [[nodiscard]] double computeMinWidth(double, double, double right, double, double left) const override { return left + right; } // as in JavaFX: 16
            [[nodiscard]] double computeMinHeight(double, double top, double, double bottom, double) const override { return top + TextLayout::controlLine(input().getFont()).height + bottom; }
            [[nodiscard]] double computeMaxHeight(double, double, double, double, double) const override { return control().prefHeight(-1); }
            [[nodiscard]] double computeBaselineOffset(double top, double, double, double) const override { return top + TextLayout::controlLine(input().getFont()).baseline; }
            void layoutChildren(double x, double y, double w, double h) override
            {
                // A line in whole pixels with its baseline at a whole pixel, as the text of a label has it: see
                // TextLayout::controlLine().
                const double line = lineHeight();
                const auto whole = TextLayout::controlLine(input().getFont());
                const auto pos = field().getAlignment().getVpos();
                const double free = h - whole.height;
                const double above = whole.baseline - TextLayout("x", input().getFont()).baseline();
                frame_->resizeRelocate(x, y + std::round(pos == geometry::VPos::TOP ? 0 : pos == geometry::VPos::BOTTOM ? free : free / 2) + above, w, line);
                clip_->resize(w, line);
                view_->resize(std::max(w, view_->prefWidth(-1)), line);
                showCaret();
            }

        protected:
            void showCaret() override
            {
                const double width = frame_->getWidth(), whole = view_->getWidth();
                const auto caret = view_->fromStart(view_->caretBox());
                double offset = view_->getLayoutX();
                if (caret.getMaxX() + offset > width)
                    offset = width - caret.getMaxX();
                if (caret.getMinX() + offset < 0)
                    offset = -caret.getMinX();
                view_->relocate(std::clamp(std::round(offset), std::min(0.0, width - whole), 0.0), 0);
            }
            bool keyPressedHere(KeyEvent& event) override
            {
                auto& f = field();
                switch (event.getCode())
                {
                case KeyCode::HOME:
                case KeyCode::UP: move(0, event.isShiftDown()); return true;
                case KeyCode::END:
                case KeyCode::DOWN: move(f.getLength(), event.isShiftDown()); return true;
                case KeyCode::ENTER:
                {
                    const auto keep = f.shared_from_this();
                    f.commitValue();
                    event::ActionEvent action;
                    const bool handled = static_cast<bool>(f.getOnAction());
                    f.fireEvent(action);
                    return handled || action.isConsumed(); // otherwise it is for the default button
                }
                case KeyCode::ESCAPE:
                    if (f.getTextFormatter())
                        f.cancelEdit();
                    return false;
                default: return false;
                }
            }

        private:
            struct Frame final : layout::Pane
            {
                void layoutChildren() override {}
            };
            [[nodiscard]] TextField& field() const { return static_cast<TextField&>(control()); }
            std::shared_ptr<Frame> frame_;
            std::shared_ptr<layout::Region> clip_;
        };

        class TextAreaSkin final : public TextInputSkin
        {
        public:
            explicit TextAreaSkin(TextArea& area) : TextInputSkin(area), scroll_(std::make_shared<ScrollPane>(view_))
            {
                scroll_->setFocusTraversable(false);
                scroll_->getProperties()["cnaui.part-of-a-control"] = true; // presses and drags are for the text area
                scroll_->setFitToHeight(true);
                scroll_->fitToWidthProperty().bind(area.wrapTextProperty());
                getChildren().setAll(scroll_);
                registerChangeListener(area.caretPositionProperty(), [this] { reveal_ = true; });
                registerChangeListener(area.wrapTextProperty(), [this] { view_->requestLayout(); });
                asked_ = area.getScrollTop() != 0 || area.getScrollLeft() != 0;
                registerChangeListener(area.scrollTopProperty(), [this] { scrolledByApplication(); });
                registerChangeListener(area.scrollLeftProperty(), [this] { scrolledByApplication(); });
                registerChangeListener(scroll_->vvalueProperty(), [this] { scrolledByUser(); });
                registerChangeListener(scroll_->hvalueProperty(), [this] { scrolledByUser(); });
            }
            /// The room that a scroll bar takes: the preferred size has it for both, as measured in JavaFX, so that the
            /// columns and rows that were asked for are seen even when the bars appear.
            [[nodiscard]] double barBreadth(bool vertical) const
            {
                for (const auto& node : scroll_->lookupAll(".scroll-bar"))
                    if (const auto* bar = dynamic_cast<const ScrollBar*>(node.get()); bar != nullptr && (bar->getOrientation() == geometry::Orientation::VERTICAL) == vertical)
                        return vertical ? bar->prefWidth(-1) : bar->prefHeight(-1);
                return 0;
            }
            [[nodiscard]] double computePrefWidth(double, double, double right, double, double left) const override
            {
                return left + area().getPrefColumnCount() * columnWidth() + around(true) + right;
            }
            [[nodiscard]] double computePrefHeight(double, double top, double, double bottom, double) const override
            {
                return top + area().getPrefRowCount() * lineHeight() + around(false) + bottom;
            }
            // As measured in JavaFX 21: the columns and rows as they are, not rounded, with the insets of the text in whole
            // pixels and the breadth of a scroll bar beside them, in both directions; at least one column and one row.
            [[nodiscard]] double computeMinWidth(double, double, double right, double, double left) const override { return left + columnWidth() + around(true) + right; }
            [[nodiscard]] double computeMinHeight(double, double top, double, double bottom, double) const override { return top + lineHeight() + around(false) + bottom; }
            /// What is around the text besides the insets of the area: the insets of the text and a scroll bar.
            [[nodiscard]] double around(bool across) const
            {
                const auto inner = view_->getInsets();
                const auto& area = control();
                return (across ? area.snapSpace(inner.getLeft()) + area.snapSpace(inner.getRight()) : area.snapSpace(inner.getTop()) + area.snapSpace(inner.getBottom())) + barBreadth(across);
            }
            void layoutChildren(double x, double y, double w, double h) override
            {
                scroll_->resizeRelocate(x, y, w, h);
                scroll_->layout();
                if (std::exchange(asked_, false))
                    scrolledByApplication(); // before there was a size
                else if (std::exchange(reveal_, false))
                    showCaret();
                scrolledByUser();
            }

        protected:
            void showCaret() override
            {
                const auto box = view_->caretBox();
                const geometry::Insets inner(view_->snappedTopInset(), view_->snappedRightInset(), view_->snappedBottomInset(), view_->snappedLeftInset());
                scroll_->reveal(view_->fromStart({box.getMinX() - inner.getLeft(), box.getMinY() - inner.getTop(), box.getWidth() + inner.getLeft() + inner.getRight(), box.getHeight() + inner.getTop() + inner.getBottom()}));
            }
            bool keyPressedHere(KeyEvent& event) override
            {
                auto& a = area();
                const bool shift = event.isShiftDown();
                const double page = std::max(lineHeight(), scroll_->getViewportBounds().getHeight() - lineHeight());
                switch (event.getCode())
                {
                case KeyCode::UP: moveVertically(-lineHeight(), shift); return true;
                case KeyCode::DOWN: moveVertically(lineHeight(), shift); return true;
                case KeyCode::PAGE_UP: moveVertically(-page, shift); return true;
                case KeyCode::PAGE_DOWN: moveVertically(page, shift); return true;
                case KeyCode::HOME: move(view_->fromShown(caretLine().start), shift); return true;
                case KeyCode::END: move(view_->fromShown(caretLine().end), shift); return true;
                case KeyCode::ENTER:
                    if (shift || event.isControlDown() || event.isAltDown())
                        return true; // nothing, as in JavaFX: only Enter alone is a new line
                    if (a.isEditable())
                        a.replaceSelection("\n");
                    return a.isEditable();
                case KeyCode::TAB:
                    if (shift || event.isControlDown() || !a.isEditable())
                    {
                        // Tab belongs to the text; Ctrl+Tab and Shift+Tab leave it.
                        if (auto* scene = a.getScene(); scene != nullptr && event.isControlDown())
                            return scene->traverse(shift ? Direction::PREVIOUS : Direction::NEXT);
                        return false;
                    }
                    a.replaceSelection("\t");
                    return true;
                default: return false;
                }
            }

        private:
            [[nodiscard]] TextArea& area() const { return static_cast<TextArea&>(control()); }
            /// How far the text can be scrolled.
            [[nodiscard]] double hidden(bool vertical) const
            {
                const auto shown = scroll_->getViewportBounds();
                return std::max(0.0, vertical ? view_->getHeight() - shown.getHeight() : view_->getWidth() - shown.getWidth());
            }
            void scrolledByApplication()
            {
                if (synchronizing_)
                    return;
                if (scroll_->getHeight() <= 0)
                {
                    asked_ = true;
                    return;
                }
                synchronizing_ = true;
                const double down = hidden(true), right = hidden(false);
                scroll_->setVvalue(down > 0 ? std::clamp(area().getScrollTop() / down, 0.0, 1.0) : 0);
                scroll_->setHvalue(right > 0 ? std::clamp(area().getScrollLeft() / right, 0.0, 1.0) : 0);
                synchronizing_ = false;
                scrolledByUser(); // within the limits
            }
            void scrolledByUser()
            {
                if (synchronizing_ || asked_ || scroll_->getHeight() <= 0)
                    return;
                synchronizing_ = true;
                if (!area().scrollTopProperty().isBound())
                    area().setScrollTop(scroll_->getVvalue() * hidden(true));
                if (!area().scrollLeftProperty().isBound())
                    area().setScrollLeft(scroll_->getHvalue() * hidden(false));
                synchronizing_ = false;
            }
            std::shared_ptr<ScrollPane> scroll_;
            bool reveal_ = false, asked_ = false, synchronizing_ = false;
        };
    }

    skin::TextFieldSkin::TextFieldSkin(TextField& control) : PublicSkin(control, [&control] { return std::make_shared<control::TextFieldSkin>(control); }) {}
    SkinPtr TextField::createDefaultSkin() { return std::make_shared<skin::TextFieldSkin>(*this); }
    skin::TextAreaSkin::TextAreaSkin(TextArea& control) : PublicSkin(control, [&control] { return std::make_shared<control::TextAreaSkin>(control); }) {}
    SkinPtr TextArea::createDefaultSkin() { return std::make_shared<skin::TextAreaSkin>(*this); }

    text::HitInfo skin::TextFieldSkin::getIndex(double x, double y) const { return static_cast<TextInputSkin&>(parts()).hitAt(x, y); }
    void skin::TextFieldSkin::positionCaret(const text::HitInfo& hit, bool select) { static_cast<TextInputSkin&>(parts()).positionCaret(hit, select); }
    geometry::Rectangle2D skin::TextFieldSkin::getCharacterBounds(int index) const
    {
        const auto box = static_cast<TextInputSkin&>(parts()).characterBounds(index);
        return {box.getMinX(), box.getMinY(), box.getWidth(), box.getHeight()};
    }
    Point2D skin::TextFieldSkin::getMenuPosition() const
    {
        const auto box = static_cast<TextInputSkin&>(parts()).caretBounds();
        return {box.getMinX(), box.getMaxY()};
    }

    text::HitInfo skin::TextAreaSkin::getIndex(double x, double y) const { return static_cast<TextInputSkin&>(parts()).hitAt(x, y); }
    void skin::TextAreaSkin::positionCaret(const text::HitInfo& hit, bool select) { static_cast<TextInputSkin&>(parts()).positionCaret(hit, select); }
    geometry::Rectangle2D skin::TextAreaSkin::getCharacterBounds(int index) const
    {
        const auto box = static_cast<TextInputSkin&>(parts()).characterBounds(index);
        return {box.getMinX(), box.getMinY(), box.getWidth(), box.getHeight()};
    }
    Point2D skin::TextAreaSkin::getMenuPosition() const
    {
        const auto box = static_cast<TextInputSkin&>(parts()).caretBounds();
        return {box.getMinX(), box.getMaxY()};
    }
    Bounds skin::TextAreaSkin::getCaretBounds() const { return static_cast<TextInputSkin&>(parts()).caretBounds(); }
}
