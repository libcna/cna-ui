// SPDX-License-Identifier: MIT
#include "CNAUI/stage/Window.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

#include "CNAUI/detail/UiHost.hpp"
#include "CNAUI/scene/Group.hpp"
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
          showing_(this, "showing", false), focused_(this, "focused", false)
    {
    }

    Window::~Window()
    {
        if (host_ != nullptr)
            host_->remove(*this);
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
        attachedScene_->resize(w, h);
        if (host_ != nullptr)
        {
            if (host_->mainWindow() == this)
                host_->platform().setContentSize(w, h);
            host_->requestFrame();
        }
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
            const double w = explicitWidth_ ? std::max(0.0, getWidth() - extraW) : attachedScene_->getWidth();
            const double h = explicitHeight_ ? std::max(0.0, getHeight() - extraH) : attachedScene_->getHeight();
            resizing_ = true;
            width_.store(w + extraW);
            height_.store(h + extraH);
            resizing_ = false;
            attachedScene_->resize(w, h);
            if (main)
                host.platform().setContentSize(w, h);
        }
        showing_.store(true);
        host.add(*this, main);
        fireEvent(WindowEvent(WindowEvent::WINDOW_SHOWN));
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
                              host()->platform().setFullScreen(isFullScreen());
                      }),
          iconified_(this, "iconified", false,
                     [this] {
                         if (host() != nullptr && host()->mainWindow() == this)
                             host()->platform().setIconified(isIconified());
                     }),
          maximized_(this, "maximized", false,
                     [this] {
                         if (host() != nullptr && host()->mainWindow() != this && isMaximized())
                         {
                             setX(0);
                             setY(0);
                             setWidth(host()->width());
                             setHeight(host()->height());
                         }
                     }),
          minWidth_(this, "minWidth", 0.0), minHeight_(this, "minHeight", 0.0), style_(style)
    {
    }

    Stage::~Stage() { Stage::hide(); }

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
                platform.setFullScreen(true);
            return;
        }
        auto* host = owner_ != nullptr && owner_->host() != nullptr ? owner_->host() : detail::UiHost::current();
        if (host == nullptr)
            throw std::logic_error("Stage.show: there is no window to show the stage in; show the primary stage first");
        const bool placed = getX() != 0 || getY() != 0;
        showIn(*host, false);
        if (!placed)
        {
            setX(std::max(0.0, std::round((host->width() - getWidth()) / 2)));
            setY(std::max(0.0, std::round((host->height() - getHeight()) / 2)));
        }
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

    // ---- Popups -----------------------------------------------------------------------------

    PopupWindow::PopupWindow()
        : autoHide_(this, "autoHide", false), hideOnEscape_(this, "hideOnEscape", true), autoFix_(this, "autoFix", true),
          consumeAutoHidingEvents_(this, "consumeAutoHidingEvents", true)
    {
    }

    PopupWindow::~PopupWindow() { PopupWindow::hide(); }

    void PopupWindow::show(Window& owner, double screenX, double screenY)
    {
        auto* host = owner.host();
        if (host == nullptr)
            throw std::logic_error("Popup.show: the owner window is not showing");
        if (!isShowing())
        {
            owner_ = &owner;
            // A popup looks like the scene it belongs to.
            if (const auto own = getScene(), from = owner.getScene(); own && from)
                for (int i = 0; i < from->getStylesheets().size(); ++i)
                    if (const auto& sheet = from->getStylesheets().get(i); !own->getStylesheets().contains(sheet))
                        own->getStylesheets().add(std::min(i, own->getStylesheets().size()), sheet);
            if (auto* parent = dynamic_cast<PopupWindow*>(&owner))
                parent->children_.push_back(this);
            showIn(*host, false);
        }
        if (isAutoFix())
        {
            screenX = std::max(0.0, std::min(screenX, host->width() - getWidth()));
            screenY = std::max(0.0, std::min(screenY, host->height() - getHeight()));
        }
        setX(std::round(screenX));
        setY(std::round(screenY));
    }

    void PopupWindow::show(scene::Node& owner, double screenX, double screenY)
    {
        if (owner.getScene() == nullptr || owner.getScene()->getWindow() == nullptr)
            throw std::logic_error("Popup.show: the owner node is not in a window");
        ownerNode_ = owner.weak_from_this();
        show(*owner.getScene()->getWindow(), screenX, screenY);
    }

    void PopupWindow::hide()
    {
        for (auto* child : std::vector<PopupWindow*>(children_))
            child->hide();
        if (auto* parent = dynamic_cast<PopupWindow*>(owner_))
            std::erase(parent->children_, this);
        owner_ = nullptr;
        Window::hide();
    }

    void PopupWindow::autoHidden()
    {
        hide();
        event::Event event(event::Event::ANY);
        onAutoHide_.handle(event);
    }

    namespace
    {
        class PopupRoot final : public scene::Group
        {
        };
    }

    PopupControl::PopupControl(const std::shared_ptr<scene::Parent>& content)
    {
        setSceneInternal(std::make_shared<scene::Scene>(content, -1, -1, scene::paint::Paint()));
    }

    Popup::Popup() { setSceneInternal(std::make_shared<scene::Scene>(std::make_shared<PopupRoot>(), -1, -1, scene::paint::Paint())); }

    collections::ObservableList<scene::NodePtr>& Popup::getContent() { return std::static_pointer_cast<PopupRoot>(getScene()->getRoot())->getChildren(); }
}
