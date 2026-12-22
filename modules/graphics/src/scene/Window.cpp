// SPDX-License-Identifier: MIT
#include "CNAUI/stage/Window.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

#include "CNAUI/detail/UiHost.hpp"
#include "CNAUI/scene/Group.hpp"
#include "CNAUI/scene/layout/StackPane.hpp"
#include "CNAUI/scene/text/Text.hpp"
#include "CNAUI/stage/Screen.hpp"
#include "CNAUI/detail/UiThread.hpp"
#include "CNAUI/stage/PopupWindow.hpp"
#include "CNAUI/stage/Stage.hpp"

namespace cnaui::stage
{
    Window::Window()
        : scene_(this, "scene", nullptr, [this] { setSceneInternal(scene_.get()); }), x_(this, "x", 0.0,
                                                                                          [this] {
                                                                                              if (host_ != nullptr)
                                                                                                  host_->requestFrame();
                                                                                          }),
          y_(this, "y", 0.0,
             [this] {
                 if (host_ != nullptr)
                     host_->requestFrame();
             }),
          width_(this, "width", 0.0,
                 [this] {
                     explicitWidth_ = explicitWidth_ || !resizing_;
                     sizeRequested();
                 }),
          height_(this, "height", 0.0,
                  [this] {
                      explicitHeight_ = explicitHeight_ || !resizing_;
                      sizeRequested();
                  }),
          opacity_(this, "opacity", 1.0,
                   [this] {
                       if (host_ != nullptr)
                           host_->requestFrame();
                   }),
          showing_(this, "showing", false), focused_(this, "focused", false), outputScaleX_(this, "outputScaleX", 1.0),
          outputScaleY_(this, "outputScaleY", 1.0), userData_(this, "userData", std::any())
    {
    }

    collections::ObservableList<Window*>& Window::getWindows()
    {
        static auto& all = *new collections::ObservableList<Window*>(); // outlives every window
        return all;
    }

    void Window::setOutputScale(double scale)
    {
        outputScaleX_.store(scale);
        outputScaleY_.store(scale);
    }

    void Window::centerOnScreen()
    {
        if (host_ == nullptr || host_->mainWindow() == this)
            return;
        setX(std::max(0.0, std::round((host_->width() - getWidth()) / 2)));
        setY(std::max(0.0, std::round((host_->height() - getHeight()) / 3))); // as JavaFX does
    }

    void Window::requestFocus()
    {
        if (host_ != nullptr)
            host_->raise(*this);
    }

    Window::~Window()
    {
        if (host_ != nullptr)
            host_->remove(*this);
        getWindows().remove(this);
        if (attachedScene_ && attachedScene_->getWindow() == this)
            attachedScene_->setWindowInternal(nullptr);
    }

    void Window::setSceneInternal(std::shared_ptr<scene::Scene> scene)
    {
        if (scene == attachedScene_)
            return;
        if (scene && scene->getWindow() != nullptr && scene->getWindow() != this)
        {
            // JavaFX moves the scene: the other window loses it.
            scene->getWindow()->setSceneInternal(nullptr);
        }
        if (attachedScene_)
            attachedScene_->setWindowInternal(nullptr);
        attachedScene_ = scene;
        if (scene)
            scene->setWindowInternal(this);
        scene_.set(scene);
        if (scene && host_ != nullptr)
        {
            const auto frame = detail::UiHost::frameInsets(*this);
            scene->initializeSize();
            scene->setPositionInternal(frame.getLeft(), frame.getTop());
            scene->resize(std::max(0.0, getWidth() - frame.getLeft() - frame.getRight()), std::max(0.0, getHeight() - frame.getTop() - frame.getBottom()));
            scene->setWindowFocused(isFocused());
            host_->requestFrame();
        }
        sceneChanged();
    }

    void Window::sizeRequested()
    {
        if (resizing_ || host_ == nullptr || !attachedScene_)
            return;
        const auto [limitedWidth, limitedHeight] = limitSize(getWidth(), getHeight());
        resizing_ = true;
        width_.store(limitedWidth);
        height_.store(limitedHeight);
        resizing_ = false;
        const auto frame = detail::UiHost::frameInsets(*this);
        const double w = std::max(0.0, getWidth() - frame.getLeft() - frame.getRight()), h = std::max(0.0, getHeight() - frame.getTop() - frame.getBottom());
        if (host_->mainWindow() == this)
            host_->platform().setContentSize(w, h);
        attachedScene_->resize(w, h);
        host_->requestFrame();
    }

    void Window::contentResized(double width, double height)
    {
        resizing_ = true;
        width_.store(width);
        height_.store(height);
        resizing_ = false;
        if (attachedScene_)
            attachedScene_->resize(width, height);
    }

    void Window::sizeToScene()
    {
        if (!attachedScene_)
            return;
        auto& root = *attachedScene_->getRoot();
        attachedScene_->pulse();
        const auto fit = [](double pref, double low, double high) { return std::ceil(std::max(low, std::min(pref, high)) - 1e-6); };
        const double w = fit(root.prefWidth(-1), root.minWidth(-1), root.maxWidth(-1));
        const double h = fit(root.prefHeight(root.getContentBias() ? w : -1), root.minHeight(-1), root.maxHeight(-1));
        const auto frame = detail::UiHost::frameInsets(*this);
        resizing_ = true;
        width_.store(w + frame.getLeft() + frame.getRight());
        height_.store(h + frame.getTop() + frame.getBottom());
        resizing_ = false;
        if (host_ != nullptr)
            sizeRequested();
        else
            attachedScene_->resize(w, h);
    }

    void Window::showIn(detail::UiHost& host, bool main)
    {
        if (isShowing())
            return;
        fireEvent(WindowEvent(WindowEvent::WINDOW_SHOWING));
        host_ = &host;
        if (attachedScene_)
        {
            const auto frame = detail::UiHost::frameInsets(*this);
            const double extraW = frame.getLeft() + frame.getRight(), extraH = frame.getTop() + frame.getBottom();
            attachedScene_->initializeSize();
            attachedScene_->setPositionInternal(frame.getLeft(), frame.getTop());
            const auto [outerWidth, outerHeight] = limitSize(explicitWidth_ ? getWidth() : attachedScene_->getWidth() + extraW, explicitHeight_ ? getHeight() : attachedScene_->getHeight() + extraH);
            const double w = std::max(0.0, outerWidth - extraW), h = std::max(0.0, outerHeight - extraH);
            resizing_ = true;
            width_.store(w + extraW);
            height_.store(h + extraH);
            resizing_ = false;
            attachedScene_->resize(w, h);
            if (main)
                host.platform().setContentSize(w, h);
        }
        setOutputScale(host.scale());
        showing_.store(true);
        getWindows().add(this);
        host.add(*this, main);
        fireEvent(WindowEvent(WindowEvent::WINDOW_SHOWN));
    }

    event::Event* Window::dispatchEvent(event::Event& event, event::EventDispatchChain& tail)
    {
        auto* result = EventTarget::dispatchEvent(event, tail);
        if (result != nullptr && event.getEventType() == WindowEvent::WINDOW_CLOSE_REQUEST && event.getTarget() == this)
            hide();
        return result;
    }

    void Window::hide()
    {
        if (!isShowing())
            return;
        fireEvent(WindowEvent(WindowEvent::WINDOW_HIDING));
        auto* host = host_;
        const bool main = host != nullptr && host->mainWindow() == this;
        host_ = nullptr;
        showing_.store(false);
        getWindows().remove(this);
        if (host != nullptr)
            host->remove(*this);
        fireEvent(WindowEvent(WindowEvent::WINDOW_HIDDEN));
        if (main)
            host->platform().mainWindowHidden();
    }

    void Window::setFocusedInternal(bool focused)
    {
        if (isFocused() == focused)
            return;
        focused_.store(focused);
        if (attachedScene_)
            attachedScene_->setWindowFocused(focused);
    }

    // ---- Stage ------------------------------------------------------------------------------

    Stage::Stage(StageStyle style)
        : title_(this, "title", "",
                 [this] {
                     if (host() == nullptr)
                         return;
                     if (host()->mainWindow() == this)
                         host()->platform().setTitle(getTitle());
                     host()->requestFrame();
                 }),
          resizable_(this, "resizable", true,
                     [this] {
                         if (host() != nullptr && host()->mainWindow() == this)
                             host()->platform().setResizable(isResizable());
                     }),
          fullScreen_(this, "fullScreen", false,
                      [this] {
                          if (host() != nullptr && host()->mainWindow() == this)
                              enterFullScreen();
                      }),
          iconified_(this, "iconified", false,
                     [this] {
                         if (host() != nullptr && host()->mainWindow() == this)
                             host()->platform().setIconified(isIconified());
                     }),
          maximized_(this, "maximized", false,
                     [this] {
                         if (host() != nullptr && host()->mainWindow() != this)
                             maximize();
                     }),
          minWidth_(this, "minWidth", 0.0, [this] { sizeRequested(); }), minHeight_(this, "minHeight", 0.0, [this] { sizeRequested(); }),
          maxWidth_(this, "maxWidth", std::numeric_limits<double>::max(), [this] { sizeRequested(); }), maxHeight_(this, "maxHeight", std::numeric_limits<double>::max(), [this] { sizeRequested(); }),
          fullScreenExitKey_(this, "fullScreenExitKeyCombination", {}), fullScreenExitHint_(this, "fullScreenExitHint", std::nullopt),
          alwaysOnTop_(this, "alwaysOnTop", false,
                       [this] {
                           if (host() != nullptr)
                               host()->raise(*this);
                       }),
          style_(style)
    {
        icons_.subscribe([this] {
            if (host() != nullptr)
                host()->requestFrame();
        });
    }

    void Stage::enterFullScreen()
    {
        exitHintEnd_ = {};
        exitHintPlace_ = {};
        exitHint_.reset();
        if (!host()->platform().setFullScreen(isFullScreen()) || !isFullScreen())
            return;
        const auto keys = getFullScreenExitKeyCombination();
        std::string hint = getFullScreenExitHint().value_or("");
        if (!getFullScreenExitHint() && keys != scene::input::KeyCombination::NO_MATCH)
            hint = "Press " + (keys.isNull() ? "Esc" : keys.getDisplayText()) + " to exit full-screen mode.";
        if (hint.empty())
            return;
        const auto text = std::make_shared<scene::text::Text>(hint);
        text->setFont(scene::text::Font(18));
        text->setFill(scene::paint::Color::WHITE);
        const auto box = std::make_shared<scene::layout::StackPane>(text);
        box->setPadding(geometry::Insets(14, 24, 14, 24));
        box->setBackground(scene::layout::Background(scene::layout::BackgroundFill(scene::paint::Color(0, 0, 0, 0.7), scene::layout::CornerRadii(6), {})));
        box->setMouseTransparent(true);
        const auto popup = std::make_shared<Popup>();
        popup->getContent().add(box);
        exitHint_ = popup;
        popup->show(*this, 0, 0);
        // The window gets its new size in one of the next frames.
        const auto place = [this, raw = popup.get()](const auto&, double, double) {
            raw->setX(std::round((getWidth() - raw->getWidth()) / 2));
            raw->setY(std::round(getHeight() / 8));
        };
        popup->widthProperty().addListener(place);
        exitHintPlace_ = widthProperty().addListener(place);
        place(*this, 0, 0);
        exitHintEnd_ = detail::UiThread::instance().schedule(std::chrono::seconds(4), [this] {
            exitHintPlace_ = {};
            exitHint_.reset();
        });
    }

    std::pair<double, double> Stage::limitSize(double width, double height) const
    {
        // The minimum wins, as everywhere in JavaFX.
        return {std::max(getMinWidth(), std::min(width, getMaxWidth())), std::max(getMinHeight(), std::min(height, getMaxHeight()))};
    }

    void Stage::maximize()
    {
        if (isMaximized())
            restored_ = {getX(), getY(), getWidth(), getHeight()};
        const auto to = isMaximized() ? geometry::Bounds(0, 0, host()->width(), host()->height()) : restored_;
        setX(to.getMinX());
        setY(to.getMinY());
        setWidth(to.getWidth());
        setHeight(to.getHeight());
    }

    Stage::~Stage() { Stage::hide(); }

    void Stage::makePrimary(detail::UiHost& host)
    {
        primaryHost_ = &host;
        host.announce();
    }
    void Stage::requireHidden() const
    {
        if (isShowing())
            throw std::logic_error("Cannot change the style, modality or owner of a stage once it is visible");
    }
    void Stage::initStyle(StageStyle style)
    {
        requireHidden();
        style_ = style;
    }
    void Stage::initModality(Modality modality)
    {
        requireHidden();
        modality_ = modality;
    }
    void Stage::initOwner(Window* owner)
    {
        requireHidden();
        owner_ = owner;
    }

    void Stage::show()
    {
        if (isShowing())
            return;
        if (primaryHost_ != nullptr)
        {
            showIn(*primaryHost_, true);
            auto& platform = primaryHost_->platform();
            platform.setTitle(getTitle());
            platform.setResizable(isResizable());
            if (isFullScreen())
                enterFullScreen();
            return;
        }
        auto* host = owner_ != nullptr && owner_->host() != nullptr ? owner_->host() : detail::UiHost::current();
        if (host == nullptr)
            throw std::logic_error("Stage.show: there is no window to show the stage in; show the primary stage first");
        const bool placed = getX() != 0 || getY() != 0;
        showIn(*host, false);
        if (!placed)
            centerOnScreen();
        if (isMaximized())
            maximize();
    }

    void Stage::showAndWait()
    {
        if (isPrimary())
            throw std::logic_error("Cannot call showAndWait on the primary stage");
        if (isShowing())
            throw std::logic_error("Stage already visible");
        show();
        auto& platform = host()->platform();
        for (bool ran = false; isShowing(); ran = true)
            if (!platform.runNestedFrame())
            {
                if (!isShowing())
                    break;
                hide();
                if (ran)
                    break; // the application is ending
                throw std::logic_error("Stage.showAndWait needs a standalone application; use show() and setOnHidden() inside a game");
            }
    }

    void Stage::toFront()
    {
        if (host() != nullptr)
            host()->raise(*this);
    }

    void Stage::toBack()
    {
        if (host() != nullptr)
            host()->lower(*this);
    }

    // ---- Popups -----------------------------------------------------------------------------

    PopupWindow::PopupWindow()
        : autoHide_(this, "autoHide", false), hideOnEscape_(this, "hideOnEscape", true), autoFix_(this, "autoFix", true),
          consumeAutoHidingEvents_(this, "consumeAutoHidingEvents", true), anchorLocation_(this, "anchorLocation", AnchorLocation::WINDOW_TOP_LEFT, [this] { placeAtAnchor(); }),
          anchorX_(this, "anchorX", std::numeric_limits<double>::quiet_NaN(), [this] { placeAtAnchor(); }), anchorY_(this, "anchorY", std::numeric_limits<double>::quiet_NaN(), [this] { placeAtAnchor(); })
    {
        for (auto* position : {&x_, &y_})
            position->addListener([this](const auto&, double, double) { followPosition(); });
        for (auto* size : {&width_, &height_})
            size->addListener([this](const auto&, double, double) { placeAtAnchor(); });
    }

    double PopupWindow::anchorPart(bool vertical) const
    {
        const auto location = static_cast<int>(getAnchorLocation()) % 4; // top left, top right, bottom left, bottom right
        return vertical ? (location >= 2 ? getHeight() : 0) : (location % 2 == 1 ? getWidth() : 0);
    }
    void PopupWindow::placeAtAnchor()
    {
        if (placing_ || !isShowing())
            return;
        placing_ = true;
        if (!std::isnan(getAnchorX()))
            setX(std::round(getAnchorX() - anchorPart(false)));
        if (!std::isnan(getAnchorY()))
            setY(std::round(getAnchorY() - anchorPart(true)));
        placing_ = false;
    }
    void PopupWindow::followPosition()
    {
        if (placing_)
            return;
        placing_ = true;
        setAnchorX(getX() + anchorPart(false));
        setAnchorY(getY() + anchorPart(true));
        placing_ = false;
    }

    namespace
    {
        /// The primary screen first, as everywhere the only one.
        collections::ObservableList<Screen>& allScreens()
        {
            static auto& all = *new collections::ObservableList<Screen>();
            return all;
        }
    }
    void Screen::update()
    {
        const auto* host = detail::UiHost::currentOrNext();
        std::pair<double, double> size;
        if (host != nullptr)
        {
            const Window* main = host->mainWindow();
            size = host->width() > 0 ? std::pair(host->width(), host->height()) : main != nullptr ? std::pair(main->getWidth(), main->getHeight()) : host->platform().monitorSize();
        }
        const Screen now({0, 0, size.first, size.second}, host != nullptr ? host->scale() : 1);
        if (allScreens().isEmpty())
            allScreens().add(now);
        else if (!(allScreens().get(0) == now))
            allScreens().set(0, now);
    }
    Screen Screen::getPrimary()
    {
        update();
        return allScreens().get(0);
    }
    collections::ObservableList<Screen>& Screen::getScreens()
    {
        update();
        return allScreens();
    }
    std::vector<Screen> Screen::getScreensForRectangle(double x, double y, double width, double height)
    {
        const Screen screen = getPrimary();
        return screen.getBounds().intersects(geometry::Rectangle2D(x, y, width, height)) ? std::vector{screen} : std::vector<Screen>();
    }

    PopupWindow::~PopupWindow() { PopupWindow::hide(); }

    void PopupWindow::show(Window& owner, double screenX, double screenY)
    {
        auto* host = owner.host();
        if (host == nullptr)
            throw std::logic_error("Popup.show: the owner window is not showing");
        if (!isShowing())
        {
            aboutToShow();
            ownerWindow_.store(&owner);
            // A popup looks like the scene it belongs to.
            if (getScene() && owner.getScene())
            {
                const auto* node = getOwnerNode();
                getScene()->setInheritedOrientation(node != nullptr && node->getScene() == owner.getScene().get() ? node->getEffectiveNodeOrientation() : owner.getScene()->getEffectiveNodeOrientation());
            }
            if (const auto own = getScene(), from = owner.getScene(); own && from)
                for (int i = 0; i < from->getStylesheets().size(); ++i)
                    if (const auto& sheet = from->getStylesheets().get(i); !own->getStylesheets().contains(sheet))
                        own->getStylesheets().add(std::min(i, own->getStylesheets().size()), sheet);
            if (auto* parent = dynamic_cast<PopupWindow*>(&owner))
                parent->children_.push_back(this);
            aboutToLayOut();
            showIn(*host, false);
        }
        screenX -= anchorPart(false);
        screenY -= anchorPart(true);
        if (isAutoFix())
        {
            screenX = std::max(0.0, std::min(screenX, host->width() - getWidth()));
            screenY = std::max(0.0, std::min(screenY, host->height() - getHeight()));
        }
        setX(std::round(screenX));
        setY(std::round(screenY));
        followPosition(); // also when the popup was at this place already
    }

    void PopupWindow::show(Window& owner)
    {
        const double x = getAnchorX(), y = getAnchorY();
        show(owner, std::isnan(x) ? 0 : x, std::isnan(y) ? 0 : y);
        if (!std::isnan(x) && !std::isnan(y))
            return;
        centerOnScreen();
        followPosition();
    }

    void PopupWindow::show(scene::Node& owner, double screenX, double screenY)
    {
        if (owner.getScene() == nullptr || owner.getScene()->getWindow() == nullptr)
            throw std::logic_error("Popup.show: the owner node is not in a window");
        ownerNode_.store(owner.weak_from_this());
        show(*owner.getScene()->getWindow(), screenX, screenY);
    }

    void PopupWindow::hide()
    {
        for (auto* child : std::vector<PopupWindow*>(children_))
            child->hide();
        if (auto* parent = dynamic_cast<PopupWindow*>(getOwnerWindow()))
            std::erase(parent->children_, this);
        ownerWindow_.store(nullptr);
        Window::hide();
    }

    void PopupWindow::aboutToLayOut()
    {
        if (!explicitWidth_ && !explicitHeight_)
            sizeToScene();
    }

    void PopupWindow::autoHidden()
    {
        hide();
        fireEvent(event::Event(AUTO_HIDE));
    }

    namespace
    {
        class PopupRoot final : public scene::Group
        {
        };
    }

    Popup::Popup() { setSceneInternal(std::make_shared<scene::Scene>(std::make_shared<PopupRoot>(), -1, -1, scene::paint::Paint())); }

    collections::ObservableList<scene::NodePtr>& Popup::getContent() { return std::static_pointer_cast<PopupRoot>(getScene()->getRoot())->getChildren(); }
}
