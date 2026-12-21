# 3. One concrete class template for properties

Status: accepted

## Context

JavaFX has about ten classes and interfaces for every value type, mostly because Java generics cannot hold primitive values.

## Decision

`Property<T>` is concrete, and the JavaFX names are aliases of it. Expression methods are part of `ObservableValue<T>` and constrained by the type.

## Consequences

Much less code. Subclassing `StringPropertyBase` becomes deriving from the property and overriding `invalidated()`.
