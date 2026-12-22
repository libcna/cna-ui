# 14. Enumerations with methods are classes

Status: accepted

## Context

Eight enumerations of JavaFX have methods: `Pos`, `Side`, `Priority`, `KeyCode`, `FontWeight`, `FontPosture`, `MatrixType` and
`ButtonBar.ButtonData`. A C++ `enum class` cannot have any. Free functions such as `getHpos(pos)` need changes in every ported program, and
`FontWeight.findByName()` and `FontPosture.findByName()` would even have the same signature.

## Decision

These eight are classes with a nested `enum class Value`, one constant of the class type for each value, and an implicit conversion to
`Value` (`CNAUI/detail/EnumClass.hpp`). So `Pos::CENTER.getHpos()`, `KeyCode::getKeyCode("A")`, comparisons and `switch` with
`case Pos::CENTER:` work. All other enumerations stay `enum class`.

## Consequences

- `static_cast<int>(pos)` becomes `pos.ordinal()`, and `using enum` does not work with them.
- `values()`, `valueOf()` and `name()` exist for no enumeration.
- Where Java returns `null` for an unknown name, `findByName()` returns an empty `std::optional`; `KeyCode::getKeyCode()` returns `UNDEFINED`.
