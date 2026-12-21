// SPDX-License-Identifier: MIT
#pragma once

#include <concepts>
#include <string>
#include <vector>

#include "CNAUI/animation/KeyValue.hpp"
#include "CNAUI/event/ActionEvent.hpp"
#include "CNAUI/event/EventHandler.hpp"

namespace cnaui::animation
{
    /// Values of properties at one time of a Timeline, and something to do then.
    class KeyFrame
    {
    public:
        using Handler = event::EventHandler<event::ActionEvent>;
        KeyFrame(util::Duration time, std::string name, Handler onFinished, std::vector<KeyValue> values);
        KeyFrame(util::Duration time, std::string name, Handler onFinished, std::same_as<KeyValue> auto... values) : KeyFrame(time, std::move(name), std::move(onFinished), std::vector<KeyValue>{std::move(values)...}) {}
        KeyFrame(util::Duration time, Handler onFinished, std::same_as<KeyValue> auto... values) : KeyFrame(time, std::string(), std::move(onFinished), std::vector<KeyValue>{std::move(values)...}) {}
        KeyFrame(util::Duration time, std::string name, std::same_as<KeyValue> auto... values) : KeyFrame(time, std::move(name), Handler(), std::vector<KeyValue>{std::move(values)...}) {}
        KeyFrame(util::Duration time, const char* name, std::same_as<KeyValue> auto... values) : KeyFrame(time, std::string(name), Handler(), std::vector<KeyValue>{std::move(values)...}) {}
        explicit KeyFrame(util::Duration time, std::same_as<KeyValue> auto... values) : KeyFrame(time, std::string(), Handler(), std::vector<KeyValue>{std::move(values)...}) {}

        [[nodiscard]] util::Duration getTime() const { return time_; }
        [[nodiscard]] const std::string& getName() const { return name_; }
        [[nodiscard]] const std::vector<KeyValue>& getValues() const { return values_; }
        [[nodiscard]] const Handler& getOnFinished() const { return onFinished_; }
        friend bool operator==(const KeyFrame&, const KeyFrame&) = default;

    private:
        util::Duration time_;
        std::string name_;
        Handler onFinished_;
        std::vector<KeyValue> values_;
    };
}
