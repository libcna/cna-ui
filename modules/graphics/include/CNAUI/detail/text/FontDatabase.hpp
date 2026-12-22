// SPDX-License-Identifier: MIT
#pragma once

#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "CNAUI/detail/text/FontFace.hpp"

namespace cnaui::detail
{
    /// Family and style, without a style that means nothing.
    [[nodiscard]] std::string fullName(const FontFace& face);

    /// Finds font files. The directories of the system are read when a family other than the
    /// bundled one, or a character it lacks, is needed for the first time.
    class FontDatabase
    {
    public:
        static FontDatabase& instance();

        /// Never null: falls back to the bundled font.
        [[nodiscard]] std::shared_ptr<FontFace> find(const std::string& family, int weight, bool italic);
        /// A face that has @p codePoint, or @p preferred when there is none.
        [[nodiscard]] std::shared_ptr<FontFace> faceFor(const std::shared_ptr<FontFace>& preferred, char32_t codePoint);
        std::shared_ptr<FontFace> load(const std::string& path, int index = 0);
        [[nodiscard]] std::vector<std::string> families();
        /// Full names of the fonts of a family, or of all if it is empty.
        [[nodiscard]] std::vector<std::string> names(const std::string& family);

    private:
        struct Entry
        {
            std::string path; ///< empty for the bundled font
            int index = 0;
            std::string family;
            int weight = 400;
            bool italic = false;
            std::shared_ptr<FontFace> face;
            std::string name;
            int width = 5; ///< FontFace::widthClass()
        };
        FontDatabase();
        void scan();
        std::shared_ptr<FontFace> open(Entry& entry);
        std::shared_ptr<FontFace> match(const std::string& family, int weight, bool italic);

        std::vector<Entry> entries_;
        std::map<std::string, std::shared_ptr<FontFace>> found_;
        std::unordered_map<char32_t, std::shared_ptr<FontFace>> fallbacks_;
        bool scanned_ = false;
    };
}
