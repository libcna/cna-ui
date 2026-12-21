// SPDX-License-Identifier: MIT
#pragma once

#include <functional>
#include <string>

namespace cnaui::scene::input
{
    /// Text to be put on the clipboard.
    class ClipboardContent
    {
    public:
        ClipboardContent& putString(std::string text)
        {
            text_ = std::move(text);
            return *this;
        }
        [[nodiscard]] const std::string& getString() const { return text_; }

    private:
        std::string text_;
    };

    /// The clipboard of the system. Without a window (in tests) it is private to the process.
    class Clipboard
    {
    public:
        static Clipboard& getSystemClipboard();
        [[nodiscard]] std::string getString() const;
        [[nodiscard]] bool hasString() const { return !getString().empty(); }
        bool setContent(const ClipboardContent& content);
        void clear() { setContent({}); }

        /// @internal Connects the clipboard of the platform.
        struct Backend
        {
            std::function<std::string()> read;
            std::function<bool(const std::string&)> write;
        };
        void setBackend(Backend backend) { backend_ = std::move(backend); }

    private:
        Backend backend_;
        std::string text_;
    };
}
