// SPDX-License-Identifier: MIT
#include "CNAUI/detail/ClipboardExchange.hpp"

#include <algorithm>
#include <array>
#include <cstdint>

#include "CNAUI/scene/image/PixelFormat.hpp"
#include "CNAUI/scene/image/PixelReader.hpp"

namespace cnaui::detail
{
    using scene::input::DataFormat;

    namespace
    {
        /// The names of text, in the order in which they are asked for: the first that is offered is read.
        constexpr std::array<std::string_view, 5> textTypes{"text/plain;charset=utf-8", "UTF8_STRING", "text/plain", "STRING", "TEXT"};
        constexpr std::array<std::string_view, 4> imageTypes{"image/png", "image/bmp", "image/jpeg", "image/gif"};
        constexpr std::string_view htmlType = "text/html", rtfType = "text/rtf", uriListType = "text/uri-list";

        bool offered(std::span<const std::string> mimeTypes, std::string_view type) { return std::ranges::find(mimeTypes, type) != mimeTypes.end(); }

        /// The first of the types that is offered and gives bytes.
        std::optional<std::string> fetchFirst(std::span<const std::string> mimeTypes, std::span<const std::string_view> types, const ClipboardFetch& fetch)
        {
            for (const auto type : types)
                if (offered(mimeTypes, type))
                    if (auto data = fetch(std::string(type)))
                        return data;
            return std::nullopt;
        }

        void appendUtf8(std::string& out, char32_t c)
        {
            if (c < 0x80)
                out += static_cast<char>(c);
            else if (c < 0x800)
            {
                out += static_cast<char>(0xC0 | (c >> 6));
                out += static_cast<char>(0x80 | (c & 0x3F));
            }
            else if (c < 0x10000)
            {
                out += static_cast<char>(0xE0 | (c >> 12));
                out += static_cast<char>(0x80 | ((c >> 6) & 0x3F));
                out += static_cast<char>(0x80 | (c & 0x3F));
            }
            else
            {
                out += static_cast<char>(0xF0 | (c >> 18));
                out += static_cast<char>(0x80 | ((c >> 12) & 0x3F));
                out += static_cast<char>(0x80 | ((c >> 6) & 0x3F));
                out += static_cast<char>(0x80 | (c & 0x3F));
            }
        }

        /// Text as other applications give it: UTF-8, or UTF-16 with a byte order mark (as some browsers give HTML),
        /// without the terminating zero that some put at the end.
        std::string textOf(std::string data)
        {
            const auto bytes = [&](std::size_t i) { return static_cast<unsigned char>(data[i]); };
            if (data.size() >= 2 && ((bytes(0) == 0xFF && bytes(1) == 0xFE) || (bytes(0) == 0xFE && bytes(1) == 0xFF)))
            {
                const bool little = bytes(0) == 0xFF;
                std::string out;
                for (std::size_t i = 2; i + 1 < data.size(); i += 2)
                {
                    char32_t unit = little ? bytes(i) | (bytes(i + 1) << 8) : (bytes(i) << 8) | bytes(i + 1);
                    if (unit >= 0xD800 && unit < 0xDC00 && i + 3 < data.size())
                    {
                        const char32_t low = little ? bytes(i + 2) | (bytes(i + 3) << 8) : (bytes(i + 2) << 8) | bytes(i + 3);
                        if (low >= 0xDC00 && low < 0xE000)
                        {
                            unit = 0x10000 + ((unit - 0xD800) << 10) + (low - 0xDC00);
                            i += 2;
                        }
                    }
                    if (unit == 0)
                        break;
                    appendUtf8(out, unit);
                }
                return out;
            }
            if (const auto end = data.find('\0'); end != std::string::npos)
                data.resize(end);
            return data;
        }

        std::uint32_t crc32(std::string_view bytes)
        {
            static const auto table = [] {
                std::array<std::uint32_t, 256> t{};
                for (std::uint32_t n = 0; n < 256; ++n)
                {
                    std::uint32_t c = n;
                    for (int k = 0; k < 8; ++k)
                        c = (c & 1) != 0 ? 0xEDB88320u ^ (c >> 1) : c >> 1;
                    t[n] = c;
                }
                return t;
            }();
            std::uint32_t c = 0xFFFFFFFFu;
            for (const char b : bytes)
                c = table[(c ^ static_cast<unsigned char>(b)) & 0xFF] ^ (c >> 8);
            return c ^ 0xFFFFFFFFu;
        }

        void putBigEndian(std::string& out, std::uint32_t value)
        {
            for (int shift = 24; shift >= 0; shift -= 8)
                out += static_cast<char>((value >> shift) & 0xFF);
        }
        void putLittleEndian(std::string& out, std::uint32_t value, int bytes)
        {
            for (int i = 0; i < bytes; ++i)
                out += static_cast<char>((value >> (8 * i)) & 0xFF);
        }

        void chunk(std::string& png, std::string_view type, std::string_view data)
        {
            putBigEndian(png, static_cast<std::uint32_t>(data.size()));
            std::string typed(type);
            typed += data;
            png += typed;
            putBigEndian(png, crc32(typed));
        }

        bool unreservedInPath(unsigned char c)
        {
            // As JavaFX escapes the paths of files on Linux (ClipboardExchangeLab): letters, digits and these stay.
            return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || std::string_view("-._~!$&'()*+,=:@/").find(static_cast<char>(c)) != std::string_view::npos;
        }

        std::string percentDecoded(std::string_view text)
        {
            const auto hex = [](char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; };
            std::string out;
            for (std::size_t i = 0; i < text.size(); ++i)
                if (text[i] == '%' && i + 2 < text.size() && hex(text[i + 1]) >= 0 && hex(text[i + 2]) >= 0)
                {
                    out += static_cast<char>(hex(text[i + 1]) * 16 + hex(text[i + 2]));
                    i += 2;
                }
                else
                    out += text[i];
            return out;
        }
    }

    std::vector<std::string> mimeTypesOf(const scene::input::ClipboardContent& content)
    {
        std::vector<std::string> types;
        if (content.hasString())
            types.insert(types.end(), textTypes.begin(), textTypes.end());
        if (content.hasHtml())
            types.emplace_back(htmlType);
        if (content.hasRtf())
            types.emplace_back(rtfType);
        if (content.hasFiles() || content.hasUrl())
            types.emplace_back(uriListType);
        if (const auto image = content.getImage(); image && !rgbaOf(*image).empty())
        {
            types.emplace_back("image/png");
            types.emplace_back("image/bmp");
        }
        return types;
    }

    std::optional<std::string> dataOf(const scene::input::ClipboardContent& content, std::string_view mimeType)
    {
        if (std::ranges::find(textTypes, mimeType) != textTypes.end() && content.hasString())
            return content.getString();
        if (mimeType == htmlType && content.hasHtml())
            return content.getHtml();
        if (mimeType == rtfType && content.hasRtf())
            return content.getRtf();
        if (mimeType == uriListType && (content.hasFiles() || content.hasUrl()))
            return toUriList(content.getFiles(), content.getUrl());
        if (mimeType == "image/png" || mimeType == "image/bmp")
            if (const auto image = content.getImage())
                if (const auto rgba = rgbaOf(*image); !rgba.empty())
                {
                    const int width = static_cast<int>(image->getWidth()), height = static_cast<int>(image->getHeight());
                    return mimeType == "image/png" ? encodePng(width, height, rgba) : encodeBmp(width, height, rgba);
                }
        return std::nullopt;
    }

    std::set<DataFormat> formatsOf(std::span<const std::string> mimeTypes, const ClipboardFetch& fetch)
    {
        std::set<DataFormat> formats;
        if (std::ranges::any_of(textTypes, [&](auto type) { return offered(mimeTypes, type); }))
            formats.insert(DataFormat::PLAIN_TEXT);
        if (offered(mimeTypes, htmlType))
            formats.insert(DataFormat::HTML);
        if (offered(mimeTypes, uriListType))
            if (const auto list = fetch(std::string(uriListType)))
            {
                const auto uris = parseUriList(textOf(*list));
                if (!uris.files.empty())
                    formats.insert(DataFormat::FILES);
                if (!uris.url.empty())
                    formats.insert(DataFormat::URL);
            }
        if (std::ranges::any_of(imageTypes, [&](auto type) { return offered(mimeTypes, type); }))
            formats.insert(DataFormat::IMAGE);
        return formats;
    }

    std::any valueOf(const DataFormat& format, std::span<const std::string> mimeTypes, const ClipboardFetch& fetch)
    {
        if (format == DataFormat::PLAIN_TEXT)
        {
            if (auto text = fetchFirst(mimeTypes, textTypes, fetch))
                return textOf(std::move(*text));
        }
        else if (format == DataFormat::HTML)
        {
            const std::array types{htmlType};
            if (auto html = fetchFirst(mimeTypes, types, fetch))
                return textOf(std::move(*html));
        }
        else if (format == DataFormat::FILES || format == DataFormat::URL)
        {
            const std::array types{uriListType};
            if (const auto list = fetchFirst(mimeTypes, types, fetch))
            {
                auto uris = parseUriList(textOf(*list));
                if (format == DataFormat::FILES && !uris.files.empty())
                    return scene::input::Files(std::move(uris.files));
                if (format == DataFormat::URL && !uris.url.empty())
                    return std::move(uris.url);
            }
        }
        else if (format == DataFormat::IMAGE)
        {
            for (const auto type : imageTypes)
                if (offered(mimeTypes, type))
                    if (const auto data = fetch(std::string(type)))
                    {
                        const auto* bytes = reinterpret_cast<const unsigned char*>(data->data());
                        auto image = std::make_shared<scene::image::Image>(std::span<const unsigned char>(bytes, data->size()));
                        if (!image->isError())
                            return scene::input::ImagePtr(std::move(image));
                    }
        }
        return {};
    }

    std::string encodePng(int width, int height, std::span<const unsigned char> rgba)
    {
        std::string png("\x89PNG\r\n\x1a\n", 8);
        std::string header;
        putBigEndian(header, static_cast<std::uint32_t>(width));
        putBigEndian(header, static_cast<std::uint32_t>(height));
        header += std::string("\x08\x06\x00\x00\x00", 5); // 8 bits, RGBA, deflate, no filter method but 0, no interlace
        chunk(png, "IHDR", header);
        // The rows, each after its filter byte 0, in blocks of deflate that are stored as they are.
        const std::size_t row = static_cast<std::size_t>(width) * 4;
        std::string raw;
        raw.reserve((row + 1) * static_cast<std::size_t>(height));
        for (int y = 0; y < height; ++y)
        {
            raw += '\0';
            raw.append(reinterpret_cast<const char*>(rgba.data()) + row * static_cast<std::size_t>(y), row);
        }
        std::string zlib("\x78\x01", 2);
        std::size_t at = 0;
        do
        {
            const std::size_t length = std::min<std::size_t>(raw.size() - at, 65535);
            zlib += static_cast<char>(at + length == raw.size() ? 1 : 0);
            putLittleEndian(zlib, static_cast<std::uint32_t>(length), 2);
            putLittleEndian(zlib, static_cast<std::uint32_t>(~length & 0xFFFF), 2);
            zlib.append(raw, at, length);
            at += length;
        } while (at < raw.size());
        std::uint32_t a = 1, b = 0;
        for (const char c : raw)
        {
            a = (a + static_cast<unsigned char>(c)) % 65521;
            b = (b + a) % 65521;
        }
        putBigEndian(zlib, (b << 16) | a);
        chunk(png, "IDAT", zlib);
        chunk(png, "IEND", {});
        return png;
    }

    std::string encodeBmp(int width, int height, std::span<const unsigned char> rgba)
    {
        const std::uint32_t pixels = static_cast<std::uint32_t>(width) * static_cast<std::uint32_t>(height) * 4;
        constexpr std::uint32_t fileHeader = 14, infoHeader = 40;
        std::string bmp("BM", 2);
        putLittleEndian(bmp, fileHeader + infoHeader + pixels, 4);
        putLittleEndian(bmp, 0, 4);
        putLittleEndian(bmp, fileHeader + infoHeader, 4);
        putLittleEndian(bmp, infoHeader, 4);
        putLittleEndian(bmp, static_cast<std::uint32_t>(width), 4);
        putLittleEndian(bmp, static_cast<std::uint32_t>(height), 4); // positive: the last row first
        putLittleEndian(bmp, 1, 2);
        putLittleEndian(bmp, 32, 2);
        putLittleEndian(bmp, 0, 4); // BI_RGB: blue, green, red, alpha
        putLittleEndian(bmp, pixels, 4);
        putLittleEndian(bmp, 2835, 4); // 72 dots an inch
        putLittleEndian(bmp, 2835, 4);
        putLittleEndian(bmp, 0, 4);
        putLittleEndian(bmp, 0, 4);
        for (int y = height - 1; y >= 0; --y)
            for (int x = 0; x < width; ++x)
            {
                const auto* p = rgba.data() + (static_cast<std::size_t>(y) * static_cast<std::size_t>(width) + static_cast<std::size_t>(x)) * 4;
                bmp += static_cast<char>(p[2]);
                bmp += static_cast<char>(p[1]);
                bmp += static_cast<char>(p[0]);
                bmp += static_cast<char>(p[3]);
            }
        return bmp;
    }

    std::vector<unsigned char> rgbaOf(const scene::image::Image& image)
    {
        const auto reader = image.getPixelReader();
        const int width = static_cast<int>(image.getWidth()), height = static_cast<int>(image.getHeight());
        if (!reader || width <= 0 || height <= 0)
            return {};
        std::vector<unsigned char> pixels(static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 4);
        reader->getPixels(0, 0, width, height, scene::image::PixelFormat::getByteBgraInstance(), std::span<unsigned char>(pixels), width * 4);
        for (std::size_t i = 0; i < pixels.size(); i += 4)
            std::swap(pixels[i], pixels[i + 2]);
        return pixels;
    }

    std::string toUriList(const std::vector<std::filesystem::path>& files, std::string_view url)
    {
        std::string list;
        for (const auto& file : files)
        {
            std::error_code error;
            auto absolute = std::filesystem::absolute(file, error);
            const std::string path = (error ? file : absolute).generic_string();
            list += "file://";
            for (const char c : path)
                if (unreservedInPath(static_cast<unsigned char>(c)))
                    list += c;
                else
                {
                    constexpr char digits[] = "0123456789ABCDEF";
                    list += '%';
                    list += digits[static_cast<unsigned char>(c) >> 4];
                    list += digits[static_cast<unsigned char>(c) & 15];
                }
            list += "\r\n";
        }
        if (!url.empty())
            list.append(url).append("\r\n");
        return list;
    }

    UriList parseUriList(std::string_view text)
    {
        UriList result;
        while (!text.empty())
        {
            const auto end = text.find('\n');
            std::string_view line = text.substr(0, end);
            text = end == std::string_view::npos ? std::string_view() : text.substr(end + 1);
            while (!line.empty() && (line.back() == '\r' || line.back() == ' '))
                line.remove_suffix(1);
            if (line.empty() || line.front() == '#')
                continue;
            if (line.starts_with("file:"))
            {
                std::string_view rest = line.substr(5);
                if (rest.starts_with("//"))
                {
                    rest.remove_prefix(2);
                    // The host: none or this one; a file of another host is no local file.
                    const auto slash = rest.find('/');
                    const auto host = rest.substr(0, slash);
                    if (slash == std::string_view::npos || (!host.empty() && host != "localhost"))
                        continue;
                    rest.remove_prefix(slash);
                }
                if (rest.starts_with('/'))
                    result.files.emplace_back(percentDecoded(rest));
            }
            else if (result.url.empty())
                result.url = std::string(line);
        }
        return result;
    }
}
