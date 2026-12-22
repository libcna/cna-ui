# Memory management

- **Nodes** are held by `std::shared_ptr`. A parent owns its children; a child knows its parent by a raw pointer that the parent
  clears. Adding a node to another parent moves it, as in JavaFX. Cycles and duplicates are refused with an exception.
- **The end of an application.** After `stop()` every window is hidden and loses its scene, and only then the application object is
  destroyed. So a listener that refers to the application may still run while the nodes go, as when a selected toggle leaves its group.
- **Stages** belong to the application; the primary stage to the runtime. Destroying a stage or popup that is showing removes it from the screen.
- **Properties** are members of their owner. `bind()` does not own the source: when the source goes first, the property keeps its last
  value and becomes unbound. Bindings returned by expressions are `shared_ptr`s and own the intermediate bindings of their chain.
- **Listeners** are removed by a `util::Subscription`. Dropping it does nothing; a `util::ScopedSubscription` unsubscribes in
  its destructor. There are no weak listeners.
- **Handlers** often capture the node they belong to. A node that captures a `shared_ptr` to itself in its own handler is never
  freed; capture a raw or weak pointer there.
- **Events** refer to source and target without owning them. The nodes on the way are kept alive during the dispatch, so a handler may
  remove its own node.
- **Skins** are owned by their control and refer to it. `dispose()` ends their subscriptions.
