// SPDX-License-Identifier: MIT
#include "CNAUI/scene/control/PopupControl.hpp"

#include "CNAUI/scene/Scene.hpp"
#include "Styles.hpp"

namespace cnaui::scene::control
{
    /// Holds the node of a skin and has the style of the popup.
    class PopupControl::Bridge final : public layout::Region
    {
    public:
        void show(const NodePtr& node)
        {
            if (node)
                getChildren().setAll({node});
            else
                getChildren().clear();
        }

    protected:
        [[nodiscard]] double computePrefWidth(double height) const override
        {
            const auto* node = child();
            return node != nullptr ? node->prefWidth(height) + snappedLeftInset() + snappedRightInset() : 0;
        }
        [[nodiscard]] double computePrefHeight(double width) const override
        {
            const auto* node = child();
            return node != nullptr ? node->prefHeight(width) + snappedTopInset() + snappedBottomInset() : 0;
        }
        void layoutChildren() override
        {
            if (auto* node = child())
                layoutInArea(*node, snappedLeftInset(), snappedTopInset(), getWidth() - snappedLeftInset() - snappedRightInset(), getHeight() - snappedTopInset() - snappedBottomInset(), 0, {}, true, true,
                             geometry::HPos::LEFT, geometry::VPos::TOP);
        }

    private:
        [[nodiscard]] Node* child() const { return getChildren().isEmpty() ? nullptr : getChildren().get(0).get(); }
    };

    PopupControl::PopupControl() : PopupControl(std::make_shared<Bridge>()) {}

    PopupControl::PopupControl(const std::shared_ptr<layout::Region>& content)
        : content_(content), styled_(content), skin_(this, "skin", nullptr, [this] { skinChanged(); }), id_(this, "id", "", [this] { styled_->setId(getId()); }),
          style_(this, "style", "", [this] { styled_->setStyle(getStyle()); }),
          minWidth_(this, "minWidth", USE_COMPUTED_SIZE, [this] { styled_->setMinWidth(getMinWidth()); }),
          minHeight_(this, "minHeight", USE_COMPUTED_SIZE, [this] { styled_->setMinHeight(getMinHeight()); }),
          prefWidth_(this, "prefWidth", USE_COMPUTED_SIZE, [this] { styled_->setPrefWidth(getPrefWidth()); }),
          prefHeight_(this, "prefHeight", USE_COMPUTED_SIZE, [this] { styled_->setPrefHeight(getPrefHeight()); }),
          maxWidth_(this, "maxWidth", USE_COMPUTED_SIZE, [this] { styled_->setMaxWidth(getMaxWidth()); }),
          maxHeight_(this, "maxHeight", USE_COMPUTED_SIZE, [this] { styled_->setMaxHeight(getMaxHeight()); })
    {
        installStyles();
        setAnchorLocation(AnchorLocation::CONTENT_TOP_LEFT); // as in JavaFX; the content fills the window here, so the place is the same
        resizing_ = true; // as in JavaFX a popup control has the size 0 before it shows, where other windows have none
        width_.store(0);
        height_.store(0);
        resizing_ = false;
        styleClassChanges_ = styleClass_.subscribe([this] { copyStyleClass(); });
        setSceneInternal(std::make_shared<Scene>(content, -1, -1, paint::Paint()));
    }

    PopupControl::~PopupControl()
    {
        if (installed_)
            installed_->dispose();
    }

    void PopupControl::aboutToShow()
    {
        if (!getSkin())
            if (auto skin = createDefaultSkin())
                setSkin(std::move(skin));
    }

    void PopupControl::skinChanged()
    {
        if (installed_)
            installed_->dispose();
        if (const auto bridge = std::dynamic_pointer_cast<Bridge>(styled_))
            bridge->show(nullptr);
        installed_ = getSkin();
        const auto node = installed_ ? installed_->getNode() : nullptr;
        if (node == content_)
            return styleNode(content_);
        auto bridge = std::dynamic_pointer_cast<Bridge>(styled_);
        if (!bridge)
            styleNode(bridge = std::make_shared<Bridge>());
        bridge->show(node);
    }

    void PopupControl::styleNode(const std::shared_ptr<layout::Region>& node)
    {
        if (node == styled_)
            return;
        for (const auto& name : std::exchange(copied_, {}))
            styled_->getStyleClass().remove(name);
        styled_ = node;
        node->setId(getId());
        node->setStyle(getStyle());
        copyStyleClass();
        for (const auto& state : states_)
            node->pseudoClassStateChanged(state, true);
        if (getMinWidth() != USE_COMPUTED_SIZE)
            node->setMinWidth(getMinWidth());
        if (getMinHeight() != USE_COMPUTED_SIZE)
            node->setMinHeight(getMinHeight());
        if (getPrefWidth() != USE_COMPUTED_SIZE)
            node->setPrefWidth(getPrefWidth());
        if (getPrefHeight() != USE_COMPUTED_SIZE)
            node->setPrefHeight(getPrefHeight());
        if (getMaxWidth() != USE_COMPUTED_SIZE)
            node->setMaxWidth(getMaxWidth());
        if (getMaxHeight() != USE_COMPUTED_SIZE)
            node->setMaxHeight(getMaxHeight());
        getScene()->setRoot(node);
    }

    void PopupControl::copyStyleClass()
    {
        auto& classes = styled_->getStyleClass(); // it also has "root"
        for (const auto& name : copied_)
            classes.remove(name);
        copied_ = styleClass_.asVector();
        classes.addAll(copied_);
    }

    void PopupControl::pseudoClassStateChanged(css::PseudoClass pseudoClass, bool active)
    {
        std::erase(states_, pseudoClass);
        if (active)
            states_.push_back(pseudoClass);
        styled_->pseudoClassStateChanged(pseudoClass, active);
    }
}
