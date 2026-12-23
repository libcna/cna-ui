// SPDX-License-Identifier: MIT
#pragma once

#include <any>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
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
    /// Only text is exchanged with other applications. The other formats can be read by this one, as
    /// long as nobody else changes the clipboard.
    class Clipboard
    {
    public:
        /// Without a window (in tests) it is private to the process.
        static Clipboard& getSystemClipboard();

        /// Replaces everything on the clipboard.
        bool setContent(const ClipboardContent& content);
        void clear() { setContent({}); }
        [[nodiscard]] bool hasContent(const DataFormat& format) const { return current().has(format); }
        /// Empty if there is nothing in this format.
        [[nodiscard]] std::any getContent(const DataFormat& format) const;
        [[nodiscard]] std::set<DataFormat> getContentTypes() const;

        [[nodiscard]] bool hasString() const { return current().hasString(); }
        [[nodiscard]] bool hasHtml() const { return current().hasHtml(); }
        [[nodiscard]] bool hasRtf() const { return current().hasRtf(); }
        [[nodiscard]] bool hasUrl() const { return current().hasUrl(); }
        [[nodiscard]] bool hasImage() const { return current().hasImage(); }
        [[nodiscard]] bool hasFiles() const { return current().hasFiles(); }
        /// Values that are not there are empty.
        /// @{
        [[nodiscard]] std::string getString() const { return current().getString(); }
        [[nodiscard]] std::string getHtml() const { return current().getHtml(); }
        [[nodiscard]] std::string getRtf() const { return current().getRtf(); }
        [[nodiscard]] std::string getUrl() const { return current().getUrl(); }
        [[nodiscard]] ImagePtr getImage() const { return current().getImage(); }
        [[nodiscard]] Files getFiles() const { return current().getFiles(); }
        /// @}

        /// @internal Connects the clipboard of the platform.
        struct Backend
        {
            std::function<std::string()> read;
            std::function<bool(const std::string&)> write;
        };
        void setBackend(Backend backend) { backend_ = std::move(backend); }

    protected:
        Clipboard() = default;
        Clipboard(const Clipboard&) = delete;
        Clipboard& operator=(const Clipboard&) = delete;
        ~Clipboard() = default;

    private:
        [[nodiscard]] ClipboardContent current() const;
        Backend backend_;
        ClipboardContent content_;
    };
}
