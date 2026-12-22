// SPDX-License-Identifier: MIT
#pragma once

#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "CNAUI/reflect/TypeRegistry.hpp"

namespace cnaui::fxml
{
    /// The language inside of `${...}`: numbers, 'texts', true, false, null, paths such as
    /// `slider.value`, the operators + - * / % ! == != < <= > >= && ||, and parentheses.
    class Expression
    {
    public:
        /// Finds a variable by name.
        using Variables = std::function<reflect::Value(const std::string&)>;
        /// A property that the result depends on.
        struct Source
        {
            reflect::Object object;
            const reflect::Member* member;
            void* self;
        };
        struct Node;

        /// Throws std::invalid_argument.
        explicit Expression(std::string_view text);
        /// Adds the properties that were read to @p sources if it is not null.
        [[nodiscard]] reflect::Value evaluate(const Variables& variables, std::vector<Source>* sources = nullptr) const;

    private:
        std::shared_ptr<const Node> root_;
    };
}
