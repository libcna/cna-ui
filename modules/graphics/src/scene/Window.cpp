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
        : scene_(this, "scene", nullptr, [this] { setSceneInternal(scene_.get()); }), x_(this, "x", std::numeric_limits<double>::quiet_NaN(), [this] { moved(); }),
          y_(this, "y", std::numeric_limits<double>::quiet_NaN(), [this] { moved(); }),
          // As in JavaFX a window that was never shown has no place and no size: all four are NaN until it shows.
          width_(this, "width", std::numeric_limits<double>::quiet_NaN(),
                 [this] {
                     explicitWidth_ = explicitWidth_ || !resizing_;
                     sizeRequested();
                 }),
          height_(this, "height", std::numeric_limits<double>::quiet_NaN(),
                  [this] {
                      explicitHeight_ = explicitHeight_ || !resizing_;
                      sizeRequested();
                  }),
          opacity_(this, "opacity", 1.0,
                   [this] {
                       if (host_ == nullptr)
                           return;
                       host_->requestFrame();
                       if (host_->mainWindow() == this)
                           host_->platform().setOpacity(getOpacity());
                   }),
          showing_(this, "showing", false, [this] { showingChanged(); }), focused_(this, "focused", false), outputScaleX_(this, "outputScaleX", 1.0),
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

    void Window::moved()
    {
        if (host_ == nullptr)
            return;
        host_->requestFrame();
        if (host_->mainWindow() == this)
            host_->mainMoved();
    }

    void Window::centerOnScreen()
    {
        if (host_ == nullptr)
            return;
        // In the middle, and a third of the free height above: as JavaFX does.
        const auto place = [this](const geometry::Bounds& area) {
            setX(area.getMinX() + std::max(0.0, std::round((area.getWidth() - getWidth()) / 2)));
            setY(area.getMinY() + std::max(0.0, std::round((area.getHeight() - getHeight()) / 3)));
        };
        if (host_->mainWindow() != this)
            place({host_->screenOrigin().getX(), host_->screenOrigin().getY(), host_->width(), host_->height()});
        else if (const auto monitor = host_->platform().workArea())
            place(*monitor); // the native window itself
    }

    void Window::requestFocus()
    {
        if (host_ == nullptr)
            return;
        if (host_->mainWindow() == this)
            host_->platform().toFront();
        else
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
        // A root that cannot be resized reaches to the far edges of its bounds in its parent (JavaFX 21, GroupRootSizeLab).
        const auto reach = root.getBoundsInParent();
        // A size the scene was made with stays, as in JavaFX 21 (the book's TextCentering: a scene of 200 x 50 around a
        // smaller group keeps its size).
        const double w = attachedScene_->getUserWidth() >= 0 ? attachedScene_->getUserWidth()
                         : root.isResizable() ? fit(root.prefWidth(-1), root.minWidth(-1), root.maxWidth(-1))
                                              : std::max(0.0, std::ceil(reach.getMaxX() - 1e-6));
        const double h = attachedScene_->getUserHeight() >= 0 ? attachedScene_->getUserHeight()
                         : root.isResizable() ? fit(root.prefHeight(root.getContentBias() ? w : -1), root.minHeight(-1), root.maxHeight(-1))
                                              : std::max(0.0, std::ceil(reach.getMaxY() - 1e-6));
        const auto frame = detail::UiHost::frameInsets(*this);
        resizing_ = true;
        width_.store(w + frame.getLeft() + frame.getRight());
        height_.store(h + frame.getTop() + frame.getBottom());
        resizing_ = false;
        if (host_ != nullptr)
            sizeRequested();
        else
            attachedScene_->resize(w, h);
        // The nodes have their sizes when this returns, also when the stage is shown, as in JavaFX 21 (NodeSizes of
        // Learn JavaFX 17: a button is as wide as it wants to be right after show() and sizeToScene()).
        attachedScene_->pulse();
    }

    void Window::showIn(detail::UiHost& host, bool main)
    {
        if (isShowing())
            return;
        // A showing window has a place and a size; what nobody has set starts at 0 and is decided by what shows it.
        // Before the window has its host, so that this moves and sizes nothing.
        resizing_ = true;
        if (std::isnan(getWidth()))
            width_.store(0);
        if (std::isnan(getHeight()))
            height_.store(0);
        resizing_ = false;
        if (std::isnan(getX()))
            x_.store(0);
        if (std::isnan(getY()))
            y_.store(0);
        host_ = &host;
        showMain_ = main;
        showing_.store(true); // which shows the window, and tells the listeners of the property afterwards
    }

    // The order of JavaFX: the window counts as showing or hidden from the first event on, and the listeners of the
    // property are told when everything is done. What a window owns leaves with it.
    void Window::showingChanged()
    {
        if (!isShowing())
        {
            fireEvent(WindowEvent(WindowEvent::WINDOW_HIDING));
            auto* host = host_;
            const bool main = host != nullptr && host->mainWindow() == this;
            host_ = nullptr;
            getWindows().remove(this);
            if (host != nullptr)
                host->remove(*this);
            fireEvent(WindowEvent(WindowEvent::WINDOW_HIDDEN));
            for (Window* other : std::vector<Window*>(getWindows().asVector()))
            {
                if (!getWindows().contains(other))
                    continue; // went with one before it
                const auto* stage = dynamic_cast<const Stage*>(other);
                const auto* popup = dynamic_cast<const PopupWindow*>(other);
                if ((stage != nullptr && stage->getOwner() == this) || (popup != nullptr && popup->getOwnerWindow() == this))
                    other->hide();
            }
            if (main)
                host->platform().mainWindowHidden();
            return;
        }
        detail::UiHost& host = *host_;
        const bool main = showMain_;
        fireEvent(WindowEvent(WindowEvent::WINDOW_SHOWING));
        if (!isShowing() || host_ != &host) // a handler hid the window again
            return;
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
        getWindows().add(this);
        host.add(*this, main);
        // The nodes have their styles and sizes when the window is shown, as in JavaFX 21 (NodeSizes of Learn JavaFX 17).
        if (attachedScene_)
            attachedScene_->pulse();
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
        if (isShowing())
            showing_.store(false); // which hides the window, see showingChanged()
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
                     // JavaFX 21 (tools/javafx-probes/FxThreadLab)
                     detail::UiThread::instance().check("This operation is permitted on the event thread only");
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
                         if (host() != nullptr && host()->mainWindow() == this && !host()->isFollowingNative())
                             host()->platform().setIconified(isIconified());
                     }),
          maximized_(this, "maximized", false,
                     [this] {
                         if (host() != nullptr)
                             maximize();
                     }),
          minWidth_(this, "minWidth", 0.0, [this] { limitsChanged(); }), minHeight_(this, "minHeight", 0.0, [this] { limitsChanged(); }),
          maxWidth_(this, "maxWidth", std::numeric_limits<double>::max(), [this] { limitsChanged(); }), maxHeight_(this, "maxHeight", std::numeric_limits<double>::max(), [this] { limitsChanged(); }),
          fullScreenExitKey_(this, "fullScreenExitKeyCombination", {}), fullScreenExitHint_(this, "fullScreenExitHint", std::nullopt),
          alwaysOnTop_(this, "alwaysOnTop", false,
                       [this] {
                           if (host() == nullptr)
                               return;
                           if (host()->mainWindow() == this)
                               host()->platform().setAlwaysOnTop(isAlwaysOnTop());
                           else
                               host()->raise(*this);
                       }),
          style_(style)
    {
        detail::UiThread::instance().check("Not on FX application thread"); // JavaFX 21 (tools/javafx-probes/FxThreadLab)
        icons_.subscribe([this] {
            if (host() == nullptr)
                return;
            host()->requestFrame();
            iconsChanged();
        });
    }

    void Stage::iconsChanged()
    {
        if (host() == nullptr || host()->mainWindow() != this)
            return;
        // The largest one: window systems make it smaller as they need it.
        std::shared_ptr<scene::image::Image> best;
        for (const auto& icon : icons_)
            if (icon && icon->texture() && (!best || icon->getWidth() > best->getWidth()))
                best = icon;
        if (best)
            host()->platform().setIcon(best->texture()->width(), best->texture()->height(), best->texture()->pixels());
        else
            host()->platform().setIcon(0, 0, {});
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

    void Stage::limitsChanged()
    {
        sizeRequested();
        if (host() == nullptr || host()->mainWindow() != this)
            return;
        // The user is held to them as well, where the platform can do that. No limit is 0 there.
        const auto limit = [](double value) { return value >= 1e9 ? 0.0 : std::max(0.0, value); };
        host()->platform().setSizeLimits(limit(getMinWidth()), limit(getMinHeight()), limit(getMaxWidth()), limit(getMaxHeight()));
    }

    void Stage::maximize()
    {
        if (isMaximized())
            restored_ = {getX(), getY(), getWidth(), getHeight()};
        const auto origin = host()->screenOrigin();
        geometry::Bounds all(origin.getX(), origin.getY(), host()->width(), host()->height());
        if (host()->mainWindow() == this)
        {
            const auto monitor = host()->platform().workArea(); // panels stay visible, as with a maximized window of JavaFX
            if (!monitor)
                return;
            all = *monitor;
        }
        const auto to = isMaximized() ? all : restored_;
        setX(to.getMinX());
        setY(to.getMinY());
        setWidth(to.getWidth());
        setHeight(to.getHeight());
    }

    Stage::~Stage() { Stage::hide(); }

    void Stage::hide()
    {
        Window::hide();
        // Not now: this may be the last owner, and the caller is a method of the stage or one of its handlers.
        if (shownSelf_)
            detail::UiThread::instance().post([self = std::move(shownSelf_)] {});
        if (!nativeWindow_)
            return;
        // The host of the window may be the one that is passing on the event that closes the stage, so it
        // leaves the screen now and the memory later.
        nativeWindow_->close();
        std::shared_ptr<detail::NativeWindow> gone = std::move(nativeWindow_);
        detail::UiThread::instance().post([gone] {});
    }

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
        detail::UiThread::instance().check("Not on FX application thread"); // JavaFX 21 (FxThreadLab), shown or not
        if (isShowing())
            return;
        shownSelf_ = weak_from_this().lock();
        // A stage without a scene and without a size of its own is 320 x 200 (JavaFX 21, StagePlaceLab).
        if (getScene() == nullptr)
        {
            if (std::isnan(getWidth()))
                setWidth(320);
            if (std::isnan(getHeight()))
                setHeight(200);
        }
        const bool placed = !std::isnan(getX()) || !std::isnan(getY()); // also at 0, 0
        const bool decorated = style_ == StageStyle::DECORATED || style_ == StageStyle::UTILITY || style_ == StageStyle::UNIFIED;
        // What a stage with a native window of its own does after it has its size.
        const auto appear = [&](detail::UiHost& own) {
            auto& platform = own.platform();
            platform.setTitle(getTitle());
            platform.setResizable(isResizable());
            limitsChanged();
            if (!icons_.isEmpty())
                iconsChanged();
            if (isAlwaysOnTop())
                platform.setAlwaysOnTop(true);
            if (getOpacity() < 1)
                platform.setOpacity(getOpacity());
            // A stage that the application has not placed is centered, the primary one too (JavaFX 21, StagePlaceLab).
            if (placed)
                platform.setPosition(getX(), getY());
            else
                centerOnScreen();
            if (isFullScreen())
                enterFullScreen();
        };
        if (primaryHost_ != nullptr)
        {
            primaryHost_->platform().setDecorated(decorated);
            showIn(*primaryHost_, true);
            appear(*primaryHost_);
            if (const auto position = primaryHost_->platform().position())
                primaryHost_->nativeMoved(*position);
            if (isMaximized())
                maximize();
            return;
        }
        auto* host = owner_ != nullptr && owner_->host() != nullptr ? owner_->host() : detail::UiHost::current();
        if (host == nullptr)
            throw std::logic_error("Stage.show: there is no window to show the stage in; show the primary stage first");
        nativeWindow_ = host->platform().openWindow({getTitle(), decorated, isResizable(), owner_ != nullptr ? owner_->host() : nullptr, modality_ != Modality::NONE});
        if (nativeWindow_)
        {
            auto& own = nativeWindow_->host();
            showIn(own, true);
            appear(own);
            nativeWindow_->show();
            if (const auto position = own.platform().position())
                own.nativeMoved(*position);
            if (isMaximized())
                maximize();
            return;
        }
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
        if (host() == nullptr)
            return;
        if (host()->mainWindow() == this)
            host()->platform().toFront();
        else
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
        // The monitor where the platform knows it; else the content of the native window, which is all that
        // a scene embedded in a game can use.
        geometry::Rectangle2D bounds(0, 0, size.first, size.second);
        if (host != nullptr)
        {
            if (const auto monitor = host->platform().monitorBounds())
                bounds = *monitor;
            else if (host->mainWindow() != nullptr)
                bounds = {host->screenOrigin().getX(), host->screenOrigin().getY(), size.first, size.second};
        }
        // All monitors where the platform tells them; else the one area found above.
        std::vector<Screen> screens;
        if (host != nullptr)
            for (const auto& monitor : host->platform().monitors())
                screens.push_back(Screen(monitor.bounds, monitor.visual.value_or(monitor.bounds), monitor.scale));
        if (screens.empty())
            screens.push_back(Screen(bounds, bounds, host != nullptr ? host->scale() : 1));
        if (allScreens().asVector() != screens)
            allScreens().setAll(std::move(screens));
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
        update();
        std::vector<Screen> result;
        for (const Screen& screen : allScreens())
            if (screen.getBounds().intersects(geometry::Rectangle2D(x, y, width, height)))
                result.push_back(screen);
        return result;
    }

    PopupWindow::~PopupWindow() { PopupWindow::hide(); }

    void PopupWindow::show(Window& owner, double screenX, double screenY)
    {
        auto* host = owner.host();
        if (host == nullptr) // an owner that is not showing shows nothing, as in JavaFX
            return;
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
            // Its scene has the style sheets of the owner's scene, those alone (JavaFX 21, PopupSheetsLab).
            if (const auto own = getScene(), from = owner.getScene(); own && from && !std::ranges::equal(own->getStylesheets(), from->getStylesheets()))
                own->getStylesheets().setAll(std::vector<std::string>(from->getStylesheets().begin(), from->getStylesheets().end()));
            if (auto* parent = dynamic_cast<PopupWindow*>(&owner))
                parent->children_.push_back(this);
            aboutToLayOut();
            showIn(*host, false);
        }
        screenX -= anchorPart(false);
        screenY -= anchorPart(true);
        if (isAutoFix())
        {
            // Popups stay inside their native window, or on its monitor where the platform shows them beyond it.
            const auto origin = host->screenOrigin();
            geometry::Bounds area(origin.getX(), origin.getY(), host->width(), host->height());
            if (host->platform().showsOverhangs())
                if (const auto monitor = host->platform().monitorBounds())
                    area = *monitor;
            screenX = area.getMinX() + std::max(0.0, std::min(screenX - area.getMinX(), area.getWidth() - getWidth()));
            screenY = area.getMinY() + std::max(0.0, std::min(screenY - area.getMinY(), area.getHeight() - getHeight()));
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
