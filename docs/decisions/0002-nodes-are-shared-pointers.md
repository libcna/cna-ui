# 2. Nodes are held by shared_ptr

Status: accepted

## Context

JavaFX relies on a garbage collector. Applications keep nodes in variables, handlers and several containers over time.

## Decision

Parents own children through `std::shared_ptr`; children point back with raw pointers. Constructors stay public and nodes are created with `std::make_shared`.

## Consequences

Ported code keeps its shape. Handlers that capture their own node by `shared_ptr` leak it, which the documentation points out.
