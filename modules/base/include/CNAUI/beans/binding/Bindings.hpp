// SPDX-License-Identifier: MIT
#pragma once

#include <algorithm>
#include <concepts>
#include <format>
#include <functional>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

#include "CNAUI/detail/JavaFormat.hpp"
#include "CNAUI/beans/binding/Binding.hpp"
#include "CNAUI/collections/ObservableList.hpp"
#include "CNAUI/collections/ObservableMap.hpp"
#include "CNAUI/collections/ObservableSet.hpp"

namespace cnaui::beans::binding::detail
{
    /// The type of the value at the end of a chain of select steps.
    template <typename Object, typename Step, typename... Rest>
    struct SelectResult
    {
        using Link = std::remove_reference_t<std::invoke_result_t<const Step&, Object&>>;
        using Held = std::decay_t<decltype(std::declval<Link&>().getValue())>;
        using type = typename SelectResult<typename Held::element_type, Rest...>::type;
    };
    template <typename Object, typename Step>
    struct SelectResult<Object, Step>
    {
        using Link = std::remove_reference_t<std::invoke_result_t<const Step&, Object&>>;
        using type = std::decay_t<decltype(std::declval<Link&>().getValue())>;
    };

    /// What a select binding follows: the observables of the chain and the objects that hold them, which it keeps alive.
    struct SelectChain
    {
        std::vector<Observable*> links;
        std::vector<std::shared_ptr<const void>> objects;
        template <typename O>
        void follow(const O& observable)
        {
            // Listening does not change the observable's value, hence the const_cast.
            links.push_back(const_cast<Observable*>(static_cast<const Observable*>(&observable))); // NOLINT(cppcoreguidelines-pro-type-const-cast)
        }
    };

    /// Walks a chain from an object to the observable at its end; none where a link holds no object.
    template <typename Object, typename Step, typename... Rest>
    auto selectWalk(Object& object, SelectChain& chain, const Step& step, const Rest&... rest)
    {
        auto& link = std::invoke(step, object);
        chain.follow(link);
        if constexpr (sizeof...(Rest) == 0)
            return &link;
        else
        {
            using End = decltype(selectWalk(*link.getValue(), chain, rest...));
            const auto next = link.getValue();
            if (!next)
                return End(nullptr);
            chain.objects.push_back(next);
            return selectWalk(*next, chain, rest...);
        }
    }

    /// Follows the links of a chain as they are when it is computed.
    template <typename T>
    class SelectBinding final : public Binding<T>
    {
    public:
        explicit SelectBinding(std::function<std::optional<T>(SelectChain&)> walk) : walk_(std::move(walk)) {}

    protected:
        [[nodiscard]] T computeValue() const override
        {
            SelectChain chain;
            auto value = walk_(chain);
            links_.clear();
            for (auto* link : chain.links)
                links_.emplace_back(link->subscribe([this] { const_cast<SelectBinding*>(this)->invalidate(); })); // NOLINT(cppcoreguidelines-pro-type-const-cast)
            objects_ = std::move(chain.objects);
            return value ? std::move(*value) : T();
        }

    private:
        std::function<std::optional<T>(SelectChain&)> walk_;
        mutable std::vector<util::ScopedSubscription> links_;
        mutable std::vector<std::shared_ptr<const void>> objects_;
    };
}

namespace cnaui::beans::binding
{
    template <typename T>
    concept Numeric = std::is_arithmetic_v<T> && !std::is_same_v<T, bool>;

    /// Factory functions for bindings; the counterpart of `javafx.beans.binding.Bindings`.
    ///
    /// The dependencies given to the create functions are the observables whose invalidation must
    /// recompute the value. The function should read only those: anything else it captures by
    /// reference has to outlive the binding.
    class Bindings
    {
    public:
        Bindings() = delete;

        template <typename F, typename... Dependency>
        [[nodiscard]] static auto createObjectBinding(F compute, const Dependency&... dependencies)
        {
            using T = std::decay_t<std::invoke_result_t<F&>>;
            return Binding<T>::create(std::move(compute), {static_cast<const Observable*>(&dependencies)...});
        }
        template <typename F, typename... D>
        [[nodiscard]] static BindingPtr<double> createDoubleBinding(F f, const D&... d) { return make<double>(std::move(f), d...); }
        template <typename F, typename... D>
        [[nodiscard]] static BindingPtr<float> createFloatBinding(F f, const D&... d) { return make<float>(std::move(f), d...); }
        template <typename F, typename... D>
        [[nodiscard]] static BindingPtr<int> createIntegerBinding(F f, const D&... d) { return make<int>(std::move(f), d...); }
        template <typename F, typename... D>
        [[nodiscard]] static BindingPtr<long long> createLongBinding(F f, const D&... d) { return make<long long>(std::move(f), d...); }
        template <typename F, typename... D>
        [[nodiscard]] static BindingPtr<bool> createBooleanBinding(F f, const D&... d) { return make<bool>(std::move(f), d...); }
        template <typename F, typename... D>
        [[nodiscard]] static BindingPtr<std::string> createStringBinding(F f, const D&... d) { return make<std::string>(std::move(f), d...); }
        /// The value at the end of a chain of properties, a.b.c, as `Bindings.select` of JavaFX 21 gives it
        /// (tools/javafx-probes/SelectLab): each step takes the object that the step before holds and gives a property of
        /// it, `&Person::addressProperty`; the binding follows every link, and where one holds no object it has the
        /// default value of its type, where JavaFX has null. JavaFX names the properties by strings and finds them by
        /// reflection; here the steps are typed.
        template <typename Root, typename... Steps>
        [[nodiscard]] static auto select(const value::ObservableValue<std::shared_ptr<Root>>& root, Steps... steps)
        {
            using T = typename detail::SelectResult<Root, Steps...>::type;
            return selectAs<T>(root, std::move(steps)...);
        }
        /// The same from an object.
        template <typename Root, typename... Steps>
        [[nodiscard]] static auto select(std::shared_ptr<Root> root, Steps... steps)
        {
            using T = typename detail::SelectResult<Root, Steps...>::type;
            return selectFrom<T>(std::move(root), std::move(steps)...);
        }
        /// `select` for the types of JavaFX's selectBoolean, selectDouble, selectFloat, selectInteger, selectLong and
        /// selectString: false, 0 or an empty text where a link holds no object (JavaFX's selectString gives null there).
        template <typename Root, typename... Steps>
        [[nodiscard]] static BindingPtr<bool> selectBoolean(const value::ObservableValue<std::shared_ptr<Root>>& root, Steps... steps) { return selectAs<bool>(root, std::move(steps)...); }
        template <typename Root, typename... Steps>
        [[nodiscard]] static BindingPtr<double> selectDouble(const value::ObservableValue<std::shared_ptr<Root>>& root, Steps... steps) { return selectAs<double>(root, std::move(steps)...); }
        template <typename Root, typename... Steps>
        [[nodiscard]] static BindingPtr<float> selectFloat(const value::ObservableValue<std::shared_ptr<Root>>& root, Steps... steps) { return selectAs<float>(root, std::move(steps)...); }
        template <typename Root, typename... Steps>
        [[nodiscard]] static BindingPtr<int> selectInteger(const value::ObservableValue<std::shared_ptr<Root>>& root, Steps... steps) { return selectAs<int>(root, std::move(steps)...); }
        template <typename Root, typename... Steps>
        [[nodiscard]] static BindingPtr<long long> selectLong(const value::ObservableValue<std::shared_ptr<Root>>& root, Steps... steps) { return selectAs<long long>(root, std::move(steps)...); }
        template <typename Root, typename... Steps>
        [[nodiscard]] static BindingPtr<std::string> selectString(const value::ObservableValue<std::shared_ptr<Root>>& root, Steps... steps) { return selectAs<std::string>(root, std::move(steps)...); }

        /// Combines two values with a function.
        template <typename A, typename B, typename F>
        [[nodiscard]] static auto combine(const value::ObservableValue<A>& a, const value::ObservableValue<B>& b, F f)
        {
            return createObjectBinding([&a, &b, f = std::move(f)] { return f(a.getValue(), b.getValue()); }, a, b);
        }
        /// Transforms one value with a function (`ObservableValue.map`).
        template <typename A, typename F>
        [[nodiscard]] static auto map(const value::ObservableValue<A>& a, F f)
        {
            return createObjectBinding([&a, f = std::move(f)] { return f(a.getValue()); }, a);
        }

        template <Numeric A, Numeric B>
        [[nodiscard]] static auto add(const value::ObservableValue<A>& a, const value::ObservableValue<B>& b)
        {
            return combine(a, b, [](A x, B y) { return addValues(x, y); });
        }
        template <Numeric A, Numeric B>
        [[nodiscard]] static auto subtract(const value::ObservableValue<A>& a, const value::ObservableValue<B>& b)
        {
            return combine(a, b, [](A x, B y) { return subtractValues(x, y); });
        }
        template <Numeric A, Numeric B>
        [[nodiscard]] static auto multiply(const value::ObservableValue<A>& a, const value::ObservableValue<B>& b)
        {
            return combine(a, b, [](A x, B y) { return multiplyValues(x, y); });
        }
        /// Integer division by zero throws std::domain_error when the value is computed.
        template <Numeric A, Numeric B>
        [[nodiscard]] static auto divide(const value::ObservableValue<A>& a, const value::ObservableValue<B>& b)
        {
            return combine(a, b, [](A x, B y) { return divideValues(x, y); });
        }
        template <Numeric A, Numeric B>
        [[nodiscard]] static auto max(const value::ObservableValue<A>& a, const value::ObservableValue<B>& b)
        {
            using C = std::common_type_t<A, B>;
            return combine(a, b, [](A x, B y) { return std::max<C>(static_cast<C>(x), static_cast<C>(y)); });
        }
        template <Numeric A, Numeric B>
        [[nodiscard]] static auto min(const value::ObservableValue<A>& a, const value::ObservableValue<B>& b)
        {
            using C = std::common_type_t<A, B>;
            return combine(a, b, [](A x, B y) { return std::min<C>(static_cast<C>(x), static_cast<C>(y)); });
        }

        /// The same with a constant on either side. The kind of the result is that of JavaFX (BindingsConstantLab): the
        /// wider of the two, as std::common_type gives it.
        /// @{
        template <Numeric A, Numeric B>
        [[nodiscard]] static auto add(const value::ObservableValue<A>& a, B b)
        {
            return map(a, [b](A x) { return addValues(x, b); });
        }
        template <Numeric A, Numeric B>
        [[nodiscard]] static auto add(A a, const value::ObservableValue<B>& b)
        {
            return map(b, [a](B y) { return addValues(a, y); });
        }
        template <Numeric A, Numeric B>
        [[nodiscard]] static auto subtract(const value::ObservableValue<A>& a, B b)
        {
            return map(a, [b](A x) { return subtractValues(x, b); });
        }
        template <Numeric A, Numeric B>
        [[nodiscard]] static auto subtract(A a, const value::ObservableValue<B>& b)
        {
            return map(b, [a](B y) { return subtractValues(a, y); });
        }
        template <Numeric A, Numeric B>
        [[nodiscard]] static auto multiply(const value::ObservableValue<A>& a, B b)
        {
            return map(a, [b](A x) { return multiplyValues(x, b); });
        }
        template <Numeric A, Numeric B>
        [[nodiscard]] static auto multiply(A a, const value::ObservableValue<B>& b)
        {
            return map(b, [a](B y) { return multiplyValues(a, y); });
        }
        /// Integer division by zero throws std::domain_error when the value is computed.
        template <Numeric A, Numeric B>
        [[nodiscard]] static auto divide(const value::ObservableValue<A>& a, B b)
        {
            return map(a, [b](A x) { return divideValues(x, b); });
        }
        template <Numeric A, Numeric B>
        [[nodiscard]] static auto divide(A a, const value::ObservableValue<B>& b)
        {
            return map(b, [a](B y) { return divideValues(a, y); });
        }
        template <Numeric A, Numeric B>
        [[nodiscard]] static auto max(const value::ObservableValue<A>& a, B b)
        {
            using C = std::common_type_t<A, B>;
            return map(a, [b](A x) { return std::max<C>(static_cast<C>(x), static_cast<C>(b)); });
        }
        template <Numeric A, Numeric B>
        [[nodiscard]] static auto max(A a, const value::ObservableValue<B>& b)
        {
            using C = std::common_type_t<A, B>;
            return map(b, [a](B y) { return std::max<C>(static_cast<C>(a), static_cast<C>(y)); });
        }
        template <Numeric A, Numeric B>
        [[nodiscard]] static auto min(const value::ObservableValue<A>& a, B b)
        {
            using C = std::common_type_t<A, B>;
            return map(a, [b](A x) { return std::min<C>(static_cast<C>(x), static_cast<C>(b)); });
        }
        template <Numeric A, Numeric B>
        [[nodiscard]] static auto min(A a, const value::ObservableValue<B>& b)
        {
            using C = std::common_type_t<A, B>;
            return map(b, [a](B y) { return std::min<C>(static_cast<C>(a), static_cast<C>(y)); });
        }
        /// @}

        template <typename T>
        [[nodiscard]] static BindingPtr<bool> equal(const value::ObservableValue<T>& a, const value::ObservableValue<T>& b)
        {
            return combine(a, b, [](const T& x, const T& y) { return x == y; });
        }
        template <typename T>
        [[nodiscard]] static BindingPtr<bool> notEqual(const value::ObservableValue<T>& a, const value::ObservableValue<T>& b)
        {
            return combine(a, b, [](const T& x, const T& y) { return !(x == y); });
        }

        /// With a constant. @{
        template <typename T, typename U>
            requires(!std::is_base_of_v<Observable, U>)
        [[nodiscard]] static BindingPtr<bool> equal(const value::ObservableValue<T>& a, const U& b) { return a.isEqualTo(b); }
        template <typename T, typename U>
            requires(!std::is_base_of_v<Observable, U>)
        [[nodiscard]] static BindingPtr<bool> notEqual(const value::ObservableValue<T>& a, const U& b) { return a.isNotEqualTo(b); }
        /// @}
        /// Whether two numbers differ by at most @p epsilon. @{
        template <Numeric A, Numeric E>
        [[nodiscard]] static BindingPtr<bool> equal(const value::ObservableValue<A>& a, const value::ObservableValue<A>& b, E epsilon)
        {
            return combine(a, b, [epsilon](A x, A y) { return std::abs(static_cast<double>(x) - static_cast<double>(y)) <= static_cast<double>(epsilon); });
        }
        template <Numeric A, Numeric B, Numeric E>
        [[nodiscard]] static BindingPtr<bool> equal(const value::ObservableValue<A>& a, B b, E epsilon)
        {
            return map(a, [b, epsilon](A x) { return std::abs(static_cast<double>(x) - static_cast<double>(b)) <= static_cast<double>(epsilon); });
        }
        template <Numeric A, typename B, Numeric E>
        [[nodiscard]] static BindingPtr<bool> notEqual(const value::ObservableValue<A>& a, const B& b, E epsilon) { return equal(a, b, epsilon)->map([](bool same) { return !same; }); }
        /// @}

#define CNAUI_DETAIL_COMPARISON(name, op)                                                                           \
    template <typename T, typename U>                                                                               \
    [[nodiscard]] static BindingPtr<bool> name(const value::ObservableValue<T>& a, const U& b) { return a.op(b); }
        CNAUI_DETAIL_COMPARISON(greaterThan, greaterThan)
        CNAUI_DETAIL_COMPARISON(greaterThanOrEqual, greaterThanOrEqualTo)
        CNAUI_DETAIL_COMPARISON(lessThan, lessThan)
        CNAUI_DETAIL_COMPARISON(lessThanOrEqual, lessThanOrEqualTo)
#undef CNAUI_DETAIL_COMPARISON
        template <Numeric A>
        [[nodiscard]] static auto negate(const value::ObservableValue<A>& a) { return a.negate(); }
        /// Compares ASCII letters without regard to case.
        [[nodiscard]] static BindingPtr<bool> equalIgnoreCase(const value::ObservableValue<std::string>& a, const value::ObservableValue<std::string>& b)
        {
            return combine(a, b, sameText);
        }
        [[nodiscard]] static BindingPtr<bool> notEqualIgnoreCase(const value::ObservableValue<std::string>& a, const value::ObservableValue<std::string>& b)
        {
            return combine(a, b, [](const std::string& x, const std::string& y) { return !sameText(x, y); });
        }
        /// For pointers and optionals.
        template <typename T>
        [[nodiscard]] static BindingPtr<bool> isNull(const value::ObservableValue<T>& a) { return map(a, [](const T& x) { return !x; }); }
        template <typename T>
        [[nodiscard]] static BindingPtr<bool> isNotNull(const value::ObservableValue<T>& a) { return map(a, [](const T& x) { return static_cast<bool>(x); }); }
        /// Text as by Binding::asString().
        template <typename T>
        [[nodiscard]] static BindingPtr<std::string> convert(const value::ObservableValue<T>& a) { return a.asString(); }
        [[nodiscard]] static BindingPtr<int> length(const value::ObservableValue<std::string>& a) { return map(a, [](const std::string& x) { return static_cast<int>(x.size()); }); }

        /// @name For observable texts, lists, maps and sets
        /// @{
        template <typename C>
        [[nodiscard]] static BindingPtr<bool> isEmpty(const C& c)
        {
            if constexpr (requires { c.length(); })
                return c.isEmpty();
            else
                return createBooleanBinding([&c] { return c.isEmpty(); }, c);
        }
        template <typename C>
        [[nodiscard]] static BindingPtr<bool> isNotEmpty(const C& c) { return not_(*isEmpty(c)); }
        template <typename C>
        [[nodiscard]] static BindingPtr<int> size(const C& c) { return createIntegerBinding([&c] { return c.size(); }, c); }
        /// The element at an index of a list, or the value of a key of a map; empty when there is none.
        template <typename C, typename K>
        [[nodiscard]] static auto valueAt(const C& c, K key)
        {
            if constexpr (requires { c.containsKey(key); })
                return createObjectBinding([&c, key = std::move(key)] {
                    const auto* found = c.get(key);
                    return found ? std::optional(*found) : std::nullopt; }, c);
            else
                return createObjectBinding([&c, key] { return key >= 0 && key < c.size() ? std::optional(c.get(key)) : std::nullopt; }, c);
        }
        /// Keeps @p target equal to @p source; ends when the subscription does.
        template <typename T>
        static util::Subscription bindContent(collections::ObservableList<T>& target, collections::ObservableList<T>& source)
        {
            target.setAll(source.asVector());
            return source.addListener([&target](typename collections::ObservableList<T>::Change& change) { target.setAll(change.getList().asVector()); });
        }
        template <typename T>
        static util::Subscription bindContent(collections::ObservableSet<T>& target, collections::ObservableSet<T>& source)
        {
            copyContent(target, source);
            return source.addListener([&target](const typename collections::ObservableSet<T>::Change& change) { apply(target, change); });
        }
        template <typename K, typename V>
        static util::Subscription bindContent(collections::ObservableMap<K, V>& target, collections::ObservableMap<K, V>& source)
        {
            copyContent(target, source);
            return source.addListener([&target](const typename collections::ObservableMap<K, V>::Change& change) { apply(target, change); });
        }
        /// Gives @p a the content of @p b and keeps both equal until the subscription ends.
        template <typename T>
        static util::Subscription bindContentBidirectional(collections::ObservableList<T>& a, collections::ObservableList<T>& b)
        {
            using Change = typename collections::ObservableList<T>::Change;
            a.setAll(b.asVector());
            const auto follow = [busy = std::make_shared<bool>(false)](collections::ObservableList<T>& other) {
                return [&other, busy](Change& change) { once(*busy, [&] { other.setAll(change.getList().asVector()); }); };
            };
            return a.addListener(follow(b)).and_(b.addListener(follow(a)));
        }
        template <typename T>
        static util::Subscription bindContentBidirectional(collections::ObservableSet<T>& a, collections::ObservableSet<T>& b)
        {
            return bindBoth(a, b);
        }
        template <typename K, typename V>
        static util::Subscription bindContentBidirectional(collections::ObservableMap<K, V>& a, collections::ObservableMap<K, V>& b)
        {
            return bindBoth(a, b);
        }
        /// @}

        /// Text from a pattern of java.util.Formatter, as in JavaFX ("%d of %d"), or of std::format ("{} of {}"), which
        /// is taken for one if it has braces. Observable arguments are read again when they change. A pattern of Java
        /// that does not fit its arguments throws std::invalid_argument at once.
        template <typename... Part>
        [[nodiscard]] static BindingPtr<std::string> format(std::string pattern, const Part&... parts)
        {
            std::vector<const Observable*> dependencies;
            (addDependency(dependencies, parts), ...);
            if (cnaui::detail::isJavaFormat(pattern))
            {
                auto compute = [pattern = std::move(pattern), ... read = valueReader(parts)] {
                    return cnaui::detail::javaFormat(pattern, std::vector<cnaui::detail::FormatArgument>{formatArgument(read())...});
                };
                (void)compute();
                return Binding<std::string>::create(std::move(compute), dependencies);
            }
            return Binding<std::string>::create(
                [pattern = std::move(pattern), ... read = valueReader(parts)] {
                    return [&](const auto&... values) { return std::vformat(pattern, std::make_format_args(values...)); }(read()...);
                },
                dependencies);
        }

        [[nodiscard]] static BindingPtr<bool> and_(const value::ObservableValue<bool>& a, const value::ObservableValue<bool>& b)
        {
            return combine(a, b, [](bool x, bool y) { return x && y; });
        }
        [[nodiscard]] static BindingPtr<bool> or_(const value::ObservableValue<bool>& a, const value::ObservableValue<bool>& b)
        {
            return combine(a, b, [](bool x, bool y) { return x || y; });
        }
        [[nodiscard]] static BindingPtr<bool> not_(const value::ObservableValue<bool>& a)
        {
            return map(a, [](bool x) { return !x; });
        }

        /// The same for results of other expressions, which are pointers. @{
#define CNAUI_BINDINGS_POINTER_FORM(name)                                                                                  \
    template <typename A, typename B>                                                                                      \
        requires(requires(const A& a) { a->getValue(); } || requires(const B& b) { b->getValue(); })                     \
    [[nodiscard]] static auto name(const A& a, const B& b)                                                                 \
    {                                                                                                                      \
        return name(observable(a), observable(b));                                                                         \
    }
        CNAUI_BINDINGS_POINTER_FORM(add)
        CNAUI_BINDINGS_POINTER_FORM(subtract)
        CNAUI_BINDINGS_POINTER_FORM(multiply)
        CNAUI_BINDINGS_POINTER_FORM(divide)
        CNAUI_BINDINGS_POINTER_FORM(max)
        CNAUI_BINDINGS_POINTER_FORM(min)
#undef CNAUI_BINDINGS_POINTER_FORM
        template <typename A, typename B>
            requires(requires(const A& a) { a->getValue(); } || requires(const B& b) { b->getValue(); })
        [[nodiscard]] static BindingPtr<bool> and_(const A& a, const B& b) { return and_(observable(a), observable(b)); }
        template <typename A, typename B>
            requires(requires(const A& a) { a->getValue(); } || requires(const B& b) { b->getValue(); })
        [[nodiscard]] static BindingPtr<bool> or_(const A& a, const B& b) { return or_(observable(a), observable(b)); }
        template <typename A>
            requires requires(const A& a) { a->getValue(); }
        [[nodiscard]] static BindingPtr<bool> not_(const A& a) { return not_(*a); }
        /// @}
        /// @internal The observable that a pointer refers to, or the argument itself.
        template <typename X>
        [[nodiscard]] static decltype(auto) observable(const X& x)
        {
            if constexpr (requires { x->getValue(); })
                return (*x);
            else
                return (x);
        }

        /// Text made of values and observables, updated when any observable changes.
        template <typename... Part>
        [[nodiscard]] static BindingPtr<std::string> concat(const Part&... parts)
        {
            std::vector<const Observable*> dependencies;
            (addDependency(dependencies, parts), ...);
            return Binding<std::string>::create(
                [... readers = reader(parts)] { return (std::string() + ... + readers()); }, dependencies);
        }

        /// Keeps two properties equal in both directions.
        template <typename A, typename B>
        static void bindBidirectional(A& a, B& b) { a.bindBidirectional(b); }
        /// A text and a value of another type.
        template <typename A, typename B, typename Converter>
        static void bindBidirectional(A& text, B& value, Converter converter) { text.bindBidirectional(value, std::move(converter)); }
        template <typename A, typename B>
        static void unbindBidirectional(A& a, B& b) { a.unbindBidirectional(b); }

        /// `when(condition).then(a).otherwise(b)`.
        [[nodiscard]] static auto when(const value::ObservableValue<bool>& condition);
        /// With the result of an expression, which is a pointer.
        template <typename Condition>
            requires requires(const Condition& c) { c->getValue(); }
        [[nodiscard]] static auto when(const Condition& condition);

        template <typename T>
        [[nodiscard]] static std::string textOf(const T& value)
        {
            if constexpr (std::is_convertible_v<const T&, std::string>)
                return value;
            else if constexpr (std::is_same_v<T, bool>)
                return value ? "true" : "false";
            else if constexpr (std::is_same_v<T, double> || std::is_same_v<T, float>)
                return cnaui::detail::javaText(value); // "3.0", as in Java; Java has no long double
            else if constexpr (std::is_arithmetic_v<T>)
                return std::format("{}", value);
            else
                return cnaui::detail::valueText(value); // also a collection: "[a, b]", as Java writes it
        }
        /// @internal
        template <typename T>
        [[nodiscard]] static cnaui::detail::FormatArgument formatArgument(const T& value)
        {
            if constexpr (std::is_same_v<T, bool>)
                return value;
            else if constexpr (std::is_integral_v<T>)
                return static_cast<long long>(value);
            else if constexpr (std::is_floating_point_v<T>)
                return static_cast<double>(value);
            else
                return textOf(value);
        }

        /// Arithmetic as Java's: integers wrap around when they overflow (Integer.MAX_VALUE + 1 is Integer.MIN_VALUE), which in
        /// C++ would be undefined for signed integers, so they are computed as unsigned numbers and turned back.
        /// @{
        template <typename A, typename B>
        [[nodiscard]] static auto addValues(A x, B y)
        {
            return wrapped<std::common_type_t<A, B>>(x, y, [](auto u, auto v) { return u + v; }, [](auto u, auto v) { return u + v; });
        }
        template <typename A, typename B>
        [[nodiscard]] static auto subtractValues(A x, B y)
        {
            return wrapped<std::common_type_t<A, B>>(x, y, [](auto u, auto v) { return u - v; }, [](auto u, auto v) { return u - v; });
        }
        template <typename A, typename B>
        [[nodiscard]] static auto multiplyValues(A x, B y)
        {
            return wrapped<std::common_type_t<A, B>>(x, y, [](auto u, auto v) { return u * v; }, [](auto u, auto v) { return u * v; });
        }
        template <typename A>
        [[nodiscard]] static A negateValue(A x)
        {
            if constexpr (std::is_integral_v<A>)
                return static_cast<A>(0ULL - static_cast<unsigned long long>(x));
            else
                return -x;
        }
        /// Integer division by zero throws std::domain_error; the least integer divided by -1 is itself, as in Java.
        template <typename A, typename B>
        [[nodiscard]] static auto divideValues(A x, B y)
        {
            using C = std::common_type_t<A, B>;
            if constexpr (std::is_integral_v<C>)
            {
                if (y == 0)
                    throw std::domain_error("Division by zero in a binding");
                if constexpr (std::is_signed_v<C>)
                    if (static_cast<C>(y) == C(-1))
                        return negateValue(static_cast<C>(x));
                return static_cast<C>(static_cast<C>(x) / static_cast<C>(y));
            }
            else
                return static_cast<C>(x / y);
        }
        /// @}

    private:
        template <typename C, typename A, typename B, typename Integers, typename Others>
        [[nodiscard]] static C wrapped(A x, B y, Integers integers, Others others)
        {
            if constexpr (std::is_integral_v<C>)
                return static_cast<C>(integers(static_cast<unsigned long long>(static_cast<C>(x)), static_cast<unsigned long long>(static_cast<C>(y))));
            else
                return static_cast<C>(others(static_cast<C>(x), static_cast<C>(y)));
        }
        template <typename T, typename Root, typename... Steps>
        [[nodiscard]] static BindingPtr<T> selectAs(const value::ObservableValue<std::shared_ptr<Root>>& root, Steps... steps)
        {
            return std::make_shared<detail::SelectBinding<T>>([start = &root, steps...](detail::SelectChain& chain) -> std::optional<T> {
                chain.follow(*start);
                const auto object = start->getValue();
                if (!object)
                    return std::nullopt;
                chain.objects.push_back(object);
                const auto* end = detail::selectWalk(*object, chain, steps...);
                return end != nullptr ? std::optional<T>(static_cast<T>(end->getValue())) : std::nullopt;
            });
        }
        template <typename T, typename Root, typename... Steps>
        [[nodiscard]] static BindingPtr<T> selectFrom(std::shared_ptr<Root> root, Steps... steps)
        {
            return std::make_shared<detail::SelectBinding<T>>([root = std::move(root), steps...](detail::SelectChain& chain) -> std::optional<T> {
                if (!root)
                    return std::nullopt;
                const auto* end = detail::selectWalk(*root, chain, steps...);
                return end != nullptr ? std::optional<T>(static_cast<T>(end->getValue())) : std::nullopt;
            });
        }
        template <typename F>
        static void once(bool& busy, F action)
        {
            if (busy)
                return;
            busy = true;
            try
            {
                action();
            }
            catch (...)
            {
                busy = false;
                throw;
            }
            busy = false;
        }
        template <typename T, typename Change>
        static void apply(collections::ObservableSet<T>& target, const Change& change)
        {
            change.wasAdded() ? target.add(change.getElement()) : target.remove(change.getElement());
        }
        template <typename K, typename V, typename Change>
        static void apply(collections::ObservableMap<K, V>& target, const Change& change)
        {
            if (change.wasAdded())
                target.put(change.getKey(), change.getValueAdded());
            else
                target.remove(change.getKey());
        }
        template <typename T>
        static void copyContent(collections::ObservableSet<T>& target, const collections::ObservableSet<T>& source)
        {
            for (const auto& item : std::vector<T>(target.begin(), target.end()))
                if (!source.contains(item))
                    target.remove(item);
            for (const auto& item : source)
                target.add(item);
        }
        template <typename K, typename V>
        static void copyContent(collections::ObservableMap<K, V>& target, const collections::ObservableMap<K, V>& source)
        {
            for (const auto& [key, value] : std::vector<std::pair<K, V>>(target.begin(), target.end()))
                if (!source.containsKey(key))
                    target.remove(key);
            for (const auto& [key, value] : source)
                target.put(key, value);
        }
        template <typename Collection>
        static util::Subscription bindBoth(Collection& a, Collection& b)
        {
            copyContent(a, b);
            const auto follow = [busy = std::make_shared<bool>(false)](Collection& other) {
                return [&other, busy](const typename Collection::Change& change) { once(*busy, [&] { apply(other, change); }); };
            };
            return a.addListener(follow(b)).and_(b.addListener(follow(a)));
        }

        template <typename T, typename F, typename... D>
        [[nodiscard]] static BindingPtr<T> make(F f, const D&... d)
        {
            return Binding<T>::create([f = std::move(f)]() mutable { return static_cast<T>(f()); },
                                      {static_cast<const Observable*>(&d)...});
        }

        template <typename P>
        static void addDependency(std::vector<const Observable*>& out, const P& part)
        {
            if constexpr (std::is_base_of_v<Observable, P>)
                out.push_back(&part);
            else if constexpr (requires { typename P::element_type; })
                out.push_back(part.get());
        }
        [[nodiscard]] static bool sameText(const std::string& a, const std::string& b)
        {
            return std::ranges::equal(a, b, [](char x, char y) { return lower(x) == lower(y); });
        }
        [[nodiscard]] static constexpr char lower(char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c + ('a' - 'A')) : c; }
        template <typename P>
        [[nodiscard]] static auto valueReader(const P& part)
        {
            if constexpr (std::is_base_of_v<Observable, P>)
                return [&part] { return part.getValue(); };
            else if constexpr (requires { typename P::element_type; })
                return [raw = part.get()] { return raw->getValue(); };
            else if constexpr (std::is_convertible_v<const P&, std::string>)
                return [text = std::string(part)] { return text; };
            else
                return [part] { return part; };
        }
        template <typename P>
        [[nodiscard]] static std::function<std::string()> reader(const P& part)
        {
            if constexpr (std::is_base_of_v<Observable, P>)
                return [&part] { return textOf(part.getValue()); };
            else if constexpr (requires { typename P::element_type; })
                return [raw = part.get()] { return textOf(raw->getValue()); }; // owned by the dependencies
            else if constexpr (std::is_convertible_v<const P&, std::string>)
                return [text = std::string(part)] { return text; };
            else
                return [text = textOf(part)] { return text; };
        }
    };

    /// The condition part of `Bindings::when`. What follows `then` and `otherwise` is a value, an observable or a
    /// pointer to one, as the result of an expression is.
    class When
    {
    public:
        explicit When(const value::ObservableValue<bool>& condition) : condition_(&condition), owner_(condition.selfReference()) {}

        template <typename T>
        class Then
        {
        public:
            Then(const value::ObservableValue<bool>* condition, std::shared_ptr<const Observable> owner, std::function<T()> value, const Observable* source)
                : condition_(condition), owner_(std::move(owner)), value_(std::move(value)), source_(source)
            {
            }
            template <typename U>
            [[nodiscard]] BindingPtr<T> otherwise(const U& other) const
            {
                const Observable* source = nullptr;
                auto no = read<T>(other, source);
                std::vector<const Observable*> dependencies{condition_};
                for (const auto* each : {source_, source})
                    if (each != nullptr)
                        dependencies.push_back(each);
                return Binding<T>::create([when = condition_, yes = value_, no = std::move(no)] { return when->getValue() ? yes() : no(); }, dependencies);
            }

        private:
            const value::ObservableValue<bool>* condition_;
            std::shared_ptr<const Observable> owner_; ///< keeps a condition that is itself a binding
            std::function<T()> value_;
            const Observable* source_;
        };

        template <typename U>
        [[nodiscard]] auto then(const U& value) const
        {
            const Observable* source = nullptr;
            if constexpr (requires { value->getValue(); })
            {
                using T = std::remove_cvref_t<decltype(value->getValue())>;
                auto get = read<T>(value, source);
                return Then<T>(condition_, owner_, std::move(get), source);
            }
            else if constexpr (std::is_base_of_v<Observable, U>)
            {
                using T = typename U::ValueType;
                auto get = read<T>(value, source);
                return Then<T>(condition_, owner_, std::move(get), source);
            }
            else if constexpr (std::is_convertible_v<U, std::string>)
                return Then<std::string>(condition_, owner_, [text = std::string(value)] { return text; }, nullptr);
            else
                return Then<U>(condition_, owner_, [value] { return value; }, nullptr);
        }

    private:
        /// A function that reads an operand, and the observable that it follows, if any.
        template <typename T, typename U>
        [[nodiscard]] static std::function<T()> read(const U& operand, const Observable*& source)
        {
            if constexpr (requires { operand->getValue(); })
            {
                source = operand.get();
                return [held = operand] { return static_cast<T>(held->getValue()); };
            }
            else if constexpr (std::is_base_of_v<Observable, U>)
            {
                source = &operand;
                return [observable = &operand] { return static_cast<T>(observable->getValue()); };
            }
            else
                return [value = T(operand)] { return value; };
        }
        const value::ObservableValue<bool>* condition_;
        std::shared_ptr<const Observable> owner_;
    };

    inline auto Bindings::when(const value::ObservableValue<bool>& condition) { return When(condition); }
    template <typename Condition>
        requires requires(const Condition& c) { c->getValue(); }
    inline auto Bindings::when(const Condition& condition)
    {
        return When(*condition);
    }
}

namespace cnaui::beans::binding::detail
{
    template <typename U>
    inline constexpr bool isObservable = std::is_base_of_v<Observable, U>;
    template <typename U>
    inline constexpr bool isObservablePtr = requires(const U& u) { u->getValue(); u->selfReference(); };

    /// Applies @p f to an observable and an operand that is a value, an observable or a pointer to one.
    template <typename T, typename U, typename F>
    [[nodiscard]] auto apply(const value::ObservableValue<T>& self, const U& operand, F f)
    {
        if constexpr (isObservable<U>)
            return Bindings::combine(self, operand, std::move(f));
        else if constexpr (isObservablePtr<U>)
            return Bindings::combine(self, *operand, std::move(f));
        else if constexpr (std::is_convertible_v<const U&, std::string>)
            return Bindings::map(self, [f = std::move(f), value = std::string(operand)](const T& x) { return f(x, value); });
        else
            return Bindings::map(self, [f = std::move(f), value = operand](const T& x) { return f(x, value); });
    }
}

namespace cnaui::beans::value
{
    template <typename T>
    template <typename F>
    auto ObservableValue<T>::map(F function) const { return binding::Bindings::map(*this, std::move(function)); }

    template <typename T>
    template <typename F>
    auto ObservableValue<T>::flatMap(F function) const
    {
        using Pointer = std::invoke_result_t<F&, const T&>;
        using U = std::decay_t<decltype(std::declval<Pointer>()->getValue())>;
        struct State final : beans::Observable
        {
            Pointer current{};
            util::ScopedSubscription subscription;
            void follow(Pointer next)
            {
                if (next == current)
                    return;
                current = std::move(next);
                subscription = current ? current->subscribe([this] { this->fireInvalidation(); }) : util::Subscription();
            }
        };
        auto state = std::make_shared<State>();
        // The state is an observable of its own, so that changes of the inner value arrive as well.
        return binding::Binding<U>::create(
            [this, state, function = std::move(function)]() mutable {
                state->follow(function(getValue()));
                return state->current ? state->current->getValue() : U();
            },
            {this, state.get()});
    }
    template <typename T>
    template <typename U>
    auto ObservableValue<T>::orElse(U other) const
    {
        if constexpr (requires(const T& x) { typename T::value_type; x.has_value(); })
            return map([other = typename T::value_type(std::move(other))](const T& x) { return x.value_or(other); });
        else
            return map([other = T(std::move(other))](const T& x) { return x ? x : other; });
    }
    template <typename T>
    auto ObservableValue<T>::when(const ObservableValue<bool>& condition) const
    {
        return binding::Binding<T>::create([this, &condition, last = getValue()]() mutable {
            if (condition.getValue())
                last = getValue();
            return last; }, {this, &condition});
    }

#define CNAUI_DETAIL_EXPRESSION(name, constraint, body)                                                                    \
    template <typename T>                                                                                                  \
    template <typename U>                                                                                                  \
    auto ObservableValue<T>::name(const U& other) const constraint                                                         \
    {                                                                                                                      \
        return binding::detail::apply(*this, other, [](const auto& x, const auto& y) { return body; });                    \
    }
#define CNAUI_DETAIL_COMMA ,
    CNAUI_DETAIL_EXPRESSION(add, requires NumericValue<T>, binding::Bindings::addValues(x CNAUI_DETAIL_COMMA y))
    CNAUI_DETAIL_EXPRESSION(subtract, requires NumericValue<T>, binding::Bindings::subtractValues(x CNAUI_DETAIL_COMMA y))
    CNAUI_DETAIL_EXPRESSION(multiply, requires NumericValue<T>, binding::Bindings::multiplyValues(x CNAUI_DETAIL_COMMA y))
    CNAUI_DETAIL_EXPRESSION(divide, requires NumericValue<T>, binding::Bindings::divideValues(x CNAUI_DETAIL_COMMA y))
    CNAUI_DETAIL_EXPRESSION(greaterThan, requires(NumericValue<T> || TextValue<T>), x > y)
    CNAUI_DETAIL_EXPRESSION(greaterThanOrEqualTo, requires(NumericValue<T> || TextValue<T>), x >= y)
    CNAUI_DETAIL_EXPRESSION(lessThan, requires(NumericValue<T> || TextValue<T>), x < y)
    CNAUI_DETAIL_EXPRESSION(lessThanOrEqualTo, requires(NumericValue<T> || TextValue<T>), x <= y)
    CNAUI_DETAIL_EXPRESSION(isEqualTo, , x == y)
    CNAUI_DETAIL_EXPRESSION(isNotEqualTo, , !(x == y))
    CNAUI_DETAIL_EXPRESSION(concat, requires TextValue<T>, x + binding::Bindings::textOf(y))
#undef CNAUI_DETAIL_COMMA
#undef CNAUI_DETAIL_EXPRESSION

    template <typename T>
    auto ObservableValue<T>::negate() const requires NumericValue<T> { return map([](T x) { return binding::Bindings::negateValue(x); }); }
    template <typename T>
    auto ObservableValue<T>::asString() const { return map([](const T& x) { return binding::Bindings::textOf(x); }); }
    template <typename T>
    auto ObservableValue<T>::asString(const std::string& format) const { return binding::Bindings::format(format, *this); }
    template <typename T>
    auto ObservableValue<T>::isEmpty() const requires TextValue<T> { return map([](const T& x) { return x.empty(); }); }
    template <typename T>
    auto ObservableValue<T>::isNotEmpty() const requires TextValue<T> { return map([](const T& x) { return !x.empty(); }); }
    /// Length in bytes of the UTF-8 text.
    template <typename T>
    auto ObservableValue<T>::length() const requires TextValue<T> { return map([](const T& x) { return static_cast<int>(x.size()); }); }
    template <typename T>
    auto ObservableValue<T>::and_(const ObservableValue<bool>& other) const requires TruthValue<T> { return binding::Bindings::and_(*this, other); }
    template <typename T>
    auto ObservableValue<T>::or_(const ObservableValue<bool>& other) const requires TruthValue<T> { return binding::Bindings::or_(*this, other); }
    template <typename T>
    auto ObservableValue<T>::not_() const requires TruthValue<T> { return binding::Bindings::not_(*this); }
    template <typename T>
    template <typename U>
    auto ObservableValue<T>::and_(const std::shared_ptr<U>& other) const requires TruthValue<T> { return binding::Bindings::and_(*this, *other); }
    template <typename T>
    template <typename U>
    auto ObservableValue<T>::or_(const std::shared_ptr<U>& other) const requires TruthValue<T> { return binding::Bindings::or_(*this, *other); }
    template <typename T>
    auto ObservableValue<T>::isNull() const requires(!NumericValue<T> && !TruthValue<T>) { return map([](const T& x) { return x == T(); }); }
    template <typename T>
    auto ObservableValue<T>::isNotNull() const requires(!NumericValue<T> && !TruthValue<T>) { return map([](const T& x) { return !(x == T()); }); }
}
