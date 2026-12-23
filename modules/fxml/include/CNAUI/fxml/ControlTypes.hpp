// SPDX-License-Identifier: MIT
// Descriptions of the controls that are class templates. Include this where a controller with
// fields such as std::shared_ptr<TableView<Person>> is described: FXML does not name the type
// parameters, so the loader takes them from the field with the same fx:id.
#pragma once

#include "CNAUI/reflect/TypeRegistry.hpp"
#include "CNAUI/scene/control/ChoiceBox.hpp"
#include "CNAUI/scene/control/ComboBox.hpp"
#include "CNAUI/scene/control/ListView.hpp"
#include "CNAUI/scene/control/Spinner.hpp"
#include "CNAUI/scene/control/TableView.hpp"
#include "CNAUI/scene/control/TreeTableView.hpp"
#include "CNAUI/scene/control/TreeView.hpp"
#include "CNAUI/scene/control/cell/PropertyValueFactory.hpp"

/// `P(text)` describes textProperty(), `L(items, Items)` describes getItems().
#define CNAUI_DESCRIBE_P(name) .property(#name, [](auto& o) -> auto& { return o.name##Property(); })
#define CNAUI_DESCRIBE_L(name, Name) .list(#name, [](auto& o) -> auto& { return o.get##Name(); })

namespace cnaui::reflect
{
    namespace detail
    {
        /// What `<PropertyValueFactory property="..."/>` stands for until a column takes it.
        struct PropertyName
        {
            std::string name;
        };
    }

    template <typename T>
    struct Description<scene::control::ComboBoxBase<T>>
    {
        static void apply(TypeBuilder<scene::control::ComboBoxBase<T>>& b)
        {
            b.template base<scene::control::Control>() CNAUI_DESCRIBE_P(value) CNAUI_DESCRIBE_P(editable) CNAUI_DESCRIBE_P(promptText) CNAUI_DESCRIBE_P(onAction) CNAUI_DESCRIBE_P(onShowing)
                CNAUI_DESCRIBE_P(onShown) CNAUI_DESCRIBE_P(onHiding) CNAUI_DESCRIBE_P(onHidden);
        }
    };
    template <typename T>
    struct Description<scene::control::ComboBox<T>>
    {
        static void apply(TypeBuilder<scene::control::ComboBox<T>>& b)
        {
            b.name("javafx.scene.control.ComboBox").template base<scene::control::ComboBoxBase<T>>().defaultProperty("items") CNAUI_DESCRIBE_L(items, Items) CNAUI_DESCRIBE_P(placeholder)
                CNAUI_DESCRIBE_P(visibleRowCount);
        }
    };
    template <typename T>
    struct Description<scene::control::ChoiceBox<T>>
    {
        static void apply(TypeBuilder<scene::control::ChoiceBox<T>>& b)
        {
            b.name("javafx.scene.control.ChoiceBox").template base<scene::control::Control>().defaultProperty("items") CNAUI_DESCRIBE_L(items, Items) CNAUI_DESCRIBE_P(value) CNAUI_DESCRIBE_P(onAction)
                CNAUI_DESCRIBE_P(onShowing) CNAUI_DESCRIBE_P(onShown) CNAUI_DESCRIBE_P(onHiding) CNAUI_DESCRIBE_P(onHidden);
        }
    };
    template <typename T>
    struct Description<scene::control::ListView<T>>
    {
        static void apply(TypeBuilder<scene::control::ListView<T>>& b)
        {
            b.name("javafx.scene.control.ListView").template base<scene::control::Control>().defaultProperty("items") CNAUI_DESCRIBE_L(items, Items) CNAUI_DESCRIBE_P(orientation)
                CNAUI_DESCRIBE_P(placeholder) CNAUI_DESCRIBE_P(fixedCellSize) CNAUI_DESCRIBE_P(editable) CNAUI_DESCRIBE_P(onEditStart) CNAUI_DESCRIBE_P(onEditCommit)
                CNAUI_DESCRIBE_P(onEditCancel) CNAUI_DESCRIBE_P(onScrollTo);
        }
    };
    template <typename T>
    struct Description<scene::control::Spinner<T>>
    {
        static void apply(TypeBuilder<scene::control::Spinner<T>>& b)
        {
            b.name("javafx.scene.control.Spinner").template base<scene::control::Control>() CNAUI_DESCRIBE_P(editable) CNAUI_DESCRIBE_P(initialDelay) CNAUI_DESCRIBE_P(repeatDelay) CNAUI_DESCRIBE_P(promptText)
                CNAUI_DESCRIBE_P(valueFactory);
            if constexpr (std::is_same_v<T, int> || std::is_same_v<T, double>)
                b.constructor({"min", "max", "initialValue", "amountToStepBy"}, [](const Arguments& a) {
                    return a.values.empty() ? std::make_shared<scene::control::Spinner<T>>()
                                            : std::make_shared<scene::control::Spinner<T>>(a.get<T>("min"), a.get<T>("max", T(100)), a.get<T>("initialValue", a.get<T>("min")), a.get<T>("amountToStepBy", T(1)));
                });
        }
    };
    template <typename T>
    struct Description<scene::control::TreeItem<T>>
    {
        static void apply(TypeBuilder<scene::control::TreeItem<T>>& b)
        {
            b.name("javafx.scene.control.TreeItem") CNAUI_DESCRIBE_P(value) CNAUI_DESCRIBE_P(graphic) CNAUI_DESCRIBE_P(expanded) CNAUI_DESCRIBE_L(children, Children);
            b.template nested<scene::control::TreeItem<T>>("TreeItem");
        }
    };
    template <typename T>
    struct Description<scene::control::TreeView<T>>
    {
        static void apply(TypeBuilder<scene::control::TreeView<T>>& b)
        {
            b.name("javafx.scene.control.TreeView").template base<scene::control::Control>().defaultProperty("root") CNAUI_DESCRIBE_P(root) CNAUI_DESCRIBE_P(showRoot) CNAUI_DESCRIBE_P(fixedCellSize)
                CNAUI_DESCRIBE_P(editable) CNAUI_DESCRIBE_P(onEditStart) CNAUI_DESCRIBE_P(onEditCommit) CNAUI_DESCRIBE_P(onEditCancel) CNAUI_DESCRIBE_P(onScrollTo);
            b.template nested<scene::control::TreeItem<T>>("TreeItem");
        }
    };

    template <>
    struct Description<scene::control::TableColumnBase>
    {
        static void apply(TypeBuilder<scene::control::TableColumnBase>& b)
        {
            b CNAUI_DESCRIBE_P(text) CNAUI_DESCRIBE_P(graphic) CNAUI_DESCRIBE_P(id) CNAUI_DESCRIBE_P(style) CNAUI_DESCRIBE_P(contextMenu) CNAUI_DESCRIBE_P(visible) CNAUI_DESCRIBE_P(resizable)
                CNAUI_DESCRIBE_P(reorderable) CNAUI_DESCRIBE_P(sortable) CNAUI_DESCRIBE_P(editable) CNAUI_DESCRIBE_P(minWidth) CNAUI_DESCRIBE_P(prefWidth) CNAUI_DESCRIBE_P(maxWidth)
                    CNAUI_DESCRIBE_P(sortNode) CNAUI_DESCRIBE_P(userData) CNAUI_DESCRIBE_L(styleClass, StyleClass);
        }
    };
    template <typename S>
    struct Description<scene::control::TableColumn<S, void>>
    {
        static void apply(TypeBuilder<scene::control::TableColumn<S, void>>& b)
        {
            b.template base<scene::control::TableColumnBase>() CNAUI_DESCRIBE_L(columns, Columns);
            b.template nested<scene::control::TableColumn<S, std::string>>("TableColumn");
        }
    };
    template <typename S, typename T>
        requires(!std::is_void_v<T>)
    struct Description<scene::control::TableColumn<S, T>>
    {
        using Column = scene::control::TableColumn<S, T>;
        static void apply(TypeBuilder<Column>& b)
        {
            b.name("javafx.scene.control.TableColumn").template base<scene::control::TableColumn<S>>().defaultProperty("columns").template setter<detail::PropertyName>("cellValueFactory", [](Column& c, detail::PropertyName p) {
                c.setCellValueFactory(scene::control::cell::PropertyValueFactory<S, T>(std::move(p.name)));
            });
            b CNAUI_DESCRIBE_P(sortType) CNAUI_DESCRIBE_P(onEditStart) CNAUI_DESCRIBE_P(onEditCommit) CNAUI_DESCRIBE_P(onEditCancel);
        }
    };
    template <typename S>
    struct Description<scene::control::TableView<S>>
    {
        static void apply(TypeBuilder<scene::control::TableView<S>>& b)
        {
            b.name("javafx.scene.control.TableView").template base<scene::control::Control>().defaultProperty("items") CNAUI_DESCRIBE_L(items, Items) CNAUI_DESCRIBE_L(columns, Columns)
                CNAUI_DESCRIBE_P(placeholder) CNAUI_DESCRIBE_P(editable) CNAUI_DESCRIBE_P(fixedCellSize) CNAUI_DESCRIBE_P(tableMenuButtonVisible);
            using View = scene::control::TableView<S>;
            b CNAUI_DESCRIBE_P(columnResizePolicy) CNAUI_DESCRIBE_L(sortOrder, SortOrder) CNAUI_DESCRIBE_P(onSort) CNAUI_DESCRIBE_P(onScrollTo) CNAUI_DESCRIBE_P(onScrollToColumn);
            b.constant("UNCONSTRAINED_RESIZE_POLICY", View::UNCONSTRAINED_RESIZE_POLICY)
                .constant("CONSTRAINED_RESIZE_POLICY", View::CONSTRAINED_RESIZE_POLICY)
                .constant("CONSTRAINED_RESIZE_POLICY_ALL_COLUMNS", View::CONSTRAINED_RESIZE_POLICY_ALL_COLUMNS)
                .constant("CONSTRAINED_RESIZE_POLICY_LAST_COLUMN", View::CONSTRAINED_RESIZE_POLICY_LAST_COLUMN)
                .constant("CONSTRAINED_RESIZE_POLICY_NEXT_COLUMN", View::CONSTRAINED_RESIZE_POLICY_NEXT_COLUMN)
                .constant("CONSTRAINED_RESIZE_POLICY_SUBSEQUENT_COLUMNS", View::CONSTRAINED_RESIZE_POLICY_SUBSEQUENT_COLUMNS);
            b.template nested<scene::control::TableColumn<S, std::string>>("TableColumn");
            if constexpr (detail::IsShared<S>::value)
                b.template nested<typename S::element_type>(TypeRegistry::get<typename S::element_type>().getSimpleName());
        }
    };
    template <typename S>
    struct Description<scene::control::TreeTableColumn<S, void>>
    {
        static void apply(TypeBuilder<scene::control::TreeTableColumn<S, void>>& b)
        {
            b.template base<scene::control::TableColumnBase>() CNAUI_DESCRIBE_L(columns, Columns);
            b.template nested<scene::control::TreeTableColumn<S, std::string>>("TreeTableColumn");
        }
    };
    template <typename S, typename T>
        requires(!std::is_void_v<T>)
    struct Description<scene::control::TreeTableColumn<S, T>>
    {
        using Column = scene::control::TreeTableColumn<S, T>;
        static void apply(TypeBuilder<Column>& b)
        {
            b.name("javafx.scene.control.TreeTableColumn").template base<scene::control::TreeTableColumn<S>>().defaultProperty("columns").template setter<detail::PropertyName>("cellValueFactory", [](Column& c, detail::PropertyName p) {
                c.setCellValueFactory(scene::control::cell::TreeItemPropertyValueFactory<S, T>(std::move(p.name)));
            });
            b CNAUI_DESCRIBE_P(sortType) CNAUI_DESCRIBE_P(onEditStart) CNAUI_DESCRIBE_P(onEditCommit) CNAUI_DESCRIBE_P(onEditCancel);
        }
    };
    template <typename S>
    struct Description<scene::control::TreeTableView<S>>
    {
        static void apply(TypeBuilder<scene::control::TreeTableView<S>>& b)
        {
            b.name("javafx.scene.control.TreeTableView").template base<scene::control::Control>().defaultProperty("root") CNAUI_DESCRIBE_P(root) CNAUI_DESCRIBE_P(showRoot) CNAUI_DESCRIBE_L(columns, Columns)
                CNAUI_DESCRIBE_P(placeholder) CNAUI_DESCRIBE_P(editable) CNAUI_DESCRIBE_P(fixedCellSize) CNAUI_DESCRIBE_P(tableMenuButtonVisible) CNAUI_DESCRIBE_P(sortMode) CNAUI_DESCRIBE_P(treeColumn);
            using View = scene::control::TreeTableView<S>;
            b CNAUI_DESCRIBE_P(columnResizePolicy) CNAUI_DESCRIBE_L(sortOrder, SortOrder) CNAUI_DESCRIBE_P(onSort) CNAUI_DESCRIBE_P(onScrollTo) CNAUI_DESCRIBE_P(onScrollToColumn);
            b.constant("UNCONSTRAINED_RESIZE_POLICY", View::UNCONSTRAINED_RESIZE_POLICY)
                .constant("CONSTRAINED_RESIZE_POLICY", View::CONSTRAINED_RESIZE_POLICY)
                .constant("CONSTRAINED_RESIZE_POLICY_ALL_COLUMNS", View::CONSTRAINED_RESIZE_POLICY_ALL_COLUMNS)
                .constant("CONSTRAINED_RESIZE_POLICY_LAST_COLUMN", View::CONSTRAINED_RESIZE_POLICY_LAST_COLUMN)
                .constant("CONSTRAINED_RESIZE_POLICY_NEXT_COLUMN", View::CONSTRAINED_RESIZE_POLICY_NEXT_COLUMN)
                .constant("CONSTRAINED_RESIZE_POLICY_SUBSEQUENT_COLUMNS", View::CONSTRAINED_RESIZE_POLICY_SUBSEQUENT_COLUMNS);
            b.template nested<scene::control::TreeTableColumn<S, std::string>>("TreeTableColumn").template nested<scene::control::TreeItem<S>>("TreeItem");
        }
    };
}
