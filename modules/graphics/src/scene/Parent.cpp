// SPDX-License-Identifier: MIT
#include "CNAUI/scene/Parent.hpp"

#include <algorithm>
#include <stdexcept>

#include "CNAUI/detail/UiThread.hpp"
#include "CNAUI/scene/Scene.hpp"
#include "CNAUI/stage/Window.hpp"

namespace cnaui::scene
{
    Parent::Parent() : children_(*this), needsLayout_(this, "needsLayout", true)
    {
        setAccessibleRole(AccessibleRole::PARENT);
        stylesheets_.subscribe([this] { reapplyCss(); });
    }

    // The children of a parent that goes away are left as if they had been removed: without parent and scene, and no
    // longer disabled or turned by what the parent was.
    Parent::~Parent()
    {
        for (const auto& child : children_)
        {
            child->parent_.store(nullptr);
            child->setSceneInternal(nullptr);
            child->updateDisabled();
            child->updateOrientation();
        }
    }

    void Parent::ChildList::onProposedChange(const std::vector<NodePtr>& items, int from, int to)
    {
        // JavaFX 21 (tools/javafx-probes/FxThreadLab): the children of a parent in a shown scene change on the UI thread
        // only; elsewhere any thread may change them.
        if (const Scene* scene = owner_.getScene(); scene != nullptr && scene->getWindow() != nullptr && scene->getWindow()->isShowing())
            detail::UiThread::instance().check("Not on FX application thread");
        for (std::size_t i = 0; i < items.size(); ++i)
        {
            const auto& item = items[i];
            if (!item)
                throw std::invalid_argument("Children: child node is null");
            if (!item->clipping_.empty())
                throw std::invalid_argument("Children: the node is the clip of another node");
            for (const Node* node = &owner_; node != nullptr; node = node->getParent())
                if (node == item.get())
                    throw std::invalid_argument("Children: cycle detected");
            if (std::find(items.begin(), items.begin() + static_cast<std::ptrdiff_t>(i), item) != items.begin() + static_cast<std::ptrdiff_t>(i))
                throw std::invalid_argument("Children: duplicate children added");
            if (item->getParent() == &owner_)
                if (const int at = indexOf(item); at >= 0 && (at < from || at >= to))
                    throw std::invalid_argument("Children: duplicate children added");
        }
        for (const auto& item : items)
            if (auto* parent = item->getParent(); parent != nullptr && parent != &owner_)
                parent->children_.remove(item);
    }

    void Parent::ChildList::onChanged(Change& change)
    {
        bool structure = false;
        while (change.next())
        {
            if (change.wasPermutated())
                continue;
            structure = true;
            for (const auto& child : change.getRemoved())
                if (!contains(child))
                {
                    child->parent_.store(nullptr); // the order of JavaFX: the parent goes before the scene
                    child->setSceneInternal(nullptr);
                    child->updateDisabled();
                    child->updateOrientation();
                }
            for (const auto& child : change.getAddedSubList())
            {
                child->parent_.store(&owner_);
                child->cssDirty_ = child->cssDeep_ = true;
                child->setSceneInternal(owner_.getScene());
                child->updateDisabled();
                child->updateOrientation();
            }
        }
        if (structure)
        {
            for (Parent* parent = &owner_; parent != nullptr && !parent->cssDirtyBelow_; parent = parent->getParent())
                parent->cssDirtyBelow_ = true;
            owner_.childrenChanged();
        }
        owner_.geometryChanged();
        owner_.requestLayout();
    }

    void Parent::setSceneInternal(Scene* scene)
    {
        if (getScene() == scene)
            return;
        Node::setSceneInternal(scene);
        for (const auto& child : std::vector<NodePtr>(children_.asVector()))
            child->setSceneInternal(scene);
    }

    void Parent::updateDisabled()
    {
        Node::updateDisabled(); // which tells the children, see the property in Node
    }

    std::vector<Node*> Parent::getManagedChildren() const
    {
        std::vector<Node*> result;
        for (const auto& child : children_)
            if (child->isManaged())
                result.push_back(child.get());
        return result;
    }

    void Parent::requestLayout()
    {
        minWidth_.valid = minHeight_.valid = prefWidth_.valid = prefHeight_.valid = false;
        if (performingLayout_)
            return;
        const bool already = needsLayout_.get();
        needsLayout_.set(true);
        Parent* parent = getParent();
        if (parent != nullptr && isManaged())
        {
            if (!already || !parent->needsLayout_.get())
                parent->requestLayout();
        }
        else if (parent != nullptr)
            parent->markBranchForLayout();
        if (parent != nullptr && parent->performingLayout_)
            parent->markBranchForLayout();
        if (parent == nullptr && subSceneHost_ != nullptr)
            subSceneHost_->hostedLayoutNeeded();
        if (auto* scene = getScene())
            scene->requestFrame();
    }

    void Parent::markBranchForLayout()
    {
        for (Parent* parent = this; parent != nullptr && !parent->layoutBelow_; parent = parent->getParent())
            parent->layoutBelow_ = true;
    }

    void Parent::layout()
    {
        if (performingLayout_)
            return;
        if (needsLayout_.get())
        {
            performingLayout_ = true;
            try
            {
                layoutChildren();
            }
            catch (...)
            {
                performingLayout_ = false;
                throw;
            }
            performingLayout_ = false;
            needsLayout_.set(false);
        }
        layoutBelow_ = false;
        for (const auto& child : std::vector<NodePtr>(children_.asVector()))
        {
            if (auto* parent = dynamic_cast<Parent*>(child.get()); parent != nullptr && (parent->needsLayout_.get() || parent->layoutBelow_))
                parent->layout();
            else if (parent == nullptr)
                child->layoutHosted();
        }
    }

    void Parent::layoutChildren()
    {
        for (Node* child : getManagedChildren())
            child->autosize();
    }

    double Parent::computePrefWidth(double) const
    {
        double low = 0, high = 0;
        for (const Node* child : getManagedChildren())
        {
            const double x = child->getLayoutBounds().getMinX() + child->getLayoutX();
            low = std::min(low, x);
            high = std::max(high, x + child->prefWidth(-1));
        }
        return high - low;
    }

    double Parent::computePrefHeight(double) const
    {
        double low = 0, high = 0;
        for (const Node* child : getManagedChildren())
        {
            const double y = child->getLayoutBounds().getMinY() + child->getLayoutY();
            low = std::min(low, y);
            high = std::max(high, y + child->prefHeight(-1));
        }
        return high - low;
    }

    double Parent::getBaselineOffset() const
    {
        for (const Node* child : getManagedChildren())
        {
            const double offset = child->getBaselineOffset();
            if (offset == BASELINE_OFFSET_SAME_AS_HEIGHT)
                continue;
            return child->getLayoutBounds().getMinY() + child->getLayoutY() + offset;
        }
        return Node::getBaselineOffset();
    }

    Node::Bounds Parent::childBounds() const
    {
        Bounds bounds;
        for (const auto& child : children_)
            if (child->isVisible())
                bounds = bounds.united(child->getBoundsInParent());
        return bounds;
    }

    Node::Bounds Parent::transformedBounds(const transform::Matrix& matrix) const
    {
        if (getEffect() || getClip()) // which change what is seen of the whole
            return Node::transformedBounds(matrix);
        Bounds bounds;
        for (const auto& child : children_)
            if (child->isVisible())
                bounds = bounds.united(child->transformedBounds(matrix * child->getLocalToParentTransform()));
        return bounds;
    }

    bool Parent::contains(double x, double y) const
    {
        return std::ranges::any_of(children_, [&](const NodePtr& child) { return child->isVisible() && child->contains(child->parentToLocal({x, y})); });
    }

    std::vector<Node*> Parent::paintOrder() const
    {
        std::vector<Node*> order;
        order.reserve(static_cast<std::size_t>(children_.size()));
        bool sorted = true;
        for (const auto& child : children_)
        {
            sorted = sorted && (order.empty() || order.back()->getViewOrder() >= child->getViewOrder());
            order.push_back(child.get());
        }
        if (!sorted)
            std::ranges::stable_sort(order, std::ranges::greater(), [](const Node* node) { return node->getViewOrder(); });
        return order;
    }

    void Parent::paintChildren(detail::Painter& painter) const
    {
        for (const Node* child : paintOrder())
            child->render(painter);
    }

    Node* Parent::pickLocal(Point2D local)
    {
        if (!getBoundsInLocal().contains(local))
            return nullptr;
        if (const auto& clip = getClip(); clip && !clip->contains(clip->parentToLocal(local)))
            return nullptr;
        const auto order = paintOrder();
        for (auto it = order.rbegin(); it != order.rend(); ++it)
            if (Node* found = (*it)->pick(local))
                return found;
        return Node::pickLocal(local);
    }

    bool Parent::paintsOverlapping() const
    {
        std::vector<Bounds> places;
        for (const auto& child : children_)
        {
            if (!child->isVisible() || child->getOpacity() <= 0)
                continue;
            const Bounds& place = child->getBoundsInParent();
            if (place.isEmpty())
                continue;
            // A child with an opacity or effect of its own is one picture already.
            if ((child->getOpacity() >= 1 && !child->getEffect() && child->paintsOverlapping()) || places.size() > 60 ||
                std::ranges::any_of(places, [&](const Bounds& other) { const Bounds both = other.intersected(place); return both.getWidth() > 0.01 && both.getHeight() > 0.01; }))
                return true;
            places.push_back(place);
        }
        return false;
    }

    std::any Parent::queryAccessibleAttribute(AccessibleAttribute attribute, const std::vector<std::any>& parameters)
    {
        if (attribute == AccessibleAttribute::CHILDREN)
            return children_.asVector();
        return Node::queryAccessibleAttribute(attribute, parameters);
    }
}
