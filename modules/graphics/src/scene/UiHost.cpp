// SPDX-License-Identifier: MIT
#include "CNAUI/detail/UiHost.hpp"

#include <algorithm>
#include <cmath>

#include "CNAUI/detail/render/Painter.hpp"
#include "CNAUI/detail/text/TextLayout.hpp"
#include "CNAUI/scene/image/Image.hpp"
#include "CNAUI/stage/PopupWindow.hpp"
#include "CNAUI/stage/Screen.hpp"
#include "CNAUI/stage/Stage.hpp"
#include "DragGesture.hpp"

namespace cnaui::detail
{
    using scene::input::KeyCode;
    using scene::input::MouseButton;
    using scene::paint::Color;
    using stage::PopupWindow;
    using stage::Stage;
    using stage::Window;

    namespace
    {
        constexpr double titleBar = 30, border = 1;
        std::vector<UiHost*>& hosts()
        {
            static std::vector<UiHost*> all;
            return all;
        }
        UiHost* announced = nullptr;
        geometry::Bounds closeButton(const geometry::Bounds& outer) { return {outer.getMaxX() - titleBar, outer.getMinY(), titleBar, titleBar}; }
    }

    UiHost::~UiHost()
    {
        const auto all = windows();
        main_ = nullptr;
        layers_.clear();
        for (Window* window : all)
            window->host_ = nullptr;
        std::erase(hosts(), this);
        if (announced == this)
            announced = nullptr;
    }

    UiHost* UiHost::current() { return hosts().empty() ? nullptr : hosts().back(); }
    UiHost* UiHost::currentOrNext() { return hosts().empty() ? announced : hosts().back(); }
    void UiHost::announce() { announced = this; }

    geometry::Insets UiHost::frameInsets(const Window& window)
    {
        const auto* stage = dynamic_cast<const Stage*>(&window);
        const bool framed = stage != nullptr && !stage->isNative() && (stage->getStyle() == stage::StageStyle::DECORATED || stage->getStyle() == stage::StageStyle::UTILITY || stage->getStyle() == stage::StageStyle::UNIFIED);
        return framed ? geometry::Insets(titleBar, border, border, border) : geometry::Insets();
    }

    std::vector<Window*> UiHost::windows() const
    {
        std::vector<Window*> result;
        if (main_ != nullptr)
            result.push_back(main_);
        result.insert(result.end(), layers_.begin(), layers_.end());
        return result;
    }

    bool UiHost::isAlive(const Window* window) const { return window != nullptr && (window == main_ || std::ranges::find(layers_, window) != layers_.end()); }

    UiHost::Point2D UiHost::screenOrigin() const { return main_ != nullptr ? Point2D(main_->getX(), main_->getY()) : Point2D(); }

    UiHost::Point2D UiHost::origin(const Window& window) const
    {
        if (&window == main_)
            return {};
        const auto frame = frameInsets(window);
        const auto screen = screenOrigin();
        return {window.getX() - screen.getX() + frame.getLeft(), window.getY() - screen.getY() + frame.getTop()};
    }

    geometry::Bounds UiHost::outerBounds(const Window& window) const
    {
        const auto screen = screenOrigin();
        return &window == main_ ? geometry::Bounds(0, 0, width_, height_) : geometry::Bounds(window.getX() - screen.getX(), window.getY() - screen.getY(), window.getWidth(), window.getHeight());
    }

    void UiHost::mainMoved()
    {
        const auto now = screenOrigin(), by = now - lastOrigin_;
        lastOrigin_ = now;
        if (by == Point2D())
            return;
        for (Window* window : std::vector<Window*>(layers_))
            if (isAlive(window))
            {
                window->setX(window->getX() + by.getX());
                window->setY(window->getY() + by.getY());
            }
        if (!followingNative_)
            platform_.setPosition(now.getX(), now.getY());
        dirty_ = true;
    }

    void UiHost::nativeMoved(Point2D position)
    {
        if (main_ == nullptr || position == screenOrigin())
            return;
        followingNative_ = true;
        main_->setX(position.getX());
        main_->setY(position.getY());
        followingNative_ = false;
    }

    void UiHost::nativeIconified(bool iconified)
    {
        auto* stage = dynamic_cast<Stage*>(main_);
        if (stage == nullptr || stage->isIconified() == iconified)
            return;
        followingNative_ = true;
        stage->setIconified(iconified);
        followingNative_ = false;
    }

    UiHost* UiHost::blocker() const
    {
        // Whether a window belongs to a stage, directly or through its owners.
        const auto ownedBy = [](const Window* window, const Window* owner) {
            for (int depth = 0; window != nullptr && depth < 64; ++depth)
            {
                if (window == owner)
                    return true;
                if (const auto* stage = dynamic_cast<const Stage*>(window))
                    window = stage->getOwner();
                else if (const auto* popup = dynamic_cast<const PopupWindow*>(window))
                    window = popup->getOwnerWindow();
                else
                    break;
            }
            return false;
        };
        const auto& all = hosts();
        for (auto it = all.rbegin(); it != all.rend(); ++it)
        {
            UiHost* other = *it;
            const auto* stage = dynamic_cast<const Stage*>(other->main_);
            // As measured in JavaFX 21 (TwoModalsLab): of two modal stages the later takes the input, and a stage shown
            // after a modal one is not blocked by it.
            if (other == this || stage == nullptr || stage->getModality() == stage::Modality::NONE || ownedBy(main_, stage) || other->shownOrder_ < shownOrder_)
                continue;
            if (stage->getModality() == stage::Modality::APPLICATION_MODAL || ownedBy(stage->getOwner(), main_))
                return other;
        }
        return nullptr;
    }

    void UiHost::resize(double width, double height, double scale)
    {
        if (width == width_ && height == height_ && scale == scale_)
            return;
        width_ = width;
        height_ = height;
        scale_ = scale;
        dirty_ = true;
        for (Window* window : windows())
            window->setOutputScale(scale);
        stage::Screen::update();
        if (main_ != nullptr)
            main_->contentResized(width, height);
        for (Window* window : std::vector<Window*>(layers_))
            if (auto* stage = dynamic_cast<Stage*>(window); isAlive(window) && stage != nullptr && stage->isMaximized())
            {
                stage->setWidth(width);
                stage->setHeight(height);
            }
    }

    void UiHost::add(Window& window, bool main)
    {
        if (std::ranges::find(hosts(), this) == hosts().end())
            hosts().push_back(this);
        if (main)
        {
            static std::uint64_t shown = 0;
            shownOrder_ = ++shown;
            main_ = &window;
            lastOrigin_ = screenOrigin();
            if (width_ > 0 && height_ > 0)
                window.contentResized(width_, height_);
        }
        else
            layers_.push_back(&window);
        keepOnTop();
        stage::Screen::update();
        dirty_ = true;
        updateFocus();
    }

    void UiHost::remove(Window& window)
    {
        if (main_ == &window)
            main_ = nullptr;
        std::erase(layers_, &window);
        if (mouseWindow_ == &window)
            mouseWindow_ = nullptr;
        if (captureWindow_ == &window)
        {
            captureWindow_ = nullptr;
            swallowRelease_ = true;
        }
        if (movedStage_ == &window)
            movedStage_ = nullptr;
        window.setFocusedInternal(false);
        dirty_ = true;
        updateFocus();
    }

    void UiHost::keepOnTop()
    {
        const auto onTop = [](Window* window) {
            while (auto* popup = dynamic_cast<PopupWindow*>(window))
                window = popup->getOwnerWindow();
            const auto* stage = dynamic_cast<const Stage*>(window);
            return stage != nullptr && stage->isAlwaysOnTop();
        };
        // A modal stage and what is above it stay above even those.
        const auto end = std::ranges::find(layers_, static_cast<Window*>(modalStage()));
        std::stable_partition(layers_.begin(), end, [&](Window* window) { return !onTop(window); });
    }

    void UiHost::raise(Window& window)
    {
        const auto it = std::ranges::find(layers_, &window);
        if (it == layers_.end())
            return;
        std::rotate(it, it + 1, layers_.end());
        keepOnTop();
        dirty_ = true;
        updateFocus();
    }

    void UiHost::lower(Window& window)
    {
        const auto it = std::ranges::find(layers_, &window);
        if (it == layers_.end())
            return;
        std::rotate(layers_.begin(), it, it + 1);
        keepOnTop();
        dirty_ = true;
        updateFocus();
    }

    UiHost::Edges UiHost::edgesAt(const Window& window, Point2D p) const
    {
        constexpr double outside = 5, inside = 2, corner = 14;
        const auto* stage = dynamic_cast<const Stage*>(&window);
        if (stage == nullptr || !stage->isResizable() || stage->isMaximized() || frameInsets(window) == geometry::Insets())
            return {};
        const auto b = outerBounds(window);
        const double left = p.getX() - b.getMinX(), right = b.getMaxX() - p.getX(), top = p.getY() - b.getMinY(), bottom = b.getMaxY() - p.getY();
        const double nearest = std::min({left, right, top, bottom});
        if (nearest < -outside || nearest > inside)
            return {};
        return {left < corner ? (left <= inside || nearest == top || nearest == bottom ? -1 : 0) : right < corner ? 1 : 0, top < corner ? -1 : bottom < corner ? 1 : 0};
    }

    UiHost::Edges UiHost::hoveredEdges() const
    {
        if (movedStage_ != nullptr)
            return movedEdges_;
        return captureWindow_ == nullptr && mouseWindow_ != nullptr && isAlive(mouseWindow_) ? edgesAt(*mouseWindow_, mouse_) : Edges();
    }

    void UiHost::dragStage(Point2D p)
    {
        auto& stage = *movedStage_;
        const auto screen = screenOrigin(); // the places of stages count from there, the pointer from the host
        if (!movedEdges_.any())
        {
            stage.setX(screen.getX() + std::clamp(p.getX() - moveOffset_.getX(), titleBar - stage.getWidth(), std::max(0.0, width_ - titleBar)));
            stage.setY(screen.getY() + std::clamp(p.getY() - moveOffset_.getY(), 0.0, std::max(0.0, height_ - titleBar)));
            return;
        }
        // The opposite edge stays, also when the size limits of the stage stop the drag.
        const auto moved = p - moveOffset_;
        if (movedEdges_.x != 0)
        {
            stage.setWidth(std::max(4 * titleBar, movedFrom_.getWidth() + movedEdges_.x * moved.getX()));
            if (movedEdges_.x < 0)
                stage.setX(screen.getX() + movedFrom_.getMaxX() - stage.getWidth());
        }
        if (movedEdges_.y != 0)
        {
            const double down = movedEdges_.y < 0 ? std::max(moved.getY(), -movedFrom_.getMinY()) : moved.getY(); // the title bar stays visible
            stage.setHeight(std::max(titleBar + border, movedFrom_.getHeight() + movedEdges_.y * down));
            if (movedEdges_.y < 0)
                stage.setY(screen.getY() + movedFrom_.getMaxY() - stage.getHeight());
        }
    }

    Window* UiHost::activeWindow() const
    {
        // The top stage; popups do not take the focus from their owner.
        for (auto it = layers_.rbegin(); it != layers_.rend(); ++it)
            if (dynamic_cast<Stage*>(*it) != nullptr)
                return *it;
        return main_;
    }

    Stage* UiHost::modalStage() const
    {
        for (auto it = layers_.rbegin(); it != layers_.rend(); ++it)
            if (auto* stage = dynamic_cast<Stage*>(*it); stage != nullptr && stage->getModality() != stage::Modality::NONE)
                return stage;
        return nullptr;
    }

    void UiHost::updateFocus()
    {
        Window* active = activeWindow();
        for (Window* window : windows())
            window->setFocusedInternal(focused_ && (window == active || dynamic_cast<PopupWindow*>(window) != nullptr));
    }

    void UiHost::setFocused(bool focused)
    {
        if (focused_ == focused)
            return;
        focused_ = focused;
        if (!focused)
            showMnemonics(false);
        if (focused)
        {
            std::erase(hosts(), this);
            hosts().push_back(this);
        }
        else
            for (Window* window : std::vector<Window*>(layers_))
                if (auto* popup = dynamic_cast<PopupWindow*>(window); isAlive(window) && popup != nullptr && popup->isAutoHide())
                    popup->autoHidden();
        updateFocus();
    }

    void UiHost::pulse()
    {
        for (Window* window : windows())
            if (isAlive(window) && window->getScene())
            {
                const auto scene = window->getScene();
                if (scene->getRoot()->isNeedsLayout())
                    window->aboutToLayOut();
                scene->pulse();
                dirty_ = dirty_ || scene->isFrameNeeded();
            }
        // Cursor and text input follow from the state after the events of this frame.
        scene::Cursor cursor;
        if (const Window* window = captureWindow_ != nullptr ? captureWindow_ : mouseWindow_; isAlive(window) && window->getScene())
            cursor = window->getScene()->currentCursor();
        if (const Edges edges = hoveredEdges(); edges.any())
        {
            using scene::Cursor;
            const Cursor cursors[3][3] = {{Cursor::NW_RESIZE, Cursor::N_RESIZE, Cursor::NE_RESIZE}, {Cursor::W_RESIZE, Cursor::DEFAULT, Cursor::E_RESIZE}, {Cursor::SW_RESIZE, Cursor::S_RESIZE, Cursor::SE_RESIZE}};
            cursor = cursors[edges.y + 1][edges.x + 1];
        }
        if (isDragging())
            cursor = gesture_->isAccepted() ? scene::Cursor::CLOSED_HAND : scene::Cursor::DISAPPEAR;
        if (cursor != cursor_)
            platform_.setCursor(cursor_ = cursor);
        std::optional<geometry::Bounds> area;
        if (focused_)
        {
            const auto textAreaOf = [&](const Window* window) -> std::optional<geometry::Bounds> {
                if (window == nullptr || !window->getScene())
                    return std::nullopt;
                const auto* owner = window->getScene()->getFocusOwner();
                const auto local = owner != nullptr && owner->isFocused() ? owner->textInputArea() : std::nullopt;
                if (!local)
                    return std::nullopt;
                const auto b = owner->localToScene(*local, true);
                const Point2D o = origin(*window);
                return geometry::Bounds(b.getMinX() + o.getX(), b.getMinY() + o.getY(), b.getWidth(), b.getHeight());
            };
            for (auto it = layers_.rbegin(); it != layers_.rend() && !area; ++it)
                area = textAreaOf(*it);
            if (!area)
                area = textAreaOf(activeWindow());
        }
        if (area != textArea_)
            platform_.setTextInput(textArea_ = area);
    }

    void UiHost::paintFrame(Painter& painter, const Window& window) const
    {
        const auto insets = frameInsets(window);
        if (insets == geometry::Insets())
            return;
        const auto outer = outerBounds(window);
        const auto* stage = dynamic_cast<const Stage*>(&window);
        const bool active = window.isFocused();
        painter.drawBoxShadow(outer, 6, 14, Color(0, 0, 0, 0.35));
        Corners corners;
        corners.rx = corners.ry = {6, 6, 0, 0};
        painter.fillRoundRect(outer, corners, Color::web(active ? "#46505c" : "#7b848e"));
        painter.fillRect({outer.getMinX() + 1, outer.getMinY() + titleBar, outer.getWidth() - 2, outer.getHeight() - titleBar - 1}, Color::WHITE);
        const scene::text::Font font = scene::text::Font::font("System", scene::text::FontWeight::BOLD, 13);
        if (!stage->getIcons().isEmpty())
            if (const auto& icon = stage->getIcons().get(0); icon && icon->texture())
                painter.drawImage(icon->texture(), {0, 0, icon->getWidth(), icon->getHeight()}, {outer.getMinX() + 8, outer.getMinY() + (titleBar - 16) / 2, 16, 16});
        const std::string title = truncateText(stage->getTitle(), font, outer.getWidth() - 2 * titleBar, "...", Truncate::End, false);
        const TextLayout text(title, font);
        text.paint(painter, std::round(outer.getMinX() + (outer.getWidth() - text.width()) / 2), std::round(outer.getMinY() + (titleBar - text.height()) / 2), Color::WHITE);
        const auto close = closeButton(outer);
        StrokeStyle style;
        style.width = 1.6;
        style.cap = scene::shape::StrokeLineCap::ROUND;
        Path2D cross;
        const double x = close.getCenterX(), y = close.getCenterY(), r = 4.5;
        cross.moveTo(x - r, y - r);
        cross.lineTo(x + r, y + r);
        cross.moveTo(x + r, y - r);
        cross.lineTo(x - r, y + r);
        painter.stroke(cross, style, Color::WHITE, close);
    }

    const DrawList& UiHost::frame()
    {
        if (!dirty_)
            return list_;
        dirty_ = false;
        ++frameNumber_;
        list_.clear();
        RenderCache::instance().beginFrame();
        Painter painter(list_, {0, 0, std::round(width_ * scale_), std::round(height_ * scale_)}, scale_);
        const Stage* modal = modalStage();
        for (const Window* window : windows())
            if (window->getScene())
                paintWindow(painter, *window, modal);
        // What reaches beyond the native window is painted once more, each window for itself.
        overhangs_.clear();
        const geometry::Bounds all(0, 0, width_, height_);
        if (platform_.showsOverhangs())
            for (const Window* window : layers_)
            {
                const auto bounds = outerBounds(*window);
                if (!window->getScene() || bounds.getWidth() < 1 || bounds.getHeight() < 1 || all.contains(bounds))
                    continue;
                auto& overhang = overhangs_.emplace_back(window, bounds);
                Painter alone(overhang.picture, {0, 0, std::round(bounds.getWidth() * scale_), std::round(bounds.getHeight() * scale_)}, scale_);
                alone.concat(scene::transform::Matrix::translation(-bounds.getMinX(), -bounds.getMinY()));
                paintWindow(alone, *window, nullptr);
            }
        if (isDragging())
            if (const auto& view = gesture_->board()->getDragView(); view && !view->isError())
                painter.drawImage(view->texture(), {0, 0, view->getWidth(), view->getHeight()},
                                  {mouse_.getX() - gesture_->board()->getDragViewOffsetX(), mouse_.getY() - gesture_->board()->getDragViewOffsetY(), view->getWidth(), view->getHeight()});
        return list_;
    }

    void UiHost::paintWindow(Painter& painter, const Window& window, const Stage* modal) const
    {
        if (&window == modal)
            painter.fillRect({0, 0, width_, height_}, Color(0, 0, 0, 0.18));
        const Painter::Scope scope(painter);
        painter.multiplyOpacity(window.getOpacity());
        paintFrame(painter, window);
        const Point2D o = origin(window);
        painter.concat(scene::transform::Matrix::translation(o.getX(), o.getY()));
        if (&window == main_ || dynamic_cast<const Stage*>(&window) != nullptr)
            painter.clip(geometry::Bounds(0, 0, window.getScene()->getWidth(), window.getScene()->getHeight()));
        window.getScene()->paint(painter);
    }

    Window* UiHost::windowAt(Point2D p) const
    {
        const Stage* modal = modalStage();
        for (auto it = layers_.rbegin(); it != layers_.rend(); ++it)
        {
            Window* window = *it;
            const bool popup = dynamic_cast<PopupWindow*>(window) != nullptr;
            // A popup covers only what its nodes cover, so that shadows let clicks through.
            if (popup ? window->getScene() && window->getScene()->isOverAnyNode(p - origin(*window)) : outerBounds(*window).contains(p) || edgesAt(*window, p).any())
                return window;
            if (window == modal)
                return nullptr;
        }
        return main_;
    }

    bool UiHost::wantsMouse(Point2D p) const
    {
        if (captureWindow_ != nullptr || movedStage_ != nullptr || modalStage() != nullptr)
            return true;
        const Window* window = windowAt(p);
        if (window == nullptr)
            return false;
        return window != main_ || (window->getScene() && window->getScene()->isOverNode(p));
    }

    bool UiHost::wantsKeyboard() const
    {
        const Window* window = activeWindow();
        return window != nullptr && focused_ && window->getScene() && window->getScene()->getFocusOwner() != nullptr;
    }

    void UiHost::moveFocusOfMouse(Window* window)
    {
        if (window == mouseWindow_)
            return;
        if (isAlive(mouseWindow_) && mouseWindow_->getScene())
            mouseWindow_->getScene()->mouseLeft();
        mouseWindow_ = window;
    }

    bool UiHost::isDragging() const { return gesture_ != nullptr && !gesture_->isFullDrag(); }

    void UiHost::moveGesture(Point2D p, const Modifiers& modifiers)
    {
        const auto gesture = gesture_;
        // The pointer may be over another native window of the application. Which of two windows is above the
        // other is not known here: the one that was used last counts as that.
        const UiHost* under = this;
        const Point2D desktop = p + screenOrigin();
        const auto& all = hosts();
        for (auto it = all.rbegin(); it != all.rend(); ++it)
        {
            const UiHost& host = **it;
            const Point2D inside = desktop - host.screenOrigin();
            if (host.main_ != nullptr && (geometry::Bounds(0, 0, host.width_, host.height_).contains(inside) || host.windowAt(inside) != host.main_))
            {
                under = &host;
                p = inside;
                break;
            }
        }
        const Window* window = under->windowAt(p);
        const auto scene = window != nullptr ? window->getScene() : nullptr;
        gesture->moved(scene, scene ? p - under->origin(*window) : p, modifiers);
        dirty_ = dirty_ || (!gesture->isFullDrag() && gesture->board()->getDragView() != nullptr);
    }

    void UiHost::takeGesture(scene::Scene& scene)
    {
        if (auto gesture = scene.takeGesture())
        {
            gesture_ = std::move(gesture);
            if (isDragging())
                captureWindow_ = nullptr;
        }
    }

    bool UiHost::filesDropped(Point2D p, const std::vector<std::string>& files)
    {
        if (blocker() != nullptr)
            return true; // a modal stage in another native window is open
        auto board = std::make_unique<scene::input::Dragboard>(std::set<scene::input::TransferMode>{scene::input::TransferMode::COPY});
        board->setContent(scene::input::ClipboardContent().putFiles({files.begin(), files.end()}));
        gesture_ = std::make_shared<DragGesture>(std::weak_ptr<event::EventTarget>(), nullptr, std::move(board));
        moveGesture(p, {});
        const auto gesture = std::exchange(gesture_, nullptr);
        return gesture && gesture->dropped({});
    }

    bool UiHost::mouseMoved(Point2D p, const Modifiers& modifiers)
    {
        mouse_ = p;
        if (captureWindow_ == nullptr && blocker() != nullptr)
        {
            moveFocusOfMouse(nullptr);
            return true;
        }
        if (isDragging())
        {
            moveGesture(p, modifiers);
            return true;
        }
        if (movedStage_ != nullptr)
        {
            dragStage(p);
            return true;
        }
        Window* window = captureWindow_ != nullptr ? captureWindow_ : windowAt(p);
        moveFocusOfMouse(window);
        if (window == nullptr || !window->getScene())
            return modalStage() != nullptr;
        const auto scene = window->getScene();
        const bool main = window == main_;
        const bool over = scene->mouseMoved(p - origin(*window), modifiers);
        if (gesture_)
            moveGesture(p, modifiers);
        takeGesture(*scene);
        return over || !main;
    }

    void UiHost::mouseLeft()
    {
        if (captureWindow_ == nullptr)
            moveFocusOfMouse(nullptr);
    }

    bool UiHost::mousePressed(Point2D p, MouseButton button, const Modifiers& modifiers)
    {
        if (UiHost* modal = blocker())
        {
            modal->platform().toFront();
            return true;
        }
        if (isDragging())
            return true;
        Window* window = captureWindow_ != nullptr ? captureWindow_ : windowAt(p);
        if (captureWindow_ == nullptr)
        {
            // Close the popups above the clicked window, unless the click is inside one of theirs.
            bool closed = false, swallow = false;
            for (std::size_t i = layers_.size(); i-- > 0 && i < layers_.size();)
            {
                Window* top = layers_[i];
                if (top == window)
                    break;
                auto* popup = dynamic_cast<PopupWindow*>(top);
                if (popup == nullptr || !popup->isAutoHide())
                    continue;
                swallow = swallow || popup->isConsumeAutoHidingEvents();
                popup->autoHidden();
                closed = true;
            }
            if (closed && swallow && dynamic_cast<PopupWindow*>(window) == nullptr)
            {
                swallowRelease_ = true;
                return true;
            }
            if (!isAlive(window))
                window = windowAt(p);
        }
        swallowRelease_ = false;
        if (window == nullptr)
            return modalStage() != nullptr;
        if (dynamic_cast<Stage*>(window) != nullptr && window != main_)
        {
            raise(*window);
            auto* stage = static_cast<Stage*>(window);
            const auto frame = frameInsets(*stage);
            const auto outer = outerBounds(*stage);
            if (const Edges edges = edgesAt(*stage, p); edges.any())
            {
                if (button == MouseButton::PRIMARY)
                {
                    movedStage_ = stage;
                    movedEdges_ = edges;
                    movedFrom_ = outer;
                    moveOffset_ = p;
                }
                return true;
            }
            if (frame.getTop() > 0 && p.getY() < outer.getMinY() + frame.getTop())
            {
                if (button != MouseButton::PRIMARY)
                    return true;
                if (closeButton(outer).contains(p))
                {
                    swallowRelease_ = true;
                    stage::WindowEvent request(stage::WindowEvent::WINDOW_CLOSE_REQUEST);
                    stage->fireEvent(request); // hides it
                    return true;
                }
                if (stage->isMaximized())
                    return true;
                movedStage_ = stage;
                movedEdges_ = {};
                moveOffset_ = p - Point2D(outer.getMinX(), outer.getMinY());
                return true;
            }
        }
        if (!window->getScene())
            return window != main_;
        const auto scene = window->getScene();
        moveFocusOfMouse(window);
        const bool over = scene->isOverNode(p - origin(*window));
        if (over || window != main_)
            captureWindow_ = window;
        const bool main = window == main_;
        const bool used = scene->mousePressed(p - origin(*window), button, modifiers);
        takeGesture(*scene);
        return used || !main;
    }

    bool UiHost::mouseReleased(Point2D p, MouseButton button, const Modifiers& modifiers)
    {
        if (isDragging())
        {
            if (!(p == mouse_))
                mouseMoved(p, modifiers);
            if (const auto gesture = std::exchange(gesture_, nullptr))
                gesture->dropped(modifiers);
            dirty_ = true;
            mouseMoved(p, modifiers);
            return true;
        }
        if (movedStage_ != nullptr)
        {
            movedStage_ = nullptr;
            return true;
        }
        if (swallowRelease_)
        {
            swallowRelease_ = false;
            mouseMoved(p, modifiers);
            return true;
        }
        const bool captured = captureWindow_ != nullptr;
        Window* window = captured ? captureWindow_ : windowAt(p);
        if (window == nullptr || !window->getScene())
            return false;
        const auto scene = window->getScene();
        const auto gesture = std::exchange(gesture_, nullptr);
        if (gesture)
            gesture->released(modifiers);
        scene->mouseReleased(p - origin(*window), button, modifiers);
        if (gesture)
            gesture->leave(modifiers);
        if (!scene->isMouseButtonDown())
            captureWindow_ = nullptr;
        if (captured && captureWindow_ == nullptr)
            mouseMoved(p, modifiers);
        return captured;
    }

    bool UiHost::touched(std::vector<TouchInput> fingers, const Modifiers& modifiers)
    {
        if (blocker() != nullptr)
            return true; // a modal stage in another native window is open
        if (fingers.empty())
            return false;
        if (touchWindow_ == nullptr)
            touchWindow_ = windowAt(fingers.front().position);
        Window* window = touchWindow_;
        if (std::ranges::all_of(fingers, [](const TouchInput& finger) { return finger.state == scene::input::TouchPoint::State::RELEASED; }))
            touchWindow_ = nullptr;
        if (!isAlive(window) || !window->getScene())
            return modalStage() != nullptr;
        for (auto& finger : fingers)
            finger.position = finger.position - origin(*window);
        const auto scene = window->getScene();
        return scene->touched(fingers, modifiers) || window != main_;
    }

    bool UiHost::scrolled(Point2D p, double deltaX, double deltaY, const Modifiers& modifiers)
    {
        if (blocker() != nullptr)
            return true; // a modal stage in another native window is open
        Window* window = windowAt(p);
        if (window == nullptr || !window->getScene())
            return modalStage() != nullptr;
        return window->getScene()->scrolled(p - origin(*window), deltaX, deltaY, modifiers) || window != main_;
    }

    bool UiHost::keyPressed(KeyCode code, const Modifiers& modifiers)
    {
        if (blocker() != nullptr)
            return true; // a modal stage in another native window is open
        if (isDragging())
        {
            if (code == KeyCode::ESCAPE)
            {
                const auto gesture = std::exchange(gesture_, nullptr);
                gesture->cancelled();
                swallowRelease_ = true;
                dirty_ = true;
            }
            else
                mouseMoved(mouse_, modifiers);
            return true;
        }
        if (code == KeyCode::ALT)
            showMnemonics(true);
        // Popups see the keys first, the top one before the others.
        for (std::size_t i = layers_.size(); i-- > 0 && i < layers_.size();)
        {
            auto* popup = dynamic_cast<PopupWindow*>(layers_[i]);
            if (popup == nullptr)
                break;
            const auto scene = popup->getScene();
            if (scene && scene->getFocusOwner() != nullptr && scene->keyPressed(code, modifiers))
                return true;
            if (code == KeyCode::ESCAPE && isAlive(popup) && popup->isHideOnEscape() && popup->isAutoHide())
            {
                popup->autoHidden();
                return true;
            }
        }
        Window* window = activeWindow();
        if (auto* stage = dynamic_cast<Stage*>(window); stage != nullptr && window == main_ && stage->isFullScreen())
        {
            const auto keys = stage->getFullScreenExitKeyCombination();
            const bool standard = keys.isNull() && keys != scene::input::KeyCombination::NO_MATCH;
            if (standard ? code == KeyCode::ESCAPE : keys.match(scene::input::KeyEvent(scene::input::KeyEvent::KEY_PRESSED, "", code, modifiers)))
            {
                stage->setFullScreen(false);
                return true;
            }
        }
        const auto scene = window != nullptr ? window->getScene() : nullptr;
        return scene && scene->keyPressed(code, modifiers);
    }

    void UiHost::showMnemonics(bool shown)
    {
        for (const Window* window : windows())
            if (window->getScene())
                window->getScene()->setMnemonicsShown(shown);
    }

    bool UiHost::keyReleased(KeyCode code, const Modifiers& modifiers)
    {
        if (code == KeyCode::ALT)
            showMnemonics(false);
        for (std::size_t i = layers_.size(); i-- > 0 && i < layers_.size();)
            if (dynamic_cast<PopupWindow*>(layers_[i]) != nullptr && layers_[i]->getScene() && layers_[i]->getScene()->getFocusOwner() != nullptr &&
                layers_[i]->getScene()->keyReleased(code, modifiers))
                return true;
        Window* window = activeWindow();
        const auto scene = window != nullptr ? window->getScene() : nullptr;
        return scene && scene->keyReleased(code, modifiers);
    }

    bool UiHost::keyTyped(const std::string& text, const Modifiers& modifiers)
    {
        if (blocker() != nullptr)
            return true; // a modal stage in another native window is open
        for (std::size_t i = layers_.size(); i-- > 0 && i < layers_.size();)
            if (dynamic_cast<PopupWindow*>(layers_[i]) != nullptr && layers_[i]->getScene() && layers_[i]->getScene()->getFocusOwner() != nullptr &&
                layers_[i]->getScene()->keyTyped(text, modifiers))
                return true;
        Window* window = activeWindow();
        const auto scene = window != nullptr ? window->getScene() : nullptr;
        return scene && scene->keyTyped(text, modifiers);
    }

    bool UiHost::textComposed(const std::string& text, int caret, int selected)
    {
        if (blocker() != nullptr)
            return true; // a modal stage in another native window is open
        Window* window = activeWindow();
        const auto scene = window != nullptr ? window->getScene() : nullptr;
        return scene && scene->textComposed(text, caret, selected);
    }

    bool UiHost::closeRequested()
    {
        if (blocker() != nullptr)
            return false;
        if (main_ == nullptr)
            return true;
        stage::WindowEvent request(stage::WindowEvent::WINDOW_CLOSE_REQUEST);
        main_->fireEvent(request);
        return !request.isConsumed();
    }
}
