// SPDX-License-Identifier: MIT
#pragma once

#include <functional>
#include <memory>
#include <string>
#include <utility>

namespace cnaui::util
{
    /// Converts between values and their text form.
    template <typename T>
    class StringConverter
    {
    public:
        virtual ~StringConverter() = default;
        [[nodiscard]] virtual std::string toString(const T& value) const = 0;
        [[nodiscard]] virtual T fromString(const std::string& text) const = 0;

        /// CNAUI extension: builds a converter from two functions.
        [[nodiscard]] static std::shared_ptr<StringConverter> of(std::function<std::string(const T&)> to,
                                                                 std::function<T(const std::string&)> from)
        {
            struct Functional final : StringConverter
            {
                std::function<std::string(const T&)> to;
                std::function<T(const std::string&)> from;
                std::string toString(const T& value) const override { return to(value); }
                T fromString(const std::string& text) const override { return from(text); }
            };
            auto converter = std::make_shared<Functional>();
            converter->to = std::move(to);
            converter->from = std::move(from);
            return converter;
        }
    };
}
