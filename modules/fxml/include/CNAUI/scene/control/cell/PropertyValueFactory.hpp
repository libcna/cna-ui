// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/reflect/TypeRegistry.hpp"
#include "CNAUI/scene/control/TableView.hpp"
#include "CNAUI/scene/control/TreeTableView.hpp"

namespace cnaui::detail
{
    /// The value of a described member of a row.
    template <typename T, typename S>
    [[nodiscard]] CellValue<T> memberValue(const S& row, const std::string& name)
    {
        const reflect::Type* type = nullptr;
        void* self = nullptr;
        if constexpr (reflect::detail::IsShared<S>::value)
        {
            type = &reflect::TypeRegistry::get<std::remove_const_t<typename S::element_type>>();
            self = const_cast<std::remove_const_t<typename S::element_type>*>(row.get());
        }
        else
        {
            type = &reflect::TypeRegistry::get<S>();
            self = const_cast<S*>(&row);
        }
        if (self == nullptr)
            return {};
        const auto found = type->member(name, self);
        if (!found)
            throw std::invalid_argument("PropertyValueFactory: the TypeRegistry has no \"" + name + "\" for the class of the rows");
        if (void* property = found.member->propertyOf(found.self, typeid(T)))
            return CellValue<T>(static_cast<const beans::value::ObservableValue<T>&>(*static_cast<beans::property::Property<T>*>(property)));
        // A column of texts shows another value by its text, as a column of JavaFX does through erasure.
        if constexpr (std::is_same_v<T, std::string>)
            return CellValue<T>(found.member->text(found.self));
        else
            return CellValue<T>(reflect::convert<T>(found.member->get(found.self)));
    }
}

namespace cnaui::scene::control::cell
{
    /// A cell value factory that finds the value by its name in the reflect::TypeRegistry:
    /// `column->setCellValueFactory(PropertyValueFactory<Person, std::string>("name"))`. A cell
    /// follows the property if that has the type of the column; otherwise it shows a copy, in a
    /// column of texts the text of the value as toString() gives it, as in JavaFX.
    template <typename S, typename T>
    class PropertyValueFactory
    {
    public:
        explicit PropertyValueFactory(std::string property) : property_(std::move(property)) {}
        [[nodiscard]] const std::string& getProperty() const { return property_; }
        [[nodiscard]] cnaui::detail::CellValue<T> operator()(const typename TableColumn<S, T>::CellDataFeatures& features) const { return cnaui::detail::memberValue<T>(features.getValue(), property_); }

    private:
        std::string property_;
    };

    /// The same for a TreeTableColumn.
    template <typename S, typename T>
    class TreeItemPropertyValueFactory
    {
    public:
        explicit TreeItemPropertyValueFactory(std::string property) : property_(std::move(property)) {}
        [[nodiscard]] const std::string& getProperty() const { return property_; }
        [[nodiscard]] cnaui::detail::CellValue<T> operator()(const typename TreeTableColumn<S, T>::CellDataFeatures& features) const
        {
            return cnaui::detail::memberValue<T>(features.getValue()->getValue(), property_);
        }

    private:
        std::string property_;
    };
}
