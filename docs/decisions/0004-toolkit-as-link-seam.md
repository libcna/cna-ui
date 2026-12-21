# 4. The core does not know CNA

Status: accepted

## Context

The core should be testable without a device and stay independent of CNA.

## Decision

The modules draw into a `DrawList` and talk to a `HostPlatform`. `detail::createToolkit()` is declared in the application module and defined by the adapter.

## Consequences

Only one module includes CNA headers. Exactly one toolkit can be linked into a program.
