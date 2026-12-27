// SPDX-License-Identifier: MIT
#include "CNAUI/fxml/FXMLLoader.hpp"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <optional>
#include <sstream>

#include "CNAUI/fxml/Initializable.hpp"
#include "CNAUI/scene/Node.hpp"
#include "CNAUI/scene/control/MenuItem.hpp"
#include "CNAUI/scene/control/Tab.hpp"
#include "CNAUI/scene/control/TableColumnBase.hpp"
#include "Expression.hpp"
#include "Types.hpp"
#include "Xml.hpp"

namespace cnaui::fxml
{
    using reflect::AnyHandler;
    using reflect::Arguments;
    using reflect::Object;
    using reflect::Type;
    using reflect::TypeRegistry;
    using reflect::Value;

    namespace
    {
        bool isClassName(const std::string& name)
        {
            const auto dot = name.rfind('.');
            const char first = name[dot == std::string::npos ? 0 : dot + 1];
            return first >= 'A' && first <= 'Z';
        }

        /// Keeps a property equal to an expression. The properties in the expression own it.
        class Binding : public std::enable_shared_from_this<Binding>
        {
        public:
            /// Objects are not held: the expression may belong to one that contains the other.
            struct Variable
            {
                Value value;
                std::weak_ptr<void> object;
                const Type* type = nullptr;
            };
            Binding(Expression expression, const Object& target, const reflect::Member* member, void* self)
                : expression_(std::move(expression)), target_(target.shared()), member_(member), self_(self)
            {
            }
            std::map<std::string, Variable> variables;
            /// Gives the binding to the object whose property it sets, so that it lives as long as that object, as a bound
            /// property owns its binding in JavaFX; the sources then hear it without keeping it. False for an object that
            /// cannot hold it: then the sources keep it until their next change after the object has gone.
            bool giveToTarget(const Object& target)
            {
                const std::string key = "cnaui.fxml.binding." + std::to_string(reinterpret_cast<std::uintptr_t>(this));
                const std::shared_ptr<Binding> self = shared_from_this();
                if (const auto node = target.as<scene::Node>())
                    node->getProperties()[key] = self;
                else if (const auto item = target.as<scene::control::MenuItem>())
                    item->getProperties()[key] = self;
                else if (const auto tab = target.as<scene::control::Tab>())
                    tab->getProperties()[key] = self;
                else if (const auto column = target.as<scene::control::TableColumnBase>())
                    column->getProperties()[key] = self;
                else
                    return false;
                owned_ = true;
                return true;
            }
            void update()
            {
                if (updating_)
                    return;
                const auto keep = shared_from_this();
                const auto target = target_.lock();
                watches_.clear();
                if (!target)
                    return;
                updating_ = true;
                try
                {
                    std::vector<Expression::Source> sources;
                    const auto value = expression_.evaluate(
                        [this](const std::string& name) -> Value {
                            const auto it = variables.find(name);
                            if (it == variables.end())
                                throw std::invalid_argument("There is no \"" + name + "\"");
                            const auto& variable = it->second;
                            if (variable.type == nullptr)
                                return variable.value;
                            auto object = variable.object.lock();
                            return object ? Value(Object(std::move(object), *variable.type)) : Value();
                        },
                        &sources);
                    const std::weak_ptr<Binding> weak = keep;
                    for (const auto& source : sources)
                        watches_.emplace_back(owned_ ? source.member->observe(source.self, [weak] {
                            if (const auto binding = weak.lock())
                                binding->update();
                        })
                                                     : source.member->observe(source.self, [keep] { keep->update(); }));
                    member_->set(self_, value);
                }
                catch (...)
                {
                    updating_ = false;
                    throw;
                }
                updating_ = false;
            }

        private:
            Expression expression_;
            std::weak_ptr<void> target_;
            const reflect::Member* member_;
            void* self_;
            std::vector<util::ScopedSubscription> watches_;
            bool updating_ = false;
            bool owned_ = false; ///< held by the object it sets
        };
    }

    /// Builds the objects of one document.
    class DocumentLoader
    {
    public:
        DocumentLoader(FXMLLoader& loader, XmlDocument document) : loader_(loader), document_(std::move(document)) {}

        void run()
        {
            for (const auto& instruction : document_.instructions)
                if (instruction.target == "import")
                    imports_.push_back(instruction.data.substr(0, instruction.data.find_last_not_of(" \t\n\r;") + 1));
                else if (instruction.target == "language")
                {
                    // No script runs, as in JavaFX 21 by default, which refuses a document in JavaScript and lets another
                    // language pass until a script is met (tools/javafx-probes/FxmlScriptLab).
                    const auto from = instruction.data.find_first_not_of(" \t\n\r"), to = instruction.data.find_last_not_of(" \t\n\r;");
                    language_ = from == std::string::npos ? std::string() : instruction.data.substr(from, to - from + 1);
                    std::string lower = language_;
                    std::ranges::transform(lower, lower.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
                    if (lower == "javascript")
                        throw LoadException((loader_.location_.empty() ? "FXML" : loader_.location_) + ": JavaScript script engine is disabled.");
                }
            auto& root = document_.root;
            if (const auto* name = root.attribute("fx:controller"))
                at(root, [&] { makeController(*name); });
            if (loader_.controller_)
                loader_.namespace_.put("controller", loader_.controller_);
            // As in JavaFX, a document can name where it comes from and its texts.
            if (!loader_.location_.empty())
                loader_.namespace_.put("location", Value(loader_.location_));
            if (loader_.resources_)
                loader_.namespace_.put("resources", Value(loader_.resources_));
            const Value value = element(root, nullptr);
            const auto* object = std::any_cast<Object>(&value);
            if (object == nullptr)
                at(root, [] { throw std::invalid_argument("The root is not an object"); });
            loader_.root_ = *object;
            for (const auto& [node, action] : later_)
                at(*node, action);
            if (loader_.controller_)
            {
                own();
                at(root, [&] { initialize(); });
            }
        }

    private:
        struct Parents
        {
            const Type* type;
            const Parents* next;
        };

        /// Adds the place to errors.
        template <typename F>
        auto at(const XmlElement& element, const F& action) -> decltype(action())
        {
            try
            {
                return action();
            }
            catch (const LoadException&)
            {
                throw;
            }
            catch (const std::exception& error)
            {
                throw LoadException((loader_.location_.empty() ? "FXML" : loader_.location_) + ":" + std::to_string(element.line) + ": <" + element.name + ">: " + error.what());
            }
        }

        // ---- the controller ---------------------------------------------------------------

        void makeController(const std::string& name)
        {
            if (loader_.controller_)
                throw std::invalid_argument("There is a controller already");
            if (loader_.controllerFactory_)
                loader_.controller_ = loader_.controllerFactory_(name);
            else if (const auto* type = resolve(name, nullptr))
                loader_.controller_ = type->create();
            else
                throw std::invalid_argument("The TypeRegistry has no controller " + name);
            if (!loader_.controller_)
                throw std::invalid_argument("The controller " + name + " cannot be made");
        }
        /// The handlers do not own the controller, or it could never be destroyed. The root does.
        void own()
        {
            const auto node = loader_.root_.as<scene::Node>();
            if (!node)
                return;
            node->getProperties()["cnaui.fxml.controller" + std::to_string(reinterpret_cast<std::uintptr_t>(loader_.controller_.get()))] = loader_.controller_.shared();
            // In JavaFX a controller may hold the root; here the two would keep each other alive for ever. That is
            // easily overlooked in a port, so it is said aloud, as the errors of a style sheet are.
            for (const auto& [name, held] : owning_)
                if (held == loader_.root_.get())
                    std::fprintf(stderr,
                                 "CNAUI FXML: %s: the field \"%s\" of the controller holds the root of the document, which owns the controller, so neither is "
                                 "ever freed. Make the field a std::weak_ptr.\n",
                                 loader_.location_.empty() ? "document" : loader_.location_.c_str(), name.c_str());
        }
        void initialize()
        {
            const auto& controller = loader_.controller_;
            // As in JavaFX, fields named location and resources get the location and the texts of the document first.
            if (const auto field = controller.type().field("location", controller.get()); field && field.member->assign)
                field.member->assign(field.self, loader_.location_);
            if (const auto field = controller.type().field("resources", controller.get()); field && field.member->set && loader_.resources_)
                field.member->set(field.self, reflect::makeObject(loader_.resources_));
            if (const auto initializable = controller.as<Initializable>())
                initializable->initialize(loader_.location_, loader_.resources_);
            else if (const auto method = controller.type().method("initialize", controller.get()))
                (*method.member)(method.self, nullptr);
        }
        void inject(const std::string& name, const Object& object)
        {
            const auto& controller = loader_.controller_;
            if (!controller)
                return;
            if (const auto field = controller.type().field(name, controller.get()))
            {
                if (!field.member->set)
                    throw std::invalid_argument("The field \"" + name + "\" of the controller holds text, not the object with that fx:id");
                const auto before = object.shared().use_count();
                field.member->set(field.self, object);
                if (object.shared().use_count() > before) // a field that owns what it gets
                    owning_.emplace_back(name, object.get());
            }
        }
        AnyHandler handler(const std::string& name)
        {
            const auto& controller = loader_.controller_;
            if (!controller)
                throw std::invalid_argument("No controller specified."); // as JavaFX 21 says (FxmlScriptLab)
            const auto method = controller.type().method(name, controller.get());
            if (!method)
                throw std::invalid_argument("The controller has no method " + name);
            // A root that is not a node cannot own the controller, so there the handlers do.
            const bool owned = rootIsNode();
            return [weak = std::weak_ptr<void>(controller.shared()), strong = owned ? nullptr : controller.shared(), function = *method.member, self = method.self](event::Event& event) {
                if (const auto alive = weak.lock())
                    function(self, &event);
            };
        }

        // ---- names ------------------------------------------------------------------------

        /// Null if the class is unknown.
        const Type* resolve(const std::string& name, const Parents* parents) const
        {
            for (const auto* p = parents; p != nullptr; p = p->next)
                if (const auto* type = p->type != nullptr ? p->type->nested(name) : nullptr)
                    return type;
            // Either the whole name, or a class inside of an imported one, such as Light.Distant.
            if (name.find('.') != std::string::npos)
                if (const auto* type = TypeRegistry::find(name))
                    return type;
            const auto outer = name.substr(0, name.find('.'));
            for (const auto& import : imports_)
            {
                const auto dot = import.rfind('.');
                const auto last = import.substr(dot + 1);
                if (last == outer || last == "*")
                    if (const auto* type = TypeRegistry::find(import.substr(0, dot + 1) + name))
                        return type;
            }
            if (const auto* type = TypeRegistry::find("java.lang." + name))
                return type;
            return TypeRegistry::find(name); // a class without a package, as a controller of a small program often is
        }
        const Type& typeOf(const XmlElement& element, const std::string& name, const Parents* parents) const
        {
            // The field of the controller knows the type parameters.
            if (const auto* id = element.attribute("fx:id"); id != nullptr && loader_.controller_)
                if (const auto field = loader_.controller_.type().field(*id))
                    if (const auto& type = field.member->type(); type.getSimpleName() == name.substr(name.rfind('.') + 1))
                        return type;
            if (const auto* type = resolve(name, parents))
                return *type;
            throw std::invalid_argument("The class " + name + " is not imported, or the TypeRegistry does not have it");
        }

        // ---- values -----------------------------------------------------------------------

        Value variable(const std::string& name) const
        {
            if (const auto* value = loader_.namespace_.get(name))
                return *value;
            throw std::invalid_argument("There is no \"" + name + "\"");
        }
        /// The path of a file that is given relative to the document.
        std::string locate(const std::string& path) const
        {
            if (path.find("://") != std::string::npos || std::filesystem::path(path).is_absolute())
                return path;
            return (std::filesystem::path(loader_.location_).parent_path() / path).string();
        }
        Value textValue(const std::string& text) const
        {
            if (text.starts_with('\\'))
                return text.substr(1);
            if (text.starts_with('@'))
                return locate(text.substr(1));
            if (text.starts_with('%'))
            {
                if (!loader_.resources_)
                    throw std::invalid_argument("There are no resources for " + text);
                return loader_.resources_->getString(std::string_view(text).substr(1));
            }
            if (text == "$null")
                return {};
            if (text.starts_with('$'))
                return Expression(std::string_view(text).substr(1)).evaluate([this](const std::string& name) { return variable(name); });
            return text;
        }
        static bool isBinding(const std::string& text) { return text.starts_with("${") && text.ends_with('}'); }

        void setText(const XmlElement& element, const Object& object, const std::string& name, const std::string& text)
        {
            const auto found = object.type().member(name, object.get());
            if (!found)
                throw std::invalid_argument(object.type().getName() + " has no property \"" + name + "\"");
            if (found.member->isHandler())
            {
                if (text.starts_with('#'))
                    found.member->set(found.self, handler(text.substr(1)));
                else if (text.starts_with('$'))
                    found.member->set(found.self, textValue(text));
                else // the words of JavaFX 21 (FxmlScriptLab), which runs no scripts either
                    throw std::invalid_argument("Error resolving " + name + "='" + text + "', either the event handler is not in the Namespace or there is an error in the script.");
            }
            else if (found.member->isList())
            {
                for (std::size_t start = 0; start <= text.size();)
                {
                    const auto end = std::min(text.find(',', start), text.size());
                    auto part = text.substr(start, end - start);
                    part.erase(0, part.find_first_not_of(' '));
                    part.erase(part.find_last_not_of(' ') + 1);
                    if (!part.empty())
                        found.member->add(found.self, textValue(part));
                    start = end + 1;
                }
            }
            else if (isBinding(text))
            {
                // Later, because it may use objects that come below.
                auto binding = std::make_shared<Binding>(Expression(std::string_view(text).substr(2, text.size() - 3)), object, found.member, found.self);
                later_.emplace_back(&element, [this, binding, object] {
                    for (const auto& [key, value] : loader_.namespace_)
                        if (const auto* o = std::any_cast<Object>(&value))
                            binding->variables[key] = {{}, o->shared(), &o->type()};
                        else
                            binding->variables[key] = {value, {}, nullptr};
                    (void)binding->giveToTarget(object);
                    binding->update();
                });
            }
            else
                found.member->set(found.self, textValue(text));
        }

        /// The value of an element that stands for an object. Null for one that has none.
        Value element(const XmlElement& e, const Parents* parents)
        {
            return at(e, [&]() -> Value {
                if (e.name == "fx:define")
                {
                    for (const auto& child : e.children)
                        (void)element(child, parents);
                    return {};
                }
                if (e.name == "fx:include")
                    return remember(e, include(e));
                if (e.name == "fx:reference")
                    return remember(e, variable(need(e, "source")));
                if (e.name == "fx:root")
                {
                    if (&e != &document_.root)
                        throw std::invalid_argument("Only the root can be fx:root");
                    if (!loader_.root_)
                        throw std::invalid_argument("Call setRoot() before loading");
                    const auto object = loader_.root_;
                    fill(e, object, parents);
                    return object;
                }
                if (e.name == "fx:script") // JavaFX 21 (FxmlScriptLab)
                    throw std::invalid_argument(language_.empty() ? "Page language not specified." : "Scripts are not supported (" + language_ + ")");
                if (e.name.starts_with("fx:"))
                    throw std::invalid_argument("This element is not supported");
                const auto& type = typeOf(e, e.name, parents);
                if (const auto* name = e.attribute("fx:factory"))
                {
                    if (type.getName() != "javafx.collections.FXCollections" || !name->starts_with("observable"))
                        throw std::invalid_argument("The factory " + *name + " is not supported");
                    std::vector<Value> values;
                    for (const auto& child : e.children)
                        values.push_back(element(child, parents));
                    return remember(e, values);
                }
                if (const auto* name = e.attribute("fx:constant"))
                {
                    const auto* value = type.constant(*name);
                    return value != nullptr ? remember(e, *value) : throw std::invalid_argument("There is no constant " + *name);
                }
                if (const auto* text = e.attribute("fx:value"); text != nullptr || (type.textReader() && e.attributes.empty() && e.children.empty()))
                {
                    if (!type.textReader())
                        throw std::invalid_argument("The class has no values that are text");
                    return remember(e, type.textReader()(text != nullptr ? *text : e.text));
                }
                if (type.constructor() != nullptr)
                    return construct(e, type, parents);
                const auto object = type.create();
                if (!object)
                    throw std::invalid_argument("The class cannot be instantiated");
                remember(e, object);
                fill(e, object, parents);
                return object;
            });
        }

        static const std::string& need(const XmlElement& e, std::string_view name)
        {
            const auto* value = e.attribute(name);
            return value != nullptr ? *value : throw std::invalid_argument("The attribute " + std::string(name) + " is missing");
        }

        Value remember(const XmlElement& e, const Value& value)
        {
            if (const auto* id = e.attribute("fx:id"))
            {
                loader_.namespace_.put(*id, value);
                if (const auto* object = std::any_cast<Object>(&value); object != nullptr && *object)
                {
                    inject(*id, *object);
                    if (const auto member = object->type().member("id", object->get()); member && e.name != "fx:reference" && e.attribute("id") == nullptr)
                        member.member->set(member.self, *id);
                }
            }
            return value;
        }

        Value include(const XmlElement& e)
        {
            if (loader_.depth_ >= 50)
                throw std::invalid_argument("The documents include each other");
            FXMLLoader inner(locate(need(e, "source")), loader_.resources_);
            if (const auto* resources = e.attribute("resources"))
                inner.setResources(util::ResourceBundle::getBundle(locate(*resources)));
            inner.setControllerFactory(loader_.controllerFactory_);
            inner.depth_ = loader_.depth_ + 1;
            inner.load();
            const auto object = inner.root_;
            if (const auto* id = e.attribute("fx:id"); id != nullptr && inner.controller_)
            {
                loader_.namespace_.put(*id + "Controller", inner.controller_);
                inject(*id + "Controller", inner.controller_);
            }
            for (const auto& attribute : e.attributes)
                if (attribute.name != "source" && attribute.name != "resources" && attribute.name != "charset" && !attribute.name.starts_with("fx:"))
                    setAttribute(e, object, attribute.name, attribute.value, nullptr);
            return object;
        }

        /// Makes a value from named arguments.
        Value construct(const XmlElement& e, const Type& type, const Parents* parents)
        {
            const auto& constructor = *type.constructor();
            const auto known = [](const std::vector<std::string>& names, const std::string& name) { return std::ranges::find(names, name) != names.end(); };
            const Parents here{&type, parents};
            Arguments arguments;
            std::vector<const XmlElement::Attribute*> attributes;
            std::vector<const XmlElement*> children;
            const auto put = [&](const std::string& name, Value value) {
                if (known(constructor.lists, name))
                {
                    auto& list = arguments.values[name];
                    if (!list.has_value())
                        list = std::vector<Value>();
                    std::any_cast<std::vector<Value>&>(list).push_back(std::move(value));
                }
                else
                    arguments.values[name] = std::move(value);
            };
            for (const auto& attribute : e.attributes)
                if (attribute.name.starts_with("fx:") || attribute.name.starts_with("xmlns"))
                    continue;
                else if (known(constructor.arguments, attribute.name) || known(constructor.lists, attribute.name))
                    put(attribute.name, textValue(attribute.value));
                else
                    attributes.push_back(&attribute);
            for (const auto& child : e.children)
                if (child.name.starts_with("fx:define"))
                    (void)element(child, &here);
                else if (isClassName(child.name) && !type.defaultProperty().empty() && known(constructor.lists, type.defaultProperty()))
                    put(type.defaultProperty(), element(child, &here));
                else if (known(constructor.arguments, child.name) || known(constructor.lists, child.name))
                {
                    for (const auto& value : child.children)
                        put(child.name, element(value, &here));
                    if (child.children.empty())
                        put(child.name, textValue(child.text));
                }
                else
                    children.push_back(&child);
            const Value value = constructor.make(arguments);
            const auto* object = std::any_cast<Object>(&value);
            if (object == nullptr && !(attributes.empty() && children.empty()))
                throw std::invalid_argument("The class has no \"" + (attributes.empty() ? children.front()->name : attributes.front()->name) + "\"");
            remember(e, value);
            if (object != nullptr)
            {
                const Parents made{&object->type(), parents}; // may be more exact than the type
                for (const auto* attribute : attributes)
                    setAttribute(e, *object, attribute->name, attribute->value, parents);
                for (const auto* child : children)
                    content(e, *child, *object, &made);
            }
            return value;
        }

        void setAttribute(const XmlElement& e, const Object& object, const std::string& name, const std::string& text, const Parents* parents)
        {
            const auto dot = name.rfind('.');
            dot == std::string::npos ? setText(e, object, name, text) : attach(object, name, dot, textValue(text), parents);
        }
        void attach(const Object& object, const std::string& name, std::size_t dot, const Value& value, const Parents* parents) const
        {
            const auto* type = resolve(name.substr(0, dot), parents);
            const auto* writer = type != nullptr ? type->attached(name.substr(dot + 1)) : nullptr;
            if (writer == nullptr)
                throw std::invalid_argument("There is no " + name);
            (*writer)(object, value);
        }

        void fill(const XmlElement& e, const Object& object, const Parents* parents)
        {
            const Parents here{&object.type(), parents};
            for (const auto& attribute : e.attributes)
                if (!attribute.name.starts_with("fx:") && !attribute.name.starts_with("xmlns") && !(e.name == "fx:root" && attribute.name == "type"))
                    setAttribute(e, object, attribute.name, attribute.value, parents);
            for (const auto& child : e.children)
                content(e, child, object, &here);
            if (!e.text.empty())
                setText(e, object, defaultProperty(object), e.text);
        }
        static std::string defaultProperty(const Object& object)
        {
            auto name = object.type().defaultProperty();
            return !name.empty() ? name : throw std::invalid_argument(object.type().getName() + " has no default property for its content");
        }

        /// A child element: a property, or something for the default property.
        void content(const XmlElement& parent, const XmlElement& child, const Object& object, const Parents* here)
        {
            at(child, [&] {
                if (child.name == "fx:define")
                    return (void)element(child, here);
                if (child.name.starts_with("fx:") || isClassName(child.name))
                    return give(object, defaultProperty(object), element(child, here));
                const auto dot = child.name.rfind('.');
                if (!child.attributes.empty())
                {
                    // The one property with attributes: the map that every node has, whose entries they are.
                    const auto node = child.name == "properties" ? object.as<scene::Node>() : nullptr;
                    if (!node)
                        throw std::invalid_argument("A property has no attributes");
                    for (const auto& attribute : child.attributes)
                        node->getProperties()[attribute.name] = std::string(attribute.value);
                    return;
                }
                if (child.children.empty())
                {
                    if (!child.text.empty())
                        setAttribute(parent, object, child.name, child.text, here);
                    return;
                }
                for (const auto& each : child.children)
                    if (const auto value = element(each, here); each.name != "fx:define")
                        dot == std::string::npos ? give(object, child.name, value) : attach(object, child.name, dot, value, here);
            });
        }
        static void give(const Object& object, const std::string& name, const Value& value)
        {
            const auto found = object.type().member(name, object.get());
            if (!found)
                throw std::invalid_argument(object.type().getName() + " has no property \"" + name + "\"");
            found.member->isList() && value.type() != typeid(std::vector<Value>) ? found.member->add(found.self, value) : found.member->set(found.self, value);
        }
        bool rootIsNode() const
        {
            const auto& name = document_.root.name;
            if (name == "fx:root")
                return loader_.root_.as<scene::Node>() != nullptr;
            const auto* type = resolve(name, nullptr);
            return type != nullptr && type->derivesFrom(typeid(scene::Node));
        }

        FXMLLoader& loader_;
        std::vector<std::pair<std::string, const void*>> owning_; ///< fields of the controller that own their object
        XmlDocument document_;
        std::vector<std::string> imports_;
        std::string language_; ///< of <?language ...?>
        std::vector<std::pair<const XmlElement*, std::function<void()>>> later_;
    };

    FXMLLoader::FXMLLoader(std::string location, Resources resources) : location_(std::move(location)), resources_(std::move(resources)) { describeTypes(); }

    void FXMLLoader::describeTypes()
    {
        static std::once_flag once;
        std::call_once(once, [] { describeJavaFXTypes(); });
    }
    void FXMLLoader::loadFile()
    {
        if (location_.empty())
            throw LoadException("FXMLLoader: the location is not set");
        std::ifstream file(location_, std::ios::binary);
        if (!file)
            throw LoadException("FXMLLoader: cannot read " + location_);
        loadStream(file);
    }
    void FXMLLoader::loadStream(std::istream& input)
    {
        std::ostringstream text;
        text << input.rdbuf();
        loadText(text.str());
    }
    void FXMLLoader::loadText(const std::string& text)
    {
        XmlDocument document;
        try
        {
            document = parseXml(text);
        }
        catch (const XmlError& error)
        {
            throw LoadException((location_.empty() ? "FXML" : location_) + ":" + std::to_string(error.line) + ": " + error.message);
        }
        DocumentLoader(*this, std::move(document)).run();
    }
}
