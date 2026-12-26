// SPDX-License-Identifier: MIT
#include "CNAUI/cna/CnaView.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

#include "CNAUI/detail/UiHost.hpp"
#include "CNAUI/detail/render/Painter.hpp"
#include "CNAUI/scene/Scene.hpp"
#include "CNAUI/stage/Window.hpp"
#include "CnaPicture.hpp"

namespace cnaui::cna
{
    CnaView::CnaView() : picture_(std::make_shared<CnaPicture>()) {}
    CnaView::~CnaView()
    {
        // A draw list may keep the picture a little longer than the view, whose functions refer to objects that go with it.
        picture_->onRender = {};
        picture_->onRelease = {};
    }

    void CnaView::setOnRender(Renderer renderer)
    {
        picture_->onRender = std::move(renderer);
        requestRender();
    }
    void CnaView::setOnRelease(std::function<void()> release) { picture_->onRelease = std::move(release); }

    void CnaView::requestRender()
    {
        ++picture_->revision;
        if (const auto* scene = getScene())
            if (const auto* window = scene->getWindow())
                if (auto* host = window->host())
                    host->requestRedraw();
    }

    void CnaView::setSamples(int samples)
    {
        picture_->samples = std::max(0, samples);
        requestRender();
    }
    int CnaView::getSamples() const { return picture_->samples; }

    void CnaView::paintUnder(detail::Painter& painter) const
    {
        Region::paintUnder(painter);
        const auto insets = getInsets();
        const geometry::Bounds area(insets.getLeft(), insets.getTop(), std::max(0.0, getWidth() - insets.getLeft() - insets.getRight()),
                                    std::max(0.0, getHeight() - insets.getTop() - insets.getBottom()));
        const double scale = painter.deviceScale();
        picture_->width = static_cast<int>(std::lround(area.getWidth() * scale));
        picture_->height = static_cast<int>(std::lround(area.getHeight() * scale));
        if (picture_->width > 0 && picture_->height > 0)
            painter.drawPicture(picture_, area);
    }
}
