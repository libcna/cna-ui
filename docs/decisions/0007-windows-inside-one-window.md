# 7. Stages share the one CNA window

Status: accepted

## Context

A CNA `Game` has exactly one window, and an embedded user interface must not open others.

## Decision

A `UiHost` stacks all stages, popups and dialogs of one native window and draws frames for secondary stages. The API does not show this.

## Consequences

`Stage`, modality and popups work in both modes. Stages cannot leave the window. The API can stay the same if CNA gets more windows.
