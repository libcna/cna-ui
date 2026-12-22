// SPDX-License-Identifier: MIT
#include "CNAUI/scene/robot/Robot.hpp"

#include <algorithm>
#include <cmath>

#include "CNAUI/detail/UiHost.hpp"
#include "CNAUI/scene/Scene.hpp"
#include "CNAUI/stage/Window.hpp"

namespace cnaui::scene::robot
{
    using geometry::Point2D;
    using input::KeyCode;

    namespace
    {
        /// The hosts of the windows that are showing, the uppermost first.
        std::vector<detail::UiHost*> hosts()
        {
            std::vector<detail::UiHost*> result;
            const auto& windows = stage::Window::getWindows();
            for (int i = windows.size(); i-- > 0;)
                if (auto* host = windows.get(i)->host(); host != nullptr && std::ranges::find(result, host) == result.end())
                    result.push_back(host);
            return result;
        }
        bool* modifier(input::Modifiers& modifiers, KeyCode code)
        {
            if (code == KeyCode::SHIFT)
                return &modifiers.shift;
            if (code == KeyCode::CONTROL)
                return &modifiers.control;
            if (code == KeyCode::ALT)
                return &modifiers.alt;
            if (code == KeyCode::META)
                return &modifiers.meta;
            return nullptr;
        }
    }

    detail::UiHost* Robot::hostAt(Point2D screen) const
    {
        const auto all = hosts();
        if (held_ != nullptr && down_ > 0 && std::ranges::find(all, held_) != all.end())
            return held_; // a drag stays with the window in which it began
        for (auto* host : all)
        {
            const Point2D local = screen - host->screenOrigin();
            if (local.getX() >= 0 && local.getY() >= 0 && local.getX() < host->width() && local.getY() < host->height())
                return host;
        }
        return nullptr;
    }
    detail::UiHost* Robot::focusedHost() const
    {
        const auto& windows = stage::Window::getWindows();
        for (int i = windows.size(); i-- > 0;)
            if (windows.get(i)->isFocused() && windows.get(i)->host() != nullptr)
                return windows.get(i)->host();
        const auto all = hosts();
        return all.empty() ? nullptr : all.front();
    }

    void Robot::keyPress(KeyCode keyCode)
    {
        if (bool* held = modifier(modifiers_, keyCode))
            *held = true;
        auto* host = focusedHost();
        if (host == nullptr)
            return;
        host->keyPressed(keyCode, modifiers_);
        // What the keyboard would write: letters, digits and the space; with Control, Alt or Meta nothing.
        if (modifiers_.control || modifiers_.alt || modifiers_.meta)
            return;
        std::string text = keyCode == KeyCode::SPACE ? " " : keyCode.isLetterKey() || keyCode.isDigitKey() ? keyCode.getChar() : std::string();
        if (text.size() != 1)
            return;
        if (keyCode.isLetterKey() && !modifiers_.shift)
            text[0] = static_cast<char>(std::tolower(static_cast<unsigned char>(text[0])));
        host->keyTyped(text, modifiers_);
    }
    void Robot::keyRelease(KeyCode keyCode)
    {
        if (auto* host = focusedHost())
            host->keyReleased(keyCode, modifiers_);
        if (bool* held = modifier(modifiers_, keyCode))
            *held = false;
    }
    void Robot::keyType(KeyCode keyCode)
    {
        keyPress(keyCode);
        keyRelease(keyCode);
    }

    void Robot::mouseMove(double x, double y)
    {
        auto* before = hostAt(mouse_);
        mouse_ = {x, y};
        auto* host = hostAt(mouse_);
        if (before != nullptr && before != host)
            before->mouseLeft();
        if (host != nullptr)
            host->mouseMoved(mouse_ - host->screenOrigin(), modifiers_);
    }
    void Robot::mousePress(const std::vector<input::MouseButton>& buttons)
    {
        for (const auto button : buttons)
            if (auto* host = hostAt(mouse_))
            {
                held_ = host;
                ++down_;
                host->mousePressed(mouse_ - host->screenOrigin(), button, modifiers_);
            }
    }
    void Robot::mouseRelease(const std::vector<input::MouseButton>& buttons)
    {
        for (const auto button : buttons)
            if (auto* host = hostAt(mouse_))
            {
                host->mouseReleased(mouse_ - host->screenOrigin(), button, modifiers_);
                down_ = std::max(0, down_ - 1);
            }
        if (down_ == 0)
            held_ = nullptr;
    }
    void Robot::mouseClick(const std::vector<input::MouseButton>& buttons)
    {
        mousePress(buttons);
        mouseRelease(buttons);
    }
    void Robot::mouseWheel(int wheelAmt)
    {
        // One notch is 40 units, and turning the wheel towards the user is a negative deltaY in a ScrollEvent.
        if (auto* host = hostAt(mouse_))
            host->scrolled(mouse_ - host->screenOrigin(), 0, -40.0 * wheelAmt, modifiers_);
    }

    paint::Color Robot::getPixelColor(double x, double y) { return getScreenCapture(nullptr, std::floor(x), std::floor(y), 1, 1)->getPixelReader()->getColor(0, 0); }

    std::shared_ptr<image::WritableImage> Robot::getScreenCapture(std::shared_ptr<image::WritableImage> image, double x, double y, double width, double height, bool scaleToFit)
    {
        (void)scaleToFit;
        const int w = std::max(1, static_cast<int>(std::ceil(width))), h = std::max(1, static_cast<int>(std::ceil(height)));
        if (!image || static_cast<int>(image->getWidth()) != w || static_cast<int>(image->getHeight()) != h)
            image = std::make_shared<image::WritableImage>(w, h);
        const auto writer = image->getPixelWriter();
        for (int row = 0; row < h; ++row)
            for (int column = 0; column < w; ++column)
                writer->setArgb(column, row, 0xFF000000U);
        // The windows from the lowest to the uppermost, each with the picture of its scene.
        const auto& windows = stage::Window::getWindows();
        for (int i = 0; i < windows.size(); ++i)
        {
            const auto scene = windows.get(i)->getScene();
            if (!scene || windows.get(i)->host() == nullptr)
                continue;
            const Point2D origin = scene->sceneToScreen({0, 0});
            const geometry::Bounds area(origin.getX(), origin.getY(), scene->getWidth(), scene->getHeight());
            if (!area.intersects(x, y, w, h))
                continue;
            const auto picture = scene->snapshot();
            const auto reader = picture->getPixelReader();
            const int pictureWidth = static_cast<int>(picture->getWidth()), pictureHeight = static_cast<int>(picture->getHeight());
            for (int row = 0; row < h; ++row)
                for (int column = 0; column < w; ++column)
                {
                    const int sx = static_cast<int>(std::floor(x + column - origin.getX())), sy = static_cast<int>(std::floor(y + row - origin.getY()));
                    if (sx >= 0 && sy >= 0 && sx < pictureWidth && sy < pictureHeight)
                        writer->setArgb(column, row, reader->getArgb(sx, sy) | 0xFF000000U);
                }
        }
        return image;
    }
}
