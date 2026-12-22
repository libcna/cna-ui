// SPDX-License-Identifier: MIT
#pragma once

#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace cnaui::fxml
{
    /// An element of an XML document. Prefixes of names stay as they are written.
    struct XmlElement
    {
        struct Attribute
        {
            std::string name, value;
        };
        std::string name;
        std::vector<Attribute> attributes;
        std::vector<XmlElement> children;
        std::string text; ///< all text directly inside, with runs of white space as one space
        int line = 0;

        [[nodiscard]] const std::string* attribute(std::string_view wanted) const
        {
            for (const auto& a : attributes)
                if (a.name == wanted)
                    return &a.value;
            return nullptr;
        }
    };
    struct XmlInstruction
    {
        std::string target, data;
    };
    struct XmlDocument
    {
        std::vector<XmlInstruction> instructions;
        XmlElement root;
    };
    /// Reads UTF-8. Throws XmlError. Document types are skipped; there are no external entities.
    [[nodiscard]] XmlDocument parseXml(std::string_view text);

    struct XmlError
    {
        std::string message;
        int line;
    };
}
