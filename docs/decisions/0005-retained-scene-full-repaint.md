# 5. Repaint the whole scene into a draw list

Status: accepted

## Context

Damage tracking saves time but is a frequent source of errors.

## Decision

Any visible change repaints the scene into a new list. Without a change nothing is painted, and standalone windows are not drawn at all.

## Consequences

Simple and correct. Very large scenes may need cached lists per node later.
