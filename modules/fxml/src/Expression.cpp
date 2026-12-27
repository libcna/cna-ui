// SPDX-License-Identifier: MIT
#include "Expression.hpp"

#include <array>
#include <cmath>

namespace cnaui::fxml
{
    using reflect::Object;
    using reflect::Value;

    struct Expression::Node
    {
        enum class Kind { Constant, Path, Unary, Binary } kind = Kind::Constant;
        Value constant;
        std::vector<std::string> path;
        std::string operation;
        std::shared_ptr<const Node> left, right;

        [[nodiscard]] Value evaluate(const Variables& variables, std::vector<Source>* sources) const;
    };

    namespace
    {
        using Node = Expression::Node;
        using NodePtr = std::shared_ptr<const Node>;

        class Parser
        {
        public:
            explicit Parser(std::string_view text) : text_(text) {}
            NodePtr all()
            {
                auto result = binary(0);
                space();
                if (at_ < text_.size())
                    fail();
                return result;
            }

        private:
            [[noreturn]] void fail() const { throw std::invalid_argument("\"" + std::string(text_) + "\" is not an expression: error at character " + std::to_string(at_ + 1)); }
            void space()
            {
                while (at_ < text_.size() && text_[at_] == ' ')
                    ++at_;
            }
            bool take(std::string_view token)
            {
                space();
                if (!text_.substr(at_).starts_with(token))
                    return false;
                at_ += token.size();
                return true;
            }
            NodePtr binary(std::size_t level)
            {
                static const std::array<std::vector<std::string_view>, 6> levels{{{"||"}, {"&&"}, {"==", "!="}, {"<=", ">=", "<", ">"}, {"+", "-"}, {"*", "/", "%"}}};
                if (level == levels.size())
                    return unary();
                auto left = binary(level + 1);
                while (true)
                {
                    const auto operation = std::ranges::find_if(levels[level], [&](std::string_view o) { return take(o); });
                    if (operation == levels[level].end())
                        return left;
                    auto node = std::make_shared<Node>();
                    node->kind = Node::Kind::Binary;
                    node->operation = *operation;
                    node->left = std::move(left);
                    node->right = binary(level + 1);
                    left = std::move(node);
                }
            }
            NodePtr unary()
            {
                for (const std::string_view operation : {"!", "-"})
                    if (take(operation))
                    {
                        auto node = std::make_shared<Node>();
                        node->kind = Node::Kind::Unary;
                        node->operation = operation;
                        if (++depth_ > 200)
                            fail();
                        node->left = unary();
                        --depth_;
                        return node;
                    }
                return primary();
            }
            NodePtr primary()
            {
                auto node = std::make_shared<Node>();
                if (take("("))
                {
                    if (++depth_ > 200)
                        fail();
                    auto inner = binary(0);
                    --depth_;
                    if (!take(")"))
                        fail();
                    return inner;
                }
                space();
                if (at_ >= text_.size())
                    fail();
                const char c = text_[at_];
                if (c == '\'' || c == '"')
                {
                    std::string value;
                    for (++at_; at_ < text_.size() && text_[at_] != c; ++at_)
                    {
                        if (text_[at_] == '\\' && at_ + 1 < text_.size())
                            ++at_;
                        value += text_[at_];
                    }
                    if (at_++ >= text_.size())
                        fail();
                    node->constant = value;
                    return node;
                }
                if (c >= '0' && c <= '9')
                {
                    const auto start = at_;
                    while (at_ < text_.size() && ((text_[at_] >= '0' && text_[at_] <= '9') || text_[at_] == '.'))
                        ++at_;
                    const std::string number(text_.substr(start, at_ - start));
                    node->constant = number.find('.') == std::string::npos ? Value(reflect::fromText<long long>(number)) : Value(reflect::fromText<double>(number));
                    return node;
                }
                do
                {
                    space();
                    const auto start = at_;
                    while (at_ < text_.size() && (std::isalnum(static_cast<unsigned char>(text_[at_])) != 0 || text_[at_] == '_'))
                        ++at_;
                    if (at_ == start)
                        fail();
                    node->path.emplace_back(text_.substr(start, at_ - start));
                } while (take("."));
                if (node->path.size() == 1 && (node->path[0] == "true" || node->path[0] == "false"))
                    node->constant = node->path[0] == "true";
                else if (node->path.size() != 1 || node->path[0] != "null")
                    node->kind = Node::Kind::Path;
                return node;
            }
            std::string_view text_;
            std::size_t at_ = 0;
            int depth_ = 0;
        };

        bool isText(const Value& v) { return v.type() == typeid(std::string); }
        std::string textOf(const Value& v) { return v.has_value() ? reflect::toText(v) : "null"; }
        double number(const Value& v)
        {
            if (const auto n = reflect::detail::numberOf(v))
                return *n;
            return isText(v) ? reflect::fromText<double>(std::any_cast<const std::string&>(v)) : throw std::invalid_argument("A number is expected in the expression");
        }
        bool whole(const Value& v) { return v.type() == typeid(int) || v.type() == typeid(long long); }
        bool equal(const Value& a, const Value& b)
        {
            if (!a.has_value() || !b.has_value())
                return a.has_value() == b.has_value();
            const auto *first = std::any_cast<Object>(&a), *second = std::any_cast<Object>(&b);
            if (first != nullptr || second != nullptr)
                return first != nullptr && second != nullptr && first->shared() == second->shared();
            if (const auto x = reflect::detail::wholeOf(a), y = reflect::detail::wholeOf(b); x && y)
                return *x == *y; // not through doubles, which cannot tell 2^53 + 1 from 2^53
            const auto x = reflect::detail::numberOf(a), y = reflect::detail::numberOf(b);
            return x && y ? *x == *y : textOf(a) == textOf(b);
        }
        /// Whole numbers wrap around as Java's long does, rather than overflow into undefined behaviour.
        long long wrapped(unsigned long long value) { return static_cast<long long>(value); }
        Value apply(const std::string& o, const Value& a, const Value& b)
        {
            if (o == "==")
                return equal(a, b);
            if (o == "!=")
                return !equal(a, b);
            if (o == "+" && (isText(a) || isText(b)))
                return textOf(a) + textOf(b);
            if (o[0] == '<' || o[0] == '>')
            {
                const auto x = reflect::detail::wholeOf(a), y = reflect::detail::wholeOf(b);
                const auto order = isText(a) && isText(b) ? std::partial_ordering(textOf(a) <=> textOf(b)) : x && y ? std::partial_ordering(*x <=> *y) : number(a) <=> number(b);
                return o == "<" ? order < 0 : o == "<=" ? order <= 0 : o == ">" ? order > 0 : order >= 0;
            }
            if (whole(a) && whole(b))
            {
                const long long x = *reflect::detail::wholeOf(a), y = *reflect::detail::wholeOf(b);
                if (y == 0 && (o == "/" || o == "%"))
                    throw std::invalid_argument("Division by zero in the expression");
                const auto ux = static_cast<unsigned long long>(x), uy = static_cast<unsigned long long>(y);
                if (o == "+")
                    return wrapped(ux + uy);
                if (o == "-")
                    return wrapped(ux - uy);
                if (o == "*")
                    return wrapped(ux * uy);
                if (y == -1) // the least long divided by -1 is itself, and its remainder 0, as in Java
                    return o == "/" ? wrapped(0ULL - ux) : 0LL;
                return o == "/" ? x / y : x % y;
            }
            const double x = number(a), y = number(b);
            return o == "+" ? x + y : o == "-" ? x - y : o == "*" ? x * y : o == "/" ? x / y : std::fmod(x, y);
        }
    }

    Value Expression::Node::evaluate(const Variables& variables, std::vector<Source>* sources) const
    {
        switch (kind)
        {
        case Kind::Constant: return constant;
        case Kind::Unary:
        {
            const Value value = left->evaluate(variables, sources);
            if (operation == "!")
                return !reflect::convert<bool>(value);
            return whole(value) ? Value(wrapped(0ULL - static_cast<unsigned long long>(*reflect::detail::wholeOf(value)))) : Value(-number(value));
        }
        case Kind::Binary:
            if (operation == "&&" || operation == "||")
            {
                // Both sides are read, so that a change of either is noticed.
                const bool a = reflect::convert<bool>(left->evaluate(variables, sources)), b = reflect::convert<bool>(right->evaluate(variables, sources));
                return operation == "&&" ? a && b : a || b;
            }
            return apply(operation, left->evaluate(variables, sources), right->evaluate(variables, sources));
        case Kind::Path: break;
        }
        Value value = variables(path[0]);
        for (std::size_t i = 1; i < path.size(); ++i)
        {
            const auto* object = std::any_cast<Object>(&value);
            if (!value.has_value() || (object != nullptr && !*object))
                return {}; // null, like the rest of the path
            if (object == nullptr)
            {
                // What a String has as a bean in Java.
                if (!isText(value) || (path[i] != "empty" && path[i] != "blank"))
                    throw std::invalid_argument("\"" + path[i - 1] + "\" is a value without a property \"" + path[i] + "\"");
                const auto& text = std::any_cast<const std::string&>(value);
                value = path[i] == "empty" ? text.empty() : text.find_first_not_of(" \t\n\r") == std::string::npos;
                continue;
            }
            const Object owner = *object;
            const auto found = owner.type().member(path[i], owner.get());
            if (!found)
                throw std::invalid_argument(owner.type().getName() + " has no property \"" + path[i] + "\"");
            if (sources != nullptr)
                sources->push_back({owner, found.member, found.self});
            value = found.member->get(found.self);
        }
        return value;
    }

    Expression::Expression(std::string_view text) : root_(Parser(text).all()) {}
    Value Expression::evaluate(const Variables& variables, std::vector<Source>* sources) const { return root_->evaluate(variables, sources); }
}
