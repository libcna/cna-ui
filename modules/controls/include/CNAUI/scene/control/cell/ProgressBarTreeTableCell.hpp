// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/CellEditors.hpp"
#include "CNAUI/scene/control/TreeTableView.hpp"

namespace cnaui::scene::control::cell
{
    /// Shows numbers from 0 to 1 as progress bars.
    template <typename S>
    class ProgressBarTreeTableCell : public TreeTableCell<S, double>
    {
    public:
        [[nodiscard]] std::string_view getTypeSelector() const override { return "ProgressBarTreeTableCell"; }
        ProgressBarTreeTableCell()
        {
            this->getStyleClass().add("progress-bar-tree-table-cell");
            bar_->setMaxWidth(1e9);
        }
        [[nodiscard]] static typename TreeTableColumn<S, double>::CellFactory forTreeTableColumn()
        {
            return [](TreeTableColumn<S, double>&) { return std::make_shared<ProgressBarTreeTableCell<S>>(); };
        }

    protected:
        void updateItem(const double& item, bool empty) override
        {
            TreeTableCell<S, double>::updateItem(item, empty);
            bar_->setProgress(item);
            bar_->prefWidthProperty().bind(this->getTableColumn() ? this->getTableColumn()->widthProperty() : bar_->maxWidthProperty());
            this->setGraphic(empty ? nullptr : NodePtr(bar_));
        }

    private:
        std::shared_ptr<ProgressBar> bar_ = std::make_shared<ProgressBar>();
    };
}
