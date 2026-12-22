// SPDX-License-Identifier: MIT
#pragma once

#include <memory>

#include "CNAUI/scene/SnapshotParameters.hpp"
#include "CNAUI/scene/image/WritableImage.hpp"

namespace cnaui::scene
{
    /// What a callback of Node::snapshot() or Scene::snapshot() gets.
    template <typename T>
    class SnapshotResult
    {
    public:
        SnapshotResult(std::shared_ptr<image::WritableImage> image, T& source, const SnapshotParameters& parameters) : image_(std::move(image)), source_(&source), parameters_(parameters) {}
        [[nodiscard]] const std::shared_ptr<image::WritableImage>& getImage() const { return image_; }
        /// The node or scene.
        [[nodiscard]] T* getSource() const { return source_; }
        [[nodiscard]] const SnapshotParameters& getSnapshotParameters() const { return parameters_; }

    private:
        std::shared_ptr<image::WritableImage> image_;
        T* source_;
        SnapshotParameters parameters_;
    };
}
