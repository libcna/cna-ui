# CNAUI

A user interface toolkit for C++23 that follows the public API of JavaFX: a retained scene graph, layout panes,
properties and bindings, CSS and controls with replaceable skins. It is native C++ without a Java runtime, and it is drawn by
[CNA](https://github.com/libcna/cna), a C++ implementation of the XNA 4.0 API.

CNAUI is an independent project. It is not affiliated with or endorsed by Oracle or the OpenJFX project, and contains none of
their code.

**Status: early development.** Scene graph, layout, CSS, text, shapes, windows, most controls including lists, trees and tables,
charts, dialogs, animation, tasks, short sounds, music and FXML work. 3D (shapes, meshes, materials, lights, cameras, sub-scenes, picking) is drawn by CNA's graphics device, lit per pixel by CNAUI's shader where the device executes GLSL. Video, web views and printing do not exist. The exact state, class by class, is in
[docs/api-compatibility/javafx-compatibility.md](docs/api-compatibility/javafx-compatibility.md).

## An application

```cpp
#include <CNAUI/application/Application.hpp>
#include <CNAUI/scene/control/Button.hpp>
#include <CNAUI/scene/layout/StackPane.hpp>

using namespace cnaui;

class Hello : public application::Application
{
public:
    void start(stage::Stage& stage) override
    {
        auto button = std::make_shared<scene::control::Button>("Say hello");
        // The handler belongs to the button, so it takes the button by a raw pointer: a shared_ptr would keep it forever.
        button->setOnAction([raw = button.get()] { raw->setText("Hello, World!"); });
        stage.setScene(std::make_shared<scene::Scene>(std::make_shared<scene::layout::StackPane>(button), 320, 200));
        stage.setTitle("Hello");
        stage.show();
    }
};

int main(int argc, char** argv) { return application::Application::launch<Hello>(argc, argv); }
```

## Inside a CNA game

```cpp
ui_ = cnaui::cna::UiComponent::attach(*this);   // in Initialize()
ui_->setScene(scene);

ui_->processInput();                            // at the start of Update()
if (!ui_->wantsMouse()) { /* the game may use the mouse */ }
```

The user interface uses the game's window, device and loop and is drawn over the game. See
[docs/architecture/cna-integration.md](docs/architecture/cna-integration.md) and `examples/embedded-game`.

## Building

Needed: CMake 3.25, Ninja, a C++23 compiler (developed with GCC 14), FreeType, a HarfBuzz source checkout, ccache for the presets,
and CNA with its own dependencies in the directory next to this one.

```sh
cmake --preset default -DCNAUI_HARFBUZZ_ROOT=/path/to/harfbuzz -DCNAUI_CNA_ROOT=/path/to/cna
cmake --build --preset default
ctest --preset default
./build/examples/hello-world
```

The `asan` preset builds everything that does not depend on CNA with AddressSanitizer and UBSan. CNAUI also builds for the
browser with Emscripten: an application becomes a page with CNA's WebGL 2 renderer. Details are in
[docs/development/building.md](docs/development/building.md).

To use CNAUI in a CMake project: `add_subdirectory(cna-ui)` and link `cnaui::cnaui`.

## Documentation

- [Architecture](docs/architecture/overview.md), [rendering](docs/architecture/rendering.md),
  [CNA integration](docs/architecture/cna-integration.md), [memory](docs/architecture/memory-management.md),
  [threads](docs/architecture/threading.md)
- [Porting a JavaFX application](docs/development/porting.md), with six worked examples, `examples/ported-contacts` to `examples/ported-settings`, each next to its JavaFX original
- [Differences from JavaFX](docs/api-compatibility/differences.md) and the [table of classes](docs/api-compatibility/javafx-compatibility.md)
- [Decisions](docs/decisions/README.md)
- [Licensing](docs/licensing/licensing.md)

## License

[MIT](LICENSE). Notices of bundled and linked components are in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
