// SPDX-License-Identifier: MIT
#pragma once

#include <string_view>

namespace cnaui::event
{
    class Event;

    /// The untyped part of an EventType: its name and its super type. Compared by identity.
    class EventTypeBase
    {
    public:
        EventTypeBase(const EventTypeBase&) = delete;
        EventTypeBase& operator=(const EventTypeBase&) = delete;

        [[nodiscard]] constexpr std::string_view getName() const { return name_; }
        /// nullptr for the root type Event::ANY.
        [[nodiscard]] constexpr const EventTypeBase* getSuperType() const { return superType_; }
        /// Whether this type is @p other or one of its descendants.
        [[nodiscard]] constexpr bool isA(const EventTypeBase& other) const
        {
            for (const auto* type = this; type != nullptr; type = type->superType_)
                if (type == &other)
                    return true;
            return false;
        }
        friend constexpr bool operator==(const EventTypeBase& a, const EventTypeBase& b) { return &a == &b; }

    protected:
        constexpr EventTypeBase(const EventTypeBase* superType, std::string_view name) : superType_(superType), name_(name) {}
        constexpr ~EventTypeBase() = default;

    private:
        const EventTypeBase* superType_;
        std::string_view name_;
    };

    /// A type of event delivered as class T. Instances must have static storage duration and be
    /// constant-initialized, so that they can be used during static initialization.
    template <typename T>
    class EventType final : public EventTypeBase
    {
    public:
        constexpr EventType(const EventTypeBase& superType, std::string_view name) : EventTypeBase(&superType, name) {}

    private:
        friend class Event;
        constexpr explicit EventType(std::string_view name) : EventTypeBase(nullptr, name) {}
    };
}
