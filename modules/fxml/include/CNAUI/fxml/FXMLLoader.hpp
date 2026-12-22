// SPDX-License-Identifier: MIT
#pragma once

#include <iosfwd>
#include <memory>
#include <string>

#include "CNAUI/collections/ObservableMap.hpp"
#include "CNAUI/fxml/LoadException.hpp"
#include "CNAUI/reflect/TypeRegistry.hpp"
#include "CNAUI/util/Callback.hpp"
#include "CNAUI/util/ResourceBundle.hpp"

namespace cnaui::fxml
{
    /// Builds objects from an FXML document. Classes of the application, such as controllers, must
    /// be described in the reflect::TypeRegistry. Locations are paths of files.
    class FXMLLoader
    {
    public:
        /// Makes the controller for the name in `fx:controller`.
        using ControllerFactory = util::Callback<const std::string&, reflect::Object>;
        using Resources = std::shared_ptr<util::ResourceBundle>;

        explicit FXMLLoader(std::string location = {}, Resources resources = nullptr);

        [[nodiscard]] const std::string& getLocation() const { return location_; }
        /// Relative paths in the document begin in the directory of this file.
        void setLocation(std::string location) { location_ = std::move(location); }
        [[nodiscard]] const Resources& getResources() const { return resources_; }
        /// Where `%key` is looked up.
        void setResources(Resources resources) { resources_ = std::move(resources); }
        /// The objects with an fx:id, and what the application adds before loading.
        [[nodiscard]] collections::ObservableMap<std::string, reflect::Value>& getNamespace() { return namespace_; }

        /// Loads the file at the location. Throws LoadException.
        template <typename T = void>
        std::shared_ptr<T> load()
        {
            loadFile();
            return result<T>();
        }
        template <typename T = void>
        std::shared_ptr<T> load(std::istream& input)
        {
            loadStream(input);
            return result<T>();
        }
        template <typename T = void>
        static std::shared_ptr<T> load(const std::string& location, Resources resources = nullptr)
        {
            return FXMLLoader(location, std::move(resources)).load<T>();
        }

        template <typename T>
        [[nodiscard]] std::shared_ptr<T> getRoot() const
        {
            return root_.as<T>();
        }
        /// The object that a document with `<fx:root>` fills.
        template <typename T>
        void setRoot(std::shared_ptr<T> root)
        {
            describeTypes();
            root_ = reflect::makeObject(std::move(root));
        }
        template <typename T>
        [[nodiscard]] std::shared_ptr<T> getController() const
        {
            return controller_.as<T>();
        }
        /// For a document without `fx:controller`.
        template <typename T>
        void setController(std::shared_ptr<T> controller)
        {
            controller_ = reflect::makeObject(std::move(controller));
        }
        [[nodiscard]] const ControllerFactory& getControllerFactory() const { return controllerFactory_; }
        void setControllerFactory(ControllerFactory factory) { controllerFactory_ = std::move(factory); }

    private:
        friend class DocumentLoader;
        static void describeTypes();
        void loadFile();
        void loadStream(std::istream& input);
        void loadText(const std::string& text);
        template <typename T>
        [[nodiscard]] std::shared_ptr<T> result() const
        {
            if constexpr (std::is_void_v<T>)
                return root_.shared();
            else if (auto root = root_.as<T>())
                return root;
            throw LoadException(location_ + ": the root has another type");
        }
        std::string location_;
        Resources resources_;
        collections::ObservableMap<std::string, reflect::Value> namespace_;
        reflect::Object root_, controller_;
        ControllerFactory controllerFactory_;
        int depth_ = 0; ///< of fx:include
    };
}
