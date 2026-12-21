// SPDX-License-Identifier: MIT
#pragma once

#include <functional>
#include <memory>
#include <type_traits>

namespace cnaui::util
{
    /// An order, like `java.util.Comparator`: made from a function that returns a negative number,
    /// zero or a positive one, or from a "less than" function. Copies compare equal.
    template <typename T>
    class Comparator
    {
    public:
        Comparator() = default;
        Comparator(std::nullptr_t) {} // NOLINT(google-explicit-constructor)
        template <typename F>
            requires(!std::is_same_v<std::remove_cvref_t<F>, Comparator> && std::is_invocable_v<std::remove_cvref_t<F>&, const T&, const T&>)
        Comparator(F&& f) // NOLINT(google-explicit-constructor)
        {
            if constexpr (std::is_same_v<std::invoke_result_t<std::remove_cvref_t<F>&, const T&, const T&>, bool>)
                compare_ = std::make_shared<Function>([less = std::forward<F>(f)](const T& a, const T& b) mutable { return less(a, b) ? -1 : less(b, a) ? 1 : 0; });
            else
                compare_ = std::make_shared<Function>(std::forward<F>(f));
        }
        [[nodiscard]] int compare(const T& a, const T& b) const { return compare_ ? (*compare_)(a, b) : 0; }
        [[nodiscard]] Comparator reversed() const
        {
            return Comparator([self = *this](const T& a, const T& b) { return self.compare(b, a); });
        }
        [[nodiscard]] Comparator thenComparing(Comparator next) const
        {
            return Comparator([self = *this, next = std::move(next)](const T& a, const T& b) {
                const int first = self.compare(a, b);
                return first != 0 ? first : next.compare(a, b);
            });
        }
        explicit operator bool() const { return compare_ != nullptr; }
        friend bool operator==(const Comparator&, const Comparator&) = default;

    private:
        using Function = std::function<int(const T&, const T&)>;
        std::shared_ptr<Function> compare_;
    };
}
