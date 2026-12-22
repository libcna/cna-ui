// SPDX-License-Identifier: MIT
#pragma once

#include <compare>
#include <string>
#include <vector>

namespace cnaui::scene::input
{
    /// Names a kind of data on a clipboard. Two formats are equal if their identifiers are.
    /// Unlike in JavaFX a format may be created more than once.
    class DataFormat
    {
    public:
        template <typename... Id>
            requires(sizeof...(Id) >= 1 && (std::convertible_to<Id, std::string> && ...))
        explicit DataFormat(Id... identifiers) : identifiers_{std::string(std::move(identifiers))...}
        {
        }
        [[nodiscard]] const std::vector<std::string>& getIdentifiers() const { return identifiers_; }
        [[nodiscard]] std::string toString() const { return "[" + identifiers_.front() + "]"; }
        friend bool operator==(const DataFormat&, const DataFormat&) = default;
        friend auto operator<=>(const DataFormat&, const DataFormat&) = default;

        static const DataFormat PLAIN_TEXT; ///< std::string
        static const DataFormat HTML;       ///< std::string
        static const DataFormat RTF;        ///< std::string
        static const DataFormat URL;        ///< std::string
        static const DataFormat IMAGE;      ///< std::shared_ptr<image::Image>
        static const DataFormat FILES;      ///< std::vector<std::filesystem::path>

    private:
        std::vector<std::string> identifiers_;
    };

    inline const DataFormat DataFormat::PLAIN_TEXT{"text/plain"};
    inline const DataFormat DataFormat::HTML{"text/html"};
    inline const DataFormat DataFormat::RTF{"text/rtf"};
    inline const DataFormat DataFormat::URL{"text/uri-list"};
    inline const DataFormat DataFormat::IMAGE{"application/x-java-rawimage"};
    inline const DataFormat DataFormat::FILES{"application/x-java-file-list", "java.file-list"};
}
