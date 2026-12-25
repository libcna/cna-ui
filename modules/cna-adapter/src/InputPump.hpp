// SPDX-License-Identifier: MIT
#pragma once

#include <chrono>
#include <map>
#include <optional>
#include <set>
#include <map>
#include <string>
#include <vector>

#include "CNAUI/detail/UiHost.hpp"
#include "CNAUI/scene/Scene.hpp"
#include "Microsoft/Xna/Framework/GameWindow.hpp"
#include "Microsoft/Xna/Framework/Input/Keyboard.hpp"
#include "Microsoft/Xna/Framework/Input/Mouse.hpp"
#include "Microsoft/Xna/Framework/Input/MouseState.hpp"
#include "Microsoft/Xna/Framework/Input/TextInputEXT.hpp"

namespace cnaui::cna
{
    /// Turns CNA's input state into events of a UiHost.
    ///
    /// CNA reports the state of keys and buttons once per frame. What happened between two frames
    /// is completed from its events, so that even very short clicks arrive.
    class InputPump
    {
    public:
        InputPump(detail::UiHost& host, Microsoft::Xna::Framework::GameWindow& window);
        ~InputPump();
        InputPump(const InputPump&) = delete;
        InputPump& operator=(const InputPump&) = delete;

        /// Sends the input to hosts of other native windows: to that of the window with the keyboard, nullptr
        /// when none of them has it, and to that of the window under the pointer. Who has the focus is then
        /// the business of the caller.
        /// @param beyond whether the pointer is over a popup of that host outside its native window.
        void setTargets(detail::UiHost* keyboard, detail::UiHost* pointer, bool beyond = false);
        /// A host is going.
        void forget(const detail::UiHost& host);
        /// Whether a button of the mouse was down when the mouse was looked at last.
        [[nodiscard]] bool isHeld() const;

        /// @param active whether the window has the input focus.
        /// @param x, y, scale place of the user interface in the back buffer, and pixels per unit.
        void poll(bool active, double x, double y, double scale);

    private:
        using Keys = Microsoft::Xna::Framework::Input::Keys;
        using Clock = std::chrono::steady_clock;
        void pollMouse(const scene::input::Modifiers& modifiers, double x, double y, double scale);
        void pollTouch(const scene::input::Modifiers& modifiers, double x, double y, double scale);
        void pollKeys(const scene::input::Modifiers& modifiers, const std::set<Keys>& down);

        detail::UiHost& host_;
        detail::UiHost* keys_ = &host_;    ///< never nullptr
        detail::UiHost* pointer_ = &host_; ///< never nullptr
        bool routed_ = false;
        bool beyond_ = false;
        bool engaged_ = false; ///< a button went down in a window without the focus and is still down
        Microsoft::Xna::Framework::GameWindow& window_;
        std::size_t dropToken_ = 0;
        std::vector<std::string> dropped_;
        std::size_t textToken_ = 0, editToken_ = 0, keyToken_ = 0, clickToken_ = 0;
        std::u16string typed_;
        std::vector<std::size_t> typedAfter_; ///< for each unit of typed_, how many keys were pressed before it came
        struct Composition
        {
            std::string text;
            int start, length; ///< in characters
        };
        std::optional<Composition> composed_;
        std::vector<Keys> pressedSince_;
        std::set<int> clickedSince_;
        std::set<Keys> down_;
        std::optional<Keys> repeating_;
        Clock::time_point repeatAt_;
        std::optional<Microsoft::Xna::Framework::Input::MouseState> mouse_;
        std::map<int, geometry::Point2D> fingers_;
        bool active_ = false;
    };
}
