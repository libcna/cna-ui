# JavaFX probes

Small JavaFX programs that write down what JavaFX does: sizes, the order of events, the values of properties, what a key
or a click changes. CNAUI is compared with these logs, never with the source of OpenJFX (see `CONTRIBUTING.md`). A unit
test runs the same script against CNAUI and expects the same text; the log is embedded in the test or stored in
`tests/data`.

```sh
tools/setup_environment.sh javafx                       # once: the OpenJFX 21.0.5 jars, a JDK must be installed
timeout -k 2 90 tools/javafx-probes/run.sh MinLab       # a probe that is one file
timeout -k 2 90 tools/javafx-probes/run.sh fxmllab FxmlLab   # a probe with a directory: fxmllab, libprobe, settings, ...
```

`run.sh` compiles into `build/javafx-probes` and runs the probe in a private X server (`xvfb-run`) with the software
pipeline (`-Dprism.order=sw`), so nothing appears on the desktop. A probe ends itself with `Platform.exit()`; the
`timeout` is for one that does not. `jshot.sh` runs a compiled program, plays keys and clicks with `xdotool` and takes
pictures.

## What is here

| Files | What they measure | Where CNAUI is held against it |
|---|---|---|
| `DefaultsLab`, `SetterLab`, `StyledLab`, `WritableLab` | every getter of a new object, every setter with odd values, every styleable property, every writable member of FXML | `tests/data/javafx-*.txt`, read by the tests that `tools/gen_defaults_test.py` and `tools/gen_setters_test.py` write |
| `ProbeSizes*`, `PartsLab`, `BarsLab`, `MinLab`, `SeparatorLab`, `MenuWidthLab`, `ChoiceWidthLab`, `ComboWidthLab`, `ColorPickerLab`, `DatePickerLab`, `EmptyLabelLab`, `MarkLab`, `LabelSnapLab`, `TableMinLab`, `ColumnWidthLab`, `ColumnFitLab`, `TwoColumnLab`, `CellPadLab`, `RowSizeLab`, `ListCellLengthLab`, `SpinnerSizeLab`, `IndicatorLab`, `TabWidthLab`, `SnapLab`, `EmLab`, `KernLab`, `LineLab*`, `CellSizeLab` | preferred and least sizes of controls and their parts, rounding, text widths and line heights | `tests/unit/PublicSkinTests.cpp` (`SizesOfJavaFX`), `FilledSizeTests.cpp`, `LayoutSnapTests.cpp`, `CssPropertyTests.cpp`, `SkinTests.cpp` (`SeparatorLikeJavaFX`), `MenuTests.cpp` (`SizesOfContextMenusLikeJavaFX`), `TableTests.cpp` (`ColumnsFitTheirContentLikeJavaFX`, `RowsAreAsHighAsInJavaFX`, `ConstrainedColumnsFirstFitTheirContentLikeJavaFX`), `ListTests.cpp` (`CellsLieAsInJavaFX`); `ChoiceWidthLab`, `ComboWidthLab`, `ColorPickerLab`, `DatePickerLab` and `EmptyLabelLab` in `PublicSkinTests.cpp` |
| `KeyLab*`, `MouseLab`, `EventLab`, `DragLab`, `ProbeDnd`, `KeyNames` | what keys, clicks and drags do | `tests/unit/KeyTests.cpp`, `EventTests.cpp` |
| `LayoutLab*`, `BorderOverflowLab`, `SplitRemoveLab`, `GroupRootSizeLab`, `BorderImageStrokeLab` (with `borderimage/`), `AccordionWidthLab`, `DatePickerEditableLab`, `DatePickerFirstPulseLab`, `TabGraphicLab`, `EditableComboKeysLab`, `ComboCloseCommitLab`, `ComboValueOrderLab`, `CheckBoxCellFactoryLab`, `TablePrefWidthLab`, `TableConstrainedLab`, `TableConstrained2Lab`, `TableConstrained3Lab`, `ComboClickOrderLab`, `Transform3DLab`, `Bounds3DLab`, `Node3DLab`, `CameraLab`, `SubSceneLab`, `ProjectionLab`, `ParallelClipLab`, `DepthLab`, `Shape3DLab`, `MeshShapeLab`, `TexCoordLab`, `DefaultLightLab`, `LightLab`, `ParallelLightLab`, `WindingLab`, `SmoothingLab`, `MaterialLab`, `LightScopeLab`, `LightCountLab`, `MapLab`, `BumpLab`, `ManyShapesBench`, `SpecularMapLab`, `DepthTestLab`, `TwoSidedLab`, `TetraLab`, `TetraBoundsLab`, `ScaledNormalLab`, `PickLab`, `FontTextLab`, `SizeToSceneLab`, `ShapeBoundsLab2`, `SliderTickLab`, `SliderAxisLab`, `SliderLabelsLab`, `SliderLabels2Lab`, `SliderLabels3Lab`, `SliderMarksLab`, `SliderPlaceLab`, `AxisFormatLab`, `AxisFromLowerLab`, `AxisEndLab`, `AxisMinorLab`, `AxisMinor2Lab`, `ChartLayoutLab`, `ChartLayout2Lab`, `LegendSymbolLab`, `PieLayoutLab`, `PieRadiusLab`, `EmptyImageViewLab`, `FxThreadLab`, `FxmlScriptLab`, `ShapeLab*`, `TextLab`, `ProbeText`, `TextFlow*Lab`, `RadialLab`, `ShadowLab`, `GradientStopLab`, `StopNormLab` | numbers of layout, shapes, texts, nodes in text flows, paints and their stops, effects | `tests/unit/LayoutTests.cpp`, `ShapeTests.cpp`, `TextTests.cpp`, `TextNodeTests.cpp`, `PaneTests.cpp` (`CentersThatDoNotFitLikeJavaFX`, `ItemsLeaveASplitPaneLikeJavaFX`, `AccordionPrefWidthLeavesOutItsInsetsLikeJavaFX`, `TheGraphicOfATabLeavesItsHeightLikeJavaFX`), `ListTests.cpp` (`KeysOfAnEditableComboBoxLikeJavaFX`, `AComboBoxWhoseWindowClosesKeepsTheTypedTextLikeJavaFX`, `OrderOfTheReportsOfValueItemAndIndexLikeJavaFX`, `EnumeratorsShowTheirNamesLikeJavaFX`, `NumbersAreWrittenLikeJava`), `PickerTests.cpp` (`CheckBoxCellsOfAColumnOrWithALabelLikeJavaFX`), `CssTests.cpp` (`StopsOfGradientsLikeJavaFX`), `ValueTests.cpp` (`StopsOfGradients`), `ChartTests.cpp` (`TickLabelsAreLeftOutLikeJavaFX`, `MarksArePathsLikeJavaFX`, `FixedRangesWriteTheirNumbersLikeJavaFX`, `PartsOfAChartStandWhereJavaFXPutsThem`, `AxesTitlesAndLegendsOnOtherSidesLikeJavaFX`, `LegendSymbolsLikeJavaFX`, `PiesLikeJavaFX`, `MarksCountFromTheLowerBoundLikeJavaFX`, `AFixedRangeHasTicksFromItsLowerBoundAndAtItsEndLikeJavaFX`), `ValueControlTests.cpp` (`SlidersLikeJavaFX`) |
| `BeansLab*`, `BindingsConstantLab`, `CollectionPropertyLab`, `PropertyTextLab`, `NanLab`, `ToggleListLab`, `ErasedCellLab`, `SelectionLab*`, `TreeItemLab`, `TreeTableSelLab`, `ValueLab*`, `ValueControlLab`, `FormatterLab` | reports of lists and properties, NaN and -0.0, selection models, toggle groups, value controls | `tests/unit/CollectionTests.cpp`, `PropertyTests.cpp` (`ConstantsOnEitherSideLikeJavaFX`), `SelectionTests.cpp`, `ButtonTests.cpp` (`ToggleGroupLikeJavaFX`), `FxmlTests.cpp` (`ColumnsOfTextsShowOtherValuesLikeJavaFX`), `ValueControlTests.cpp` |
| `StageLab`, `StagePlaceLab`, `HostLab`, `MarkTargetLab`, `KeyTextLab`, `PopupSheetsLab`, `TwoModalsLab`, `GraphLab`, `SceneRootLab`, `FocusOrderLab`, `PopupLab`, `AnimLab`, `ProbeAnim*` | order of window events, style sheets and modality of popups and dialogs, rules of the scene graph, focus, animation states | `tests/unit/StageEventTests.cpp`, `DialogTests.cpp` (`StyleSheetsOfTheOwnerLikeJavaFX`), `SceneGraphTests.cpp`, `AnimationStateTests.cpp` |
| `ImageLab`, `CanvasStateLab`, `ClipboardLab`, `ClipboardExchangeLab` (needs xclip and ImageMagick), `CssNamesLab`, `CssFactoryLab`, `CssUrlLab`, `LookupLab`, `StructureLab` | images, the state of a canvas, the clipboard, names of CSS properties, parts and style classes of controls | `tests/unit/ImageSizeTests.cpp`, `CanvasStateTests.cpp`, `ClipboardTests.cpp`, `tests/integration/SystemClipboardTests.cpp`, `CssPropertyTests.cpp` |
| `SliderTicksLab`, `SliderGeometryLab` | where a slider puts its track, thumb and axis of ticks; measured for a later step, no test yet | |
| `Probe*.java` | one question each, mostly from porting the applications in `examples/ported-*` | named in the commit that used it |
| `fxml/`, `fxmllab/`, `libprobe/`, `settings/`, `settingsprobe/` | whole small applications and FXML documents | `tests/unit/Fxml*Tests.cpp`, `examples/ported-*` |
| `*-fx.txt` | the output of the probe of that name, as it was when the test was written | |

The four large logs behind `tests/data/javafx-*.txt` are not kept twice: `run.sh DefaultsLab > tests/data/javafx-defaults.txt`
and so on writes them again.

## Writing a probe

- One question per probe. Print one line per step in a form that a test can compare as text; print numbers with
  `String.format(Locale.US, "%.2f", value)`.
- Set the font that CNAUI has: `-fx-font-family: 'DejaVu Sans'; -fx-font-size: 13px;` on the root. With the font of the system
  every size differs by a pixel or two and the comparison says nothing.
- Call `applyCss()` and `layout()` on the root before asking for sizes, after the stage is shown.
- Steps that depend on a pulse (focus, layout after a change, window events) belong in separate frames: queue them and
  take one per `AnimationTimer` tick.
- A JavaFX quirk that CNAUI does not copy is written into `docs/api-compatibility/differences.md` and into the `known`
  list of the test, with the reason.
