// SPDX-License-Identifier: MIT
#include "CNAUI/reflect/TypeRegistry.hpp"

#include <cmath>
#include <format>
#include <unordered_map>

namespace cnaui::reflect
{
    std::shared_ptr<void> Object::cast(const std::type_info& target) const
    {
        void* result = pointer_ ? type_->cast(pointer_.get(), target) : nullptr;
        return result == nullptr ? nullptr : std::shared_ptr<void>(pointer_, result);
    }

    namespace
    {
        std::string describe(const Value& value)
        {
            if (!value.has_value())
                return "null";
            if (const auto* text = std::any_cast<std::string>(&value))
                return "\"" + *text + "\"";
            if (const auto* object = std::any_cast<Object>(&value))
                return "an object of type " + (object->type().getName().empty() ? std::string(object->type().info().name()) : object->type().getName());
            return std::string("a value of type ") + value.type().name();
        }
    }
    void conversionFailed(const Value& value, const std::type_info& target) { throw std::invalid_argument("Cannot convert " + describe(value) + " to " + target.name()); }

    namespace detail
    {
        std::optional<double> numberOf(const Value& value)
        {
            if (const auto* number = std::any_cast<double>(&value))
                return *number;
            if (const auto* number = std::any_cast<int>(&value))
                return *number;
            if (const auto* number = std::any_cast<long long>(&value))
                return static_cast<double>(*number);
            if (const auto* number = std::any_cast<float>(&value))
                return *number;
            return std::nullopt;
        }
        std::optional<long long> wholeOf(const Value& value)
        {
            if (const auto* number = std::any_cast<int>(&value))
                return *number;
            if (const auto* number = std::any_cast<long long>(&value))
                return *number;
            return std::nullopt;
        }
    }

    std::string toText(const Value& value)
    {
        if (const auto* text = std::any_cast<std::string>(&value))
            return *text;
        if (const auto* flag = std::any_cast<bool>(&value))
            return *flag ? "true" : "false";
        if (const auto* number = std::any_cast<double>(&value))
        {
            if (std::isinf(*number))
                return *number > 0 ? "Infinity" : "-Infinity";
            const auto text = std::format("{}", *number);
            return text.find_first_of(".en") == std::string::npos ? text + ".0" : std::isnan(*number) ? "NaN" : text;
        }
        if (const auto whole = detail::wholeOf(value))
            return std::to_string(*whole);
        if (const auto number = detail::numberOf(value))
            return std::format("{:.0f}", *number);
        conversionFailed(value, typeid(std::string));
    }

    // ---- members ------------------------------------------------------------------------------

    void Member::set(void*, const Value&) const { throw std::invalid_argument("it cannot be changed"); }
    void Member::add(void*, const Value&) const { throw std::invalid_argument("it is not a list"); }
    util::Subscription Member::observe(void*, std::function<void()>) const { return {}; }
    void* Member::propertyOf(void*, const std::type_info&) const { return nullptr; }
    std::string Member::text(void* self) const { return toText(get(self)); }

    std::string Type::defaultProperty() const
    {
        if (!defaultProperty_.empty())
            return defaultProperty_;
        for (const auto& base : bases_)
            if (auto name = base.type->defaultProperty(); !name.empty())
                return name;
        return {};
    }
    const Type* Type::nested(std::string_view name) const
    {
        const auto it = nested_.find(name);
        if (it != nested_.end())
            return it->second();
        for (const auto& base : bases_)
            if (const auto* type = base.type->nested(name))
                return type;
        return nullptr;
    }
    void* Type::cast(void* self, const std::type_info& target) const
    {
        if (*info_ == target)
            return self;
        for (const auto& base : bases_)
            if (void* found = base.type->cast(base.cast(self), target))
                return found;
        return nullptr;
    }

    // ---- registry -----------------------------------------------------------------------------

    namespace
    {
        struct Types
        {
            std::recursive_mutex mutex;
            std::unordered_map<std::type_index, std::unique_ptr<Type>> all;
            std::map<std::string, const Type*> names;
        };
        Types& types()
        {
            static Types result;
            return result;
        }
    }
    Type& TypeRegistry::entry(const std::type_info& info)
    {
        auto& t = types();
        const std::scoped_lock lock(t.mutex);
        auto& type = t.all[info];
        if (!type)
            type = std::make_unique<Type>(info);
        return *type;
    }
    const Type* TypeRegistry::described(const std::type_info& info)
    {
        auto& t = types();
        const std::scoped_lock lock(t.mutex);
        const auto it = t.all.find(info);
        return it == t.all.end() || (it->second->name_.empty() && it->second->bases_.empty() && it->second->members_.empty()) ? nullptr : it->second.get();
    }
    void TypeRegistry::rename(Type& type, std::string name)
    {
        auto& t = types();
        const std::scoped_lock lock(t.mutex);
        t.names[name] = &type;
        type.name_ = std::move(name);
    }
    const Type* TypeRegistry::find(const std::string& name)
    {
        auto& t = types();
        const std::scoped_lock lock(t.mutex);
        auto it = t.names.find(name);
        if (it == t.names.end() && name.starts_with("cnaui."))
            it = t.names.find("javafx." + name.substr(6));
        return it == t.names.end() ? nullptr : it->second;
    }
}
