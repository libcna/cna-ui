// SPDX-License-Identifier: MIT
#pragma once

#include <algorithm>
#include <cmath>
#include <concepts>
#include <cstdint>
#include <type_traits>
#include <functional>
#include <memory>
#include <utility>
#include <vector>

namespace cnaui::detail
{
    /// Type-erased part of a listener list, so that a util::Subscription can refer to any of them.
    class ListenerListState
    {
    public:
        virtual ~ListenerListState() = default;
        virtual bool remove(std::uint64_t id) = 0;
        [[nodiscard]] virtual bool contains(std::uint64_t id) const = 0;
    };

    /// Ordered callbacks that may be added and removed while they are being called.
    ///
    /// - A callback removed during a dispatch is not called any more, not even by that dispatch.
    /// - A callback added during a dispatch is first called by the next one.
    /// - The list may be destroyed by one of its own callbacks.
    ///
    /// An unused list is one null pointer, which matters because every property owns one.
    template <typename... Args>
    class ListenerList
    {
    public:
        using Function = std::function<void(Args...)>;

        ListenerList() = default;
        ListenerList(const ListenerList&) = delete;
        ListenerList& operator=(const ListenerList&) = delete;

        ~ListenerList()
        {
            if (state_)
                state_->clear();
        }

        struct Handle
        {
            std::weak_ptr<ListenerListState> list;
            std::uint64_t id = 0;
        };

        Handle add(Function function)
        {
            if (!state_)
                state_ = std::make_shared<State>();
            const auto id = ++state_->lastId;
            state_->entries.push_back(std::make_shared<Entry>(id, std::move(function)));
            return {state_, id};
        }

        void clear()
        {
            if (const auto state = state_)
                state->clear();
        }
        [[nodiscard]] bool empty() const { return !state_ || state_->entries.empty(); }
        [[nodiscard]] std::size_t size() const { return state_ ? state_->entries.size() : 0; }

        void fire(Args... args) const
        {
            if (empty())
                return;
            const auto state = state_; // keeps the entries valid when a callback destroys the owner
            const auto snapshot = state->entries;
            for (const auto& entry : snapshot)
                if (entry->active)
                    entry->function(args...);
        }

    private:
        struct Entry
        {
            Entry(std::uint64_t entryId, Function entryFunction) : id(entryId), function(std::move(entryFunction)) {}
            std::uint64_t id;
            Function function;
            bool active = true;
        };

        struct State final : ListenerListState
        {
            std::vector<std::shared_ptr<Entry>> entries;
            std::uint64_t lastId = 0;

            bool remove(std::uint64_t id) override
            {
                const auto it = std::ranges::find_if(entries, [id](const auto& entry) { return entry->id == id; });
                if (it == entries.end())
                    return false;
                (*it)->active = false;
                // The captured objects may own the list; destroy them after the list is consistent.
                const auto removed = std::move(*it);
                entries.erase(it);
                return true;
            }

            [[nodiscard]] bool contains(std::uint64_t id) const override
            {
                return std::ranges::any_of(entries, [id](const auto& entry) { return entry->id == id; });
            }

            void clear()
            {
                auto removed = std::move(entries);
                entries.clear();
                for (const auto& entry : removed)
                    entry->active = false;
            }
        };

        std::shared_ptr<State> state_;
    };

    /// Whether two values are the same as Java's equals() decides it, which is how change events and collections of
    /// JavaFX compare: two NaN are the same, 0.0 and -0.0 are not. Types without == are never the same.
    template <typename T>
    [[nodiscard]] bool valuesEqual(const T& a, const T& b)
    {
        if constexpr (std::is_floating_point_v<T>)
            return a == b ? std::signbit(a) == std::signbit(b) : std::isnan(a) && std::isnan(b);
        else if constexpr (requires { { a == b } -> std::convertible_to<bool>; })
            return a == b;
        else
            return false;
    }

    /// Whether setting @p b on a property that holds @p a changes nothing, as JavaFX decides it with !=: NaN always
    /// differs, so that a property set to NaN again is invalidated again, and 0.0 is the same as -0.0.
    template <typename T>
    [[nodiscard]] bool settingChangesNothing(const T& a, const T& b)
    {
        if constexpr (requires { { a == b } -> std::convertible_to<bool>; })
            return a == b;
        else
            return false;
    }
}
