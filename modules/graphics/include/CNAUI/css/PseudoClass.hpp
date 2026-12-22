// SPDX-License-Identifier: MIT
#pragma once

#include <string_view>

namespace cnaui::css
{
    /// A state of a node that selectors can refer to, such as `:hover`. One instance per name.
    class PseudoClass
    {
    public:
        [[nodiscard]] static PseudoClass getPseudoClass(std::string_view name);
        [[nodiscard]] std::string_view getPseudoClassName() const;
        /// @internal
        [[nodiscard]] static PseudoClass withId(int id) { return PseudoClass(id); }
        [[nodiscard]] int id() const { return id_; }
        friend bool operator==(PseudoClass, PseudoClass) = default;

    private:
        explicit PseudoClass(int id) : id_(id) {}
        int id_;
    };
}
