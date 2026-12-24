// SPDX-License-Identifier: MIT
#pragma once

#include <any>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>

#include "CNAUI/scene/image/Image.hpp"
#include "CNAUI/scene/input/DataFormat.hpp"

namespace cnaui::scene::input
{
    using ImagePtr = std::shared_ptr<image::Image>;
    using Files = std::vector<std::filesystem::path>;

    /// Data in one or more formats, to be put on a clipboard.
    class ClipboardContent
    {
    public:
        /// Any type may be stored under an own format; the others need the type of DataFormat.
        ClipboardContent& put(const DataFormat& format, std::any value)
        {
            data_.insert_or_assign(format, std::move(value));
            return *this;
        }
        ClipboardContent& putString(std::string text) { return put(DataFormat::PLAIN_TEXT, std::move(text)); }
        ClipboardContent& putHtml(std::string html) { return put(DataFormat::HTML, std::move(html)); }
        ClipboardContent& putRtf(std::string rtf) { return put(DataFormat::RTF, std::move(rtf)); }
        ClipboardContent& putUrl(std::string url) { return put(DataFormat::URL, std::move(url)); }
        ClipboardContent& putImage(ImagePtr image) { return put(DataFormat::IMAGE, std::move(image)); }
        ClipboardContent& putFiles(Files files) { return put(DataFormat::FILES, std::move(files)); }
        ClipboardContent& putFilesByPath(const std::vector<std::string>& paths) { return putFiles(Files(paths.begin(), paths.end())); }

        [[nodiscard]] bool has(const DataFormat& format) const { return data_.contains(format); }
        template <typename T>
        [[nodiscard]] T get(const DataFormat& format) const
        {
            const auto it = data_.find(format);
            const T* value = it == data_.end() ? nullptr : std::any_cast<T>(&it->second);
            return value != nullptr ? *value : T();
        }
        [[nodiscard]] bool hasString() const { return has(DataFormat::PLAIN_TEXT); }
        [[nodiscard]] bool hasHtml() const { return has(DataFormat::HTML); }
        [[nodiscard]] bool hasRtf() const { return has(DataFormat::RTF); }
        [[nodiscard]] bool hasUrl() const { return has(DataFormat::URL); }
        [[nodiscard]] bool hasImage() const { return has(DataFormat::IMAGE); }
        [[nodiscard]] bool hasFiles() const { return has(DataFormat::FILES); }
        [[nodiscard]] std::string getString() const { return get<std::string>(DataFormat::PLAIN_TEXT); }
        [[nodiscard]] std::string getHtml() const { return get<std::string>(DataFormat::HTML); }
        [[nodiscard]] std::string getRtf() const { return get<std::string>(DataFormat::RTF); }
        [[nodiscard]] std::string getUrl() const { return get<std::string>(DataFormat::URL); }
        [[nodiscard]] ImagePtr getImage() const { return get<ImagePtr>(DataFormat::IMAGE); }
        [[nodiscard]] Files getFiles() const { return get<Files>(DataFormat::FILES); }
        /// All formats with their values.
        [[nodiscard]] const std::map<DataFormat, std::any>& data() const { return data_; }
        /// @name What the map that a ClipboardContent of JavaFX is has as well
        /// @{
        [[nodiscard]] int size() const { return static_cast<int>(data_.size()); }
        [[nodiscard]] bool isEmpty() const { return data_.empty(); }
        [[nodiscard]] bool containsKey(const DataFormat& format) const { return data_.contains(format); }
        /// The value of a format, or an empty one.
        [[nodiscard]] std::any get(const DataFormat& format) const
        {
            const auto it = data_.find(format);
            return it == data_.end() ? std::any() : it->second;
        }
        [[nodiscard]] std::set<DataFormat> keySet() const
        {
            std::set<DataFormat> formats;
            for (const auto& entry : data_)
                formats.insert(entry.first);
            return formats;
        }
        /// Takes a format out; tells what it held.
        std::any remove(const DataFormat& format)
        {
            std::any old = get(format);
            data_.erase(format);
            return old;
        }
        void clear() { data_.clear(); }
        /// @}

    private:
        std::map<DataFormat, std::any> data_;
    };

    /// The clipboard of the system, or the data of a drag gesture (see Dragboard).
    ///
    /// With native windows of SDL text, HTML, RTF, a URL, files and images are exchanged with other applications, as
    /// JavaFX exchanges them on Linux; formats of the application's own stay in this one. Elsewhere only text is
    /// exchanged, and the other formats can be read by this application as long as nobody else changes the clipboard.
    class Clipboard
    {
    public:
        /// Without a window (in tests) it is private to the process.
        static Clipboard& getSystemClipboard();
        /// Replaces everything on the clipboard.
        bool setContent(const ClipboardContent& content);
        void clear() { setContent({}); }
        [[nodiscard]] bool hasContent(const DataFormat& format) const;
        /// Empty if there is nothing in this format.
        [[nodiscard]] std::any getContent(const DataFormat& format) const;
        [[nodiscard]] std::set<DataFormat> getContentTypes() const;
        [[nodiscard]] bool hasString() const { return hasContent(DataFormat::PLAIN_TEXT); }
        [[nodiscard]] bool hasHtml() const { return hasContent(DataFormat::HTML); }
        [[nodiscard]] bool hasRtf() const { return hasContent(DataFormat::RTF); }
        [[nodiscard]] bool hasUrl() const { return hasContent(DataFormat::URL); }
        [[nodiscard]] bool hasImage() const { return hasContent(DataFormat::IMAGE); }
        [[nodiscard]] bool hasFiles() const { return hasContent(DataFormat::FILES); }
        /// Values that are not there are empty.
        /// @{
        [[nodiscard]] std::string getString() const { return value<std::string>(DataFormat::PLAIN_TEXT); }
        [[nodiscard]] std::string getHtml() const { return value<std::string>(DataFormat::HTML); }
        [[nodiscard]] std::string getRtf() const { return value<std::string>(DataFormat::RTF); }
        [[nodiscard]] std::string getUrl() const { return value<std::string>(DataFormat::URL); }
        [[nodiscard]] ImagePtr getImage() const { return value<ImagePtr>(DataFormat::IMAGE); }
        [[nodiscard]] Files getFiles() const { return value<Files>(DataFormat::FILES); }
        /// @}
        /// @internal Connects the clipboard of the platform.
        struct Backend
        {
            /// The formats that another application has put on the clipboard since this one put its content there;
            /// nothing while that content is still there.
            std::function<std::optional<std::set<DataFormat>>()> foreignFormats;
            /// The value of a format that another application has put there; empty if it cannot be read.
            std::function<std::any(const DataFormat&)> read;
            /// Puts the content on the clipboard of the system; false if it could not.
            std::function<bool(const ClipboardContent&)> write;
        };
        void setBackend(Backend backend) { backend_ = std::move(backend); }

    protected:
        Clipboard() = default;
        Clipboard(const Clipboard&) = delete;
        Clipboard& operator=(const Clipboard&) = delete;
        ~Clipboard() = default;

    private:
        /// What another application has put there, if it has.
        [[nodiscard]] std::optional<std::set<DataFormat>> foreign() const { return backend_.foreignFormats ? backend_.foreignFormats() : std::nullopt; }
        template <typename T>
        [[nodiscard]] T value(const DataFormat& format) const
        {
            const std::any any = getContent(format);
            const T* found = std::any_cast<T>(&any);
            return found != nullptr ? *found : T();
        }
        Backend backend_;
        ClipboardContent content_;
    };
}
