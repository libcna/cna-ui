// SPDX-License-Identifier: MIT
#pragma once

#include <map>
#include <memory>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

#include "CNAUI/css/CssValue.hpp"
#include "CNAUI/detail/StyleMap.hpp"

namespace cnaui::scene
{
    class Node;
    class Scene;
    class SubScene;
}

namespace cnaui::detail
{
    /// A style sheet prepared for finding the rules that may match a node.
    struct IndexedSheet
    {
        struct Candidate
        {
            int rule;
            const css::Selector* selector;
        };
        std::shared_ptr<const css::Stylesheet> sheet;
        css::StyleOrigin origin = css::StyleOrigin::AUTHOR;
        std::unordered_map<std::string, std::vector<Candidate>> byId, byClass, byType;
        std::vector<Candidate> universal;
        std::set<int> deepPseudoClasses; ///< those whose change can affect descendants
    };
    using SheetPtr = std::shared_ptr<const IndexedSheet>;

    /// Finds, merges and applies the styles of the nodes of one scene.
    class StyleEngine
    {
    public:
        explicit StyleEngine(scene::Scene& scene) : scene_(scene) {}

        /// Applies styles where something changed.
        void applyPending();
        /// Applies styles to a subtree, whatever changed.
        void apply(scene::Node& node);
        /// The style sheets of the scene changed.
        void sheetsChanged();
        [[nodiscard]] bool affectsDescendants(css::PseudoClass pseudoClass);

        [[nodiscard]] static bool matches(const css::Selector& selector, const scene::Node& node);
        /// Sheets used below everything else by all scenes.
        static void addUserAgentStylesheet(std::string_view text);

    private:
        void visit(scene::Node& node, bool force);
        void style(scene::Node& node);
        [[nodiscard]] const std::vector<SheetPtr>& sceneSheets();
        [[nodiscard]] std::vector<SheetPtr> sheetsFor(const scene::Node& node);
        [[nodiscard]] static const scene::SubScene* subSceneOf(const scene::Node& node);
        [[nodiscard]] std::vector<SheetPtr> sheetsInside(const scene::Node& node, const scene::SubScene& host);
        [[nodiscard]] std::shared_ptr<const StyleMap> matched(const scene::Node& node);

        scene::Scene& scene_;
        std::vector<SheetPtr> sheets_;
        bool sheetsValid_ = false;
        std::size_t userAgentCount_ = 0, userAgentRevision_ = 0;
        bool parentSheets_ = false; ///< some parent has style sheets of its own
        std::map<std::vector<const void*>, std::shared_ptr<const StyleMap>> cache_;
    };
}
