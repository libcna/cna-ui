// SPDX-License-Identifier: MIT
// How the content of a clipboard is exchanged with other applications by MIME type, as JavaFX does it on Linux
// (tools/javafx-probes/ClipboardExchangeLab.java). The platform moves the bytes; this decides what they are.
#pragma once

#include <any>
#include <filesystem>
#include <functional>
#include <optional>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "CNAUI/scene/input/Clipboard.hpp"

namespace cnaui::detail
{
    /// Gives the bytes that another application offers in a MIME type, or nothing if it offers none.
    using ClipboardFetch = std::function<std::optional<std::string>(const std::string& mimeType)>;

    /// The MIME types in which a content is offered to other applications: text under the names of text that X11
    /// knows, HTML, RTF, files and a URL in one text/uri-list, an image as PNG and BMP. Formats of the
    /// application's own are not offered: JavaFX offers them as serialized Java objects, which nobody else reads.
    [[nodiscard]] std::vector<std::string> mimeTypesOf(const scene::input::ClipboardContent& content);
    /// The bytes of a content in one of those MIME types; nothing for another one.
    [[nodiscard]] std::optional<std::string> dataOf(const scene::input::ClipboardContent& content, std::string_view mimeType);

    /// The formats that another application offers with these MIME types: text, HTML, files and a URL from a
    /// text/uri-list (which is fetched to tell which of the two it holds), an image from PNG, BMP, JPEG or GIF.
    /// Not RTF, which JavaFX does not read from others either.
    [[nodiscard]] std::set<scene::input::DataFormat> formatsOf(std::span<const std::string> mimeTypes, const ClipboardFetch& fetch);
    /// The value of one of those formats, as Clipboard gives it: std::string, Files or ImagePtr; empty if it cannot
    /// be read.
    [[nodiscard]] std::any valueOf(const scene::input::DataFormat& format, std::span<const std::string> mimeTypes, const ClipboardFetch& fetch);

    /// @name Building blocks
    /// @{
    /// A PNG file of straight RGBA pixels, row by row; its data are not compressed.
    [[nodiscard]] std::string encodePng(int width, int height, std::span<const unsigned char> rgba);
    /// A BMP file of 32 bits a pixel, with alpha, of straight RGBA pixels, row by row.
    [[nodiscard]] std::string encodeBmp(int width, int height, std::span<const unsigned char> rgba);
    /// The straight RGBA pixels of an image, row by row; empty if it has none.
    [[nodiscard]] std::vector<unsigned char> rgbaOf(const scene::image::Image& image);
    /// A text/uri-list: a file:// URI for each file (made absolute, escaped as JavaFX escapes it), then the URL;
    /// each line ends with CR LF.
    [[nodiscard]] std::string toUriList(const std::vector<std::filesystem::path>& files, std::string_view url);
    /// What a text/uri-list holds: the local files and the first other URI. Comments are left out.
    struct UriList
    {
        std::vector<std::filesystem::path> files;
        std::string url;
    };
    [[nodiscard]] UriList parseUriList(std::string_view text);
    /// @}
}
