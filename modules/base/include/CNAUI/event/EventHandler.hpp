// SPDX-License-Identifier: MIT
#pragma once

#include <functional>
#include <memory>
#include <type_traits>
#include <utility>

namespace cnaui::event
{
    /// A callback for events of class T. Accepts any callable that takes the event (`T&`,
    /// `const T&`, `auto&`) or nothing at all: `button->setOnAction([] { ... })`.
    /// Copies share the callable and compare equal.
    template <typename T>
    class EventHandler
    {
    public:
        EventHandler() = default;
        EventHandler(std::nullptr_t) {} // NOLINT(google-explicit-constructor)

        template <typename F>
            requires(!std::is_same_v<std::remove_cvref_t<F>, EventHandler> &&
                     (std::is_invocable_v<std::remove_cvref_t<F>&> || std::is_invocable_v<std::remove_cvref_t<F>&, T&>))
        EventHandler(F&& callable) // NOLINT(google-explicit-constructor)
        {
            using Callable = std::remove_cvref_t<F>;
            if constexpr (std::is_invocable_v<Callable&>)
                function_ = std::make_shared<std::function<void(T&)>>(
                    [call = std::forward<F>(callable)](T&) mutable { std::invoke(call); });
            else
                function_ = std::make_shared<std::function<void(T&)>>(
                    [call = std::forward<F>(callable)](T& event) mutable { std::invoke(call, event); });
        }

        void handle(T& event) const
        {
            if (const auto function = function_) // a handler may replace itself
                (*function)(event);
        }
        void operator()(T& event) const { handle(event); }
        explicit operator bool() const { return function_ != nullptr; }
        friend bool operator==(const EventHandler&, const EventHandler&) = default;

    private:
        std::shared_ptr<std::function<void(T&)>> function_;
    };
}
