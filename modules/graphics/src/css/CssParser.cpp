// SPDX-License-Identifier: MIT
#include <algorithm>
#include <charconv>
#include <deque>
#include <filesystem>
#include <format>
#include <stdexcept>
#include <unordered_map>

#include "CNAUI/detail/Numbers.hpp"
#include "CNAUI/css/CssValue.hpp"

namespace cnaui::css
{
    namespace
    {
        /// Gives every distinct string a number.
        class Names
        {
        public:
            int idOf(std::string_view name)
            {
                if (const auto it = ids_.find(name); it != ids_.end())
                    return it->second;
                names_.emplace_back(name); // a deque never moves its elements
                const int id = static_cast<int>(names_.size()) - 1;
                ids_.emplace(names_.back(), id);
                return id;
            }
            [[nodiscard]] int find(std::string_view name) const
            {
                const auto it = ids_.find(name);
                return it == ids_.end() ? -1 : it->second;
            }
            [[nodiscard]] std::string_view nameOf(int id) const { return names_.at(static_cast<std::size_t>(id)); }

        private:
            std::deque<std::string> names_;
            std::unordered_map<std::string_view, int> ids_;
        };
        Names& propertyNames()
        {
            static Names names;
            return names;
        }
        Names& pseudoClassNames()
        {
            static Names names;
            return names;
        }

        bool isNameStart(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || c == '-' || static_cast<unsigned char>(c) >= 0x80; }
        bool isDigit(char c) { return c >= '0' && c <= '9'; }
        bool isName(char c) { return isNameStart(c) || isDigit(c); }

        class Reader
        {
        public:
            explicit Reader(std::string_view text) : text_(text) {}

            [[nodiscard]] bool atEnd() const { return at_ >= text_.size(); }
            [[nodiscard]] char peek(std::size_t ahead = 0) const { return at_ + ahead < text_.size() ? text_[at_ + ahead] : '\0'; }
            char take() { return text_[at_++]; }
            bool accept(char c)
            {
                if (peek() != c)
                    return false;
                ++at_;
                return true;
            }
            void expect(char c)
            {
                if (!accept(c))
                    throw std::invalid_argument(atEnd() ? std::format("expected '{}' before the end", c) : std::format("expected '{}' instead of '{}'", c, peek()));
            }
            /// Skips blanks and comments; true when there were any.
            bool skipBlanks()
            {
                const std::size_t before = at_;
                while (!atEnd())
                {
                    if (peek() == ' ' || (peek() >= '\t' && peek() <= '\r'))
                        ++at_;
                    else if (peek() == '/' && peek(1) == '*')
                    {
                        const auto end = text_.find("*/", at_ + 2);
                        at_ = end == std::string_view::npos ? text_.size() : end + 2;
                    }
                    else
                        break;
                }
                return at_ != before;
            }
            std::string name()
            {
                const std::size_t start = at_;
                if (!atEnd() && isNameStart(peek()))
                    while (!atEnd() && isName(peek()))
                        ++at_;
                if (start == at_)
                    throw std::invalid_argument(atEnd() ? "expected a name before the end" : std::format("expected a name instead of '{}'", peek()));
                return std::string(text_.substr(start, at_ - start));
            }
            std::string quoted()
            {
                const char quote = take();
                std::string result;
                while (!atEnd() && peek() != quote)
                {
                    if (peek() == '\\' && at_ + 1 < text_.size())
                        ++at_;
                    result += take();
                }
                expect(quote);
                return result;
            }
            double number()
            {
                if (peek() == '+')
                    ++at_;
                double value = 0;
                const auto [end, error] = cnaui::detail::fromChars(text_.data() + at_, text_.data() + text_.size(), value, std::chars_format::fixed);
                if (error != std::errc())
                    throw std::invalid_argument("expected a number");
                at_ = static_cast<std::size_t>(end - text_.data());
                return value;
            }
            [[nodiscard]] bool startsNumber() const
            {
                const std::size_t sign = peek() == '-' || peek() == '+' ? 1 : 0;
                return isDigit(peek(sign)) || (peek(sign) == '.' && isDigit(peek(sign + 1)));
            }
            std::string until(char end)
            {
                const auto found = std::min(text_.find(end, at_), text_.size());
                std::string result(text_.substr(at_, found - at_));
                at_ = found;
                return result;
            }
            /// Skips to just behind the next @p stop outside of nested braces, or before a closing brace.
            void recover(char stop)
            {
                int depth = 0;
                while (!atEnd())
                {
                    const char c = peek();
                    if (depth == 0 && (c == stop || c == '}'))
                    {
                        if (c == stop)
                            ++at_;
                        return;
                    }
                    if (c == '"' || c == '\'')
                    {
                        const auto end = text_.find(c, at_ + 1);
                        at_ = end == std::string_view::npos ? text_.size() : end + 1;
                        continue;
                    }
                    depth += c == '{' ? 1 : c == '}' ? -1 : 0;
                    ++at_;
                }
            }
            void skipBlock()
            {
                if (!accept('{'))
                    return;
                for (int depth = 1; !atEnd() && depth > 0;)
                {
                    const char c = take();
                    depth += c == '{' ? 1 : c == '}' ? -1 : 0;
                }
            }
            [[nodiscard]] int line() const { return 1 + static_cast<int>(std::count(text_.begin(), text_.begin() + static_cast<std::ptrdiff_t>(at_), '\n')); }

        private:
            std::string_view text_;
            std::size_t at_ = 0;
        };

        CssValue layered(Reader& in);

        CssValue term(Reader& in)
        {
            CssValue value;
            const char c = in.peek();
            if (c == '"' || c == '\'')
            {
                value.kind = CssValue::Kind::String;
                value.text = in.quoted();
            }
            else if (in.startsNumber())
            {
                value.kind = CssValue::Kind::Number;
                value.number = in.number();
                if (in.accept('%'))
                    value.text = "%";
                else if (isNameStart(in.peek()))
                    value.text = in.name();
            }
            else if (in.accept('#'))
            {
                value.kind = CssValue::Kind::Hash;
                while (isName(in.peek()))
                    value.text += in.take();
            }
            else if (in.accept('/'))
                value.kind = CssValue::Kind::Slash;
            else
            {
                value.text = in.name();
                if (in.accept('('))
                {
                    if (value.text == "url")
                    {
                        value.kind = CssValue::Kind::Url;
                        in.skipBlanks();
                        value.text = in.peek() == '"' || in.peek() == '\'' ? in.quoted() : in.until(')');
                        in.skipBlanks();
                        in.expect(')');
                        return value;
                    }
                    value.kind = CssValue::Kind::Function;
                    in.skipBlanks();
                    if (in.peek() != ')')
                    {
                        CssValue arguments = layered(in);
                        if (arguments.kind == CssValue::Kind::Layers)
                            value.items = std::move(arguments.items);
                        else
                            value.items.push_back(std::move(arguments));
                    }
                    in.skipBlanks();
                    in.expect(')');
                }
            }
            return value;
        }

        bool endsValue(char c) { return c == '\0' || c == ',' || c == ';' || c == '}' || c == ')' || c == '!'; }

        CssValue listed(Reader& in)
        {
            CssValue list;
            list.kind = CssValue::Kind::List;
            for (in.skipBlanks(); !endsValue(in.peek()); in.skipBlanks())
                list.items.push_back(term(in));
            if (list.items.empty())
                throw std::invalid_argument("expected a value");
            if (list.items.size() == 1)
                return CssValue(std::move(list.items.front()));
            return list;
        }

        CssValue layered(Reader& in)
        {
            CssValue layers;
            layers.kind = CssValue::Kind::Layers;
            do
                layers.items.push_back(listed(in));
            while (in.accept(','));
            if (layers.items.size() == 1)
                return CssValue(std::move(layers.items.front()));
            return layers;
        }

        Selector selector(Reader& in)
        {
            Selector result;
            for (;;)
            {
                SimpleSelector compound;
                bool any = false;
                if (in.accept('*'))
                    any = true;
                else if (isNameStart(in.peek()))
                {
                    compound.type = in.name();
                    any = true;
                    result.specificity += 1;
                }
                for (;; any = true)
                {
                    if (in.accept('#'))
                    {
                        compound.id = in.name();
                        result.specificity += 10000;
                    }
                    else if (in.accept('.'))
                    {
                        compound.styleClasses.push_back(in.name());
                        result.specificity += 100;
                    }
                    else if (in.accept(':'))
                    {
                        in.accept(':');
                        std::string name = in.name();
                        if (in.accept('('))
                        {
                            name += "(" + in.until(')') + ")";
                            in.expect(')');
                        }
                        compound.pseudoClasses.push_back(PseudoClass::getPseudoClass(name).id());
                        result.specificity += 100;
                    }
                    else
                        break;
                }
                if (!any)
                    throw std::invalid_argument(in.atEnd() ? "expected a selector" : std::format("expected a selector instead of '{}'", in.peek()));
                result.compounds.push_back(std::move(compound));
                const bool blank = in.skipBlanks();
                if (in.accept('>'))
                {
                    in.skipBlanks();
                    result.child.push_back(true);
                }
                else if (in.peek() == ',' || in.peek() == '{' || in.atEnd() || !blank)
                    return result;
                else
                    result.child.push_back(false);
            }
        }

        std::vector<Declaration> declarations(Reader& in, std::vector<ParseError>& errors)
        {
            std::vector<Declaration> result;
            for (in.skipBlanks(); !in.atEnd() && in.peek() != '}'; in.skipBlanks())
            {
                if (in.accept(';'))
                    continue;
                try
                {
                    const NameId property = nameId(in.name());
                    in.skipBlanks();
                    in.expect(':');
                    Declaration declaration{property, layered(in), false};
                    in.skipBlanks();
                    if (in.accept('!'))
                    {
                        in.skipBlanks();
                        if (in.name() != "important")
                            throw std::invalid_argument("expected '!important'");
                        declaration.important = true;
                        in.skipBlanks();
                    }
                    if (!in.atEnd() && in.peek() != '}')
                        in.expect(';');
                    result.push_back(std::move(declaration));
                }
                catch (const std::invalid_argument& error)
                {
                    errors.push_back({in.line(), error.what()});
                    in.recover(';');
                }
            }
            return result;
        }
    }

    NameId nameId(std::string_view name) { return propertyNames().idOf(name); }
    NameId existingNameId(std::string_view name) { return propertyNames().find(name); }
    std::string_view nameOf(NameId id) { return propertyNames().nameOf(id); }

    PseudoClass PseudoClass::getPseudoClass(std::string_view name)
    {
        if (name.empty())
            throw std::invalid_argument("pseudoClass cannot be null or empty String");
        return PseudoClass(pseudoClassNames().idOf(name));
    }
    std::string_view PseudoClass::getPseudoClassName() const { return pseudoClassNames().nameOf(id_); }

    std::vector<const CssValue*> CssValue::layers() const
    {
        std::vector<const CssValue*> result;
        if (kind == Kind::Layers)
            for (const auto& item : items)
                result.push_back(&item);
        else
            result.push_back(this);
        return result;
    }

    std::vector<const CssValue*> CssValue::parts() const
    {
        std::vector<const CssValue*> result;
        if (kind == Kind::List)
            for (const auto& item : items)
                result.push_back(&item);
        else
            result.push_back(this);
        return result;
    }

    std::string CssValue::toString() const
    {
        const auto join = [this](std::string_view separator) {
            std::string result;
            for (const auto& item : items)
                result += (result.empty() ? "" : std::string(separator)) + item.toString();
            return result;
        };
        switch (kind)
        {
        case Kind::String:
            return "\"" + text + "\"";
        case Kind::Url:
            return "url(" + text + ")";
        case Kind::Number:
            return std::format("{}{}", number, text);
        case Kind::Hash:
            return "#" + text;
        case Kind::Function:
            return text + "(" + join(", ") + ")";
        case Kind::List:
            return join(" ");
        case Kind::Layers:
            return join(", ");
        case Kind::Slash:
            return "/";
        case Kind::Identifier:
            break;
        }
        return text;
    }

    std::shared_ptr<const Stylesheet> CssParser::parse(std::string_view docbase, std::string_view text) const
    {
        auto sheet = std::make_shared<Stylesheet>(*parse(text));
        const std::string directory(docbase.substr(0, docbase.find_last_of('/') + 1));
        if (directory.empty())
            return sheet;
        // As measured in JavaFX 21 (CssUrlLab): relative to the style sheet.
        const auto resolve = [&directory](auto& self, CssValue& value) -> void {
            if (value.kind == CssValue::Kind::Url)
            {
                const auto colon = value.text.find(':'), slash = value.text.find('/');
                const bool scheme = colon != std::string::npos && (slash == std::string::npos || colon < slash);
                if (!value.text.empty() && !value.text.starts_with('/') && !scheme)
                    value.text = std::filesystem::path(directory + value.text).lexically_normal().generic_string();
            }
            for (auto& item : value.items)
                self(self, item);
        };
        for (auto& rule : sheet->rules_)
            for (auto& declaration : rule.declarations)
                resolve(resolve, declaration.value);
        return sheet;
    }

    std::shared_ptr<const Stylesheet> CssParser::parse(std::string_view text) const
    {
        auto sheet = std::make_shared<Stylesheet>();
        Reader in(text);
        for (in.skipBlanks(); !in.atEnd(); in.skipBlanks())
        {
            try
            {
                if (in.accept('@'))
                {
                    const std::string keyword = in.name();
                    in.skipBlanks();
                    if (keyword == "import")
                    {
                        const CssValue source = term(in);
                        sheet->imports_.push_back(source.text);
                        in.recover(';');
                    }
                    else if (keyword == "font-face")
                    {
                        in.expect('{');
                        for (const auto& declaration : declarations(in, sheet->errors_))
                            if (declaration.getProperty() == "src")
                                for (const auto* layer : declaration.value.layers())
                                    if (const auto* first = layer->parts().front(); first->kind == CssValue::Kind::Url)
                                        sheet->fonts_.push_back(first->text);
                        in.expect('}');
                    }
                    else
                        throw std::invalid_argument("unsupported rule '@" + keyword + "'");
                    continue;
                }
                Rule rule;
                do
                {
                    in.skipBlanks();
                    rule.selectors.push_back(selector(in));
                    in.skipBlanks();
                } while (in.accept(','));
                in.expect('{');
                rule.declarations = declarations(in, sheet->errors_);
                in.expect('}');
                sheet->rules_.push_back(std::move(rule));
            }
            catch (const std::invalid_argument& error)
            {
                sheet->errors_.push_back({in.line(), error.what()});
                in.until('{');
                in.skipBlock();
            }
        }
        return sheet;
    }

    std::shared_ptr<const Stylesheet> CssParser::parseInlineStyle(std::string_view text) const
    {
        auto sheet = std::make_shared<Stylesheet>();
        Reader in(text);
        Rule rule;
        while (!in.atEnd())
        {
            auto more = declarations(in, sheet->errors_);
            rule.declarations.insert(rule.declarations.end(), std::make_move_iterator(more.begin()), std::make_move_iterator(more.end()));
            in.accept('}');
        }
        sheet->rules_.push_back(std::move(rule));
        return sheet;
    }

    CssValue CssParser::parseValue(std::string_view text)
    {
        Reader in(text);
        CssValue value = layered(in);
        in.skipBlanks();
        if (!in.atEnd())
            throw std::invalid_argument(std::format("unexpected '{}' in value", in.peek()));
        return value;
    }
}
