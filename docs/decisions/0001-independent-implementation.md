# 1. Independent implementation of the JavaFX API

Status: accepted

## Context

JavaFX programs should be portable to CNAUI, while CNAUI is licensed under the MIT license.

## Decision

All public names follow JavaFX 21 exactly. The implementation is written from documentation and observed behaviour, never from OpenJFX sources. A script compares the names.

## Consequences

Porting is mostly a change of syntax. Behaviour has to be found out by experiments, and small differences remain.
