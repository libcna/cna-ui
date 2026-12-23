# Porting a JavaFX application

Packages, classes, methods and enumerations have the names of JavaFX, so most of a port is mechanical.
Six small JavaFX applications were written and ported for this page, each with the statements of the port in the order of the
original: [`examples/ported-contacts`](../../examples/ported-contacts) (`Contacts.java` and `main.cpp`: a table with a filter, a
form, bindings, dialogs and a task), [`examples/ported-sketch`](../../examples/ported-sketch) (`Sketch.java` and `main.cpp`:
shapes drawn with the mouse, a list with cells of its own, tools, an animation and keys),
[`examples/ported-notes`](../../examples/ported-notes) (`Notes.java` and `main.cpp`: a tree, an editor, a search, accelerators, a
clock and a question before the window closes), [`examples/ported-dashboard`](../../examples/ported-dashboard)
(`Dashboard.java`, `main.cpp` and a style sheet that both use: charts with new data, a form that checks its fields with pseudo
classes, transitions and an animation timer on a canvas), [`examples/ported-library`](../../examples/ported-library)
(`Library.java` and `main.cpp`: a tree table, a control of its own, drag and drop between a list and a tree, the clipboard, a
context menu with accelerators, tooltips and a service) and [`examples/ported-settings`](../../examples/ported-settings)
(`Settings.java` and `main.cpp`: tabs, a form in a grid with a text formatter, pickers, a spinner, a table that is edited in place,
menus with check and radio items, an accordion and a second, modal stage). This page lists what had to change and why.
[differences.md](../api-compatibility/differences.md) has the complete list, and
[javafx-compatibility.md](../api-compatibility/javafx-compatibility.md) tells which classes and members exist.

## What changes mechanically

| JavaFX | CNAUI |
|---|---|
| `import javafx.scene.control.Button;` | `#include <CNAUI/scene/control/Button.hpp>`; every class has a header of its own name |
| `import javafx.scene.control.*;` | `using namespace cnaui::scene::control;` |
| `new Button("OK")` | `std::make_shared<Button>("OK")` |
| `Button add = ...` | `auto add = ...` |
| `add.setDefaultButton(true)` | `add->setDefaultButton(true)` |
| `Insets`, `Color`, `Duration`, `KeyCombination`, `Background`, `Font` and other values | values here too: `Insets(10)`, without `new` and without a pointer |
| `e -> name.clear()` | `[=](auto& e) { name->clear(); }`, or `[=] { name->clear(); }` when the event is not used |
| `(observable, old, value) -> ...` | `[=](const auto& observable, const std::string& old, const std::string& value) { ... }` |
| `null` | `nullptr` for objects, an empty `std::optional` for values that may be missing, `""` for texts |
| `a.or(b)`, `a.and(b)`, `a.not()` | `a->or_(b)`, `a->and_(b)`, `a->not_()`: the words are keywords of C++ |
| `public static void main(String[] args) { launch(args); }` | `int main(int argc, char** argv) { return Application::launch<Contacts>(argc, argv); }` |
| `new Thread(task).start()` | `std::thread([task] { task->run(); }).detach()` |

## Where to write `.` and where `->`

Java has one kind of reference. C++ tells apart what is shared from what is a part of something else:

- **Nodes, scenes, cells, menu items, tasks and your own model objects** are shared: make them with `std::make_shared` and use `->`.
- **Properties** are parts of their owner, and `xProperty()` returns a reference: `name->textProperty().addListener(...)`. A property
  of your own class is a member, `StringProperty name{this, "name", ""};`, and its getter returns `StringProperty&`.
- **Lists of an object**, such as `getChildren()`, `getItems()` or `getColumns()`, are parts too: `table->getColumns().add(column)`.
  A list that you create is shared: `FXCollections::observableArrayList<PersonPtr>()` returns a pointer, and so `people->add(...)`.
- **Objects that a property holds** are shared: `table->getSelectionModel()->getSelectedItem()`, `spinner->getValueFactory()->setValue(1)`.
- **Bindings made by expressions** are shared: `name->textProperty().isEmpty()->or_(email->textProperty().isEmpty())`. `bind()` and
  the expressions themselves take them as they are.

The compiler names the right one whenever the wrong one is written.

## What needs thought

- **Generic types.** A `TableView<Person>` of JavaFX holds references, so its port is a `TableView<std::shared_ptr<Person>>`. `Number`
  is the number type itself: `TableColumn<PersonPtr, int>`.
- **Varargs of objects.** `shelf("Novels", new Entry("Middlemarch", 880), new Entry("Persuasion", 249))` with a parameter
  `Entry... entries` becomes a `std::initializer_list<Entry>`: `shelf("Novels", {{"Middlemarch", 880}, {"Persuasion", 249}})`.
- **Anonymous classes** become local classes: `new TableCell<>() { @Override protected void updateItem(...) }` is a
  `class AgeCell : public TableCell<PersonPtr, int>` inside the function, and the cell factory returns `std::make_shared<AgeCell>()`.
  A local class cannot use the variables around it, so it gets what it needs through its constructor: the `Task` that an
  anonymous `Service` creates in Java, with a local variable in it, is two local classes and a constructor argument in C++.
  A control of your own overrides the same methods as in JavaFX; those that compute a size are `const`.
- **Who keeps what alive.** There is no garbage collector. A lambda that copies a shared pointer keeps that object alive as long as
  the lambda exists, and two objects whose handlers refer to each other are never freed. In an application with one window
  that is of little consequence, but a window that is opened and closed many times must not leak: let one direction of such a
  pair be a plain pointer (`[table = table.get()]`), or make the controls members of a class and capture `this`. A node must not
  capture a shared pointer to itself in its own handler. Handlers and listeners may refer to the application with `this`: when it
  ends, its scenes are destroyed first and the application itself last. A `Task` is the exception: when it has finished it lets go of its handlers,
  so `task->setOnSucceeded([=] { use(task->getValue()); })` is fine.
- **Timers and animations.** An `AnimationTimer` is a class with `handle(long long now)`. A timer or an animation that is made with
  `std::make_shared` keeps itself alive while it runs, as in JavaFX; one that is a local object or a member stops with it.
- **Resources.** `getClass().getResource("style.css").toExternalForm()` becomes the path of the file.
- **Captured locals that change**, for which Java uses an array of one element, are a `std::make_shared<double>()` or a member.
- **Reflection.** `PropertyValueFactory`, FXML and controllers find members by name. C++ cannot, so the classes are described once:
  `reflect::TypeRegistry::add<Person>("Person").property("name", &Person::nameProperty);`. A lambda as cell value factory needs
  nothing of the kind.
- **Java itself.** `x instanceof Circle circle` is `auto circle = std::dynamic_pointer_cast<Circle>(x)`. `getUserData()` is a `std::any`,
  so `(Tool) toggle.getUserData()` becomes `std::any_cast<Tool>(toggle->getUserData())`. An `enum class` knows neither its values nor
  their names, and there is no `getClass().getSimpleName()`: a small table or function takes their place.
- **Lists of another type.** `pane.getChildren().setAll(shapes)` with a list of shapes needs the nodes:
  `pane->getChildren().setAll(std::vector<NodePtr>(shapes->begin(), shapes->end()))`.
- **FXML, style sheets and resource bundles** are taken over as they are. The files of [`examples/fxml`](../../examples/fxml) are
  loaded unchanged by JavaFX, with the classes in `examples/fxml/java`, and by CNAUI. Only the controller is written again, and
  what `@FXML` marks is listed for the `TypeRegistry`.
- **Styleable properties of your own controls** keep their names: `StyleablePropertyFactory`, `CssMetaData`,
  `SimpleStyleableDoubleProperty` and the converters of `javafx.css.converter`. The property is a member that is made in place:
  `css::StyleableProperty<double> gap = FACTORY.createStyleableNumberProperty(this, "gap", "-my-gap", [](Gauge& g) { return &g.gap; }, 3.0);`
  with `static inline css::StyleablePropertyFactory<Gauge> FACTORY;`. An anonymous subclass of `CssMetaData` becomes a named one, or
  the function that finds the property goes to the constructor. `getCssMetaData()`, `getControlCssMetaData()` and
  `getClassCssMetaData()` are left out: a property registers itself with its node, so no class lists its properties.
- **Extractors** return `std::vector<Observable*>` in place of `Observable[]`.
- **`Optional`** is `std::optional`: `alert.showAndWait().filter(b -> b == ButtonType.YES).ifPresent(...)` becomes
  `if (alert.showAndWait() == ButtonType::YES) ...`.
- **Classes of Java that are not JavaFX**, such as `java.time`, `java.io` or `String.format()`, are replaced by what C++ has:
  `std::chrono`, `std::filesystem`, `std::format`.
- **Strings** are UTF-8 `std::string`s. Places in a text (`getCaretPosition()`, `selectRange()`) count bytes. `text == null || text.isEmpty()` is `text.empty()`, and methods of `String` are those of
  `std::string` or of your own helpers.
- **Further stages.** `Stage dialog = new Stage(); ... dialog.show();` becomes `auto dialog = std::make_shared<Stage>(); ...
  dialog->show();`: a stage that is held by shared pointers keeps itself alive while it is shown. Its own handlers take it as a
  plain pointer (`[dialog = dialog.get()] { dialog->close(); }`), or it would never be freed.
- **Bindings** that a method returns are shared pointers: `BooleanBinding dirty = text.isNotEqualTo(saved); dirty.not()` is
  `auto dirty = text.isNotEqualTo(saved); dirty->not_()`. `not`, `and` and `or` are keywords of C++, hence the underscore.
- **Dialogs.** One that is waited for is a local variable: `Alert alert(...); alert.showAndWait();`. One that is only shown is made
  with `std::make_shared` and stays alive until it is closed: `std::make_shared<Alert>(Alert::AlertType::INFORMATION, "Done")->show();`.
- **Threads.** As in JavaFX, only the UI thread may touch the scene; `Platform::runLater()` and the update methods of `Task` cross
  over. A thread cannot be interrupted, so `call()` asks `isCancelled()`.
- **Names.** Keywords of C++ such as `export`, `delete` or `register` cannot be names of variables, and a field cannot have the name
  of a method of its class, as `start` next to `start(Stage)`.

## What is not there

3D, `WebView`, video, printing and Swing and SWT interoperation do not exist. Music plays, one `MediaPlayer` at a
time. Accessible texts, roles, questions and actions work inside the program, but no reader of screens gets them. A `Robot` acts inside the application only. The look is CNAUI's own style sheet, so pictures do not match pixel by pixel.
