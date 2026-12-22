// SPDX-License-Identifier: MIT
#pragma once

#include <map>
#include <memory>
#include <string>
#include <string_view>

namespace cnaui::util
{
    /// Texts by key, for one language: `java.util.ResourceBundle`.
    class ResourceBundle
    {
    public:
        explicit ResourceBundle(std::map<std::string, std::string, std::less<>> texts = {}) : texts_(std::move(texts)) {}
        /// Reads a Java `.properties` file in UTF-8; throws std::runtime_error if it cannot be read.
        /// There is no search for a language: choose the file.
        [[nodiscard]] static std::shared_ptr<ResourceBundle> getBundle(const std::string& path);
        /// The same with the content of a file.
        [[nodiscard]] static std::shared_ptr<ResourceBundle> parse(std::string_view content);
        [[nodiscard]] bool containsKey(std::string_view key) const { return texts_.contains(key); }
        /// Throws std::out_of_range if there is no such key.
        [[nodiscard]] const std::string& getString(std::string_view key) const;

    private:
        std::map<std::string, std::string, std::less<>> texts_;
    };
}
