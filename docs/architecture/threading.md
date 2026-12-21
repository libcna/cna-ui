# Threads

There is one UI thread: the thread that calls `Application::launch()`, or the one that runs the game's loop. Scene graph, stages and
controls may be used on this thread only, as in JavaFX.

`Platform::runLater()` may be called from any thread. The action runs on the UI thread in the next frame, in the order of the calls.
`Platform::isFxApplicationThread()` tells where the caller is.

Differences from JavaFX: there is no separate render thread, and `Application::init()` runs on the UI thread too.

An exception that leaves an event handler or a `runLater()` action is written to the standard error stream; the application goes on.
