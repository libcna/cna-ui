// SPDX-License-Identifier: MIT
#include "CNAUI/scene/image/ImageView.hpp"

namespace cnaui::scene::image
{
    namespace
    {
        std::optional<std::pair<ImagePtr, css::StyleOrigin>> readImage(const css::StyleLookup& styles, const ImagePtr&)
        {
            static const css::NameId name = css::nameId("-fx-image");
            const auto found = styles.find(name, false);
            if (!found || (found->value.kind != css::CssValue::Kind::Url && found->value.kind != css::CssValue::Kind::String))
                return std::nullopt;
            return std::pair(std::make_shared<Image>(found->value.text), found->origin);
        }
    }

    ImageView::ImageView()
        : image_(this, this, "image", "-fx-image", nullptr, css::StyleableProperty<ImagePtr>::Reader(readImage), [this] { geometryChanged(); }), x_(this, "x", 0.0, [this] { geometryChanged(); }),
          y_(this, "y", 0.0, [this] { geometryChanged(); }), fitWidth_(this, "fitWidth", 0.0, [this] { geometryChanged(); }), fitHeight_(this, "fitHeight", 0.0, [this] { geometryChanged(); }),
          preserveRatio_(this, "preserveRatio", false, [this] { geometryChanged(); }), smooth_(this, "smooth", true, [this] { requestRepaint(); }),
          viewport_(this, "viewport", geometry::Rectangle2D(), [this] { geometryChanged(); })
    {
        setAccessibleRole(AccessibleRole::IMAGE_VIEW);
        setNodeOrientation(geometry::NodeOrientation::LEFT_TO_RIGHT); // as in JavaFX: a picture is not mirrored
    }

    Node::Bounds ImageView::source() const
    {
        const auto& image = getImage();
        if (!image)
            return {0, 0, 0, 0};
        // A viewport without a width or a height is none, as in JavaFX.
        const auto port = getViewport();
        return port.getWidth() <= 0 || port.getHeight() <= 0 ? Bounds(0, 0, image->getWidth(), image->getHeight()) : Bounds(port.getMinX(), port.getMinY(), port.getWidth(), port.getHeight());
    }

    Node::Bounds ImageView::computeLayoutBounds() const
    {
        const Bounds from = source();
        double w = from.getWidth(), h = from.getHeight();
        const double fw = getFitWidth(), fh = getFitHeight();
        // Without a picture the fit sizes count, preserveRatio or not, as in JavaFX 21 (tools/javafx-probes/EmptyImageViewLab).
        if (isPreserveRatio() && (fw > 0 || fh > 0) && w > 0 && h > 0)
        {
            const double scale = fw <= 0 ? fh / h : fh <= 0 ? fw / w : std::min(fw / w, fh / h);
            w *= scale;
            h *= scale;
        }
        else
        {
            w = fw > 0 ? fw : w;
            h = fh > 0 ? fh : h;
        }
        return {getX(), getY(), w, h};
    }

    void ImageView::paint(detail::Painter& painter) const
    {
        const auto& image = getImage();
        if (image && !image->isError())
            painter.drawImage(image->texture(), source(), getLayoutBounds(), isSmooth());
    }
}
