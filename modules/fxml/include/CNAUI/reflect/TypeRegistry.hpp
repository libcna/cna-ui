// SPDX-License-Identifier: MIT
// Descriptions of classes for FXML and PropertyValueFactory, in place of Java's reflection.
//
//     reflect::TypeRegistry::add<Person>("app.Person")
//         .property("name", &Person::nameProperty)
//         .value("age", &Person::getAge);
#pragma once

#include <map>
#include <mutex>
#include <typeindex>
#include <vector>

#include "CNAUI/beans/property/Property.hpp"
#include "CNAUI/collections/ObservableList.hpp"
#include "CNAUI/detail/ItemText.hpp"
#include "CNAUI/reflect/Value.hpp"
#include "CNAUI/util/Subscription.hpp"

namespace cnaui::reflect
{
    /// A property, a list or a value of a class. @p self points to an object of the class that
    /// describes it.
    class Member
    {
    public:
        virtual ~Member() = default;
        [[nodiscard]] virtual Value get(void* self) const = 0;
        virtual void set(void* self, const Value& value) const;
        /// Only for lists.
        [[nodiscard]] virtual bool isList() const { return false; }
        virtual void add(void* self, const Value& value) const;
        [[nodiscard]] virtual bool isHandler() const { return false; }
        /// Calls @p action whenever the value may have changed.
        [[nodiscard]] virtual util::Subscription observe(void* self, std::function<void()> action) const;
        /// The property itself if it is a Property of the given type of value, else null.
        [[nodiscard]] virtual void* propertyOf(void* self, const std::type_info& valueType) const;
        /// The value as a text, as toString() gives it in Java: what a column of texts shows for a value of another
        /// type. Throws std::invalid_argument if the value has no text.
        [[nodiscard]] virtual std::string text(void* self) const;
    };

    /// The named arguments of a constructor.
    class Arguments
    {
    public:
        std::map<std::string, Value, std::less<>> values;
        [[nodiscard]] bool has(std::string_view name) const { return values.contains(name); }
        template <typename T>
        [[nodiscard]] T get(std::string_view name, T otherwise = T()) const
        {
            const auto it = values.find(name);
            return it == values.end() ? std::move(otherwise) : convert<T>(it->second);
        }
        /// An argument that consists of several values.
        template <typename T>
        [[nodiscard]] std::vector<T> list(std::string_view name) const
        {
            std::vector<T> result;
            if (const auto it = values.find(name); it != values.end())
                for (const auto& value : std::any_cast<const std::vector<Value>&>(it->second))
                    result.push_back(convert<T>(value));
            return result;
        }
    };

    /// The description of a class.
    class Type
    {
    public:
        struct Base
        {
            const Type* type;
            void* (*cast)(void*);
        };
        struct Field
        {
            const Type& (*type)();
            std::function<void(void* self, const Object&)> set; ///< empty for a field of text
            std::function<void(void* self, const std::string&)> assign; ///< only for a field of text
        };
        struct Constructor
        {
            std::vector<std::string> arguments;
            std::vector<std::string> lists; ///< the arguments that have several values
            std::function<Value(const Arguments&)> make;
        };
        using Method = std::function<void(void* self, event::Event*)>;
        using Attached = std::function<void(const Object& node, const Value& value)>;

        explicit Type(const std::type_info& info) : info_(&info) {}
        [[nodiscard]] const std::string& getName() const { return name_; }
        /// The part of the name after the last dot.
        [[nodiscard]] std::string getSimpleName() const { return name_.substr(name_.rfind('.') + 1); }
        [[nodiscard]] const std::type_info& info() const { return *info_; }
        /// Makes an object; empty if the class cannot do that without arguments.
        [[nodiscard]] Object create() const { return create_ ? create_() : Object(); }
        [[nodiscard]] bool isCreatable() const { return static_cast<bool>(create_); }

        template <typename M>
        struct Found
        {
            const M* member = nullptr;
            void* self = nullptr;
            explicit operator bool() const { return member != nullptr; }
        };
        /// These look into the bases as well, and give @p self as the class that has the member.
        [[nodiscard]] Found<Member> member(std::string_view name, void* self = nullptr) const { return find<Member>(self, [name](const Type& t) { return t.at(t.members_, name); }); }
        [[nodiscard]] Found<Method> method(std::string_view name, void* self = nullptr) const { return find<Method>(self, [name](const Type& t) { return t.at(t.methods_, name); }); }
        [[nodiscard]] Found<Field> field(std::string_view name, void* self = nullptr) const { return find<Field>(self, [name](const Type& t) { return t.at(t.fields_, name); }); }
        [[nodiscard]] const Attached* attached(std::string_view name) const { return at(attached_, name); }
        [[nodiscard]] const Value* constant(std::string_view name) const { return find<Value>(nullptr, [name](const Type& t) { return t.at(t.constants_, name); }).member; }
        [[nodiscard]] const Constructor* constructor() const { return constructor_ ? &*constructor_ : nullptr; }
        [[nodiscard]] const std::function<Value(const std::string&)>& textReader() const { return fromText_; }
        [[nodiscard]] std::string defaultProperty() const;
        /// The type that a short name stands for inside an element of this type.
        [[nodiscard]] const Type* nested(std::string_view name) const;
        /// Converts a pointer to this type into one to @p target; null if that is not a base.
        [[nodiscard]] void* cast(void* self, const std::type_info& target) const;
        [[nodiscard]] bool derivesFrom(const std::type_info& target) const
        {
            return *info_ == target || std::ranges::any_of(bases_, [&](const Base& base) { return base.type->derivesFrom(target); });
        }

    private:
        template <typename C>
        friend class TypeBuilder;
        friend class TypeRegistry;
        template <typename M>
        using Table = std::map<std::string, M, std::less<>>;
        template <typename M>
        [[nodiscard]] static const M* at(const Table<M>& table, std::string_view name)
        {
            const auto it = table.find(name);
            return it == table.end() ? nullptr : &it->second;
        }
        [[nodiscard]] static const Member* at(const Table<std::shared_ptr<const Member>>& table, std::string_view name)
        {
            const auto it = table.find(name);
            return it == table.end() ? nullptr : it->second.get();
        }
        template <typename M, typename F>
        [[nodiscard]] Found<M> find(void* self, const F& here) const
        {
            if (const M* found = here(*this))
                return {found, self};
            for (const auto& base : bases_)
                if (auto found = base.type->find<M>(self == nullptr ? nullptr : base.cast(self), here))
                    return found;
            return {};
        }
        const std::type_info* info_;
        std::string name_;
        std::vector<Base> bases_;
        std::function<Object()> create_;
        std::optional<Constructor> constructor_;
        std::function<Value(const std::string&)> fromText_;
        Table<std::shared_ptr<const Member>> members_;
        Table<Method> methods_;
        Table<Field> fields_;
        Table<Attached> attached_;
        Table<Value> constants_;
        Table<const Type* (*)()> nested_;
        std::string defaultProperty_;
    };

    template <typename C>
    class TypeBuilder;

    /// Describes a class template: a specialization has `static void apply(TypeBuilder<X<T>>&)`.
    /// The ones for the controls are in CNAUI/fxml/ControlTypes.hpp.
    template <typename C>
    struct Description
    {
    };

    /// All described classes.
    class TypeRegistry
    {
    public:
        /// Describes class C under a name, by which FXML finds it. If C is a base class of others,
        /// add it first.
        template <typename C>
        static TypeBuilder<C> add(std::string name)
        {
            auto& type = entry(typeid(C));
            rename(type, std::move(name));
            return TypeBuilder<C>(type);
        }
        /// The description of C, which may still be empty.
        template <typename C>
        [[nodiscard]] static const Type& get()
        {
            if constexpr (requires(TypeBuilder<C>& builder) { Description<C>::apply(builder); })
            {
                static const bool described = [] {
                    TypeBuilder<C> builder(entry(typeid(C)));
                    Description<C>::apply(builder);
                    return true;
                }();
                (void)described;
            }
            return entry(typeid(C));
        }
        /// Null if there is no class of this name. `cnaui.` may stand for `javafx.`.
        [[nodiscard]] static const Type* find(const std::string& name);
        /// Null if nobody has described the class.
        [[nodiscard]] static const Type* described(const std::type_info& info);

    private:
        template <typename C>
        friend class TypeBuilder;
        [[nodiscard]] static Type& entry(const std::type_info& info);
        static void rename(Type& type, std::string name);
    };

    template <typename T>
    [[nodiscard]] Object makeObject(std::shared_ptr<T> pointer)
    {
        if constexpr (std::is_polymorphic_v<T>)
            if (pointer)
                if (const auto* exact = TypeRegistry::described(typeid(*pointer)))
                {
                    void* whole = dynamic_cast<void*>(pointer.get());
                    return Object(std::shared_ptr<void>(std::move(pointer), whole), *exact);
                }
        return pointer ? Object(std::move(pointer), TypeRegistry::get<T>()) : Object();
    }

    namespace detail
    {
        template <typename T>
        [[nodiscard]] Value toValue(const T& value)
        {
            if constexpr (IsShared<T>::value)
            {
                if constexpr (std::is_const_v<typename T::element_type>)
                    return value;
                else
                    return value ? Value(makeObject(value)) : Value();
            }
            else
                return value;
        }

        template <typename T>
        class PropertyMember final : public Member
        {
        public:
            using Locate = std::function<beans::property::Property<T>&(void*)>;
            explicit PropertyMember(Locate locate) : locate_(std::move(locate)) {}
            [[nodiscard]] Value get(void* self) const override { return toValue<T>(locate_(self).getValue()); }
            void set(void* self, const Value& value) const override { locate_(self).setValue(convert<T>(value)); }
            [[nodiscard]] bool isHandler() const override { return IsHandler<T>::value; }
            [[nodiscard]] util::Subscription observe(void* self, std::function<void()> action) const override
            {
                return locate_(self).addListener(beans::value::ChangeListener<T>([action = std::move(action)](const auto&, const T&, const T&) { action(); }));
            }
            [[nodiscard]] void* propertyOf(void* self, const std::type_info& valueType) const override { return valueType == typeid(T) ? &locate_(self) : nullptr; }
            [[nodiscard]] std::string text(void* self) const override
            {
                // As measured in JavaFX 21 (ErasedCellLab): numbers as Java writes them, an object by its toString(), null
                // as no text.
                const T& value = locate_(self).getValue();
                if constexpr (std::is_arithmetic_v<T> || std::is_same_v<T, std::string>)
                    return Member::text(self);
                else if constexpr (requires { { value.toString() } -> std::convertible_to<std::string>; } || requires { { value->toString() } -> std::convertible_to<std::string>; } ||
                                   requires(std::ostream& out) { out << value; })
                    return cnaui::detail::itemText(value);
                else
                    return Member::text(self);
            }

        private:
            Locate locate_;
        };

        template <typename T>
        class ListMember final : public Member
        {
        public:
            using Locate = std::function<collections::ObservableList<T>&(void*)>;
            explicit ListMember(Locate locate) : locate_(std::move(locate)) {}
            [[nodiscard]] Value get(void* self) const override { return &locate_(self); }
            /// Replaces the elements by those of a list.
            void set(void* self, const Value& value) const override
            {
                const auto* values = std::any_cast<std::vector<Value>>(&value);
                if (values == nullptr)
                    conversionFailed(value, typeid(std::vector<T>));
                std::vector<T> items;
                for (const auto& each : *values)
                    items.push_back(convert<T>(each));
                locate_(self).setAll(std::move(items));
            }
            [[nodiscard]] bool isList() const override { return true; }
            void add(void* self, const Value& value) const override { locate_(self).add(convert<T>(value)); }

        private:
            Locate locate_;
        };

        template <typename T>
        class ValueMember final : public Member
        {
        public:
            using Read = std::function<T(void*)>;
            using Write = std::function<void(void*, T)>;
            explicit ValueMember(Read read, Write write = nullptr) : read_(std::move(read)), write_(std::move(write)) {}
            [[nodiscard]] Value get(void* self) const override { return read_ ? toValue<T>(read_(self)) : Value(); }
            void set(void* self, const Value& value) const override { write_ ? write_(self, convert<T>(value)) : Member::set(self, value); }

        private:
            Read read_;
            Write write_;
        };
    }

    /// Fills the description of class C.
    template <typename C>
    class TypeBuilder
    {
    public:
        explicit TypeBuilder(Type& type) : type_(&type)
        {
            if constexpr (std::is_default_constructible_v<C> && !std::is_abstract_v<C>)
                type_->create_ = [] { return makeObject(std::make_shared<C>()); };
        }

        TypeBuilder& name(std::string name)
        {
            type_->name_ = std::move(name);
            return *this;
        }
        template <typename B>
            requires std::derived_from<C, B>
        TypeBuilder& base()
        {
            const auto& type = TypeRegistry::get<B>();
            if (std::ranges::none_of(type_->bases_, [&](const Type::Base& b) { return b.type == &type; }))
                type_->bases_.push_back({&type, [](void* self) -> void* { return static_cast<B*>(static_cast<C*>(self)); }});
            return *this;
        }

        /// A property, given by the function that returns it: `&Person::nameProperty`.
        template <typename F>
        TypeBuilder& property(std::string name, F accessor)
        {
            using T = std::remove_cvref_t<decltype(std::invoke(accessor, std::declval<C&>()).getValue())>;
            return put(std::move(name), std::make_shared<detail::PropertyMember<T>>([accessor](void* self) -> beans::property::Property<T>& { return std::invoke(accessor, *static_cast<C*>(self)); }));
        }
        /// An ObservableList, given by the function that returns it.
        template <typename F>
        TypeBuilder& list(std::string name, F accessor)
        {
            using T = std::remove_cvref_t<decltype(std::invoke(accessor, std::declval<C&>()).get(0))>;
            return put(std::move(name), std::make_shared<detail::ListMember<T>>([accessor](void* self) -> collections::ObservableList<T>& { return std::invoke(accessor, *static_cast<C*>(self)); }));
        }
        /// Something that is not a property: a member variable or a function to read it, and perhaps
        /// one to change it.
        template <typename F>
        TypeBuilder& value(std::string name, F reader)
        {
            using T = std::remove_cvref_t<decltype(std::invoke(reader, std::declval<C&>()))>;
            return put(std::move(name), std::make_shared<detail::ValueMember<T>>([reader](void* self) -> T { return std::invoke(reader, *static_cast<C*>(self)); }));
        }
        template <typename T, typename F>
        TypeBuilder& setter(std::string name, F writer)
        {
            return put(std::move(name), std::make_shared<detail::ValueMember<T>>(nullptr, [writer](void* self, T value) { std::invoke(writer, *static_cast<C*>(self), std::move(value)); }));
        }

        /// For controllers: a variable of type std::shared_ptr<...> that gets the object with this
        /// fx:id.
        template <typename T, typename B>
        TypeBuilder& field(std::string name, std::shared_ptr<T> B::* variable)
        {
            type_->fields_[std::move(name)] = {[]() -> const Type& { return TypeRegistry::get<T>(); }, [variable](void* self, const Object& object) {
                                                   auto pointer = object.as<T>();
                                                   if (!pointer)
                                                       conversionFailed(object, typeid(T));
                                                   static_cast<C*>(self)->*variable = std::move(pointer);
                                               },
                                               {}};
            return *this;
        }
        /// The same for a variable that does not own the object. Use it for the root, which owns the
        /// controller.
        template <typename T, typename B>
        TypeBuilder& field(std::string name, std::weak_ptr<T> B::* variable)
        {
            type_->fields_[std::move(name)] = {[]() -> const Type& { return TypeRegistry::get<T>(); }, [variable](void* self, const Object& object) {
                                                   auto pointer = object.as<T>();
                                                   if (!pointer)
                                                       conversionFailed(object, typeid(T));
                                                   static_cast<C*>(self)->*variable = pointer;
                                               },
                                               {}};
            return *this;
        }
        /// For controllers: a variable of text. FXML puts the location of the document into one named `location`,
        /// as JavaFX puts its URL into an `@FXML URL location`.
        template <typename B>
        TypeBuilder& field(std::string name, std::string B::* variable)
        {
            type_->fields_[std::move(name)] = {[]() -> const Type& { return TypeRegistry::get<std::string>(); }, {},
                                               [variable](void* self, const std::string& text) { static_cast<C*>(self)->*variable = text; }};
            return *this;
        }
        /// For controllers: a function without parameters or with an event, for `onAction="#name"`.
        template <typename B>
        TypeBuilder& method(std::string name, void (B::*function)())
        {
            type_->methods_[std::move(name)] = [function](void* self, event::Event*) { (static_cast<C*>(self)->*function)(); };
            return *this;
        }
        template <typename B, typename E>
            requires std::derived_from<std::remove_cvref_t<E>, event::Event>
        TypeBuilder& method(std::string name, void (B::*function)(E))
        {
            type_->methods_[std::move(name)] = [function](void* self, event::Event* event) {
                auto* typed = dynamic_cast<std::remove_cvref_t<E>*>(event);
                if (typed == nullptr)
                    throw std::invalid_argument("The method takes another class of events");
                (static_cast<C*>(self)->*function)(*typed);
            };
            return *this;
        }

        /// The property that the content of the element belongs to.
        TypeBuilder& defaultProperty(std::string name)
        {
            type_->defaultProperty_ = std::move(name);
            return *this;
        }
        TypeBuilder& constant(std::string name, Value value)
        {
            type_->constants_[std::move(name)] = std::move(value);
            return *this;
        }
        /// A setting that a class keeps for other objects, such as `GridPane.rowIndex`.
        template <typename N, typename T, typename F>
        TypeBuilder& attached(std::string name, F writer)
        {
            type_->attached_[std::move(name)] = [writer](const Object& object, const Value& value) {
                const auto node = object.as<N>();
                if (!node)
                    conversionFailed(object, typeid(N));
                writer(node, convert<T>(value));
            };
            return *this;
        }
        /// Makes objects or values from named arguments. Those in @p lists have several values.
        template <typename F>
        TypeBuilder& constructor(std::vector<std::string> arguments, F make, std::vector<std::string> lists = {})
        {
            type_->constructor_ = {std::move(arguments), std::move(lists), [make](const Arguments& given) { return detail::toValue(make(given)); }};
            type_->create_ = nullptr;
            return *this;
        }
        /// Allows `fx:value` and content that is text.
        TypeBuilder& readable()
        {
            type_->fromText_ = [](const std::string& text) -> Value { return fromText<C>(text); };
            return *this;
        }
        /// Inside of an element of this type, @p name means the type N.
        template <typename N>
        TypeBuilder& nested(std::string name)
        {
            type_->nested_[std::move(name)] = []() -> const Type* { return &TypeRegistry::get<N>(); };
            return *this;
        }

    private:
        TypeBuilder& put(std::string name, std::shared_ptr<const Member> member)
        {
            type_->members_[std::move(name)] = std::move(member);
            return *this;
        }
        Type* type_;
    };
}
