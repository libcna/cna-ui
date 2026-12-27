// SPDX-License-Identifier: MIT
#include "CNAUI/css/converter/Converters.hpp"
#include "CNAUI/scene/Node.hpp"

#include "CNAUI/scene/Camera.hpp"
#include "CNAUI/event/ActionEvent.hpp"
#include "CNAUI/scene/effect/Effects.hpp"
#include "CNAUI/scene/input/Mnemonic.hpp"

#include <cstdint>
#include <format>
#include <utility>
#include <cctype>
#include <algorithm>
#include <cmath>
#include <map>
#include <tuple>

#include "../css/StyleEngine.hpp"
#include "CNAUI/scene/Parent.hpp"
#include "CNAUI/scene/Scene.hpp"
#include "CNAUI/stage/Window.hpp"

namespace cnaui::scene
{
    using event::Event;
    using input::MouseEvent;
    using transform::Matrix;

    namespace
    {
        using EffectPtr = std::shared_ptr<effect::Effect>;

        std::optional<std::pair<EffectPtr, css::StyleOrigin>> readEffect(const css::StyleLookup& styles, const EffectPtr&)
        {
            static const css::NameId name = css::nameId("-fx-effect");
            const auto found = styles.find(name, false);
            return found ? std::optional(std::pair(css::toEffect(found->value, styles.units()), found->origin)) : std::nullopt;
        }
    }

    namespace
    {
        int blendingNodes = 0;

        std::optional<std::pair<std::optional<effect::BlendMode>, css::StyleOrigin>> readBlendMode(const css::StyleLookup& styles, const std::optional<effect::BlendMode>&)
        {
            using E = effect::BlendMode;
            static const css::NameId name = css::nameId("-fx-blend-mode");
            static constexpr std::pair<std::string_view, E> names[] = {
                {"add", E::ADD}, {"blue", E::BLUE}, {"color-burn", E::COLOR_BURN}, {"color-dodge", E::COLOR_DODGE}, {"darken", E::DARKEN}, {"difference", E::DIFFERENCE},
                {"exclusion", E::EXCLUSION}, {"green", E::GREEN}, {"hard-light", E::HARD_LIGHT}, {"lighten", E::LIGHTEN}, {"multiply", E::MULTIPLY}, {"overlay", E::OVERLAY},
                {"red", E::RED}, {"screen", E::SCREEN}, {"soft-light", E::SOFT_LIGHT}, {"src-atop", E::SRC_ATOP}, {"src-over", E::SRC_OVER}};
            const auto found = styles.find(name, false);
            if (!found)
                return std::nullopt;
            return std::pair(css::toEnum<E>(found->value, names), found->origin);
        }
    }

    Node::BlendProperty::BlendProperty(Node& owner)
        : StyleableProperty(&owner, &owner, "blendMode", "-fx-blend-mode", std::nullopt, Reader(readBlendMode), [this, &owner] {
              count();
              owner.requestRepaint();
          })
    {
    }
    Node::BlendProperty::~BlendProperty()
    {
        if (counted_)
            --blendingNodes;
    }
    void Node::BlendProperty::count()
    {
        if (const bool now = get().has_value(); std::exchange(counted_, now) != now)
            blendingNodes += now ? 1 : -1;
    }

    Node::Node()
        : id_(this, "id", "", [this] { reapplyCss(); }), style_(this, "style", "",
                                                                 [this] {
                                                                     inlineSheet_ = getStyle().empty() ? nullptr : css::CssParser().parseInlineStyle(getStyle());
                                                                     reapplyCss();
                                                                 }),
          userData_(this, "userData"), parent_(this, "parent", nullptr, [this] { updateDisabled(); }), scene_(this, "scene", nullptr),
          visible_(this, this, "visible", "visibility", true,
                   css::StyleableProperty<bool>::Reader([](const css::StyleLookup& styles, const bool&) -> std::optional<std::pair<bool, css::StyleOrigin>> {
                       static const css::NameId name = css::nameId("visibility");
                       const auto found = styles.find(name, true);
                       return found ? std::optional(std::pair(found->value.isIdentifier("visible"), found->origin)) : std::nullopt;
                   }),
                   [this] {
                       if (auto* parent = getParent())
                           parent->geometryChanged();
                       requestRepaint();
                       if (getScene() != nullptr)
                           getScene()->checkFocusOwner();
                   }),
          managed_(this, this, "managed", "-fx-managed", true,
                   [this] {
                       if (auto* parent = getParent())
                           parent->requestLayout();
                   }),
          opacity_(this, this, "opacity", "-fx-opacity", 1.0, [this] { requestRepaint(); }), cursor_(this, this, "cursor", "-fx-cursor", Cursor(), {}, true),
          effect_(this, this, "effect", "-fx-effect", nullptr, css::StyleableProperty<EffectPtr>::Reader(readEffect),
                  [this] {
                      effectWatch_ = getEffect() ? util::ScopedSubscription(getEffect()->stampProperty().addListener([this](const beans::Observable&) { geometryChanged(false); })) : util::ScopedSubscription();
                      geometryChanged(false);
                  }),
          clip_(*this), viewOrder_(this, this, "viewOrder", "-fx-view-order", 0.0, [this] { requestRepaint(); }),
          layoutX_(this, "layoutX", 0.0, [this] { transformChanged(); }), layoutY_(this, "layoutY", 0.0, [this] { transformChanged(); }),
          translateX_(this, this, "translateX", "-fx-translate-x", 0.0, [this] { transformChanged(); }),
          translateY_(this, this, "translateY", "-fx-translate-y", 0.0, [this] { transformChanged(); }),
          scaleX_(this, this, "scaleX", "-fx-scale-x", 1.0, [this] { transformChanged(); }), scaleY_(this, this, "scaleY", "-fx-scale-y", 1.0, [this] { transformChanged(); }),
          rotate_(this, this, "rotate", "-fx-rotate", 0.0, [this] { transformChanged(); }), translateZ_(this, "translateZ", 0.0, [this] { transformChanged(); }),
          scaleZ_(this, "scaleZ", 1.0, [this] { transformChanged(); }), rotationAxis_(this, "rotationAxis", geometry::Point3D(0, 0, 1), [this] { transformChanged(); }),
          layoutBounds_(*this, "layoutBounds", &Node::computeLayoutBounds),
          boundsInLocal_(*this, "boundsInLocal", &Node::computeBoundsInLocal), boundsInParent_(*this, "boundsInParent", &Node::computeBoundsInParent),
          disable_(this, "disable", false, [this] { updateDisabled(); }), disabled_(this, "disabled", false,
                    [this] {
                        // As in JavaFX what is inside hears of it first, the node itself last.
                        for (const auto& child : std::vector<NodePtr>(childNodes()))
                            child->updateDisabled();
                    }),
          nodeOrientation_(this, "nodeOrientation", geometry::NodeOrientation::INHERIT, [this] { updateOrientation(); }),
          effectiveNodeOrientation_(this, "effectiveNodeOrientation", geometry::NodeOrientation::LEFT_TO_RIGHT), mouseTransparent_(this, "mouseTransparent", false),
          pickOnBounds_(this, "pickOnBounds", false), hover_(this, "hover", false), pressed_(this, "pressed", false), focused_(this, "focused", false), focusVisible_(this, "focusVisible", false), focusWithin_(this, "focusWithin", false),
          focusTraversable_(this, this, "focusTraversable", "-fx-focus-traversable", false)
    {
        styleClass_.subscribe([this] { reapplyCss(); });
        transforms_.subscribe([this] {
            transformListeners_.clear();
            for (const auto& item : transforms_)
                transformListeners_.emplace_back(item->addListener([this](const beans::Observable&) { transformChanged(); }));
            transformChanged();
        });
    }

    namespace
    {
        int sceneMatrixProperties = 0; ///< how many localToSceneTransform properties there are
    }

    Node::~Node()
    {
        if (localToSceneTransform_)
            --sceneMatrixProperties;
    }

    beans::property::ReadOnlyProperty<Matrix>& Node::localToParentTransformProperty() const
    {
        if (!localToParentTransform_)
            localToParentTransform_ = std::make_unique<MatrixProperty>(*this, "localToParentTransform", [](const Node& node) { return node.getLocalToParentTransform(); });
        return *localToParentTransform_;
    }
    beans::property::ReadOnlyProperty<Matrix>& Node::localToSceneTransformProperty() const
    {
        if (!localToSceneTransform_)
        {
            localToSceneTransform_ = std::make_unique<MatrixProperty>(*this, "localToSceneTransform", [](const Node& node) { return node.getLocalToSceneTransform(); });
            ++sceneMatrixProperties;
        }
        return *localToSceneTransform_;
    }
    void Node::matrixChanged()
    {
        localToParent_.reset();
        if (localToParentTransform_)
            localToParentTransform_->notify();
        if (sceneMatrixProperties > 0)
            sceneMatrixChanged();
    }
    void Node::sceneMatrixChanged()
    {
        if (localToSceneTransform_)
            localToSceneTransform_->notify();
        for (const auto& child : std::vector<NodePtr>(childNodes()))
            child->sceneMatrixChanged();
    }

    double Node::computeAreaInScreen() const
    {
        const Bounds& b = getBoundsInLocal();
        const auto* window = getScene() != nullptr ? getScene()->getWindow() : nullptr;
        if (window == nullptr || b.isEmpty())
            return 0;
        return b.getWidth() * b.getHeight() * std::abs(getLocalToSceneTransform().determinant()) * window->getOutputScaleX() * window->getOutputScaleY();
    }

    std::optional<Node::Bounds> Node::textInputArea() const
    {
        if (!getInputMethodRequests())
            return std::nullopt;
        const auto p = screenToLocal(getInputMethodRequests()->getTextLocation(0));
        return Bounds(p.getX(), p.getY(), 1, 1);
    }

    void Node::ClipProperty::release()
    {
        if (current_)
        {
            std::erase(current_->clipping_, &owner_);
            current_->setSceneInternal(nullptr);
        }
        current_ = nullptr;
    }
    // A node is at one place only: among the children of one parent, the root of one scene or the clip of one node.
    void Node::ClipProperty::invalidated()
    {
        const NodePtr now = getValue();
        if (now == current_)
            return;
        if (now)
        {
            bool inside = false; // the node, or something that it is in, would clip itself
            for (const Node* node = &owner_; node != nullptr && !inside; node = node->getParent() != nullptr ? node->getParent() : node->clipping_.empty() ? nullptr : node->clipping_.front())
                inside = node == now.get();
            const bool root = now->getScene() != nullptr && now->getScene()->getRoot() == now;
            if (inside || root || now->getParent() != nullptr || !now->clipping_.empty())
            {
                storeValue(current_); // nobody has heard of the value yet
                throw std::invalid_argument("Node's clip set to incorrect value (node already connected or cycle detected)");
            }
        }
        release();
        current_ = now;
        if (now)
        {
            now->clipping_.push_back(&owner_);
            now->setSceneInternal(owner_.getScene());
        }
        owner_.geometryChanged(false);
    }

    const geometry::Bounds& Node::LazyBounds::getValue() const
    {
        if (!valid_)
        {
            value_ = (owner_.*compute_)();
            valid_ = true;
        }
        return value_;
    }

    void Node::pseudoClassStateChanged(css::PseudoClass pseudoClass, bool active)
    {
        const auto it = std::ranges::lower_bound(pseudoClasses_, pseudoClass.id());
        const bool present = it != pseudoClasses_.end() && *it == pseudoClass.id();
        if (present == active)
            return;
        if (active)
            pseudoClasses_.insert(it, pseudoClass.id());
        else
            pseudoClasses_.erase(it);
        reapplyCss(getScene() == nullptr || getScene()->styleEngine().affectsDescendants(pseudoClass));
    }

    bool Node::hasPseudoClass(css::PseudoClass pseudoClass) const { return std::ranges::binary_search(pseudoClasses_, pseudoClass.id()); }

    void Node::reapplyCss(bool deep)
    {
        if (applyingCss_ || (cssDirty_ && (cssDeep_ || !deep)))
            return;
        cssDirty_ = true;
        cssDeep_ = deep;
        markCssDirtyAbove();
        if (auto* scene = getScene())
            scene->requestFrame();
    }

    void Node::markCssDirtyAbove()
    {
        // The root of a sub scene has no parent; the sub scene that shows it stands for one, or its styles would wait for a
        // change elsewhere in the scene.
        for (Node* at = this;;)
        {
            Node* up = at->getParent();
            if (up == nullptr)
            {
                const auto* root = dynamic_cast<const Parent*>(at);
                up = root != nullptr ? root->getSubSceneHost() : nullptr;
            }
            if (up == nullptr || up->cssDirtyBelow_)
                return;
            up->cssDirtyBelow_ = true;
            at = up;
        }
    }

    void Node::applyCss()
    {
        if (auto* scene = getScene())
            scene->styleEngine().apply(*this);
    }

    std::string Node::toString() const
    {
        std::string text(getTypeSelector());
        const bool named = !getId().empty();
        if (!named)
            text += std::format("@{:x}", static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(this) >> 4));
        if (named || !styleClass_.isEmpty())
        {
            text += named ? "[id=" + getId() : "[";
            if (!styleClass_.isEmpty())
            {
                text += named ? ", styleClass=" : "styleClass=";
                for (int i = 0; i < styleClass_.size(); ++i)
                    text += (i > 0 ? " " : "") + styleClass_.get(i);
            }
            text += "]";
        }
        return text;
    }

    NodePtr Node::lookup(const std::string& selector)
    {
        const auto all = lookupAll(selector);
        return all.empty() ? nullptr : all.front();
    }

    std::vector<NodePtr> Node::lookupAll(const std::string& selector)
    {
        // As in JavaFX, a search knows nothing of states: ".check-box:selected" finds every check box, ":hover" every
        // node. So the pseudo classes are left out, and a part that has nothing else stands for anything.
        std::string plain;
        bool only = false; // the part so far is nothing but pseudo classes
        const auto part = [&] {
            if (std::exchange(only, false))
                plain += '*';
        };
        for (std::size_t i = 0; i < selector.size(); ++i)
        {
            const char c = selector[i];
            if (c == ':')
            {
                only = plain.empty() || plain.back() == ' ' || plain.back() == '>' || plain.back() == ',' || only;
                while (i + 1 < selector.size() && (std::isalnum(static_cast<unsigned char>(selector[i + 1])) != 0 || selector[i + 1] == '-' || selector[i + 1] == '_'))
                    ++i;
                continue;
            }
            if (c == ' ' || c == '>' || c == ',')
                part();
            else
                only = false;
            plain += c;
        }
        part();
        const auto sheet = css::CssParser().parse(plain + "{}");
        std::vector<NodePtr> result;
        if (sheet->getRules().empty())
            return result;
        const auto visit = [&](const auto& self, Node& node) -> void {
            for (const auto& candidate : sheet->getRules().front().selectors)
                if (detail::StyleEngine::matches(candidate, node))
                {
                    result.push_back(node.shared_from_this());
                    break;
                }
            for (const auto& child : node.childNodes())
                self(self, *child);
        };
        visit(visit, *this);
        return result;
    }

    void Node::toFront()
    {
        if (auto* parent = getParent())
        {
            const auto self = shared_from_this();
            auto& siblings = parent->children_;
            const int index = siblings.indexOf(self), count = siblings.size();
            std::vector<int> order;
            for (int i = 0; i < count; ++i)
                if (i != index)
                    order.push_back(i);
            order.push_back(index);
            if (index != count - 1)
                siblings.permute(order);
        }
    }

    void Node::toBack()
    {
        if (auto* parent = getParent())
        {
            auto& siblings = parent->children_;
            const int index = siblings.indexOf(shared_from_this());
            std::vector<int> order{index};
            for (int i = 0; i < siblings.size(); ++i)
                if (i != index)
                    order.push_back(i);
            if (index != 0)
                siblings.permute(order);
        }
    }

    const Matrix& Node::getLocalToParentTransform() const
    {
        if (!localToParent_)
        {
            Matrix m = getTranslateZ() == 0 ? Matrix::translation(getLayoutX() + getTranslateX(), getLayoutY() + getTranslateY())
                                             : Matrix::translation(getLayoutX() + getTranslateX(), getLayoutY() + getTranslateY(), getTranslateZ());
            if (getScaleX() != 1 || getScaleY() != 1 || getScaleZ() != 1 || getRotate() != 0)
            {
                // As in JavaFX 21 (Node3DLab): rotation and scale about the center of the layout bounds, also in z.
                const Bounds& b = getLayoutBounds();
                const double x = b.isEmpty() ? 0 : b.getCenterX(), y = b.isEmpty() ? 0 : b.getCenterY(), z = b.isEmpty() ? 0 : b.getCenterZ();
                const Matrix turn = Matrix::rotation(getRotate(), getRotationAxis());
                if (z == 0 && getScaleZ() == 1 && turn.is2D())
                    m = m * Matrix::translation(x, y) * turn * Matrix::scaling(getScaleX(), getScaleY()) * Matrix::translation(-x, -y);
                else
                    m = m * Matrix::translation(x, y, z) * turn * Matrix::scaling(getScaleX(), getScaleY(), getScaleZ()) * Matrix::translation(-x, -y, -z);
            }
            for (const auto& item : transforms_)
                m = m * item->toMatrix();
            if (mirrored_)
                m = m * Matrix(-1, 0, getLayoutBounds().getMinX() + getLayoutBounds().getMaxX(), 0, 1, 0);
            localToParent_ = m;
        }
        return *localToParent_;
    }

    Matrix Node::getLocalToSceneTransform() const
    {
        Matrix m = getLocalToParentTransform();
        for (const Parent* parent = getParent(); parent != nullptr; parent = parent->getParent())
            m = parent->getLocalToParentTransform() * m;
        return m;
    }

    namespace
    {
        geometry::Point2D inverse(const Matrix& m, geometry::Point2D p) { return m.determinant() == 0 ? geometry::Point2D() : m.createInverse().transform(p); }
        geometry::Point3D inverse(const Matrix& m, geometry::Point3D p) { return m.determinant() == 0 ? geometry::Point3D() : m.createInverse().transform(p); }
        /// Whether this node and all its ancestors have 2D transforms, so that the 2D conversions may go in one step.
        bool flatUp(const Node& node)
        {
            for (const Node* n = &node; n != nullptr; n = n->getParent())
                if (!n->getLocalToParentTransform().is2D())
                    return false;
            return true;
        }
    }
    Node::Point2D Node::parentToLocal(Point2D p) const { return inverse(getLocalToParentTransform(), p); }
    Node::Point2D Node::localToScene(Point2D p) const
    {
        if (flatUp(*this))
            return getLocalToSceneTransform().transform(p);
        for (const Node* n = this; n != nullptr; n = n->getParent())
            p = n->getLocalToParentTransform().transform(p); // z is left behind at each parent, as in JavaFX
        return p;
    }
    Node::Point2D Node::sceneToLocal(Point2D p) const
    {
        if (flatUp(*this))
            return inverse(getLocalToSceneTransform(), p);
        return getParent() != nullptr ? parentToLocal(getParent()->sceneToLocal(p)) : parentToLocal(p);
    }
    namespace
    {
        /// The SubScene that holds the top of the graph of @p node, if one does.
        const Node* hostOf(const Node& node)
        {
            const Node* top = &node;
            while (top->getParent() != nullptr)
                top = top->getParent();
            const auto* root = dynamic_cast<const Parent*>(top);
            return root != nullptr ? root->getSubSceneHost() : nullptr;
        }
    }
    Node::Point2D Node::localToScene(Point2D p, bool rootScene) const
    {
        p = localToScene(p);
        const Node* host = rootScene ? hostOf(*this) : nullptr;
        return host != nullptr ? host->localToScene(p, true) : p; // the root's scene is the local space of the SubScene
    }
    Node::Point3D Node::localToScene(Point3D p, bool rootScene) const
    {
        p = localToScene(p);
        const Node* host = rootScene ? hostOf(*this) : nullptr;
        return host != nullptr ? host->localToScene(p, true) : p;
    }
    Node::Bounds Node::localToScene(const Bounds& b, bool rootScene) const
    {
        const Bounds s = localToScene(b);
        const Node* host = rootScene ? hostOf(*this) : nullptr;
        return host != nullptr ? host->localToScene(s, true) : s;
    }
    Node::Point2D Node::sceneToLocal(Point2D p, bool rootScene) const
    {
        const Node* host = rootScene ? hostOf(*this) : nullptr;
        return sceneToLocal(host != nullptr ? host->sceneToLocal(p, true) : p);
    }
    Node::Bounds Node::sceneToLocal(const Bounds& b, bool rootScene) const
    {
        const Node* host = rootScene ? hostOf(*this) : nullptr;
        return sceneToLocal(host != nullptr ? host->sceneToLocal(b, true) : b);
    }
    Node::Point3D Node::parentToLocal(Point3D p) const { return inverse(getLocalToParentTransform(), p); }
    Node::Point3D Node::sceneToLocal(Point3D p) const { return inverse(getLocalToSceneTransform(), p); }
    Node::Bounds Node::parentToLocal(const Bounds& b) const
    {
        const Matrix& m = getLocalToParentTransform();
        return m.determinant() == 0 ? Bounds() : m.createInverse().transform(b);
    }
    Node::Bounds Node::sceneToLocal(const Bounds& b) const
    {
        const Matrix m = getLocalToSceneTransform();
        return m.determinant() == 0 ? Bounds() : m.createInverse().transform(b);
    }
    Node::Point2D Node::localToScreen(Point2D p) const
    {
        const Point2D inScene = localToScene(p, true);
        return getScene() != nullptr ? getScene()->sceneToScreen(inScene) : inScene;
    }
    Node::Bounds Node::localToScreen(const Bounds& b) const
    {
        const Bounds s = localToScene(b, true);
        const Point2D origin = getScene() != nullptr ? getScene()->sceneToScreen({s.getMinX(), s.getMinY()}) : Point2D(s.getMinX(), s.getMinY());
        return {origin.getX(), origin.getY(), s.getWidth(), s.getHeight()};
    }

    Node::Bounds Node::computeBoundsInLocal() const
    {
        Bounds bounds = computeContentBounds();
        if (const auto& effect = getEffect(); effect && !bounds.isEmpty())
            bounds = effect->boundsFor(bounds);
        if (const auto& clip = getClip())
            bounds = bounds.intersected(clip->getBoundsInParent());
        return bounds;
    }

    Node::Bounds Node::computeBoundsInParent() const { return transformedBounds(getLocalToParentTransform()); }
    Node::Bounds Node::transformedBounds(const Matrix& matrix) const { return matrix.transform(getBoundsInLocal()); }

    void Node::requestRepaint() const
    {
        if (auto* scene = getScene())
            scene->requestFrame();
        else
        {
            for (const Node* node : clipping_)
                node->requestRepaint();
            if (const auto* camera = dynamic_cast<const Camera*>(this)) // the camera of a scene, outside its graph
                camera->viewChanged();
        }
    }

    void Node::boundsInParentChanged()
    {
        const bool had = boundsInParent_.clear();
        if (had)
            if (auto* parent = getParent(); parent != nullptr && isVisible())
            {
                // Bounds of a plain parent follow from its children, those of a region do not.
                parent->boundsInLocal_.clear();
                const bool sized = parent->layoutBounds_.clear() && !parent->isResizable();
                parent->boundsInParentChanged();
                if (sized)
                {
                    parent->matrixChanged();
                    parent->layoutBounds_.notify();
                    if (auto* outer = parent->getParent(); outer != nullptr && parent->isManaged() && !outer->performingLayout_ && !parent->performingLayout_)
                        outer->childLayoutBoundsChanged();
                }
                parent->boundsInLocal_.notify();
            }
        for (Node* node : clipping_)
            node->geometryChanged(false);
        requestRepaint();
        if (had)
            boundsInParent_.notify();
    }

    void Node::geometryChanged(bool layoutBoundsToo)
    {
        const bool hadLayout = layoutBoundsToo && layoutBounds_.clear();
        boundsInLocal_.clear();
        if (layoutBoundsToo && (getScaleX() != 1 || getScaleY() != 1 || getRotate() != 0 || mirrored_))
            matrixChanged(); // the pivot moved
        boundsInParentChanged();
        if (hadLayout)
            layoutBounds_.notify();
        boundsInLocal_.notify();
        if (layoutBoundsToo && isManaged() && !isResizable())
            if (auto* parent = getParent(); parent != nullptr && !parent->performingLayout_)
                parent->childLayoutBoundsChanged();
    }

    void Node::transformChanged()
    {
        matrixChanged();
        boundsInParentChanged();
    }

    double Node::minWidth(double height) const { return prefWidth(height); }
    double Node::minHeight(double width) const { return prefHeight(width); }
    double Node::prefWidth(double) const { return std::max(0.0, getLayoutBounds().getWidth()); }
    double Node::prefHeight(double) const { return std::max(0.0, getLayoutBounds().getHeight()); }
    double Node::maxWidth(double height) const { return prefWidth(height); }
    double Node::maxHeight(double width) const { return prefHeight(width); }

    void Node::relocate(double x, double y)
    {
        const Bounds& b = getLayoutBounds();
        setLayoutX(x - (b.isEmpty() ? 0 : b.getMinX()));
        setLayoutY(y - (b.isEmpty() ? 0 : b.getMinY()));
    }
    void Node::resizeRelocate(double x, double y, double width, double height)
    {
        resize(width, height);
        relocate(x, y);
    }
    void Node::autosize()
    {
        if (!isResizable())
            return;
        const auto clamp = [](double value, double low, double high) { return std::max(low, std::min(value, high)); };
        if (getContentBias() == geometry::Orientation::HORIZONTAL)
        {
            const double w = clamp(prefWidth(-1), minWidth(-1), maxWidth(-1));
            resize(w, clamp(prefHeight(w), minHeight(w), maxHeight(w)));
        }
        else if (getContentBias() == geometry::Orientation::VERTICAL)
        {
            const double h = clamp(prefHeight(-1), minHeight(-1), maxHeight(-1));
            resize(clamp(prefWidth(h), minWidth(h), maxWidth(h)), h);
        }
        else
            resize(clamp(prefWidth(-1), minWidth(-1), maxWidth(-1)), clamp(prefHeight(-1), minHeight(-1), maxHeight(-1)));
    }

    /// Few nodes are described, so the properties exist only for those that are.
    struct Node::Accessibility
    {
        Accessibility(Node& node, AccessibleRole initialRole)
            : role(&node, "accessibleRole", initialRole), roleDescription(&node, "accessibleRoleDescription", std::string()), text(&node, "accessibleText", std::string()),
              help(&node, "accessibleHelp", std::string())
        {
        }
        css::OwnedProperty<AccessibleRole> role;
        css::OwnedProperty<std::string> roleDescription, text, help;
    };
    Node::Accessibility& Node::accessibility()
    {
        if (!accessibility_)
            accessibility_ = std::make_shared<Accessibility>(*this, accessibleRole_);
        return *accessibility_;
    }
    namespace
    {
        const std::string NO_TEXT;
    }
    beans::property::Property<AccessibleRole>& Node::accessibleRoleProperty() { return accessibility().role; }
    AccessibleRole Node::getAccessibleRole() const { return accessibility_ ? accessibility_->role.get() : accessibleRole_; }
    void Node::setAccessibleRole(AccessibleRole value)
    {
        if (accessibility_)
            accessibility_->role.set(value);
        else
            accessibleRole_ = value;
    }
    beans::property::Property<std::string>& Node::accessibleRoleDescriptionProperty() { return accessibility().roleDescription; }
    const std::string& Node::getAccessibleRoleDescription() const { return accessibility_ ? accessibility_->roleDescription.get() : NO_TEXT; }
    void Node::setAccessibleRoleDescription(std::string value) { accessibility().roleDescription.set(std::move(value)); }
    beans::property::Property<std::string>& Node::accessibleTextProperty() { return accessibility().text; }
    const std::string& Node::getAccessibleText() const { return accessibility_ ? accessibility_->text.get() : NO_TEXT; }
    void Node::setAccessibleText(std::string value) { accessibility().text.set(std::move(value)); }
    beans::property::Property<std::string>& Node::accessibleHelpProperty() { return accessibility().help; }
    const std::string& Node::getAccessibleHelp() const { return accessibility_ ? accessibility_->help.get() : NO_TEXT; }
    void Node::setAccessibleHelp(std::string value) { accessibility().help.set(std::move(value)); }

    std::any Node::queryAccessibleAttribute(AccessibleAttribute attribute, const std::vector<std::any>& parameters)
    {
        (void)parameters;
        const auto text = [](const std::string& value) { return value.empty() ? std::any() : std::any(value); };
        switch (attribute)
        {
        case AccessibleAttribute::ROLE: return getAccessibleRole();
        case AccessibleAttribute::ROLE_DESCRIPTION: return text(getAccessibleRoleDescription());
        case AccessibleAttribute::TEXT: return text(getAccessibleText());
        case AccessibleAttribute::HELP: return text(getAccessibleHelp());
        case AccessibleAttribute::PARENT: return getParent() != nullptr ? std::any(getParent()) : std::any();
        case AccessibleAttribute::SCENE: return getScene() != nullptr ? std::any(getScene()) : std::any();
        case AccessibleAttribute::BOUNDS: return localToScreen(getBoundsInLocal());
        case AccessibleAttribute::DISABLED: return isDisabled();
        case AccessibleAttribute::FOCUSED: return isFocused();
        case AccessibleAttribute::VISIBLE: return isVisible(); // of the node itself, also in a parent that is not visible
        default: return {};
        }
    }
    void Node::executeAccessibleAction(AccessibleAction action, const std::vector<std::any>& parameters)
    {
        (void)parameters;
        if (action == AccessibleAction::REQUEST_FOCUS && isFocusTraversable())
            requestFocus();
    }

    void Node::requestFocus()
    {
        if (auto* scene = getScene())
            scene->requestFocus(this);
    }

    void Node::setStateFlag(Internal<bool>& property, bool value, std::string_view pseudoClass)
    {
        pseudoClassStateChanged(css::PseudoClass::getPseudoClass(pseudoClass), value);
        property.store(value);
    }

    void Node::updateDisabled()
    {
        const bool now = isDisable() || (getParent() != nullptr && getParent()->isDisabled());
        if (now == isDisabled())
            return;
        setStateFlag(disabled_, now, "disabled");
        if (getScene() != nullptr) // the focus leaves a disabled node, and a scene without a focus owner looks for one
            getScene()->checkFocusOwner();
    }

    void Node::updateOrientation()
    {
        using geometry::NodeOrientation;
        const Parent* parent = getParent();
        const Scene* scene = getScene();
        auto now = getNodeOrientation();
        if (now == NodeOrientation::INHERIT)
            now = !inheritsNodeOrientation() ? NodeOrientation::LEFT_TO_RIGHT
                  : parent != nullptr        ? parent->getEffectiveNodeOrientation()
                  : scene != nullptr         ? scene->getEffectiveNodeOrientation()
                                             : NodeOrientation::LEFT_TO_RIGHT;
        const bool other = now != getEffectiveNodeOrientation();
        const bool flipped = usesMirroring() && now == NodeOrientation::RIGHT_TO_LEFT, mirrored = flipped != (parent != nullptr && parent->flipped_);
        const bool below = other || flipped != flipped_;
        flipped_ = flipped;
        if (other)
        {
            effectiveNodeOrientation_.store(now);
            pseudoClassStateChanged(css::PseudoClass::getPseudoClass("dir(rtl)"), now == NodeOrientation::RIGHT_TO_LEFT);
            reapplyCss();
            nodeOrientationChanged();
        }
        if (std::exchange(mirrored_, mirrored) != mirrored)
            transformChanged();
        if (below)
            for (const auto& child : std::vector<NodePtr>(childNodes()))
                child->updateOrientation();
    }

    void Node::setSceneInternal(Scene* scene)
    {
        Scene* old = getScene();
        if (old == scene)
            return;
        if (old != nullptr)
            old->forget(*this);
        cssDirty_ = cssDeep_ = true;
        scene_.store(scene);
        if (const NodePtr clip = clip_.getValue()) // a clip is in the scene of its node
            clip->setSceneInternal(scene);
        if (localToSceneTransform_)
            localToSceneTransform_->notify();
        sceneChanged(old);
    }

    void Node::buildEventDispatchChain(event::EventDispatchChain& chain)
    {
        // Through every SubScene up to the root of the scene, as in JavaFX 21 (tools/javafx-probes/SubSceneLab).
        for (Node* node = this; node != nullptr;)
        {
            chain.prepend(*node, node->weak_from_this().lock());
            Node* up = node->getParent();
            if (up == nullptr)
                if (auto* root = dynamic_cast<Parent*>(node))
                    up = root->getSubSceneHost();
            node = up;
        }
        if (auto* scene = getScene())
            scene->buildEventDispatchChain(chain);
    }

    namespace
    {
        /// An event such as MOUSE_ENTERED is for the target alone; its ancestors see MOUSE_ENTERED_TARGET.
        /// False if @p event has no such type.
        template <typename F>
        bool dispatchToAncestor(Event& event, const F& dispatch)
        {
            const auto as = [&]<typename E>(const event::EventType<E>& type, const event::EventType<E>& ancestors) {
                if (&event.getEventType() != &type)
                    return false;
                E copy = static_cast<E&>(event).withType(ancestors);
                dispatch(copy);
                if (copy.isConsumed())
                    event.consume();
                return true;
            };
            using input::DragEvent;
            using input::MouseDragEvent;
            return as(MouseEvent::MOUSE_ENTERED, MouseEvent::MOUSE_ENTERED_TARGET) || as(MouseEvent::MOUSE_EXITED, MouseEvent::MOUSE_EXITED_TARGET) ||
                   as(DragEvent::DRAG_ENTERED, DragEvent::DRAG_ENTERED_TARGET) || as(DragEvent::DRAG_EXITED, DragEvent::DRAG_EXITED_TARGET) ||
                   as(MouseDragEvent::MOUSE_DRAG_ENTERED, MouseDragEvent::MOUSE_DRAG_ENTERED_TARGET) || as(MouseDragEvent::MOUSE_DRAG_EXITED, MouseDragEvent::MOUSE_DRAG_EXITED_TARGET);
        }
    }

    void Node::dispatchCapturingEvent(Event& event)
    {
        if (event.getTarget() == this || !dispatchToAncestor(event, [this](Event& e) { EventTarget::dispatchCapturingEvent(e); }))
            EventTarget::dispatchCapturingEvent(event);
    }
    void Node::dispatchBubblingEvent(Event& event)
    {
        if (event.getTarget() == this || !dispatchToAncestor(event, [this](Event& e) { EventTarget::dispatchBubblingEvent(e); }))
            EventTarget::dispatchBubblingEvent(event);
    }

    void Node::mnemonicFired() { fireEvent(event::ActionEvent()); }
    void input::Mnemonic::fire() const
    {
        if (const auto node = getNode())
            node->mnemonicFired();
    }

    Node::Point2D Node::screenToLocal(Point2D p) const { return getScene() != nullptr ? sceneToLocal(p - getScene()->sceneToScreen({0, 0}), true) : sceneToLocal(p, true); }

    input::Dragboard& Node::beginDrag(std::set<input::TransferMode> modes)
    {
        if (getScene() == nullptr)
            throw std::logic_error("A node without a scene cannot start a drag gesture");
        return getScene()->beginDrag(shared_from_this(), std::move(modes));
    }
    void Node::startFullDrag()
    {
        if (getScene() == nullptr)
            throw std::logic_error("A node without a scene cannot start a drag gesture");
        getScene()->beginDrag(shared_from_this(), std::nullopt);
    }

    detail::Path2D Node::clipOutline() const
    {
        detail::Path2D path;
        if (const Bounds& b = getLayoutBounds(); !b.isEmpty())
            path.addRect(b);
        return path;
    }

    bool Node::clipIsMask() const
    {
        const auto& clip = getClip();
        return clip && (!clip->clipsSimply() || clip->getOpacity() < 1 || !clip->isVisible() || clip->getClip() || clip->getEffect());
    }
    bool Node::descendantBlends() const
    {
        const auto* parent = blendingNodes > 0 ? dynamic_cast<const Parent*>(this) : nullptr;
        return parent != nullptr && std::ranges::any_of(parent->childNodes(), [](const NodePtr& child) { return child->isVisible() && (child->getBlendMode() || child->descendantBlends()); });
    }
    bool Node::needsBackdrop() const
    {
        if (blendingNodes == 0 || !isVisible() || getOpacity() <= 0)
            return false;
        if (const auto& mode = getBlendMode())
            return !detail::isSimpleBlend(*mode);
        const auto* parent = dynamic_cast<const Parent*>(this);
        return parent != nullptr && getOpacity() >= 1 && !getEffect() && !clipIsMask() && std::ranges::any_of(parent->childNodes(), [](const NodePtr& child) { return child->needsBackdrop(); });
    }

    void Node::render(detail::Painter& painter) const
    {
        if (!isVisible() || getOpacity() <= 0)
            return;
        const detail::Painter::Scope scope(painter);
        painter.concat(getLocalToParentTransform());
        renderInPlace(painter);
    }

    void Node::renderInPlace(detail::Painter& painter) const
    {
        if (!isVisible() || getOpacity() <= 0)
            return;
        const detail::Painter::Scope scope(painter);
        const Bounds& bounds = getBoundsInLocal();
        if (bounds.isEmpty() || painter.isHidden(bounds))
            return;
        painter.multiplyOpacity(getOpacity());
        detail::Painter::Layer layer;
        if (const auto& clip = getClip())
        {
            const Matrix& m = clip->getLocalToParentTransform();
            if (clipIsMask())
                layer.mask = [&clip](detail::Painter& p) { clip->render(p); };
            else if (const detail::Path2D shape = clip->clipOutline(); m.isAxisAligned() && shape.isRect())
                painter.clip(m.transform(shape.bounds()));
            else
            {
                detail::Path2D outline;
                outline.append(shape, m);
                painter.clip(outline);
            }
        }
        // The shadow of a plain box needs no layer.
        const auto* box = dynamic_cast<const effect::DropShadow*>(getEffect().get());
        const auto corner = box != nullptr && !box->getInput() && box->getSpread() == 0 && box->getWidth() == box->getHeight() ? shadowCorner() : std::nullopt;
        const auto content = [&](detail::Painter& p) {
            if (corner)
            {
                const Bounds area = computeContentBounds();
                p.drawBoxShadow({area.getMinX() + box->getOffsetX(), area.getMinY() + box->getOffsetY(), area.getWidth(), area.getHeight()}, *corner, box->getRadius(), box->getColor());
            }
            paint(p);
        };
        if (getEffect() && !corner)
        {
            layer.effect = getEffect().get();
            layer.effectStamp = getEffect()->stampProperty().getValue();
        }
        const auto& mode = getBlendMode();
        if (mode)
            painter.setBlendMode(*mode);
        // Something that covers no place twice need not become one picture first.
        const bool together = (mode || getOpacity() < 1) && descendantBlends();
        const bool plain = painter.opacity() >= 1 && painter.blendMode() == effect::BlendMode::SRC_OVER;
        if (layer.effect == nullptr && !layer.mask && !together && (plain || (!corner && !paintsOverlapping())))
            return content(painter);
        layer.content = layer.effect != nullptr ? computeContentBounds() : bounds;
        painter.drawLayer(layer, content);
    }

    Node* Node::pick(Point2D inParent)
    {
        if (!isVisible() || isMouseTransparent())
            return nullptr;
        return pickLocal(parentToLocal(inParent));
    }

    Node* Node::pickLocal(Point2D local)
    {
        if (!getBoundsInLocal().contains(local))
            return nullptr;
        if (const auto& clip = getClip(); clip && !clip->contains(clip->parentToLocal(local)))
            return nullptr;
        return isPickOnBounds() || contains(local) ? this : nullptr;
    }

    const std::vector<NodePtr>& Node::childNodes() const
    {
        static const std::vector<NodePtr> none;
        return none;
    }
}

namespace cnaui::css
{
    /// dropshadow( <blur-type> , <color> , <radius> , <spread> , <offset-x> , <offset-y> ) and the same with innershadow
    std::shared_ptr<scene::effect::Effect> toEffect(const CssValue& v, const Units& units)
    {
        using namespace scene;
        using EffectPtr = std::shared_ptr<effect::Effect>;
        const bool inner = v.text == "innershadow";
        const auto color = v.kind == css::CssValue::Kind::Function && (inner || v.text == "dropshadow") && v.items.size() == 6 ? css::toColor(v.items[1]) : std::nullopt;
        if (!color)
            return nullptr;
        const auto size = [&](std::size_t i) { return css::toSize(v.items[i], units).value_or(0); };
        const auto type = v.items[0].isIdentifier("gaussian")       ? effect::BlurType::GAUSSIAN
                          : v.items[0].isIdentifier("one-pass-box") ? effect::BlurType::ONE_PASS_BOX
                          : v.items[0].isIdentifier("two-pass-box") ? effect::BlurType::TWO_PASS_BOX
                                                                    : effect::BlurType::THREE_PASS_BOX;
        // The same declaration gives the same effect, so that applying styles again changes nothing.
        using Key = std::tuple<bool, effect::BlurType, double, double, double, double, double, double, double, double>;
        static std::map<Key, std::weak_ptr<effect::Effect>> known;
        const Key key(inner, type, color->getRed(), color->getGreen(), color->getBlue(), color->getOpacity(), size(2), size(3), size(4), size(5));
        EffectPtr effect = known[key].lock();
        if (!effect)
        {
            std::erase_if(known, [](const auto& item) { return item.second.expired(); });
            effect = inner ? EffectPtr(std::make_shared<effect::InnerShadow>(type, *color, size(2), size(3), size(4), size(5)))
                           : EffectPtr(std::make_shared<effect::DropShadow>(type, *color, size(2), size(3), size(4), size(5)));
            known[key] = effect;
        }
        return effect;
    }
}
