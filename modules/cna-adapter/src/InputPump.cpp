// SPDX-License-Identifier: MIT
#include "InputPump.hpp"

#include <algorithm>
#include <limits>

#include "Microsoft/Xna/Framework/Input/Touch/TouchPanel.hpp"
#include "CNAUI/scene/input/Clipboard.hpp"
#include "SystemClipboard.hpp"

namespace cnaui::cna
{
    using scene::input::KeyCode;
    using scene::input::Modifiers;
    using scene::input::MouseButton;
    using scene::input::ScrollEvent;
    using namespace Microsoft::Xna::Framework::Input;

    namespace
    {
        constexpr auto repeatDelay = std::chrono::milliseconds(500), repeatInterval = std::chrono::milliseconds(33);

        KeyCode toKeyCode(Keys key)
        {
            const int k = static_cast<int>(key);
            const auto offset = [&](KeyCode first, Keys base) { return static_cast<KeyCode::Value>(first.ordinal() + k - static_cast<int>(base)); };
            if (key >= Keys::A && key <= Keys::Z)
                return offset(KeyCode::A, Keys::A);
            if (key >= Keys::D0 && key <= Keys::D9)
                return offset(KeyCode::DIGIT0, Keys::D0);
            if (key >= Keys::NumPad0 && key <= Keys::NumPad9)
                return offset(KeyCode::NUMPAD0, Keys::NumPad0);
            if (key >= Keys::F1 && key <= Keys::F24)
                return offset(KeyCode::F1, Keys::F1);
            static const std::map<Keys, KeyCode> others = {
                {Keys::Back, KeyCode::BACK_SPACE}, {Keys::Tab, KeyCode::TAB}, {Keys::Enter, KeyCode::ENTER}, {Keys::Pause, KeyCode::PAUSE}, {Keys::CapsLock, KeyCode::CAPS},
                {Keys::Escape, KeyCode::ESCAPE}, {Keys::Space, KeyCode::SPACE}, {Keys::PageUp, KeyCode::PAGE_UP}, {Keys::PageDown, KeyCode::PAGE_DOWN}, {Keys::End, KeyCode::END},
                {Keys::Home, KeyCode::HOME}, {Keys::Left, KeyCode::LEFT}, {Keys::Up, KeyCode::UP}, {Keys::Right, KeyCode::RIGHT}, {Keys::Down, KeyCode::DOWN},
                {Keys::PrintScreen, KeyCode::PRINTSCREEN}, {Keys::Insert, KeyCode::INSERT}, {Keys::Delete, KeyCode::DELETE}, {Keys::Help, KeyCode::HELP}, {Keys::LeftWindows, KeyCode::WINDOWS},
                {Keys::RightWindows, KeyCode::WINDOWS}, {Keys::Apps, KeyCode::CONTEXT_MENU}, {Keys::Multiply, KeyCode::MULTIPLY}, {Keys::Add, KeyCode::ADD}, {Keys::Separator, KeyCode::SEPARATOR},
                {Keys::Subtract, KeyCode::SUBTRACT}, {Keys::Decimal, KeyCode::DECIMAL}, {Keys::Divide, KeyCode::DIVIDE}, {Keys::NumLock, KeyCode::NUM_LOCK}, {Keys::Scroll, KeyCode::SCROLL_LOCK},
                {Keys::LeftShift, KeyCode::SHIFT}, {Keys::RightShift, KeyCode::SHIFT}, {Keys::LeftControl, KeyCode::CONTROL}, {Keys::RightControl, KeyCode::CONTROL}, {Keys::LeftAlt, KeyCode::ALT},
                {Keys::RightAlt, KeyCode::ALT}, {Keys::OemSemicolon, KeyCode::SEMICOLON}, {Keys::OemPlus, KeyCode::EQUALS}, {Keys::OemComma, KeyCode::COMMA}, {Keys::OemMinus, KeyCode::MINUS},
                {Keys::OemPeriod, KeyCode::PERIOD}, {Keys::OemQuestion, KeyCode::SLASH}, {Keys::OemTilde, KeyCode::BACK_QUOTE}, {Keys::OemOpenBrackets, KeyCode::OPEN_BRACKET},
                {Keys::OemPipe, KeyCode::BACK_SLASH}, {Keys::OemBackslash, KeyCode::BACK_SLASH}, {Keys::OemCloseBrackets, KeyCode::CLOSE_BRACKET}, {Keys::OemQuotes, KeyCode::QUOTE}};
            const auto it = others.find(key);
            return it == others.end() ? KeyCode::UNDEFINED : it->second;
        }

        struct Typed
        {
            std::string text;
            std::size_t first; ///< the index of its first unit
        };
        /// Converts complete characters; a lone first half of a pair stays in @p text.
        std::vector<Typed> takeCharacters(std::u16string& text)
        {
            std::vector<Typed> result;
            std::size_t i = 0;
            for (; i < text.size(); ++i)
            {
                char32_t c = text[i];
                if (c >= 0xD800 && c < 0xDC00)
                {
                    if (i + 1 == text.size())
                        break;
                    c = 0x10000 + ((c - 0xD800) << 10) + (static_cast<char32_t>(text[++i]) - 0xDC00);
                }
                if (c < 0x20 || c == 0x7F) // keys such as Enter have their own events
                    continue;
                const std::size_t first = c >= 0x10000 ? i - 1 : i;
                std::string s;
                if (c < 0x80)
                    s += static_cast<char>(c);
                else
                {
                    const int extra = c < 0x800 ? 1 : c < 0x10000 ? 2 : 3;
                    constexpr int lead[] = {0, 0xC0, 0xE0, 0xF0};
                    s += static_cast<char>(lead[extra] | static_cast<int>(c >> (6 * extra)));
                    for (int k = extra - 1; k >= 0; --k)
                        s += static_cast<char>(0x80 | ((c >> (6 * k)) & 0x3F));
                }
                result.push_back({std::move(s), first});
            }
            text.erase(0, i);
            return result;
        }
    }

    InputPump::InputPump(detail::UiHost& host, Microsoft::Xna::Framework::GameWindow& window) : host_(host), window_(window)
    {
        dropToken_ = window_.FileDropEXT.Add([this](void*, const Microsoft::Xna::Framework::FileDropEventArgsEXT& e) {
            for (const auto& file : e.getFilesProperty())
                dropped_.push_back(file);
        });
        textToken_ = TextInputEXT::TextInput.Add([this](SharpRuntime::charcs c) {
            typed_ += static_cast<char16_t>(c);
            typedAfter_.push_back(pressedSince_.size());
        });
        editToken_ = TextInputEXT::TextEditing.Add([this](const std::string& text, int start, int length) { composed_ = Composition{text, start, length}; });
        keyToken_ = Keyboard::KeyDownEXT.Add([this](Keys key) { pressedSince_.push_back(key); });
        clickToken_ = Mouse::ClickedEXT.Add([this](int button) { clickedSince_.insert(button); });
        scene::input::Clipboard::getSystemClipboard().setBackend(systemClipboard());
    }

    InputPump::~InputPump()
    {
        window_.FileDropEXT.Remove(dropToken_);
        TextInputEXT::TextInput.Remove(textToken_);
        TextInputEXT::TextEditing.Remove(editToken_);
        Keyboard::KeyDownEXT.Remove(keyToken_);
        Mouse::ClickedEXT.Remove(clickToken_);
        scene::input::Clipboard::getSystemClipboard().setBackend({});
    }

    namespace
    {
        Modifiers modifiersOf(const std::set<Keys>& down)
        {
            const auto any = [&](Keys a, Keys b) { return down.contains(a) || down.contains(b); };
            // The right key is AltGr on many keyboards: it types characters. Windows adds Ctrl to it.
            const bool altGr = down.contains(Keys::RightAlt);
            return {any(Keys::LeftShift, Keys::RightShift), any(Keys::LeftControl, Keys::RightControl) && !altGr, down.contains(Keys::LeftAlt), any(Keys::LeftWindows, Keys::RightWindows)};
        }
    }

    void InputPump::setTargets(detail::UiHost* keyboard, detail::UiHost* pointer, bool beyond)
    {
        routed_ = true;
        beyond_ = beyond;
        keys_ = keyboard != nullptr ? keyboard : &host_;
        if (pointer == nullptr)
            pointer = &host_;
        if (pointer != pointer_)
            pointer_->mouseLeft();
        pointer_ = pointer;
    }
    bool InputPump::isHeld() const
    {
        const auto down = [](ButtonState state) { return state == ButtonState::Pressed; };
        return mouse_ && (down(mouse_->getLeftButtonProperty()) || down(mouse_->getMiddleButtonProperty()) || down(mouse_->getRightButtonProperty()) || down(mouse_->getXButton1Property()) ||
                          down(mouse_->getXButton2Property()));
    }
    void InputPump::forget(const detail::UiHost& host)
    {
        if (keys_ == &host)
            keys_ = &host_;
        if (pointer_ == &host)
            pointer_ = &host_;
    }

    void InputPump::poll(bool active, double x, double y, double scale)
    {
        if (active != active_)
        {
            active_ = active;
            if (!routed_)
                host_.setFocused(active);
        }
        std::set<Keys> down;
        if (active)
            for (const Keys key : Keyboard::GetState().GetPressedKeys())
                down.insert(key);
        const Modifiers modifiers = modifiersOf(down);
        pollTouch(modifiers, x, y, scale);
        pollMouse(modifiers, x, y, scale);
        pollKeys(modifiers, down);
    }

    void InputPump::pollTouch(const Modifiers& modifiers, double x, double y, double scale)
    {
        using State = scene::input::TouchPoint::State;
        std::vector<detail::TouchInput> now, taps;
        auto gone = std::exchange(fingers_, {});
        if (active_)
            for (const auto& touch : Touch::TouchPanel::GetState())
            {
                const auto state = touch.getStateProperty();
                const int id = touch.getIdProperty();
                const geometry::Point2D p((touch.getPositionProperty().X - x) / scale, (touch.getPositionProperty().Y - y) / scale);
                if (state == Touch::TouchLocationState::Released)
                {
                    // Other fingers that left are completed below. This one came and left since the last frame.
                    Touch::TouchLocation previous;
                    if (!gone.contains(id) && !touch.TryGetPreviousLocation(previous))
                        taps.push_back({id, State::PRESSED, p});
                    else if (gone.contains(id))
                        gone[id] = p;
                    continue;
                }
                if (state == Touch::TouchLocationState::Invalid)
                    continue;
                const auto before = gone.find(id);
                now.push_back({id, before == gone.end() ? State::PRESSED : before->second == p ? State::STATIONARY : State::MOVED, p});
                fingers_[id] = p;
                gone.erase(id);
            }
        for (const auto& [id, p] : gone)
            now.push_back({id, State::RELEASED, p});
        if (!now.empty())
            pointer_->touched(now, modifiers);
        if (taps.empty())
            return;
        std::erase_if(now, [](const detail::TouchInput& finger) { return finger.state == State::RELEASED; });
        for (auto& finger : now)
            finger.state = State::STATIONARY;
        for (const State state : {State::PRESSED, State::RELEASED})
        {
            auto all = now;
            for (const auto& tap : taps)
                all.push_back({tap.id, state, tap.position});
            pointer_->touched(std::move(all), modifiers);
        }
    }

    void InputPump::pollMouse(const Modifiers& modifiers, double x, double y, double scale)
    {
        const MouseState now = Mouse::GetState();
        const auto clicked = std::exchange(clickedSince_, {});
        const geometry::Point2D p((now.getXProperty() - x) / scale, (now.getYProperty() - y) / scale);
        if (!mouse_)
        {
            mouse_ = now;
            return;
        }
        const MouseState before = *std::exchange(mouse_, now);
        // The window does not have to be the active one to receive a drop.
        if (!dropped_.empty())
            pointer_->filesDropped(p, std::exchange(dropped_, {}));
        // Without the focus the state of the mouse tells of the whole desktop: a button may be down over the
        // window of another program. A click that CNA reports as an event, however, was made in a window of
        // this one, and it is the click that gives the window the focus: it counts, as in JavaFX, and so does
        // what follows until the buttons are up again.
        if (!active_ && clicked.empty() && !engaged_)
        {
            pointer_->mouseLeft();
            return;
        }
        const auto down = [](ButtonState state) { return state == ButtonState::Pressed; };
        engaged_ = !active_ && (down(now.getLeftButtonProperty()) || down(now.getMiddleButtonProperty()) || down(now.getRightButtonProperty()) || down(now.getXButton1Property()) ||
                                down(now.getXButton2Property()));
        const bool inside = beyond_ || (p.getX() >= 0 && p.getY() >= 0 && p.getX() < pointer_->width() && p.getY() < pointer_->height());
        if (now.getXProperty() != before.getXProperty() || now.getYProperty() != before.getYProperty())
        {
            if (inside)
                pointer_->mouseMoved(p, modifiers);
            else
            {
                pointer_->mouseLeft();
                pointer_->mouseMoved(p, modifiers); // a drag goes on outside
            }
        }
        const auto button = [&](MouseButton which, int index, ButtonState was, ButtonState is) {
            const bool wasDown = was == ButtonState::Pressed, isDown = is == ButtonState::Pressed;
            if (!wasDown && (isDown || clicked.contains(index)) && inside)
                pointer_->mousePressed(p, which, modifiers);
            else if (wasDown && isDown && clicked.contains(index)) // released and pressed again
            {
                pointer_->mouseReleased(p, which, modifiers);
                pointer_->mousePressed(p, which, modifiers);
            }
            if (!isDown && (wasDown || (clicked.contains(index) && inside)))
                pointer_->mouseReleased(p, which, modifiers);
        };
        button(MouseButton::PRIMARY, 0, before.getLeftButtonProperty(), now.getLeftButtonProperty());
        button(MouseButton::MIDDLE, 1, before.getMiddleButtonProperty(), now.getMiddleButtonProperty());
        button(MouseButton::SECONDARY, 2, before.getRightButtonProperty(), now.getRightButtonProperty());
        button(MouseButton::BACK, 3, before.getXButton1Property(), now.getXButton1Property());
        button(MouseButton::FORWARD, 4, before.getXButton2Property(), now.getXButton2Property());
        const double wheelY = (now.getScrollWheelValueProperty() - before.getScrollWheelValueProperty()) / 120.0;
        const double wheelX = (now.getHorizontalScrollWheelValueEXTProperty() - before.getHorizontalScrollWheelValueEXTProperty()) / 120.0;
        if ((wheelX != 0 || wheelY != 0) && inside)
            pointer_->scrolled(p, -wheelX * ScrollEvent::NOTCH, wheelY * ScrollEvent::NOTCH, modifiers);
    }

    void InputPump::pollKeys(const Modifiers& modifiers, const std::set<Keys>& down)
    {
        const auto now = Clock::now();
        const auto pressed = std::exchange(pressedSince_, {});
        const auto before = std::exchange(down_, down);
        const auto release = [&](Keys key) { keys_->keyReleased(toKeyCode(key), modifiers); };
        // The events keep the order of the keys; the state has those that the events missed. Each has the number of
        // keys pressed before it, so that the characters typed in the same frame come between them as they came.
        // A key pressed twice in one frame was released in between.
        std::vector<std::pair<Keys, std::size_t>> fresh;
        for (std::size_t i = 0; i < pressed.size(); ++i)
            if (active_ && !before.contains(pressed[i]))
                fresh.emplace_back(pressed[i], i);
        for (const Keys key : down)
            if (!before.contains(key) && std::ranges::find(fresh, key, &std::pair<Keys, std::size_t>::first) == fresh.end())
                fresh.emplace_back(key, pressed.size());
        auto after = std::exchange(typedAfter_, {});
        const auto typedNow = takeCharacters(typed_);
        // a lone first half of a pair stays for the next frame, before its keys
        typedAfter_.assign(typed_.size(), 0);
        Modifiers typing = modifiers;
        std::size_t next = 0;
        const auto compose = [&] {
            if (!composed_)
                return;
            const auto composed = *std::exchange(composed_, std::nullopt);
            const auto bytes = [&](int characters) {
                std::size_t at = 0;
                while (characters-- > 0 && at < composed.text.size())
                    do
                        ++at;
                    while (at < composed.text.size() && (static_cast<unsigned char>(composed.text[at]) & 0xC0) == 0x80);
                return static_cast<int>(at);
            };
            // No start means the end.
            const int start = composed.start < 0 ? static_cast<int>(composed.text.size()) : bytes(composed.start);
            keys_->textComposed(composed.text, start, composed.start < 0 || composed.length <= 0 ? 0 : bytes(composed.start + composed.length) - start);
        };
        // The text being composed comes before the characters, as it did before them.
        const auto typeUpTo = [&](std::size_t keys) {
            for (; next < typedNow.size() && after.at(typedNow[next].first) <= keys; ++next)
            {
                compose();
                if (active_ && (!typing.control || typing.alt) && !typing.meta)
                    keys_->keyTyped(typedNow[next].text, typing);
            }
        };
        // A modifier may already be up again, so each key gets those that were down when it was pressed.
        auto held = before;
        for (const auto& [key, index] : fresh)
        {
            typeUpTo(index);
            if (held.contains(key))
                release(key);
            held.insert(key);
            const Modifiers then = modifiersOf(held);
            keys_->keyPressed(toKeyCode(key), then);
            if (!toKeyCode(key).isModifierKey())
            {
                typing = then;
                repeating_ = key;
                repeatAt_ = now + repeatDelay;
            }
        }
        if (repeating_ && !down.contains(*repeating_))
            repeating_.reset();
        if (repeating_ && now >= repeatAt_)
        {
            repeatAt_ = now + repeatInterval;
            keys_->keyPressed(toKeyCode(*repeating_), modifiers);
        }
        compose();
        typeUpTo(std::numeric_limits<std::size_t>::max());
        for (const Keys key : before)
            if (!down.contains(key))
                release(key);
        for (const Keys key : held)
            if (!before.contains(key) && !down.contains(key))
                release(key);
    }
}
