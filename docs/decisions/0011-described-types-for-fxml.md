# 11. FXML uses descriptions of classes

Status: accepted

## Context

`FXMLLoader` in Java finds classes, properties, constructors and the `@FXML` members of a controller by reflection. C++23 has none.

## Decision

`cnaui::reflect::TypeRegistry` holds descriptions that are written in code. The fxml module describes the classes of CNAUI; an
application describes its controllers and its own nodes. Descriptions are found at run time by the name that the document uses, so
`javafx.scene.control.Button` works unchanged in an existing file.

Alternatives: a code generator that reads headers needs a C++ parser in every build. Translating FXML into C++ at build time would
give up loading files at run time, and with it most of what FXML is used for.

FXML does not name type parameters. The loader takes them from the field of the controller with the same `fx:id`, then from the
parent, for example a column from its table, and otherwise uses `std::string`.

## Consequences

A controller needs a list of its fields and methods. Forgetting one gives an error that names it only if the document uses it; a
field that no element has stays null, as in Java. A new property of a control has to be added to its description as well.
