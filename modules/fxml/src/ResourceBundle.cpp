// SPDX-License-Identifier: MIT
#include "CNAUI/util/ResourceBundle.hpp"

#include <charconv>
#include <fstream>
#include <sstream>
#include <stdexcept>

#include "CNAUI/detail/text/Unicode.hpp"

namespace cnaui::util
{
    const std::string& ResourceBundle::getString(std::string_view key) const
    {
        const auto it = texts_.find(key);
        return it != texts_.end() ? it->second : throw std::out_of_range("ResourceBundle: there is no \"" + std::string(key) + "\"");
    }

    std::shared_ptr<ResourceBundle> ResourceBundle::getBundle(const std::string& path)
    {
        std::ifstream file(path, std::ios::binary);
        std::ostringstream content;
        if (!file || !(content << file.rdbuf()))
            throw std::runtime_error("ResourceBundle: cannot read " + path);
        return parse(content.str());
    }

    std::shared_ptr<ResourceBundle> ResourceBundle::parse(std::string_view content)
    {
        std::map<std::string, std::string, std::less<>> texts;
        std::size_t at = 0;
        const auto blank = [](char c) { return c == ' ' || c == '\t' || c == '\f'; };
        const auto skipBlanks = [&] {
            while (at < content.size() && blank(content[at]))
                ++at;
        };
        const auto ends = [&] { return at >= content.size() || content[at] == '\n' || content[at] == '\r'; };
        /// After a backslash; joins lines and decodes \n, \t and \uXXXX.
        const auto escape = [&](std::string& out) {
            if (at >= content.size())
                return;
            const char c = content[at++];
            if (c == '\r' || c == '\n')
            {
                if (c == '\r' && at < content.size() && content[at] == '\n')
                    ++at;
                skipBlanks();
            }
            else if (c == 'u' && at + 4 <= content.size())
            {
                unsigned code = 0;
                std::from_chars(content.data() + at, content.data() + at + 4, code, 16);
                at += 4;
                if (code >= 0xD800 && code < 0xDC00 && content.substr(at).starts_with("\\u") && at + 6 <= content.size())
                {
                    unsigned low = 0;
                    std::from_chars(content.data() + at + 2, content.data() + at + 6, low, 16);
                    at += 6;
                    code = 0x10000 + ((code - 0xD800) << 10) + (low - 0xDC00);
                }
                cnaui::detail::appendUtf8(out, code);
            }
            else
                out += c == 'n' ? '\n' : c == 't' ? '\t' : c == 'r' ? '\r' : c == 'f' ? '\f' : c;
        };
        while (at < content.size())
        {
            skipBlanks();
            if (at < content.size() && (content[at] == '#' || content[at] == '!'))
            {
                while (!ends())
                    ++at;
            }
            else if (!ends())
            {
                std::string key, value;
                while (!ends() && !blank(content[at]) && content[at] != '=' && content[at] != ':')
                    if (const char c = content[at++]; c == '\\')
                        escape(key);
                    else
                        key += c;
                skipBlanks();
                if (!ends() && (content[at] == '=' || content[at] == ':'))
                    ++at;
                skipBlanks();
                while (!ends())
                    if (const char c = content[at++]; c == '\\')
                        escape(value);
                    else
                        value += c;
                texts[key] = value;
            }
            if (at < content.size())
                ++at;
        }
        return std::make_shared<ResourceBundle>(std::move(texts));
    }
}
