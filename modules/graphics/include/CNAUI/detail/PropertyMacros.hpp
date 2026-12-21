// SPDX-License-Identifier: MIT
// Accessors in the JavaFX style for a property member called <field>_. Used inside class bodies of
// CNAUI's own headers and available to your node classes as well.
#pragma once

#include "CNAUI/css/StyleableProperty.hpp"

/// fieldProperty(), getName(), setName()
#define CNAUI_PROPERTY(Type, Name, field)                                                          \
    [[nodiscard]] ::cnaui::beans::property::Property<Type>& field##Property() { return field##_; } \
    [[nodiscard]] std::add_const_t<Type>& get##Name() const { return field##_.get(); }                         \
    void set##Name(Type value) { field##_.set(std::move(value)); }

/// fieldProperty(), isName(), setName()
#define CNAUI_BOOL_PROPERTY(Name, field)                                                           \
    [[nodiscard]] ::cnaui::beans::property::Property<bool>& field##Property() { return field##_; } \
    [[nodiscard]] bool is##Name() const { return field##_.get(); }                                 \
    void set##Name(bool value) { field##_.set(value); }

/// fieldProperty(), getName()
#define CNAUI_READ_ONLY_PROPERTY(Type, Name, field)                                                                        \
    [[nodiscard]] const ::cnaui::beans::property::ReadOnlyProperty<Type>& field##Property() const { return field##_; } \
    [[nodiscard]] ::cnaui::beans::property::ReadOnlyProperty<Type>& field##Property() { return field##_; }             \
    [[nodiscard]] std::add_const_t<Type>& get##Name() const { return field##_.get(); }

/// fieldProperty(), isName()
#define CNAUI_READ_ONLY_BOOL_PROPERTY(Name, field)                                                                         \
    [[nodiscard]] const ::cnaui::beans::property::ReadOnlyProperty<bool>& field##Property() const { return field##_; } \
    [[nodiscard]] ::cnaui::beans::property::ReadOnlyProperty<bool>& field##Property() { return field##_; }             \
    [[nodiscard]] bool is##Name() const { return field##_.get(); }

/// onNameProperty(), getOnName(), setOnName(handler): the single handler that runs after those added with addEventHandler().
#define CNAUI_ON_EVENT(Name, EventClass, TYPE)                                                                                      \
    [[nodiscard]] ::cnaui::beans::property::Property<::cnaui::event::EventHandler<EventClass>>& on##Name##Property()                \
    {                                                                                                                               \
        return this->eventHandlerProperty(EventClass::TYPE, "on" #Name);                                                             \
    }                                                                                                                               \
    [[nodiscard]] ::cnaui::event::EventHandler<EventClass> getOn##Name() const { return this->getEventHandler(EventClass::TYPE); }  \
    void setOn##Name(::cnaui::event::EventHandler<EventClass> handler) { on##Name##Property().set(std::move(handler)); }
