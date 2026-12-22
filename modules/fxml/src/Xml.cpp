// SPDX-License-Identifier: MIT
#include "Xml.hpp"

#include <charconv>

#include "CNAUI/detail/text/Unicode.hpp"

namespace cnaui::fxml
{
    namespace
    {
        bool isSpace(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r'; }
        bool isName(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-' || c == '.' || c == ':' || static_cast<unsigned char>(c) >= 0x80; }

        class Parser
        {
        public:
            explicit Parser(std::string_view text) : text_(text)
            {
                if (text_.starts_with("\xEF\xBB\xBF"))
                    at_ = 3;
            }
            XmlDocument document()
            {
                XmlDocument result;
                bool found = false;
                while (true)
                {
                    space();
                    if (at_ >= text_.size())
                        break;
                    if (take("<?"))
                    {
                        auto target = name();
                        space();
                        auto data = std::string(until("?>"));
                        if (target != "xml")
                            result.instructions.push_back({std::move(target), std::move(data)});
                    }
                    else if (take("<!--"))
                        until("-->");
                    else if (take("<!DOCTYPE"))
                        until(">");
                    else if (!found && take("<"))
                    {
                        found = true;
                        element(result.root, 0);
                    }
                    else
                        fail(found ? "there is something after the root element" : "an element is expected");
                }
                if (!found)
                    fail("there is no element");
                return result;
            }

        private:
            [[noreturn]] void fail(std::string message) const { throw XmlError{std::move(message), line()}; }
            [[nodiscard]] int line() const
            {
                int result = 1;
                for (std::size_t i = 0; i < std::min(at_, text_.size()); ++i)
                    result += text_[i] == '\n';
                return result;
            }
            void space()
            {
                while (at_ < text_.size() && isSpace(text_[at_]))
                    ++at_;
            }
            bool take(std::string_view token)
            {
                if (!text_.substr(at_).starts_with(token))
                    return false;
                at_ += token.size();
                return true;
            }
            void need(std::string_view token)
            {
                if (!take(token))
                    fail("\"" + std::string(token) + "\" is expected");
            }
            std::string_view until(std::string_view end)
            {
                const auto stop = text_.find(end, at_);
                if (stop == std::string_view::npos)
                    fail("\"" + std::string(end) + "\" is missing");
                const auto result = text_.substr(at_, stop - at_);
                at_ = stop + end.size();
                return result;
            }
            std::string name()
            {
                const auto start = at_;
                while (at_ < text_.size() && isName(text_[at_]))
                    ++at_;
                if (at_ == start)
                    fail("a name is expected");
                return std::string(text_.substr(start, at_ - start));
            }
            void entity(std::string& out)
            {
                const auto name = until(";");
                if (name == "lt")
                    out += '<';
                else if (name == "gt")
                    out += '>';
                else if (name == "amp")
                    out += '&';
                else if (name == "quot")
                    out += '"';
                else if (name == "apos")
                    out += '\'';
                else if (name.starts_with('#'))
                {
                    const bool hex = name.starts_with("#x");
                    const auto digits = name.substr(hex ? 2 : 1);
                    unsigned code = 0;
                    const auto read = std::from_chars(digits.data(), digits.data() + digits.size(), code, hex ? 16 : 10);
                    if (read.ec != std::errc() || read.ptr != digits.data() + digits.size() || code == 0 || code > 0x10FFFF || (code >= 0xD800 && code < 0xE000))
                        fail("&" + std::string(name) + "; is not a character");
                    cnaui::detail::appendUtf8(out, code);
                }
                else
                    fail("the entity &" + std::string(name) + "; is unknown");
            }
            std::string attributeValue()
            {
                const char quote = at_ < text_.size() ? text_[at_] : ' ';
                if (quote != '"' && quote != '\'')
                    fail("a value in quotes is expected");
                ++at_;
                std::string result;
                while (at_ < text_.size() && text_[at_] != quote)
                {
                    if (text_[at_] == '<')
                        fail("\"<\" is not allowed in a value");
                    if (take("&"))
                        entity(result);
                    else
                    {
                        result += isSpace(text_[at_]) ? ' ' : text_[at_];
                        ++at_;
                    }
                }
                need(std::string_view(&quote, 1));
                return result;
            }
            void element(XmlElement& result, int depth)
            {
                if (depth > 200)
                    fail("the elements are nested too deeply");
                result.line = line();
                result.name = name();
                while (true)
                {
                    const auto before = at_;
                    space();
                    if (take("/>"))
                        return;
                    if (take(">"))
                        break;
                    if (at_ == before)
                        fail("a space is expected");
                    XmlElement::Attribute attribute;
                    attribute.name = name();
                    space();
                    need("=");
                    space();
                    attribute.value = attributeValue();
                    if (result.attribute(attribute.name) != nullptr)
                        fail("the attribute " + attribute.name + " is there twice");
                    result.attributes.push_back(std::move(attribute));
                }
                std::string text;
                while (true)
                {
                    if (at_ >= text_.size())
                        fail("</" + result.name + "> is missing");
                    if (take("</"))
                    {
                        if (const auto closing = name(); closing != result.name)
                            fail("</" + result.name + "> is expected, not </" + closing + ">");
                        space();
                        need(">");
                        break;
                    }
                    if (take("<!--"))
                        until("-->");
                    else if (take("<![CDATA["))
                        text += until("]]>");
                    else if (take("<?"))
                        until("?>");
                    else if (take("<"))
                        element(result.children.emplace_back(), depth + 1);
                    else if (take("&"))
                        entity(text);
                    else
                        text += text_[at_++];
                }
                for (const char c : text)
                    if (!isSpace(c))
                        result.text += c;
                    else if (!result.text.empty() && result.text.back() != ' ')
                        result.text += ' ';
                if (result.text.ends_with(' '))
                    result.text.pop_back();
            }
            std::string_view text_;
            std::size_t at_ = 0;
        };
    }

    XmlDocument parseXml(std::string_view text) { return Parser(text).document(); }
}
