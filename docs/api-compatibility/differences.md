# Differences from JavaFX

Names are identical wherever C++ allows it. The table in [javafx-compatibility.md](javafx-compatibility.md) shows what exists; this
page describes what is different although the name is the same.

## Language

| JavaFX | CNAUI |
|---|---|
| `javafx.scene.control.Button` | `cnaui::scene::control::Button`, `#include <CNAUI/scene/control/Button.hpp>` |
| `new Button("OK")` | `std::make_shared<Button>("OK")` |
| `getChildren().add(b)` | the same; `new VBox(a, b)` is `std::make_shared<VBox>(a, b)` |
| `null` for a missing node | `nullptr` |
| `and`, `or`, `not` | `and_`, `or_`, `not_`, because the names are C++ keywords |
| `KeyCode.A.getName()`, `isLetterKey()` and other methods of enums | functions: `getName(KeyCode::A)`, `isLetterKey(code)` |
| `SimpleStringProperty`, `StringPropertyBase` | one concrete class; `SimpleStringProperty` is another name for `StringProperty` |
| `list.remove(int)` | `removeAt(int)`; `remove(x)` always removes the element |
| `WeakInvalidationListener` | `util::ScopedSubscription` |
| `GridPane.setMargin(node, null)` | `GridPane::setMargin(node, std::nullopt)` |
| `save::fire` and other method references | a lambda: `[save] { save->fire(); }` |
| `list.removeAll(a, b)`, `new LinearGradient(0, 0, 1, 0, true, cycle, stop1, stop2)` and other variable arguments | the same; an array is a `std::vector` or a `std::span` |
| `event.getEventType() == KeyEvent.KEY_PRESSED` | the same |
| `removeEventHandler(type, handler)` | `removeEventHandler(subscription)` with what `addEventHandler()` returned, because C++ functions cannot be compared |

## Behaviour

- **Text positions** (`HitInfo`, selections, `length()`) count bytes of the UTF-8 text, not UTF-16 units. A node other
  than a `Text` in a `TextFlow` counts as one position, as in JavaFX.
- **A `Text` in a `TextFlow`** stays at the flow's top left corner (inside its insets) and draws its part of the flow
  from there; JavaFX moves it to where its first run begins (to the start of the line when it spans several lines).
  Its letters are in the same places either way; `getLayoutX()`, `getLayoutY()` and its bounds in the flow differ. After
  a node in a flow, a hyphen lets the line break before a following letter in CNAUI but not in JavaFX.
- **Editing a text.** The methods of `TextInputControl` do what those of JavaFX 21 do, step by step (`tests/unit/TextEditTests.cpp`).
  The caret moves by words as in JavaFX on Linux and Windows, on every system: a word is what stands between blanks, and the
  end of a line is a stop of its own. A range that ends before it starts is a `std::invalid_argument`, one outside of the text a
  `std::out_of_range`. There is no `null` text: an empty one takes its place.
- **Text formatters** do what those of JavaFX 21 do (`tests/unit/FormatterTests.cpp`): the filter sees every change, also one made
  with `setText()`, and may refuse or alter it; a text that the program sets is the value at once, and one that has no value gives
  way to the last value. A filter returns the change it was given, or `nullptr` to refuse it.
- **Events.** One event object travels along the dispatch chain; its source changes on the way. Handlers must not keep it.
  An `EventDispatcher` returns the event or `nullptr`; `setEventDispatcher()` also takes a function.
- **Events made by an application.** `ActionEvent(source, target)`, the constructors of `KeyEvent` with 8 and 10 arguments and those of
  `MouseEvent` with 18, 20 and 22 arguments exist as in JavaFX. A source or target is a pointer, a shared pointer, an object or `nullptr`;
  firing the event replaces both. The pick result is not used, so `nullptr` will do. Other input events are made by the scene only.
- **`addEventHandler`** returns a `Subscription`, which takes the place of the handler object when it is removed.
- **Pixel buffers.** A `PixelBuffer<std::uint32_t>` or `PixelBuffer<unsigned char>` refers to a span; its memory must live as long as the
  images that show it. The pixels are copied when the buffer is updated.
- **Input methods.** The parts of a composed text are `UNSELECTED_RAW` or `SELECTED_RAW`, because CNA does not tell more. Positions are
  byte offsets, as everywhere in texts.
- **The web.** An application built with Emscripten is a page whose canvas is the window of the primary stage
  ([decision 20](../decisions/0020-cnaui-on-the-web.md)): other stages, dialogs and popups are drawn inside it as in a game,
  `showAndWait()` blocks as natively, a `Service` refuses to start without an executor of its own unless the page is built with
  `-pthread`, and the page is drawn at one pixel per CSS pixel.
- **Windows.** In a standalone application every stage has a native window, placed in desktop coordinates like in JavaFX; see
  [decision 15](../decisions/0015-native-windows.md). The place of a stage is that of the content of its window, without the frame of
  the window system. Popups, menus and tooltips may reach beyond the window of their stage while CNA's platform is SDL3; elsewhere they end at its edge. Inside a game all
  stages share the window of the game: the primary stage fills it, other stages are drawn inside with a title bar of their own, and
  “screen” coordinates and `Screen` describe the content of that window. In a standalone application `Screen::getScreens()` has the
  monitors of the desktop; their visual bounds are their whole bounds, because CNA does not tell where panels are.
- **File dialogs.** `FileChooser` and `DirectoryChooser` show a dialog of CNAUI, not the one of the system. Files are
  `std::filesystem::path`s, and an empty `std::optional` or `std::vector` stands for `null`. Inside a game use the variants with a callback,
  because the others throw as `showAndWait()` does.
- **`showAndWait()`** throws in a scene embedded in a game.
- **The text of key events.** A key that is pressed or released has the text that JavaFX 21 gives it on Linux
  (`tools/javafx-probes/KeyTextLab.java`): the character that the key makes, a control character for Tab, Backspace, Escape,
  Delete and Ctrl with a letter, and nothing for Enter, modifiers, function and navigation keys. CNAUI knows the key and the
  modifiers only, so a key with Shift gives the character of the US layout (`Shift+1` is `!`), where JavaFX asks the layout.
- **`Application.launch()`** returns an exit code. As in JavaFX (`InitThreadLab.java`), `init()` runs on a launcher thread
  of its own, which may make nodes but no stage, and `start()` waits for it; on a page built without threads `init()` runs
  on the UI thread. As in JavaFX, an exception that `init()`
  or `start()` throws is reported ("Exception in Application start method" and its message on the standard error output) and
  ends the program with the code 1, without `stop()`.
- **`HostServices`** writes addresses as JavaFX 21 does (`tools/javafx-probes/HostLab.java`): the document base is the current
  directory as Java writes a file's URI (`file:/home/a%20b/`), and `resolveURI()` resolves as Java's `URI.resolve()`, refusing
  what a URI cannot hold with `std::invalid_argument`. Different: `getCodeBase()` is the directory of the program, as JavaFX
  gives the directory of the jar; for classes outside a jar JavaFX gives an empty text.
- **CSS.** The default style sheet is CNAUI's own. Colors are derived from the same looked-up names (`-fx-base`, `-fx-accent`, ...), but
  the internal structure of controls, and with it selectors such as `.scroll-bar > .thumb`, is only the same where the table of
  a control says so. A property that the program has bound and unbound again keeps its value until a style sheet has one for it.
  Styleable properties of a program's own classes have the names of JavaFX (`StyleablePropertyFactory`, `CssMetaData`,
  `SimpleStyleableXProperty`, `css::converter`), with these differences: a property registers itself with its bean, so the bean is
  needed and no class lists its meta data (`getCssMetaData()` of a property is `nullptr` for the properties of CNAUI's own classes);
  the factory returns the property itself, which becomes a member; where JavaFX has `null` for a value or an origin there is the
  default value of the type and `StyleOrigin::USER_AGENT`; a relative `url()` of a style sheet names a file next to the
  sheet, as in JavaFX (`Css.RelativeUrlsOfStyleSheetsLikeJavaFX`, `CssParser::parse(docbase, text)`), but an address with a leading
  `/` is a path of the file system, where JavaFX takes it from the root of the class path, and `URLConverter` gives the address as
  the sheet has it then, a path rather than a `file:` URL; an effect is a `dropshadow()` or `innershadow()`. There are no transitions. `Application.STYLESHEET_CASPIAN` and `STYLESHEET_MODENA` both
  mean the look of CNAUI.
- **No value.** Items of `ListView<T>`, `ComboBox<T>` and others are values, not references. Where JavaFX has `null` (no selected
  item, an empty cell, a combo box without value) CNAUI has a default constructed `T`, for example `""`. Where `T()` is an ordinary
  value too, such as the number 0, ask `getSelectedIndex()` or `isEmpty()`.
- **`Bindings.select`** takes typed steps, member functions that give a property of the object before
  (`Bindings::select(person, &Person::addressProperty, &Address::streetProperty)`), where JavaFX takes names and reflection.
  It follows every link as JavaFX does (`SelectLab.java`); where a link holds nothing the value is the default of its type:
  JavaFX gives null there, also for `selectString`, here an empty text.
- **`select(int)`** always means an index. In a control with `int` items, `selectItem(value)` selects a value.
- **Controls with a value** (`Spinner`, `Slider`, `ScrollBar`, `Pagination`, `ProgressBar`) do what those of JavaFX 21 do, step by step
  (`tests/unit/ValueControlTests.cpp`): limits that pass each other, values outside of them, steps and blocks, another number of
  pages. Two things are not copied: around the ends an integer spinner goes on in a circle for every range, where JavaFX comes out
  at other numbers when the range does not start at 0; and a list spinner steps on after a value that it did not take.
- **Spinner value factories** are classes of their own (`IntegerSpinnerValueFactory`), not members of `SpinnerValueFactory`.
- **Editors.** In an editable `ComboBox` and in a `Spinner` the text field itself has the focus, so `isFocusWithin()` of the control
  is true and `isFocused()` is not. Text that the converter cannot read is replaced by the last value; `commitValue()` throws.
- **Items that are null.** `setItems(nullptr)` of a table, list, combo box or choice box gives it an empty list. A binding can
  still give the items null: the control then shows none and `getItems()` is an empty list, where JavaFX gives null
  (`NullItemsLab`). JavaFX's choice box throws for such items, and its table throws when they become null again; CNAUI's do not.
- **Tables.** `TableColumn<S>` stands for `TableColumn<S, ?>`. A cell value factory may return a property, a shared observable or
  just a value; a lambda that returns a property needs the return type `auto&`. `TableColumnBase` has no type parameters. Columns
  belong to the table, so a column cannot be in two tables. With `cellSelectionEnabled`, Shift and the arrow keys select a
  rectangle; JavaFX adds single cells. Header cells are not nested, so there is no `.nested-column-header`. `PropertyValueFactory`
  finds properties in the `TypeRegistry`, see FXML. As in JavaFX 21, `CONSTRAINED_RESIZE_POLICY` is
  `CONSTRAINED_RESIZE_POLICY_FLEX_LAST_COLUMN`, and when such a table is first shown its columns fit their content and then share
  the space left evenly, each rounded to a whole pixel (`TableConstrainedLab`, `TableConstrained2Lab`). Different: when the table
  later changes its width, the columns share the change evenly and keep fractions; JavaFX keeps whole pixels and gives a change
  of a few pixels to single columns (`TableConstrained3Lab`).
- **Reports of a selection.** As in JavaFX, a listener of the selected index or item finds the other one changed already, the lists
  of selected indices and items tell what left and what came, `clearSelection()` takes the focus away, and the value of a
  `ComboBox` stays when its items are replaced by others. The steps of `tests/unit/SelectionTests.cpp` are those of JavaFX 21, but
  for its oddities, which the test names: in a single selection it does not report the row that goes; `selectPrevious()` at the first
  row and `selectNext()` at the last empty the lists and leave the index; `selectAll()`, a sorted list and a change of the selection
  mode take everything away and put it back; a new list with equal items is selected again; an item that the list has not, chosen
  by `select(item)`, is kept by JavaFX when `select(-1)` or `clearSelection()` clears the selection later, and goes here
  (`tools/javafx-probes/SelectMinusOneLab`). The order of the reports inside one
  step is that of JavaFX for a `ListView` and a `ToggleGroup`; a `ComboBox`, a `ChoiceBox` and a `TabPane` report the same changes in
  an order of their own. In a tree, `select(item)` expands what is above the item, a new root ends the selection, and so does
  the removal of the parent of the selected item, all as in JavaFX; the focus goes with its item when rows come or go above it,
  where JavaFX leaves it at its number, and `getRow()` of an item under a collapsed one is -1, as the documentation of JavaFX says.
  In a table with cell selection, `selectAll()` ends at the last cell, `isSelected(row, nullptr)` asks for any cell of the row, the
  focus leaves a removed column for the first one, and the last row stays selected when cell selection is switched off.
- **Selection after a change of the items.** As observed in JavaFX: a new predicate of a `FilteredList` replaces all items; a
  `ListView` loses its selection when all items are replaced and keeps the selected place when single items are; a `TableView` stays
  with the selected item and loses the selection when that item is gone. When the selected row is removed, the row before it is
  selected. JavaFX subtracts the number of removed rows from the index instead, which is another row when several are removed at once.
- **`lookup()` and `lookupAll()`** find what they find in JavaFX 21 (`tests/unit/LookupTests.cpp`), in the order of the tree and without
  regard to pseudo classes, as there. Several selectors with commas between them find the nodes of all of them, where JavaFX finds
  nothing. The inner parts of controls have the names of the table of each control.
- **Bounds and coordinates** of nodes with transforms, effects, clips and groups are those of JavaFX 21
  (`tests/unit/CoordinateTests.cpp`): the bounds of a turned group are as small as its children, a circle stays round, and a
  shadow or a blur reaches as far as there. `Region::contains()` asks for the box of the region itself; JavaFX also says yes
  for a point outside of it that a child contains. An empty box stays empty when it is transformed.
- **3D** (decisions [18](../decisions/0018-3d-through-cna.md) and [19](../decisions/0019-light-on-the-device.md)). A scene or sub-scene
  with `SceneAntialiasing.BALANCED` is drawn with four samples a pixel where CNA's device has them (`BalancedAntialiasingSmoothsTheEdgesWhereTheDeviceCan`); on the processor, in layers and snapshots, its edges are hard. Transforms, bounds and the coordinates of nodes are those of JavaFX 21 in
  three dimensions (`tests/unit/Transform3DTests.cpp`, `Node3DTests.cpp`); JavaFX computes bounds in floats, CNAUI in doubles. Cameras,
  `Scene`'s depth buffer and `SubScene` have the values of JavaFX (`tests/unit/SubSceneTests.cpp`). A scene or sub-scene with a
  `PerspectiveCamera` or a depth buffer is drawn through them where JavaFX draws (`tests/unit/ProjectionTests.cpp`: within a pixel, two
  close to the eye; `tests/render/SceneRenderTests.cpp` on the graphics device): what lies in one plane, and a node with an effect or a
  clip, is painted into a picture by the processor and drawn in space by the device; what is transparent in it hides nothing, as in
  JavaFX. Without antialiasing JavaFX draws flat nodes in space with hard edges, while CNAUI's picture of a plane has smoothed
  edges, and the half-covered pixels at them write depth: where a nearer card that comes first in the list ends over a farther
  one, a column a pixel wide shows what was behind both (`tools/javafx-probes/DepthSeamLab`, es2: the farther card at once).
  A parent with children in space has its background and border in its own plane under them, and is picked there
  (`AParentKeepsItsBackgroundUnderShapesInSpace`, `AParentWithShapesInSpaceIsPickedOnItsBackgroundLikeJavaFX`). Blend modes of the parents that are gone through are left out. Without a perspective camera or a depth buffer a scene is drawn
  flat, also what JavaFX leaves out for being farther than half the larger side of the scene. A turned `SubScene` cuts its content to
  the box around it. A scene drawn through a camera or with anything out of its plane is picked along rays as JavaFX's
  is (`tests/unit/Pick3DTests.cpp`): the nearest node between the clipping planes of the camera, its point, distance, face and texture
  coordinates, and the event at the point it meets; `isOverNode()`, which an embedding game asks through `UiComponent::wantsMouse()`,
  picks the same way; inside such a `SubScene` the node is picked through its camera, but the coordinates of the event are those of a flat
  pick, and touch points are flat everywhere. A `SubScene` has no `userAgentStylesheet` of its own, and
  selectors of descendants do not reach from outside into it.
- **3D shapes** (`Box`, `Sphere`, `Cylinder`, `MeshView` with a `TriangleMesh`) have the values, bounds, divisions, texture coordinates,
  culling and lines of JavaFX 21 (`tests/unit/Shape3DTests.cpp`). Where CNA's device executes GLSL (`OPENGLES3`, `OPENGL33`,
  `WEBGL2`), a filled shape is one draw of its mesh, uploaded once, lit per pixel on the GPU by JavaFX's formulas in CNAUI's shader
  ([decision 19](../decisions/0019-light-on-the-device.md); `ShapesLitOnTheDeviceLikeOnTheProcessor` compares it with the
  processor's picture). Equal shapes share their geometry and are drawn as instances of one draw
  (`EqualShapesAreDrawnTogetherLikeOneByOne`): `examples/many-shapes 6000 8 boxes` draws 6000 small lit boxes at 41 frames per
  second on Mesa's llvmpipe, where JavaFX 21 draws the same scene (`ManyShapesBench`) at 18. Elsewhere, and in layers and snapshots, they are lit per corner by the same formulas on the processor, with
  large faces divided and finer where a highlight is: without lights, the colours of JavaFX's light from the eye come out within 1 of 255. Between smoothed
  corners JavaFX shades up to 8 darker than interpolated normals give. The bounds of a `MeshView` follow its mesh at once, JavaFX's at
  the next pulse. The edge of a light's `maxRange` is as sharp as the division of the faces it crosses (2 units). The specular map
  raises the power of the highlight by the brightness of its texel, as JavaFX's does; CNAUI takes the texel at each divided corner,
  so a map that varies within a division varies the power more coarsely. The bump map turns the normal as JavaFX's does
  (`BumpLab`, `BumpMapsLikeJavaFX`): normalize(rgb / 255 × 2 − 1) in the plane of the face, x where u grows and y where v grows; on
  the device per pixel, on the processor by the texel at each divided corner, so there detail finer than the division is lost.
- **Lights** (`AmbientLight`, `PointLight`, `SpotLight`, `DirectionalLight`) light as JavaFX 21's do, within 3 of 255 in every
  measured case (`ShapesDrawn.LightsLikeJavaFX`, `WhichLightsReachAShapeLikeJavaFX`): attenuation, range, cones, scopes, three lights
  besides ambient ones per shape, lights in sub-scenes. A light takes a box of 1 ending at its place in the bounds of its parent, as in
  JavaFX. `Node.depthTest` and `RotateTransition.axis` do what JavaFX's do (`DepthTestLab`).
- **Scaled shapes** are lit as JavaFX lights them, which is not by their true normals (`ScaledNormalLab`,
  `ScaledNormal2Lab`, `ScaledNormal3Lab`, `ScaledShapesAreLitLikeJavaFX`): a face is lit in its frame taken to the scene
  by the shape's transform M. The vectors to the eye and to a point or spot light are taken into the frame by Mᵀ and
  made unit there; the direction of a directional light is taken in by Mᵀ and not made unit again, so that under it a
  shape scaled by 2 is twice as bright, also when scaled evenly. The book's Tetrahedron, scaled (10, 20, 10) under a point
  light, has JavaFX's colours within 1 (`TetraLab`).
- **Normals shared by faces at a wide angle** (one smoothing group) light the faces otherwise between their corners: the
  Tetrahedron with its front faces only differs from JavaFX by up to 39 of 255 at places, also with its scale put into
  its points (`TetraBakedLab`), and none of averaging the faces' normals by area, unweighted or by angle, nor smoothing
  only faces with the same texture coordinate at a point, gives JavaFX's colours; what JavaFX does was not found out.
  Where neighbouring normals are close, as on spheres and cylinders, the pictures are alike.
- **Bounds of shapes.** The layout bounds of lines, polygons, paths and curves with a stroke are those of JavaFX, which reach half a
  unit beyond the stroke for all but rectangles, circles, ellipses and lines, worked out from the curves (`ShapeBoundsLab2`: within
  float precision). Shapes made by `Shape.union`, `intersect` and `subtract` are outlines of straight pieces in CNAUI, where JavaFX
  keeps curves: their stroked bounds differ by up to half a unit at sharp corners, where their miters point otherwise.
  The bounds in the parent of a shape that is rotated or sheared are those of its turned outline with its stroke, as in JavaFX
  (`TurnedOutlineLab`, `TurnedShapesHaveTheBoundsOfTheirTurnedOutlineLikeJavaFX`): within float precision for arcs, polygons,
  lines and outlines without a stroke; where a stroke follows a curve, JavaFX's reaches up to a fifth of a unit farther. A
  text and a rectangle with square corners are their boxes turned, also as in JavaFX; a line without a stroke has no bounds.
- **Sliders and axes.** The marks and numbers of a `Slider` are a `NumberAxis`, its first child while they are shown, and
  the slider's parts stand where JavaFX 21 puts them (`SliderTickLab`, `SliderPlaceLab`). An axis shows its tick labels by the
  rule JavaFX follows (`SliderLabelsLab`, `SliderLabels2Lab`, `SliderLabels3Lab`): where all labels together are longer than
  the axis, every n-th; otherwise all but the second and the last but one where they come within 3 of their neighbour at the
  end; a tick that falls beyond an end by rounding has no mark and no label. Its marks are paths half a unit off the pixels
  and the line along a chart's axis is its border (`SliderMarksLab`); a range the axis did not find itself writes numbers
  without zeros at their end (`AxisFormatLab`). The marks start at the lower bound and add the unit while below the upper
  bound, which comes last (10, 35, ... 185, 200), and the minor marks add their unit from each mark to the next
  (`AxisFromLowerLab`, `AxisEndLab`, `AxisMinorLab`, `AxisMinor2Lab`). A number axis that finds its range itself takes the
  data with 1 % of their range as air, not beyond zero, and the finest unit of 1, 2.5 and 5 times a power of ten that needs
  at most 20 intervals, at most one for each twice the size of the label font, and whose labels fit, centred on their marks
  with half the first, 6 and half the largest between two (`AutoRange4Lab`, `AutoRange8Lab`): so in 99 of 100 measured
  cases; JavaFX takes a coarser unit than this rule for some ranges, such as -0.37 to 0.12 on a short axis. Cells show `double` and `float` items as Java writes
  them ("50.0", "1.0E7"). Different: where a sum of minor units misses the next mark by a rounding error, JavaFX sometimes
  leaves that minor mark out (with five minor marks a unit, not with four) and CNAUI draws it under the mark; the baseline of a slider with ticks is 2 higher than JavaFX's
  (28 against 30 with DejaVu Sans of 13), where JavaFX takes it from the empty name of the axis; tick labels on an exact
  tie in their fourth decimal are rounded up, where JavaFX rounds them to even.
- **Layout of charts.** Title, legend, plot, axes and the names of the axes stand where JavaFX 21 puts them
  (`ChartLayoutLab`, `ChartLayout2Lab`): the title as wide (at a side as high) as the chart, the legend a tile pane of
  tiles as large as its largest item with as many in a row as fit, the axes with their sizes rounded up and the plot a unit
  larger than what they leave, the name of an axis along its whole length at its far edge. Legend symbols have the size
  of their kind of chart (`LegendSymbolLab`). A pie fills the smaller side of its space less, for the names, their font
  size and the upward part of the line of the name that points highest up; a name stands 6 from the end of its line, which
  ends in a ring of 2 (`PieLayoutLab`, `PieRadiusLab`). The colours are CNAUI's own (decision 10).
- **An `ImageView` without a picture** is as large as its fit width and height, or 0 where they are not set, with or
  without `preserveRatio`, as in JavaFX 21 (`EmptyImageViewLab`).
- **The UI thread.** As in JavaFX 21 (`FxThreadLab`), another thread may not change the children of a parent in a shown
  scene, make or show a `Stage` or set its title while a UI thread runs: that throws `std::logic_error` (JavaFX's
  `IllegalStateException`) saying "Not on FX application thread" or "This operation is permitted on the event thread
  only", and the id of the thread where JavaFX names it. Parents outside a shown scene, the properties of shapes and new
  scenes are not checked, as in JavaFX. Different: JavaFX reports an exception that a listener throws, such as the skin of a
  label whose text another thread changes, and goes on; CNAUI lets it through to the caller.
- **Events of tree items** are those of JavaFX 21, step by step (`tests/unit/TreeItemTests.cpp`): what is reported at the item and
  at those above it, with the item that changed as the source. An item has one parent: one that is added to another item leaves
  the first, where JavaFX leaves it among the children of both.
- **Trees.** `TreeItem` is used through `std::shared_ptr`. An item knows its parent only as long as the parent exists. The row that has
  the focus is the first one, as in a list. One case of JavaFX is taken over because many applications have it: a root that is not
  shown is expanded by the view, and a view that expanded its root before it was first shown has no focused row then, so the first
  arrow key takes the first row. Where the focused row of JavaFX goes when items are added or the root is replaced later is not
  imitated.
- **Dialogs.** A result is a `std::optional<R>`; nothing stands for `null`. A result converter gets a
  `const std::optional<ButtonType>&`.  A `Dialog` is an object with an owner, usually a local variable; destroying it
  closes it. A dialog made with `std::make_shared` keeps itself alive from `show()` until it is closed. As in JavaFX, a dialog with an
  owner appears in the middle of it, and one without in the middle of the screen, a third from its top.
- **Dates.** `java.time.LocalDate` is `std::chrono::year_month_day`, and a value that is not `ok()` stands for `null`. A
  `DatePicker` writes dates as `2024-02-29`, because CNAUI knows no locales; set a `LocalDateStringConverter` with another pattern.
  In JavaFX 21 the field of a `DatePicker` has no padding in the pulse that makes its skin (at `show()`, or when it is added to a
  scene that shows) and gets it in a later one, so a window sized at `show()` is 16 narrower per picker and keeps that size
  (`tools/javafx-probes/DatePickerFirstPulseLab`); CNAUI gives the field its padding from the start.
  Weeks start on Monday, the names of months and days are English, and there is no `Chronology`.
- **Colour picker.** The palette and the dialog for custom colours are CNAUI's own. The dialog does not block the caller.
- **Cells with editors.** A `ComboBoxListCell` and its relatives commit when the popup closes or on Enter. The callback of a
  `CheckBoxListCell` or `CheckBoxTableCell` returns a property, a shared observable or a value, like a cell value factory.
- **Animation.** Interpolators are shared pointers: `Interpolator::LINEAR->interpolate(a, b, 0.5)`. A `KeyValue` takes the property
  itself; a property that is destroyed is left out. Animations and timers belong to the UI thread. One that is made with
  `std::make_shared` keeps itself alive while it runs; any other ends with its owner. `FillTransition` has optional colors in
  place of `null`. There is no `z` and no `RotateTransition.axis`. What animations tell of themselves without time passing is what
  those of JavaFX 21 tell (`tests/unit/AnimationStateTests.cpp`): states, places after `jumpTo()`, durations with cycles and delays,
  the defaults of the transitions, the curves of the interpolators. A fraction outside of 0 to 1 is taken as the nearer end, where
  JavaFX computes on; `getTargetFramerate()` is 0 for "as often as frames come", where JavaFX has 60.
- **Bindings with a converter.** `text.bindBidirectional(number, converter)` takes the converter as a shared pointer. A
  `NumberStringConverter` serves properties of all numeric types. Text that cannot be read sets the default value of the other side, as in
  JavaFX, but without a warning.
- **Formats.** `Bindings::format()` and `asString(format)` take the patterns of `java.util.Formatter` (`"%.1f of %d"`) with the results
  of the locale US, and also those of `std::format` (`"{} of {}"`), which a pattern with braces is taken for. `%d` and `%f` accept a
  number of the other kind, where Java throws. Decimal numbers in a text are written as Java writes them: `3.0`, `1.0E10`.
- **Bindings of one's own** derive from `StringBinding`, `DoubleBinding` and their kin as in JavaFX: the constructor calls `bind()`,
  the class overrides `computeValue()` and may override `onInvalidating()` and `dispose()`; it is made with `std::make_shared`,
  as every binding is owned by a shared pointer. `computeValue()` is `const`. What it does matches JavaFX 21 step by step
  (`BindingSubclassLab`, `ABindingOfOnesOwnBehavesLikeJavaFX`), also where JavaFX is surprising: `unbind()` of one dependency
  stops it listening to all, and `dispose()` does nothing for such a binding. `getDependencies()` is not there.
- **`isNull()` and `isNotNull()`** of an observable value ask for what stands for `null`: a null pointer, an empty optional or an
  empty text. Numbers and booleans have none.
- **Reports of lists and properties** follow JavaFX 21, step by step, in `tests/unit/CollectionTests.cpp`: what a list reports for each
  of its methods, what a filtered and a sorted view report, the order of invalidation and change listeners, lazy bindings and
  properties that are bound in both directions. Two things differ: a text has no `null` apart from the empty text, and
  `subscribe()` with a function without arguments does not compute a lazy value, as `addListener()` does.
- **Collection properties** (`ListProperty`, `SetProperty`, `MapProperty`) tell their listeners what JavaFX 21's tell
  (`tools/javafx-probes/CollectionPropertyLab.java`, `tests/unit/PropertyTests.cpp`): a change of the content reaches the change
  listeners with the same collection as old and new value, the changes of the collection are passed on, and another collection
  in its place is reported as a change of all elements (of each element or key of a set or map). They are no collections
  themselves: their content is reached with `->` (`lp->add("x")`), a change names the collection where JavaFX names the property,
  and the replacement of a bound property's collection is reported when the property computes its value. `valueAt()` and
  `asString()` follow whichever collection the property holds; `bindContent()` returns a subscription, which ends the binding
  where JavaFX has `unbindContent()`.
- **`toString()` of properties and bindings** writes what JavaFX 21 writes (`PropertyTextLab`): `IntegerProperty [bean: …, name:
  count, value: 10]`, `bound, invalid` for a bound property that has not computed its value, `ReadOnlyIntegerProperty [...]` for
  the read-only view of a wrapper, `IntegerBinding [invalid]`. The bean is written as its address, where JavaFX writes its
  `toString()`. `ObservableSet` has `addAll()`, `removeAll()` and `retainAll()` of `java.util.Set`.
- **The order of sets and maps.** An `ObservableSet` and an `ObservableMap` keep their elements and keys sorted (`std::set`,
  `std::map`), so they are walked, written and cleared in that order. JavaFX's `observableSet()` and `observableHashMap()` are hash
  tables, which Java walks in the order of the hash codes: `[two, three, one]` there is `[one, three, two]` here.
- **Roots of scenes** are checked as in JavaFX 21, with its messages (`SceneGraphLikeJavaFX.RootsOfScenes`): null, a node inside
  a scene graph and the root of another scene are refused, also by the constructor. Different: where JavaFX keeps the root
  that it refused, so that the scene and its old root disagree, a scene keeps its old root. A bound root that becomes such a
  node is unbound, as in JavaFX, the refusal is written to the standard error and the scene keeps its old root. The root of a
  scene may be added to another parent, as in JavaFX; it is then in the scene of that parent, and the scene that names it
  as root no longer takes it out of there when it goes away or gets another root. The children of a parent that goes away
  are left as if they had been removed.
- **The toggles of a `ToggleGroup`** can be changed in `getToggles()` as in JavaFX 21 (`ToggleGroupLikeJavaFX.TheListOfToggles`):
  a toggle added there gets the group and leaves its old one, a toggle removed there gets none and, if it was the selected
  one, is no longer selected; a toggle that is there already is refused with the message of JavaFX, unless the whole list is
  replaced. For this the group must be held by a `std::shared_ptr`, which the toggles keep (`std::logic_error` otherwise).
  Different: null and the same toggle twice in one change are refused, where JavaFX takes them into the list and then fails
  or has the toggle twice; a toggle that moves by `setToggleGroup(h)` reports its group once, old → new, after both groups,
  where JavaFX reports old → null while the old group reports and null → new before the new one does.
- **Numbers of floating point** are compared as in JavaFX (`Property.FloatingValuesAreComparedAsInJavaFX`): setting a property
  compares with `!=`, so NaN set again invalidates again and 0.0 does not become -0.0; change listeners and collections compare as
  Java's `equals()`, so they do not report NaN replaced by NaN, `indexOf(NaN)` finds it and 0.0 and -0.0 are different elements. An
  `ObjectProperty<Double>` of JavaFX is invalidated by every new box, even of the same number; here it is a `DoubleProperty`.
- **Extractors.** `FXCollections::observableArrayList<T>(extractor)` reports `wasUpdated()` like JavaFX. The extractor returns a
  `std::vector<beans::Observable*>`, and these observables must live as long as the element is in the list, so the elements are usually
  shared pointers.
- **Lifetime of a stage.** A `Stage` is an object: one that is a local variable or a member is hidden when it is destroyed. One made
  with `std::make_shared` keeps itself alive from `show()` until it is hidden, as a showing window of JavaFX is not collected.
- **Close requests.** `stage.fireEvent(WindowEvent(stage, WindowEvent::WINDOW_CLOSE_REQUEST))` closes the window unless a handler consumes
  the event, as in JavaFX. The first argument is not used: the window that the event is fired at is its source.
- **A window that was never shown** has `NaN` as its place and size, as in JavaFX; a place that the program sets is kept when
  the window shows, also 0, 0, and a window without one is put in the middle.
- **Events of windows** come in the order of JavaFX 21 (`tests/unit/StageEventTests.cpp`): a window counts as showing from its
  `WINDOW_SHOWING` on and as hidden from its `WINDOW_HIDING` on, and the listeners of `showingProperty()` are told last. A stage or
  popup that a window owns is hidden with it and stays hidden when the owner shows again. `Popup::show(owner)` with an owner that is
  not showing does nothing.
- **What new objects tell.** The values that a new object of JavaFX 21 tells through its getters are in
  `tests/data/javafx-defaults.txt` (7000 values of 174 classes); `tests/unit/DefaultsTests.cpp` compares those that the
  descriptions for FXML can read, about 2400, and the tests `tests/unit/Getters*Tests.cpp`, which
  `tools/gen_defaults_test.py` writes from that file, call the getters of 160 classes themselves (1400 values; a value that
  the classes share is asked of a few of them). What differs on purpose is in `tests/unit/GettersKnown.cpp` with the reason: a
  control has its skin from the start and so knows its baseline, an axis has the scale 1 before it is laid out, the fill of
  `SnapshotParameters` is white where JavaFX tells `null`. Different on purpose: an axis without a chart is at the bottom, where JavaFX tells `null`; `Spinner` and `DatePicker` are
  not `focusTraversable`, because the text field inside has the focus; a text is empty where JavaFX has `null`. A `ContextMenu`
  does not consume the click that closes it, as in JavaFX; the menus that a `MenuButton` or a table opens for itself do, so that
  a click on the button closes the menu.
- **The clipboard** gives back what JavaFX 21 gives back (`tests/unit/ClipboardTests.cpp`): a content that is set replaces
  everything and is copied, an empty content clears the clipboard and tells `false`, a clipboard without files tells an empty
  list. A `ClipboardContent` has the functions of the map that it is in JavaFX (`size()`, `containsKey()`, `get()`, `keySet()`,
  `remove()`, `clear()`). Different on purpose: `putString()` and its like return the content, so that they can be chained,
  where JavaFX returns `true`; a `DataFormat` may be made more than once with the same identifiers, where JavaFX throws; a
  value of the wrong kind is read as an empty one, where JavaFX throws a `ClassCastException`.
- **The state of a graphics context** is that of JavaFX 21 (`tests/unit/CanvasStateTests.cpp`): the defaults, the values that
  are refused (a line width or a miter limit that is not above 0, dashes with a negative length, an offset that is no number),
  dashes of an odd number of lengths taken twice, what `save()` and `restore()` keep, and a path that lies where it was made.
- **Sizes of images** are those of JavaFX 21 (`tests/unit/ImageSizeTests.cpp`): a wanted size counts in whole pixels, less than
  half a pixel or a negative number is no wish, `getRequestedWidth()` tells what was asked; an image from a URL alone is not
  smooth; a viewport without a width or a height is none; an `ImageView` of an image that could not be loaded still has the
  fit size that was set. Different: a plain path is taken as well as a URL, where JavaFX wants a scheme.
- **Properties of style sheets.** Of the 175 properties that the nodes of JavaFX 21 list (`getCssMetaData()` of every node with
  its skin), these are not read here: `-fx-skin`, `-fx-use-system-menu-bar` and the third dimension
  (`-fx-scale-z`, `-fx-translate-z`). `-fx-cell-size` works as measured in JavaFX (`tests/unit/CssPropertyTests.cpp`): the cell
  of a list is at least that large, the row of a table exactly that high, the cells of trees and tables do not look at it, and
  a fixed cell size wins.
- **The selection of a tree table** ends when the tree table gets another root, as in JavaFX and as in a tree. An item inside
  a collapsed item that is selected is told as the selected item without a selected row, in JavaFX and here; a `TreeView`
  shows such an item (`SelectionLikeJavaFX.ATreeTable`).
- **Lengths of style sheets.** As measured in JavaFX 21, a length in `em` or `ex` is rounded to tenths of a pixel, also the
  size of a font; the other units are not rounded. So the padding of a button is 4.3 and 8.7 with a font of 13 pixels, as in
  JavaFX.
- **The parts of a progress indicator** are those of JavaFX 21 with its geometry (`IndicatorTickLab.java` and the others
  among the probes, `PublicSkins.AProgressIndicatorHasThePartsOfJavaFX`): a circle, a pie, a tick and the percentage, or a
  ring of twelve dots that turns once in 3.9 seconds and lights up its dots one after another; the colours are CNAUI's and
  the tick a figure of CNAUI's own. `-fx-indeterminate-segment-count` and `-fx-spin-enabled` work as measured
  (`IndicatorSegmentsLab.java`): fewer segments take the first of twelve places and make the ring smaller, more have no
  place; without spinning nothing moves. The turning indicator wants the size of its dots unturned (51.96 by 52.5);
  JavaFX tells the size of the ring as it is turned at the time (51.96 by 52.73 or 52.73 by 52.5).
- **The height of a text node.** As in JavaFX the text node of a labelled control is placed by its baseline, its `layoutY`
  the baseline (`TextOriginLab.java`, `PublicSkins.TheTextOfALabelIsPlacedByItsBaselineLikeJavaFX`). Its bounds are the
  height of the line in CNAUI's measure of a text node (15.13 with DejaVu Sans of 13 pixels, the top 0.93 below the top of
  the line); JavaFX rounds the parts of the line of a text node to whole pixels (16, the baseline 13 below the top), as
  CNAUI does for the line of a control.
- **Controls that hold something** have the sizes of JavaFX 21 with the same font (`tests/unit/FilledSizeTests.cpp`, 28
  controls with the sizes of some of their parts): a button with a graphic, a wrapped label, lists, trees and tables with
  rows, tabs, tool bars, menu bars, button bars and more. The text of a control is centred on the height of its capital letters, as measured in JavaFX for
  many sizes of several fonts: a line is as high as the capital letters and twice what is below the baseline, the baseline
  is below the capital letters and once that, and every part counts in whole pixels, a quarter of a pixel being enough for
  the next one (16 and 13 with DejaVu Sans of 13 pixels, 14 and 11 at 10, 25 and 20 at 20). A row of a list or of a tree is as high as what
  it shows (22), a row of a table 24, the heading of a table 26. Named in the test as different: the width of a table column,
  some least sizes.
- **Insets that are no whole pixels.** As measured in JavaFX 21 (`tests/unit/LayoutSnapTests.cpp`), a `Region`, a `Pane`, a
  `StackPane`, a `BorderPane` and a `FlowPane` count their insets as they are when they tell their sizes, while `HBox`, `VBox`,
  `GridPane`, `AnchorPane`, `TilePane` and the skins of controls round them to whole pixels; an `AnchorPane` rounds its anchors.
  A pane with `snapToPixel` off counts its padding, its children and their places as they are, as in JavaFX; the lines of a
  label stay whole pixels high also then (`LayoutSnapLikeJavaFX`). The circle of a radio button does not snap to pixels in
  JavaFX, so a radio button is 17.2 high at 13 where a check box is 17.5.
- **Sizes of controls.** With the same font, 38 of the 39 controls that were measured have exactly the preferred and the
  minimal size of JavaFX. `PublicSkins.SizesOfJavaFX` compares all of them to a hundredth of a pixel and names the one that
  differs, the height of the turning `ProgressIndicator`, for which JavaFX tells the size of its ring as it is turned.
  A table can become as small as its insets and its header, which is as narrow as its hidden button for the columns and at
  least `-fx-size` high (2em, as in JavaFX), and while its placeholder shows, as that and a pixel more each way
  (`PublicSkins.TableMinimumLikeJavaFX`). A choice box is as wide as the
  text of its value with its button or as the menu of its items, whichever is wider, and wants 50 without items
  (`PublicSkins.ChoiceBoxSizesLikeJavaFX`); JavaFX measures that menu with its default font, so its width depends on the
  machine there, while CNAUI's default font is always DejaVu Sans 13. A combo box wants the width of its list: the value
  with the button, or the widest item in a cell of a list with the insets of the list and 30 pixels more, whichever is wider
  (`PublicSkins.ComboBoxSizesLikeJavaFX`, 32 boxes at four sizes of the font). The button of a combo box, a date picker or a
  colour picker counts its padding in whole pixels and its arrow rounded up; the calendar of a date picker is as large as
  its padding in whole pixels (7 to 15 at 9 to 20 pixels). A colour picker is as wide as its label with the longest name
  that it shows, whatever colour it has; it names the 30 colours that JavaFX 21 names (Black, Dark Magenta, Light Yellow,
  Medium Blue, ...) and writes every other colour, and a named one that is not opaque, as `#rrggbb`
  (`PublicSkins.ColorPickerLikeJavaFX`, 152 colours). A labelled control without text is a line high, also
  at least. A scroll pane
  can become 36 by 36 and wants 100 by 100 with nothing in it; a menu bar can become as narrow as its titles cut to their dots. A combo box is at least 50 wide, the row of tabs wants 15 more than its tabs, a progress indicator
  is as wide as the text "Done" (which it shows at 100 %) or 51.96 by 52.5 when its progress is not known, a scroll bar is 15
  thick and 14 inside a scroll pane or a list.
- **Context menus** have the sizes of JavaFX 21, and their rows the parts of JavaFX at the same places
  (`Menus.SizesOfContextMenusLikeJavaFX`, 15 menus at 9, 13 and 20 pixels): a `.left-container` for the mark of a check or
  radio item, a `.graphic-container`, the `.label` and a `.right-container` with the arrow of a submenu or the
  `.accelerator-text`. The rows share columns, each as wide as its widest part rounded up; the mark takes no room. An empty
  menu is not shown at all, where JavaFX shows a window of 0 by 0. A selected item has the pseudo class `:checked`, not the
  style class `selected` of JavaFX.
- **What styled nodes tell.** `tests/data/javafx-styled.txt` holds what the nodes of JavaFX 21 tell once they are in a scene and
  its style sheet has been applied; the tests `tests/unit/Styled*Tests.cpp` compare 1400 of these values. What differs is in
  `tests/unit/StyledKnown.cpp` with the reason: the colours are those of the own style sheet of CNAUI; the cells of trees and
  tables have the padding that makes their rows as high as those of JavaFX with a font whose lines are lower; some paddings are
  at the control where JavaFX has them at a part inside; a tab has no fixed height.
- **What setters keep.** `tests/data/javafx-setters.txt` holds what the getters of JavaFX 21 tell after their setters were given
  numbers, also negative ones, large ones and `NaN`; the tests `tests/unit/Setters*Tests.cpp`, which
  `tools/gen_setters_test.py` writes from that file, do the same here (2100 values). JavaFX limits or refuses very little, and so
  does CNAUI: the value of a `Slider` stays within its limits, a `majorTickUnit` that is not above 0 and a negative
  `prefColumnCount` or `prefRowCount` throw `std::invalid_argument`, the page of a `Pagination` is not below 0, the `minWidth`
  of a table column and the `tickLength` of an axis are not below 0, a step of a transition that is no number is 0. Different
  on purpose: a `FloatMap` refuses a size that is not from 1 to 4096 (`tests/unit/SettersKnown.cpp`).
- **What an FXML document may set.** `tests/data/javafx-writable.txt` names the setters, lists and static setters of every class
  of JavaFX 21; `tests/unit/FxmlCoverageTests.cpp` holds each of them against the descriptions for FXML and names those that a
  document cannot set here, with the reason: the third dimension, objects that only a program makes (factories, selection models,
  converters, skins), lists that are only read, and the maps of properties other than that of a node. Dialogs, choosers and
  cells are made by programs, not by documents. A `Spinner` takes `<valueFactory>` with a
  `SpinnerValueFactory.IntegerSpinnerValueFactory` or `DoubleSpinnerValueFactory`, or `min`, `max`, `initialValue` and
  `amountToStepBy` as its own attributes.
- **The scene graph** follows the rules of JavaFX 21 (`tests/unit/SceneGraphTests.cpp`): a node is at one place only, among the
  children of one parent, as the root of one scene or as the clip of one node, and anything else throws `std::invalid_argument`;
  a node that is added to another parent leaves the first one and tells of its parent before its scene; a clip is in the scene of
  its node; what is inside a node hears that it is disabled before the node itself. The focus goes as in JavaFX too: the scene
  tells its new focus owner before any listener hears of the change, the node that lost the focus is told first, then the one
  that got it, then the listeners of `focusOwnerProperty()`; a focus owner that is disabled, hidden or removed keeps the focus
  until the next frame, which gives it to the next node (after a removal to the first one), so a node that is put elsewhere in
  the scene within a frame keeps the focus; a scene without a focus owner looks for one when a node is enabled or shown.
  Different: inside the listener of the node that lost the focus, the node that gets it does not tell `isFocused()` yet;
  `setRoot(nullptr)` throws and leaves the scene as it was.
- **`Node::toString()`** writes a node as JavaFX does: `Button[id=ok, styleClass=button primary]'OK'`, and for a node without an
  identifier `Label@1f3a[styleClass=label]'x'`, where the number tells it from other nodes. Shapes and texts are written in the
  same way; JavaFX writes their geometry and paints instead (`Rectangle[id=rect, x=0.0, y=0.0, width=10.0, ...]`).
- **Tasks.** A `Task` is made with `std::make_shared` and started with `std::thread([task] { task->run(); })`. C++ cannot interrupt
  a thread, so `cancel()` only sets a mark: `call()` must ask `isCancelled()`. The exception is a `std::exception_ptr`. `Task<void>`
  stands for `Task<Void>`. The `source` of a `WorkerStateEvent` is an `EventTarget*`. An overridden `succeeded()` or `failed()` of a
  `ScheduledService` must call that of the base class. Its running state changes before the event, not after it. A `Task` that has
  finished forgets its event handlers, which could not run again; so a handler may refer to its task.
- **Sounds.** `AudioClip` reads files, not `http:` addresses. CNA has one position for a sound, so `balance` and `pan` are added; `rate`
  works from 0.5 to 2. Between the repetitions of a `cycleCount` can be a gap of a frame; `INDEFINITE` has none. Clips belong to the UI
  thread.
- **Music.** A `MediaPlayer` plays the sound of a `Media` (WAV, Ogg, FLAC, MP3, as CNA can), with the states, the events and their
  moments as in JavaFX: ready a moment after it was made, `PLAYING` also at the end of the media, `onEndOfMedia` and `onRepeat` for
  every cycle. CNA has one player of music, so only one `MediaPlayer` sounds at a time: playing another one stops the first, and in
  a game the music of the game and a `MediaPlayer` take the player from each other. `seek()` only goes back to the beginning. There
  is no rate, balance, start or stop time, marker event or equalizer, and no video: `MediaView` does not exist, see
  [decision 12](../decisions/0012-media-and-web.md). A player is made with `std::make_shared` or as a member and stops with its object,
  as a player of JavaFX stops when it is collected.
- **The spectrum** (`AudioSpectrumListener`) is made as JavaFX's was seen to be made (`SpectrumLab.java`,
  `AudioClips.TheSpectrumOfAMediaPlayerLikeJavaFX`): the bands from 0 to half the rate of the samples, the magnitudes of a
  Hamming window of 2·(bands − 1) samples in decibels, within 0.1 dB of JavaFX's for the same sound, after the volume. It
  differs where CNA's player differs: the samples are those of all that CNA mixes, at the rate of its mixer (often 48000 where
  the file has 44100, which moves the bands), and only the last 256 samples are kept, so that more than 129 bands see fewer
  samples. The listener hears on the steps of the interval of the playback, as often as frames come; JavaFX's first
  timestamp is 0.046 s and its steps follow from there. A new interval counts at once, where JavaFX keeps the old one while
  it plays, and the arrays have as many values as there are bands, where JavaFX keeps arrays of 128 values after a change to
  64 bands.
- **3D in FXML.** Shapes, `PhongMaterial`, the four lights, both cameras, `SubScene` (with its arguments `root`, `width`,
  `height`, `depthBuffer` and `antiAliasing`), `Point3D` and the axes of `Rotate` are known to FXML, as are the z values, the axis of
  rotation and the depth test of nodes and the camera of a scene (`Fxml.ThreeDimensionalTypes`). Not known: `TriangleMesh`, whose
  arrays are not lists.
- **Charts in FXML.** The axes decide about the types: a `CategoryAxis` has `std::string`, a `NumberAxis` has `double`, so that a chart is for
  example a `LineChart<std::string, double>`; axes of an application cannot be used there. Values of `XYChart.Data` are converted to that
  type, while JavaFX leaves them texts. `PieChart.Data` can be used, which JavaFX's FXML cannot make.
- **FXML.** C++ has no reflection, so controllers and own classes are described in code:
  `reflect::TypeRegistry::add<Controller>("app.Controller").field("name", &Controller::name).method("save", &Controller::save)`; see
  [decision 11](../decisions/0011-described-types-for-fxml.md) and `examples/fxml`. `getController<T>()` and `load<T>()` return shared
  pointers. The root node owns the controller; a controller that holds the root uses a `std::weak_ptr`, or neither is
  ever freed: the loader writes a warning to the standard error output when a field that owns its object gets the root. Tables, lists and other
  templates get their type from the field with the same `fx:id`, whose class needs `#include <CNAUI/fxml/ControlTypes.hpp>`; a
  `TableView` needs such a field. Locations are file paths instead of URLs, and a `ResourceBundle` is one UTF-8 `.properties` file
  without a choice by locale. As in JavaFX, a controller gets the location and the texts of its document in fields named
  `location` (a `std::string`, described with `.field("location", &Controller::location)`) and `resources` before
  `initialize()`. In `${...}`, an unknown property is an error; JavaFX takes it as `null`. An expression may name an `fx:id` that
  follows later in the file; JavaFX fails there. A property that `${...}` sets is kept equal to the expression, but `isBound()` is
  false and it can still be set. Not supported: `fx:copy` and factories other than those of `FXCollections`. No script runs,
  as in JavaFX 21 by default (`FxmlScriptLab`): `<?language javascript?>` fails with "JavaScript script engine is disabled.",
  `fx:script` and a script as an event handler fail with the words of JavaFX.
- **Drag and drop** works between all windows of the application. Where two of its native windows overlap, the one that was
  used last counts as the upper one. Of other applications only files are received: they arrive as one
  drop at the last known place of the pointer, without `DRAG_OVER` on the way, and nothing can be dragged out. `DRAG_DONE` has no transfer
  mode if the target did not call `setDropCompleted(true)`, as documented; JavaFX on Linux reports the accepted mode. `TransferMode` is a
  class, so a `switch` uses `TransferMode::Copy` and so on. A `Dragboard` lives as long as its gesture.
- **Clipboard.** With the windows of SDL (the CNA adapter), text, HTML, RTF, a URL, files and images are exchanged with other
  applications in the MIME types in which JavaFX 21 exchanges them on Linux (`tools/javafx-probes/ClipboardExchangeLab.java`,
  `tests/unit/ClipboardTests.cpp`, `tests/integration/SystemClipboardTests.cpp`): text under the names of text of X11, files and a URL
  in one `text/uri-list` (escaped as JavaFX escapes paths), RTF offered but not read from others. Different: an image is offered as
  PNG and BMP alone, where JavaFX offers every type that GTK can write (JPEG, TIFF, icons); a format of the application's own is
  not offered, where JavaFX offers it as a serialized Java object; a `text/uri-list` with comments and web addresses besides files
  gives the files and the first web address, where JavaFX fails with an exception inside; `getContentTypes()` of what another
  application offers lists the formats of `DataFormat` alone, where JavaFX adds one for each MIME type. Without SDL only plain text
  is exchanged, and the other formats can be read back by the same application. A `DataFormat` may be created twice.
- **Transforms** are two-dimensional. `Node::getLocalToSceneTransform()` and `getLocalToParentTransform()` return a `Matrix`, an immutable
  value with the same getters as `Transform`; `Affine` is the adjustable transform of JavaFX.
- **Images** are loaded at once, also with `backgroundLoading`. Snapshots are drawn by the processor at one pixel per unit; the variants
  with a callback need the parameters or the image to be given. Pixel arrays are spans of `std::uint32_t` (ARGB) or bytes.
- **Windows.** `requestFocus()` also raises a window. The size limits, `alwaysOnTop`, `opacity` and the largest of the `icons` of a stage with a
  native window are those of that window while CNA's platform is SDL3; elsewhere the limits hold only for sizes set by the application.
  `toBack()` works for the stages inside a native window only. A maximized stage fills its whole monitor, panels of the desktop included.
  A `TRANSPARENT` stage has no frame but is opaque. A dialog appears in the middle of the monitor, not of its owner. The render scale
  cannot be changed. On Wayland, which an application uses only when the user asks for it, windows cannot be placed.
- **Skins of popups.** `Skin` belongs to a `Control`. The skin of a `PopupControl` is a `PopupSkin` with `getNode()` and `dispose()`; a
  class derived from it takes the place of `Skin<PopupControl>`. `getStyleableNode()` has the identifier, style and style classes of the
  popup. With `setPrefSize()` and the like the popup really gets that size; in JavaFX the skin has to see to it.
- **Node orientation.** Mirroring works as in JavaFX. In a mirrored `ScrollPane` a sideways wheel or finger moves the content in its own
  direction, whereas JavaFX moves it in the opposite one. `Text::rangeShape()` and the like return the place where the letters are seen.
- **Touch.** Fingers on a touch screen send touch, scroll, zoom, rotate and swipe events; touch pads arrive as a wheel. Gestures end with
  the last movement: there is no inertia, and `isInertia()` is always false. The thresholds at which gestures begin are CNAUI's own.
  `TouchPoint::getTarget()` and `getGrabbed()` are nodes, `nullptr` for the scene. SDL also turns the first finger into a mouse; CNA
  does not mark those mouse events, so `isSynthesized()` is always false.
- **Input.** A wheel sends `SCROLL` only, without `SCROLL_STARTED` and `SCROLL_FINISHED`, which come from fingers. The result of
  `getPickResult()` is computed when it is asked for. CNA does
  not tell whether Caps Lock is on, so `Platform::isKeyLocked()` is always empty. Of `InputMethodRequests` only `getTextLocation()` is used.
- **`cache` and `cacheHint`** of a node have no effect, because pictures of letters, shapes and layers are always kept.
- **Charts.** `Number` is `double`: a `LineChart<Number, Number>` becomes a `LineChart<double, double>` with two `NumberAxis`. Series and
  data are shared pointers. Changes appear at once; `animated` has no effect. The bubble radius is an extra value of type `double` or `int`.
  Points outside a fixed range are cut off at the edge of the plot. Automatic ranges follow JavaFX's rule (see "Sliders and axes").
  A chart of its own derives from `XYChart<X, Y>` as in JavaFX and overrides `seriesAdded()`, `seriesRemoved()`, `dataItemAdded()`,
  `dataItemRemoved()`, `dataItemChanged()`, `layoutPlotChildren()` and `updateAxisRange()`; it makes the nodes of its series and
  data, CNAUI's base makes none (`AChartOfItsOwnMakesItsNodesInTheHooksLikeJavaFX`). Different: the hooks are called when the chart
  next lays out or is asked for a node, not while the list is changed; a removed node leaves the plot when its hook returns, so that
  a fading out must keep the node itself; `getDisplayedSeriesIterator()` and `getDisplayedDataIterator()` give lists to go through;
  `getCurrentDisplayedXValue()` and its kin give the values, and their setters and `removeDataItemFromDisplay()` are not there, as
  nothing moves over time. A new chart of its own has an empty list of data, JavaFX's `XYChart` has none until `setData()`
  (`CustomLegendLab`). The legend symbol of a scatter chart lacks the class `data0` that JavaFX gives it.
- **Fonts in CSS.** A part such as `-fx-font-size` from a weaker style sheet does not change a font set as a whole by a stronger one. Within
  one origin the parts always win; JavaFX also compares the specificity of the rules.
- **Skins.** The skins of the package `skin` can be derived from: `slider->setSkin(std::make_shared<MySliderSkin>(*slider))`, where `MySliderSkin`
  overrides `layoutChildren()` or the `compute` functions and may add children. What JavaFX has as protected parts of a skin, such as the
  highlight of a text field or the cells of a table row, is internal here. The rows of a table get the internal skin of a row, not a `TableRowSkin`.
  Listeners registered by a skin take no argument. A skin measures through `computePrefWidth(height, top, right, bottom, left)` and the like, as in JavaFX.
- **Shapes of regions.** A border on a region with a shape has one color, width and style all around. `cacheShape` and `opaqueInsets` exist
  but have no effect.
- **Borders.** `BorderStrokeStyle` is a class, as in JavaFX. `BorderRepeat.ROUND` takes the number of pieces that needs the least scaling.
  Widths in percent are drawn as computed; JavaFX draws them one pixel wide. Dashes meet a little differently at corners whose sides have
  different styles.
- **Text** is as wide as in JavaFX with the same font (measured with `KernLab.java` among the probes): pairs of letters are
  not moved together and letters are not joined, so a text is as wide as its letters one after another. `fontSmoothingType` has no effect: letters
  have shades of gray. `LOGICAL_VERTICAL_CENTER` gives the same bounds as `LOGICAL`. `FontWeight.findByName()` returns an
  empty `std::optional` for unknown names.
- **Mnemonics** are the letters A to Z and digits, and only the left Alt key triggers them, because the right one types characters on
  many keyboards. A `CheckBox` or `ToggleButton` is toggled by its mnemonic; JavaFX only sends the `ActionEvent`. Underlines are shown
  while Alt is held.
- **Menus.** A `MenuBar` is always in the window; there is no `useSystemMenuBar`.
- **Effects** are shared pointers: `node->setEffect(std::make_shared<DropShadow>())`. Their pixels differ from JavaFX by a few steps of 255.
  A `Light.Point` is relative to the content, as measured. After changing the samples of a `FloatMap`, set it again. See [rendering](../architecture/rendering.md) for the cost.
- **Blend modes.** `Node::getBlendMode()` is an empty `std::optional` in place of `null`. Colors match JavaFX within rounding, except that
  a translucent node with `ADD` is brighter where the sum of the colors is above the maximum: the graphics device adds first and cuts off then. Of the embedding
  game nothing can be read, so in an overlay the modes other than `ADD`, `MULTIPLY` and `SCREEN` only blend with what the scene itself painted.
- **Canvas.** The commands are kept, so a canvas stays sharp at any scale. What needs pixels turns everything drawn so far into an image:
  `applyEffect()` and drawing with an effect with the resolution of the window, a `PixelWriter` with one pixel per unit. `getEffect()` returns
  the effect itself, not a copy; changing it does not change what is drawn already.
- **Cursors** are values: `node->setCursor(ImageCursor(image, 4, 4))`. A node without a cursor has `nullptr`, as in JavaFX; for a `switch` use
  `cursor.value()`.
- **Combined shapes.** `Shape.union()` is `Shape::union_()`, because `union` is a C++ keyword. The results of the three operations have
  many short lines where JavaFX keeps the curves.
- **Texts of values.** `toString()` of points, insets, boxes, colors, gradients, durations, key combinations and transforms gives what
  JavaFX writes, and `valueOf()` reads what it reads, with these differences. `Rectangle2D` is the same class as `BoundingBox`: it
  writes itself as one, rectangles that only touch intersect, and a negative size is an empty box, not an error.
  `Paint.valueOf()` refuses a gradient stop whose position is not a percentage even in a gradient measured in pixels, where
  JavaFX takes the length as a share of the gradient's length (`from 0px 0px to 0px 100px, red 30` puts red at 30%).
  `KeyCombination::valueOf()` also takes the names of the enumerators ("PAGE_UP") and "Escape", "Control" and "Cmd", which JavaFX
  reads as characters that no key types or refuses; a combination of the key `UNDEFINED` is "no combination", where JavaFX has
  `null`. A quarter turn is exact, where JavaFX has numbers such as 6.1e-17. A concatenation of transforms of different kinds is an
  `Affine`, where JavaFX sometimes finds a `Scale` with a pivot for the same matrix. `Color::web("hsl(...)")` reads hue, saturation
  and brightness, as JavaFX does in spite of the name.
- **Fonts.** The default font is DejaVu Sans at 13 pixels on every system; its family is "System" and its name "System Regular", as
  in JavaFX. Of the faces of a family the one of normal width is taken before a condensed or extended one. `Font(name, size)`
  takes the name of a family or the full name of a font.
- **Scrolling.** A notch of the wheel, an arrow key, Home, End and a click on the track of a scroll bar scroll a `ScrollPane` as far
  as in JavaFX. Page Up, Page Down and the space bar move like a click on the track; in JavaFX they move no further than an arrow
  key.
- **Selecting cells of a table with the keyboard.** The first cell has the focus at first, and Shift with an arrow key selects the
  rectangle between the cell where it began and the focused one. JavaFX begins without a focused cell, selects all cells of the first
  row with the first Down, and switches cells on and off along the way of the focus. Selecting rows is as in JavaFX.
- **Cells that are edited with a combo box or a choice box.** The box has the focus while the cell is edited, so that the keyboard
  chooses in it. In JavaFX the table keeps the focus, and the arrow keys move its selection.
- **Accessibility.** `setAccessibleText()`, `setAccessibleHelp()`, `setAccessibleRole()` and `setAccessibleRoleDescription()` keep
  their values, the nodes have the roles of JavaFX, and `queryAccessibleAttribute()` and `executeAccessibleAction()` answer and act
  inside the program. No reader of screens is told anything, because CNA has no way to the accessibility of a platform, and
  `notifyAccessibleAttributeChanged()` therefore does nothing. An answer is a `std::any`, empty for `null`; the values of JavaFX's
  variable arguments are given in braces: `executeAccessibleAction(AccessibleAction::SET_VALUE, {70.0})`. `CHILDREN` is a
  `std::vector<NodePtr>`, `PARENT` a `Parent*`, `SCENE` a `Scene*`. What is answered so far: the attributes of every node and parent,
  and those of labels, buttons, toggles, check boxes, hyperlinks, sliders, scroll bars, progress indicators, titled panes, text
  inputs, spinners, combo boxes, date pickers, scroll panes and paginations, the counts of lists, tables, trees and tab panes, and
  index, selection, level and text of their cells. A view does not hand out its cells, scroll bars or header, menus answer as plain
  nodes, and `LABELED_BY` is not answered. `AccessibleAttribute` is a class in the way of
  [decision 14](../decisions/0014-enumerations-with-methods.md), so that `AccessibleAttribute::ToggleState` exists. `BLOCK_DECREMENT` of a scroll bar goes down by a block; in JavaFX 21 it goes up.
- **Accelerators of a context menu.** They are in the scene of the control for as long as the control has the menu, as in JavaFX,
  also after the same menu was taken away and set again, where JavaFX leaves them out until the control enters a scene anew.
- **Parts of skins.** The nodes of the skins carry the style classes of JavaFX 21's where CSS reaches them
  (`tools/javafx-probes/SkinTreeLab`, `PublicSkins.PartsThatSelectorsReachLikeJavaFX`): the title, arrow and text of a
  `TitledPane`, the label and arrow of a `MenuButton`, the parts of a `ProgressIndicator` and its twelve segments, the arrows of a
  `Spinner`, the flow, clipped container and sheet of a list. A text field draws its text, caret and selection in one node of the
  class `content`, where JavaFX has a `Text` of the class `text` and paths: `lookup(".text")` on a text field finds nothing. JavaFX
  binds the fill and font of that `Text` to the control, so CSS cannot style it there either.
- **Button bars.** A `ButtonBar` places its buttons and gaps as JavaFX 21 does (`tools/javafx-probes/ButtonBarGapLab`,
  `PublicSkins.ButtonBarGapsLikeJavaFX`): gaps next to each other are one, gaps at the end go and at the start unless big, a big
  gap takes the width that is left, and without one the buttons stand in the middle; a button whose kind has no letter in the
  order stands with the others. JavaFX puts a region into each gap; CNAUI leaves the room empty, so the container holds the
  buttons alone.
- **Combo and choice boxes whose items change.** CNAUI follows JavaFX 21 where JavaFX ends in a consistent state
  (`tools/javafx-probes/ComboItemsLab`, `ComboEditorLab`, `PublicSkins.ItemsChangeUnderAComboAndChoiceValueLikeJavaFX`): a combo
  box whose selected item goes selects the one before, a choice box keeps the value unselected and drops it when its last item
  goes with it, and other item lists keep or drop the value as JavaFX does. It does not take over JavaFX's other states: replacing
  the selected item with `set` keeps the old value at an index that now shows the new item, `set` of the same item or `setAll` with
  the value among the new items drops the value but may keep the index, and `setAll` without it can leave the index past the end.
  In CNAUI the selection and the value stay consistent: a replaced item becomes the value, and items that keep the value keep it
  selected. The editor of a combo box shows the value whenever the box becomes editable; JavaFX does so only the first time.
- **Tabs and their selection.** Tabs report selection changes as in JavaFX 21 when they are selected, added, removed and moved by
  code (`tools/javafx-probes/TabEventsLab`); a tab removed by code is not closed. `clearSelection()` of a tab pane deselects its
  tab; JavaFX empties the selection model but leaves the tab selected without telling, so that after `select(b)` two tabs are
  selected there.
- **Keyboard in a menu bar.** F10 lights the first menu, the arrow keys go through the menus, items and submenus, disabled
  items are marked, Home and End do nothing, Escape closes one level, as in JavaFX 21 (`tools/javafx-probes/MenuKeysLab`). F10
  and Down then open the lit menu with its first item marked; JavaFX did so the first time in the probe and marked nothing the
  last time, after other menus had been used, which CNAUI does not copy.
- **Focus of cells.** The cell that the focus model of a list, tree or table marks has `:focused` whether or not the control has
  the keyboard, as in JavaFX (`tools/javafx-probes/PseudoClassLab`). JavaFX makes that cell a focused node, so it and its control
  also say `:focus-within` while another node has the keyboard; in CNAUI `:focus-within` follows the keyboard only.
- **Text bounds.** The layout bounds and baseline of a `Text` with wrapping widths, line spacing, alignment, tabs, newlines and the
  bounds types `LOGICAL` and `VISUAL` are JavaFX 21's (`tools/javafx-probes/TextLayoutLab`). `LOGICAL_VERTICAL_CENTER` is laid out
  as `LOGICAL`: JavaFX uses whole-pixel ascents and descents of its own there (13 and 3 for DejaVu Sans at 13, 20 and 5 at 20, 39
  and 10 at 40: `VerticalCenterLab`), which neither the font's tables nor FreeType's hinted metrics give.
- **Trees whose items go.** The selection of a tree goes where JavaFX 21 puts it (`tools/javafx-probes/TreeRemoveLab`,
  `PublicSkins.TreeRemovalsMoveTheSelectionLikeJavaFX`): a removed selected item hands it to the row before, a removed branch
  with the selection inside to the row that takes its place, and to nobody if none does. CNAUI's focus goes with the selection;
  JavaFX often leaves the focus at its number while rows come and go above it, and keeps the selected number for an item that
  has gone when a branch above it goes (selected index 5, item null). Clearing the children of an item whose child is selected
  selects that item in CNAUI and the root in JavaFX.
- **Spinners that wrap around** go round the values cyclically: from 2 in 0..10, `decrement(25)` gives 10. JavaFX 21 does not
  (`tools/javafx-probes/SpinnerWrapLab`): steps past the end can land on the same value twice or stay at the first value (3..7
  gives 3 again and again, `increment(19)` and `increment(20)` from 0 in 0..10 both give 0, a double factory stays at 0.0 after
  passing the end). Otherwise a spinner edits, commits, cancels and steps as in JavaFX (`SpinnerEditLab`); an `int` spinner has
  no null value, so an empty editor commits 0 where JavaFX commits null. Without a value factory `increment()` and
  `decrement()` throw `std::logic_error` (JavaFX's `IllegalStateException`); the arrows and keys then do nothing, where JavaFX
  reports the exception and goes on.
- **Scroll panes.** The values, their ranges and the content size follow JavaFX 21 (`tools/javafx-probes/ScrollPaneValueLab`,
  `ScrollFitLab`): a value stays within its least and greatest (the least wins when it is above the greatest), it goes to its
  least when the content fits in that direction, and fitting gives the content the viewport's size within the content's least
  and greatest. The viewport bounds follow the values at once; JavaFX moves their corner only when sizes or ranges change, and
  computes it from the value divided by the range without taking the least off. After fitting is switched off and on again
  JavaFX leaves the content at its old size; CNAUI fits it again.
- **Split panes.** Dividers are placed as JavaFX 21 places them (`tools/javafx-probes/SplitTabLab`, `SplitRemoveLab2`): a divider
  moved before the one after it stays where it was, dividers that overlap push the later ones on, and when an item goes the last
  divider goes and the one at the item's place starts again at the middle. One case differs: removing the first item of five with
  dividers at 0.1, 0.3, 0.5, 0.7 gives 0.485, 0.500, 0.515 in JavaFX and 0.500, 0.515, 0.530 in CNAUI.
- **Robot.** `scene::robot::Robot` moves the mouse, presses keys and reads pixels inside the application only: its events reach the
  windows of CNAUI as if the user had made them, the pointer of the desktop stays where it is, and a picture shows the windows of the
  application on black. A letter, a digit or the space is typed as well as pressed.
- **Screens.** `Screen::getVisualBounds()` leaves out the panels and docks of the desktop where SDL tells of them, and a maximized
  primary stage fills that area. A stage in full screen keeps the resolution of the monitor. `getDpi()` is 96 times the scale of
  the display, as SDL knows no physical size of a monitor; JavaFX reads it from the window system (95.0 for an Xvfb of 1280x1024).
  A stage that the application has not placed, the primary one too, is centered across and a third of the free height down,
  as in JavaFX (`StagePlaceLab`); a stage without a scene is 320 x 200 and black, as there, but it is centered too, where JavaFX
  leaves its place to the window system and reports `NaN` for it.
- **Default sizes.** With the same font, buttons, labels, text fields, spinners, lists, trees, tables, titled panes and accordions have
  the preferred sizes of JavaFX (a button of one line is 24 high at 13 pixels, a list is 247.21 wide). Combo boxes, pickers, bars,
  indicators, tab panes, menu bars and paginations follow CNAUI's own style sheet and differ by a few pixels.
