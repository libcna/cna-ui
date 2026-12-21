# 6. Paths are rasterized on the CPU

Status: accepted

## Context

CNA offers no path rendering, and multisampling depends on the renderer.

## Decision

Paths become coverage masks in an atlas, and rectangles are drawn directly. Clips are applied to geometry on the CPU.

## Consequences

The same quality everywhere and tests without a GPU. Big paths that change in every frame are expensive, and clips are limited to convex outlines.
