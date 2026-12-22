// SPDX-License-Identifier: MIT
#pragma once

#include <memory>

#include "CNAUI/scene/input/KeyCombination.hpp"

namespace cnaui::scene::input
{
    /// Keys, usually Alt and a letter, that focus and activate a node. Controls make them from an
    /// underscore in their text; see Scene::addMnemonic() for others.
    class Mnemonic
    {
    public:
        Mnemonic(const std::shared_ptr<Node>& node, KeyCombination keyCombination) : node_(node), keyCombination_(std::move(keyCombination)) {}
        [[nodiscard]] std::shared_ptr<Node> getNode() const { return node_.lock(); }
        void setNode(const std::shared_ptr<Node>& node) { node_ = node; }
        [[nodiscard]] const KeyCombination& getKeyCombination() const { return keyCombination_; }
        void setKeyCombination(KeyCombination combination) { keyCombination_ = std::move(combination); }
        /// Activates the node: a button does what a click does, other nodes get an ActionEvent.
        void fire() const;

    private:
        std::weak_ptr<Node> node_;
        KeyCombination keyCombination_;
    };
}
