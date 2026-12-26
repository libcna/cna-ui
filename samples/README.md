# Samples

CNAUI's own samples: one program with a page for each JavaFX class that CNAUI has, showing the class in its cases. They are
written for CNAUI, not ported; the ports of JavaFX's own samples are in the separate repository cna-ui-samples, and the small
programs in `examples/` each show one topic.

```
build/samples/samples                 # the browser: classes on the left, the page and its log on the right
build/samples/samples --page=Button   # opens at a page
build/samples/samples --list          # prints the pages
build/samples/samples --all           # shows every page for a few frames; ends with "failures 0" if none threw
```

ctest runs `--all` in memory, without a display or sound (`SamplesShowEveryPage`).

## A page

A page is registered in a file under `pages/`, one file for each package or group:

```cpp
CNAUI_SAMPLE("javafx.scene.control", "Button", "What the page shows, in a sentence or two.",
             [](samples::Context& context) -> NodePtr {
                 auto button = std::make_shared<Button>("Press");
                 button->setOnAction([&context] { context.log("pressed"); });
                 return button;
             })
```

`context.log()` writes to the log under the page, so that a page tells what happened and which value came out.
`samples::keep(node, state)` keeps the state of a page (properties, bindings, subscriptions) alive as long as its nodes.
A page shows the class in all its cases: every property, every event, the states and the edge cases, as far as they can
be shown.

## Coverage

`python3 tools/samples_coverage.py <directory with the OpenJFX jars>` writes [COVERAGE.md](COVERAGE.md): which classes and
members of the JavaFX API that CNAUI has the samples use, and which classes they do not show yet. It compares names only.
