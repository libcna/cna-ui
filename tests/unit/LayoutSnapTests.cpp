// SPDX-License-Identifier: MIT
// How panes count paddings and children that are no whole pixels, next to JavaFX 21
// (tools/javafx-probes/SnapLab.java): preferred and minimal sizes, and where the children are put. JavaFX counts
// the paddings of some panes as they are and those of others rounded; its output stands below.
#include "UiFixture.hpp"

#include <algorithm>
#include <format>
#include <map>

#include "CNAUI/detail/JavaFormat.hpp"
#include "CNAUI/scene/Group.hpp"
#include "CNAUI/scene/control/Button.hpp"
#include "CNAUI/scene/control/Label.hpp"
#include "CNAUI/scene/layout/AnchorPane.hpp"
#include "CNAUI/scene/layout/BorderPane.hpp"
#include "CNAUI/scene/layout/FlowPane.hpp"
#include "CNAUI/scene/layout/GridPane.hpp"
#include "CNAUI/scene/layout/HBox.hpp"
#include "CNAUI/scene/layout/Pane.hpp"
#include "CNAUI/scene/layout/StackPane.hpp"
#include "CNAUI/scene/layout/TilePane.hpp"
#include "CNAUI/scene/layout/VBox.hpp"

using namespace cnaui::scene;
using namespace cnaui::scene::layout;
using cnaui::detail::javaText;
using cnaui::geometry::Insets;

namespace
{
    const char* const JAVAFX = R"fx(
snap StackPane padding 0.0 0.0 0.0 0.0: pref 12.00 x 12.00 min 12.00 x 12.00 size 12.00 x 12.00 children 0.00,0.00 12.00x12.00 0.00,0.00 12.00x12.00
snap HBox padding 0.0 0.0 0.0 0.0: pref 22.00 x 12.00 min 22.00 x 12.00 size 22.00 x 12.00 children 0.00,0.00 9.00x12.00 10.00,0.00 12.00x12.00
snap VBox padding 0.0 0.0 0.0 0.0: pref 12.00 x 18.00 min 12.00 x 18.00 size 12.00 x 18.00 children 0.00,0.00 12.00x5.00 0.00,6.00 12.00x12.00
snap BorderPane padding 0.0 0.0 0.0 0.0: pref 13.00 x 17.00 min 13.00 x 17.00 size 13.00 x 17.00 children 4.00,12.00 9.00x5.00 0.00,0.00 13.00x12.00 0.00,12.00 4.00x5.00
snap FlowPane padding 0.0 0.0 0.0 0.0: pref 400.00 x 12.00 min 12.00 x 12.00 size 400.00 x 12.00 children 0.00,0.00 9.00x12.00 10.00,0.00 12.00x12.00
snap GridPane padding 0.0 0.0 0.0 0.0: pref 22.00 x 18.00 min 22.00 x 18.00 size 22.00 x 18.00 children 0.00,0.00 9.00x5.00 10.00,6.00 12.00x12.00
snap AnchorPane padding 0.0 0.0 0.0 0.0: pref 10.00 x 8.00 min 10.00 x 8.00 size 10.00 x 8.00 children 1.00,3.00 9.00x5.00
snap TilePane padding 0.0 0.0 0.0 0.0: pref 64.00 x 12.00 min 12.00 x 12.00 size 64.00 x 12.00 children 0.00,0.00 12.00x12.00 13.00,0.00 12.00x12.00
snap Pane padding 0.0 0.0 0.0 0.0: pref 9.90 x 7.00 min 0.00 x 0.00 size 9.90 x 7.00 children 1.30,2.60 8.60x4.40
snap Region padding 0.0 0.0 0.0 0.0: pref 0.00 x 0.00 min 0.00 x 0.00 size 0.00 x 0.00 children
snap Label padding 0.0 0.0 0.0 0.0: pref 7.69 x 16.00 min 7.69 x 16.00 size 7.69 x 16.00 children 0.00,13.00 7.69x16.00
snap Button padding 0.0 0.0 0.0 0.0: pref 7.69 x 16.00 min 7.69 x 16.00 size 7.69 x 16.00 children 0.00,13.00 7.69x16.00
snap StackPane padding 2.2 2.2 3.3 3.3: pref 17.50 x 17.50 min 17.50 x 17.50 size 17.50 x 17.50 children 3.00,2.00 12.00x12.00 3.00,2.00 12.00x12.00
snap HBox padding 2.2 2.2 3.3 3.3: pref 27.00 x 17.00 min 27.00 x 17.00 size 27.00 x 17.00 children 3.00,2.00 9.00x12.00 13.00,2.00 12.00x12.00
snap VBox padding 2.2 2.2 3.3 3.3: pref 17.00 x 23.00 min 17.00 x 23.00 size 17.00 x 23.00 children 3.00,2.00 12.00x5.00 3.00,8.00 12.00x12.00
snap BorderPane padding 2.2 2.2 3.3 3.3: pref 18.50 x 22.50 min 18.50 x 22.50 size 18.50 x 22.50 children 7.00,14.00 9.00x5.00 3.00,2.00 13.00x12.00 3.00,14.00 4.00x5.00
snap FlowPane padding 2.2 2.2 3.3 3.3: pref 405.50 x 17.50 min 17.50 x 17.50 size 405.50 x 17.50 children 3.00,2.00 9.00x12.00 13.00,2.00 12.00x12.00
snap GridPane padding 2.2 2.2 3.3 3.3: pref 27.00 x 23.00 min 27.00 x 23.00 size 27.00 x 23.00 children 3.00,2.00 9.00x5.00 13.00,8.00 12.00x12.00
snap AnchorPane padding 2.2 2.2 3.3 3.3: pref 15.00 x 13.00 min 15.00 x 13.00 size 15.00 x 13.00 children 4.00,5.00 9.00x5.00
snap TilePane padding 2.2 2.2 3.3 3.3: pref 69.00 x 17.00 min 17.50 x 17.00 size 69.00 x 17.00 children 3.00,2.00 12.00x12.00 16.00,2.00 12.00x12.00
snap Pane padding 2.2 2.2 3.3 3.3: pref 15.40 x 12.50 min 5.50 x 5.50 size 15.40 x 12.50 children 1.30,2.60 8.60x4.40
snap Region padding 2.2 2.2 3.3 3.3: pref 5.50 x 5.50 min 5.50 x 5.50 size 5.50 x 5.50 children
snap Label padding 2.2 2.2 3.3 3.3: pref 12.69 x 21.00 min 12.69 x 21.00 size 12.69 x 21.00 children 3.00,15.00 7.69x16.00
snap Button padding 2.2 2.2 3.3 3.3: pref 12.69 x 21.00 min 12.69 x 21.00 size 12.69 x 21.00 children 3.00,15.00 7.69x16.00
snap StackPane padding 4.3 8.7 4.3 8.7: pref 29.40 x 20.60 min 29.40 x 20.60 size 29.40 x 20.60 children 9.00,4.00 12.00x12.00 9.00,4.00 12.00x12.00
snap HBox padding 4.3 8.7 4.3 8.7: pref 40.00 x 20.00 min 40.00 x 20.00 size 40.00 x 20.00 children 9.00,4.00 9.00x12.00 19.00,4.00 12.00x12.00
snap VBox padding 4.3 8.7 4.3 8.7: pref 30.00 x 26.00 min 30.00 x 26.00 size 30.00 x 26.00 children 9.00,4.00 12.00x5.00 9.00,10.00 12.00x12.00
snap BorderPane padding 4.3 8.7 4.3 8.7: pref 30.40 x 25.60 min 30.40 x 25.60 size 30.40 x 25.60 children 13.00,16.00 9.00x5.00 9.00,4.00 13.00x12.00 9.00,16.00 4.00x5.00
snap FlowPane padding 4.3 8.7 4.3 8.7: pref 417.40 x 20.60 min 29.40 x 20.60 size 417.40 x 20.60 children 9.00,4.00 9.00x12.00 19.00,4.00 12.00x12.00
snap GridPane padding 4.3 8.7 4.3 8.7: pref 40.00 x 26.00 min 40.00 x 26.00 size 40.00 x 26.00 children 9.00,4.00 9.00x5.00 19.00,10.00 12.00x12.00
snap AnchorPane padding 4.3 8.7 4.3 8.7: pref 28.00 x 16.00 min 28.00 x 16.00 size 28.00 x 16.00 children 10.00,7.00 9.00x5.00
snap TilePane padding 4.3 8.7 4.3 8.7: pref 82.00 x 20.00 min 29.40 x 20.00 size 82.00 x 20.00 children 9.00,4.00 12.00x12.00 22.00,4.00 12.00x12.00
snap Pane padding 4.3 8.7 4.3 8.7: pref 27.30 x 15.60 min 17.40 x 8.60 size 27.30 x 15.60 children 1.30,2.60 8.60x4.40
snap Region padding 4.3 8.7 4.3 8.7: pref 17.40 x 8.60 min 17.40 x 8.60 size 17.40 x 8.60 children
snap Label padding 4.3 8.7 4.3 8.7: pref 25.69 x 24.00 min 25.69 x 24.00 size 25.69 x 24.00 children 9.00,17.00 7.69x16.00
snap Button padding 4.3 8.7 4.3 8.7: pref 25.69 x 24.00 min 25.69 x 24.00 size 25.69 x 24.00 children 9.00,17.00 7.69x16.00
snap StackPane padding 0.5 0.5 0.5 0.5: pref 13.00 x 13.00 min 13.00 x 13.00 size 13.00 x 13.00 children 1.00,1.00 12.00x12.00 1.00,1.00 12.00x12.00
snap HBox padding 0.5 0.5 0.5 0.5: pref 24.00 x 14.00 min 24.00 x 14.00 size 24.00 x 14.00 children 1.00,1.00 9.00x12.00 11.00,1.00 12.00x12.00
snap VBox padding 0.5 0.5 0.5 0.5: pref 14.00 x 20.00 min 14.00 x 20.00 size 14.00 x 20.00 children 1.00,1.00 12.00x5.00 1.00,7.00 12.00x12.00
snap BorderPane padding 0.5 0.5 0.5 0.5: pref 14.00 x 18.00 min 14.00 x 18.00 size 14.00 x 18.00 children 5.00,13.00 9.00x5.00 1.00,1.00 13.00x12.00 1.00,13.00 4.00x5.00
snap FlowPane padding 0.5 0.5 0.5 0.5: pref 401.00 x 13.00 min 13.00 x 13.00 size 401.00 x 13.00 children 1.00,1.00 9.00x12.00 11.00,1.00 12.00x12.00
snap GridPane padding 0.5 0.5 0.5 0.5: pref 24.00 x 20.00 min 24.00 x 20.00 size 24.00 x 20.00 children 1.00,1.00 9.00x5.00 11.00,7.00 12.00x12.00
snap AnchorPane padding 0.5 0.5 0.5 0.5: pref 12.00 x 10.00 min 12.00 x 10.00 size 12.00 x 10.00 children 2.00,4.00 9.00x5.00
snap TilePane padding 0.5 0.5 0.5 0.5: pref 66.00 x 14.00 min 13.00 x 14.00 size 66.00 x 14.00 children 1.00,1.00 12.00x12.00 14.00,1.00 12.00x12.00
snap Pane padding 0.5 0.5 0.5 0.5: pref 10.90 x 8.00 min 1.00 x 1.00 size 10.90 x 8.00 children 1.30,2.60 8.60x4.40
snap Region padding 0.5 0.5 0.5 0.5: pref 1.00 x 1.00 min 1.00 x 1.00 size 1.00 x 1.00 children
snap Label padding 0.5 0.5 0.5 0.5: pref 9.69 x 18.00 min 9.69 x 18.00 size 9.69 x 18.00 children 1.00,14.00 7.69x16.00
snap Button padding 0.5 0.5 0.5 0.5: pref 9.69 x 18.00 min 9.69 x 18.00 size 9.69 x 18.00 children 1.00,14.00 7.69x16.00
snap StackPane padding 1.5 2.5 1.5 2.5: pref 17.00 x 15.00 min 17.00 x 15.00 size 17.00 x 15.00 children 3.00,2.00 12.00x12.00 3.00,2.00 12.00x12.00
snap HBox padding 1.5 2.5 1.5 2.5: pref 28.00 x 16.00 min 28.00 x 16.00 size 28.00 x 16.00 children 3.00,2.00 9.00x12.00 13.00,2.00 12.00x12.00
snap VBox padding 1.5 2.5 1.5 2.5: pref 18.00 x 22.00 min 18.00 x 22.00 size 18.00 x 22.00 children 3.00,2.00 12.00x5.00 3.00,8.00 12.00x12.00
snap BorderPane padding 1.5 2.5 1.5 2.5: pref 18.00 x 20.00 min 18.00 x 20.00 size 18.00 x 20.00 children 7.00,14.00 9.00x5.00 3.00,2.00 13.00x12.00 3.00,14.00 4.00x5.00
snap FlowPane padding 1.5 2.5 1.5 2.5: pref 405.00 x 15.00 min 17.00 x 15.00 size 405.00 x 15.00 children 3.00,2.00 9.00x12.00 13.00,2.00 12.00x12.00
snap GridPane padding 1.5 2.5 1.5 2.5: pref 28.00 x 22.00 min 28.00 x 22.00 size 28.00 x 22.00 children 3.00,2.00 9.00x5.00 13.00,8.00 12.00x12.00
snap AnchorPane padding 1.5 2.5 1.5 2.5: pref 16.00 x 12.00 min 16.00 x 12.00 size 16.00 x 12.00 children 4.00,5.00 9.00x5.00
snap TilePane padding 1.5 2.5 1.5 2.5: pref 70.00 x 16.00 min 17.00 x 16.00 size 70.00 x 16.00 children 3.00,2.00 12.00x12.00 16.00,2.00 12.00x12.00
snap Pane padding 1.5 2.5 1.5 2.5: pref 14.90 x 10.00 min 5.00 x 3.00 size 14.90 x 10.00 children 1.30,2.60 8.60x4.40
snap Region padding 1.5 2.5 1.5 2.5: pref 5.00 x 3.00 min 5.00 x 3.00 size 5.00 x 3.00 children
snap Label padding 1.5 2.5 1.5 2.5: pref 13.69 x 20.00 min 13.69 x 20.00 size 13.69 x 20.00 children 3.00,15.00 7.69x16.00
snap Button padding 1.5 2.5 1.5 2.5: pref 13.69 x 20.00 min 13.69 x 20.00 size 13.69 x 20.00 children 3.00,15.00 7.69x16.00
snap StackPane padding 0.4 0.6 0.4 0.6: pref 13.20 x 12.80 min 13.20 x 12.80 size 13.20 x 12.80 children 1.00,0.00 12.00x12.00 1.00,0.00 12.00x12.00
snap HBox padding 0.4 0.6 0.4 0.6: pref 24.00 x 12.00 min 24.00 x 12.00 size 24.00 x 12.00 children 1.00,0.00 9.00x12.00 11.00,0.00 12.00x12.00
snap VBox padding 0.4 0.6 0.4 0.6: pref 14.00 x 18.00 min 14.00 x 18.00 size 14.00 x 18.00 children 1.00,0.00 12.00x5.00 1.00,6.00 12.00x12.00
snap BorderPane padding 0.4 0.6 0.4 0.6: pref 14.20 x 17.80 min 14.20 x 17.80 size 14.20 x 17.80 children 5.00,12.00 9.00x5.00 1.00,0.00 13.00x12.00 1.00,12.00 4.00x5.00
snap FlowPane padding 0.4 0.6 0.4 0.6: pref 401.20 x 12.80 min 13.20 x 12.80 size 401.20 x 12.80 children 1.00,0.00 9.00x12.00 11.00,0.00 12.00x12.00
snap GridPane padding 0.4 0.6 0.4 0.6: pref 24.00 x 18.00 min 24.00 x 18.00 size 24.00 x 18.00 children 1.00,0.00 9.00x5.00 11.00,6.00 12.00x12.00
snap AnchorPane padding 0.4 0.6 0.4 0.6: pref 12.00 x 8.00 min 12.00 x 8.00 size 12.00 x 8.00 children 2.00,3.00 9.00x5.00
snap TilePane padding 0.4 0.6 0.4 0.6: pref 66.00 x 12.00 min 13.20 x 12.00 size 66.00 x 12.00 children 1.00,0.00 12.00x12.00 14.00,0.00 12.00x12.00
snap Pane padding 0.4 0.6 0.4 0.6: pref 11.10 x 7.80 min 1.20 x 0.80 size 11.10 x 7.80 children 1.30,2.60 8.60x4.40
snap Region padding 0.4 0.6 0.4 0.6: pref 1.20 x 0.80 min 1.20 x 0.80 size 1.20 x 0.80 children
snap Label padding 0.4 0.6 0.4 0.6: pref 9.69 x 16.00 min 9.69 x 16.00 size 9.69 x 16.00 children 1.00,13.00 7.69x16.00
snap Button padding 0.4 0.6 0.4 0.6: pref 9.69 x 16.00 min 9.69 x 16.00 size 9.69 x 16.00 children 1.00,13.00 7.69x16.00
exact StackPane padding 0.0 0.0 0.0 0.0: pref 11.90 x 11.90 min 11.90 x 11.90 size 11.90 x 11.90 children 0.00,0.00 11.90x11.90 0.00,0.00 11.90x11.90
exact HBox padding 0.0 0.0 0.0 0.0: pref 21.80 x 11.90 min 21.80 x 11.90 size 21.80 x 11.90 children 0.00,0.00 8.60x11.90 9.90,0.00 11.90x11.90
exact VBox padding 0.0 0.0 0.0 0.0: pref 11.90 x 17.60 min 11.90 x 17.60 size 11.90 x 17.60 children 0.00,0.00 11.90x4.40 0.00,5.70 11.90x11.90
exact BorderPane padding 0.0 0.0 0.0 0.0: pref 11.90 x 16.30 min 11.90 x 16.30 size 11.90 x 16.30 children 3.30,11.90 8.60x4.40 0.00,0.00 11.90x11.90 0.00,11.90 3.30x4.40
exact FlowPane padding 0.0 0.0 0.0 0.0: pref 400.00 x 11.90 min 11.90 x 11.90 size 400.00 x 11.90 children 0.00,0.00 8.60x11.90 9.90,0.00 11.90x11.90
exact GridPane padding 0.0 0.0 0.0 0.0: pref 21.80 x 17.60 min 21.80 x 17.60 size 21.80 x 17.60 children 0.00,0.00 8.60x4.40 9.90,5.70 11.90x11.90
exact AnchorPane padding 0.0 0.0 0.0 0.0: pref 9.90 x 7.00 min 9.90 x 7.00 size 9.90 x 7.00 children 1.30,2.60 8.60x4.40
exact TilePane padding 0.0 0.0 0.0 0.0: pref 64.70 x 11.90 min 11.90 x 11.90 size 64.70 x 11.90 children 0.00,0.00 11.90x11.90 13.20,0.00 11.90x11.90
exact Pane padding 0.0 0.0 0.0 0.0: pref 9.90 x 7.00 min 0.00 x 0.00 size 9.90 x 7.00 children 1.30,2.60 8.60x4.40
exact Region padding 0.0 0.0 0.0 0.0: pref 0.00 x 0.00 min 0.00 x 0.00 size 0.00 x 0.00 children
exact Label padding 0.0 0.0 0.0 0.0: pref 7.69 x 16.00 min 7.69 x 16.00 size 7.69 x 16.00 children 0.00,13.00 7.69x16.00
exact Button padding 0.0 0.0 0.0 0.0: pref 7.69 x 16.00 min 7.69 x 16.00 size 7.69 x 16.00 children 0.00,13.00 7.69x16.00
exact StackPane padding 2.2 2.2 3.3 3.3: pref 17.40 x 17.40 min 17.40 x 17.40 size 17.40 x 17.40 children 3.30,2.20 11.90x11.90 3.30,2.20 11.90x11.90
exact HBox padding 2.2 2.2 3.3 3.3: pref 27.30 x 17.40 min 27.30 x 17.40 size 27.30 x 17.40 children 3.30,2.20 8.60x11.90 13.20,2.20 11.90x11.90
exact VBox padding 2.2 2.2 3.3 3.3: pref 17.40 x 23.10 min 17.40 x 23.10 size 17.40 x 23.10 children 3.30,2.20 11.90x4.40 3.30,7.90 11.90x11.90
exact BorderPane padding 2.2 2.2 3.3 3.3: pref 17.40 x 21.80 min 17.40 x 21.80 size 17.40 x 21.80 children 6.60,14.10 8.60x4.40 3.30,2.20 11.90x11.90 3.30,14.10 3.30x4.40
exact FlowPane padding 2.2 2.2 3.3 3.3: pref 405.50 x 17.40 min 17.40 x 17.40 size 405.50 x 17.40 children 3.30,2.20 8.60x11.90 13.20,2.20 11.90x11.90
exact GridPane padding 2.2 2.2 3.3 3.3: pref 27.30 x 23.10 min 27.30 x 23.10 size 27.30 x 23.10 children 3.30,2.20 8.60x4.40 13.20,7.90 11.90x11.90
exact AnchorPane padding 2.2 2.2 3.3 3.3: pref 15.40 x 12.50 min 15.40 x 12.50 size 15.40 x 12.50 children 4.60,4.80 8.60x4.40
exact TilePane padding 2.2 2.2 3.3 3.3: pref 70.20 x 17.40 min 17.40 x 17.40 size 70.20 x 17.40 children 3.30,2.20 11.90x11.90 16.50,2.20 11.90x11.90
exact Pane padding 2.2 2.2 3.3 3.3: pref 15.40 x 12.50 min 5.50 x 5.50 size 15.40 x 12.50 children 1.30,2.60 8.60x4.40
exact Region padding 2.2 2.2 3.3 3.3: pref 5.50 x 5.50 min 5.50 x 5.50 size 5.50 x 5.50 children
exact Label padding 2.2 2.2 3.3 3.3: pref 13.19 x 21.50 min 13.19 x 21.50 size 13.19 x 21.50 children 3.30,15.20 7.69x16.00
exact Button padding 2.2 2.2 3.3 3.3: pref 13.19 x 21.50 min 13.19 x 21.50 size 13.19 x 21.50 children 3.30,15.20 7.69x16.00
exact StackPane padding 4.3 8.7 4.3 8.7: pref 29.30 x 20.50 min 29.30 x 20.50 size 29.30 x 20.50 children 8.70,4.30 11.90x11.90 8.70,4.30 11.90x11.90
exact HBox padding 4.3 8.7 4.3 8.7: pref 39.20 x 20.50 min 39.20 x 20.50 size 39.20 x 20.50 children 8.70,4.30 8.60x11.90 18.60,4.30 11.90x11.90
exact VBox padding 4.3 8.7 4.3 8.7: pref 29.30 x 26.20 min 29.30 x 26.20 size 29.30 x 26.20 children 8.70,4.30 11.90x4.40 8.70,10.00 11.90x11.90
exact BorderPane padding 4.3 8.7 4.3 8.7: pref 29.30 x 24.90 min 29.30 x 24.90 size 29.30 x 24.90 children 12.00,16.20 8.60x4.40 8.70,4.30 11.90x11.90 8.70,16.20 3.30x4.40
exact FlowPane padding 4.3 8.7 4.3 8.7: pref 417.40 x 20.50 min 29.30 x 20.50 size 417.40 x 20.50 children 8.70,4.30 8.60x11.90 18.60,4.30 11.90x11.90
exact GridPane padding 4.3 8.7 4.3 8.7: pref 39.20 x 26.20 min 39.20 x 26.20 size 39.20 x 26.20 children 8.70,4.30 8.60x4.40 18.60,10.00 11.90x11.90
exact AnchorPane padding 4.3 8.7 4.3 8.7: pref 27.30 x 15.60 min 27.30 x 15.60 size 27.30 x 15.60 children 10.00,6.90 8.60x4.40
exact TilePane padding 4.3 8.7 4.3 8.7: pref 82.10 x 20.50 min 29.30 x 20.50 size 82.10 x 20.50 children 8.70,4.30 11.90x11.90 21.90,4.30 11.90x11.90
exact Pane padding 4.3 8.7 4.3 8.7: pref 27.30 x 15.60 min 17.40 x 8.60 size 27.30 x 15.60 children 1.30,2.60 8.60x4.40
exact Region padding 4.3 8.7 4.3 8.7: pref 17.40 x 8.60 min 17.40 x 8.60 size 17.40 x 8.60 children
exact Label padding 4.3 8.7 4.3 8.7: pref 25.09 x 24.60 min 25.09 x 24.60 size 25.09 x 24.60 children 8.70,17.30 7.69x16.00
exact Button padding 4.3 8.7 4.3 8.7: pref 25.09 x 24.60 min 25.09 x 24.60 size 25.09 x 24.60 children 8.70,17.30 7.69x16.00
exact StackPane padding 0.5 0.5 0.5 0.5: pref 12.90 x 12.90 min 12.90 x 12.90 size 12.90 x 12.90 children 0.50,0.50 11.90x11.90 0.50,0.50 11.90x11.90
exact HBox padding 0.5 0.5 0.5 0.5: pref 22.80 x 12.90 min 22.80 x 12.90 size 22.80 x 12.90 children 0.50,0.50 8.60x11.90 10.40,0.50 11.90x11.90
exact VBox padding 0.5 0.5 0.5 0.5: pref 12.90 x 18.60 min 12.90 x 18.60 size 12.90 x 18.60 children 0.50,0.50 11.90x4.40 0.50,6.20 11.90x11.90
exact BorderPane padding 0.5 0.5 0.5 0.5: pref 12.90 x 17.30 min 12.90 x 17.30 size 12.90 x 17.30 children 3.80,12.40 8.60x4.40 0.50,0.50 11.90x11.90 0.50,12.40 3.30x4.40
exact FlowPane padding 0.5 0.5 0.5 0.5: pref 401.00 x 12.90 min 12.90 x 12.90 size 401.00 x 12.90 children 0.50,0.50 8.60x11.90 10.40,0.50 11.90x11.90
exact GridPane padding 0.5 0.5 0.5 0.5: pref 22.80 x 18.60 min 22.80 x 18.60 size 22.80 x 18.60 children 0.50,0.50 8.60x4.40 10.40,6.20 11.90x11.90
exact AnchorPane padding 0.5 0.5 0.5 0.5: pref 10.90 x 8.00 min 10.90 x 8.00 size 10.90 x 8.00 children 1.80,3.10 8.60x4.40
exact TilePane padding 0.5 0.5 0.5 0.5: pref 65.70 x 12.90 min 12.90 x 12.90 size 65.70 x 12.90 children 0.50,0.50 11.90x11.90 13.70,0.50 11.90x11.90
exact Pane padding 0.5 0.5 0.5 0.5: pref 10.90 x 8.00 min 1.00 x 1.00 size 10.90 x 8.00 children 1.30,2.60 8.60x4.40
exact Region padding 0.5 0.5 0.5 0.5: pref 1.00 x 1.00 min 1.00 x 1.00 size 1.00 x 1.00 children
exact Label padding 0.5 0.5 0.5 0.5: pref 8.69 x 17.00 min 8.69 x 17.00 size 8.69 x 17.00 children 0.50,13.50 7.69x16.00
exact Button padding 0.5 0.5 0.5 0.5: pref 8.69 x 17.00 min 8.69 x 17.00 size 8.69 x 17.00 children 0.50,13.50 7.69x16.00
exact StackPane padding 1.5 2.5 1.5 2.5: pref 16.90 x 14.90 min 16.90 x 14.90 size 16.90 x 14.90 children 2.50,1.50 11.90x11.90 2.50,1.50 11.90x11.90
exact HBox padding 1.5 2.5 1.5 2.5: pref 26.80 x 14.90 min 26.80 x 14.90 size 26.80 x 14.90 children 2.50,1.50 8.60x11.90 12.40,1.50 11.90x11.90
exact VBox padding 1.5 2.5 1.5 2.5: pref 16.90 x 20.60 min 16.90 x 20.60 size 16.90 x 20.60 children 2.50,1.50 11.90x4.40 2.50,7.20 11.90x11.90
exact BorderPane padding 1.5 2.5 1.5 2.5: pref 16.90 x 19.30 min 16.90 x 19.30 size 16.90 x 19.30 children 5.80,13.40 8.60x4.40 2.50,1.50 11.90x11.90 2.50,13.40 3.30x4.40
exact FlowPane padding 1.5 2.5 1.5 2.5: pref 405.00 x 14.90 min 16.90 x 14.90 size 405.00 x 14.90 children 2.50,1.50 8.60x11.90 12.40,1.50 11.90x11.90
exact GridPane padding 1.5 2.5 1.5 2.5: pref 26.80 x 20.60 min 26.80 x 20.60 size 26.80 x 20.60 children 2.50,1.50 8.60x4.40 12.40,7.20 11.90x11.90
exact AnchorPane padding 1.5 2.5 1.5 2.5: pref 14.90 x 10.00 min 14.90 x 10.00 size 14.90 x 10.00 children 3.80,4.10 8.60x4.40
exact TilePane padding 1.5 2.5 1.5 2.5: pref 69.70 x 14.90 min 16.90 x 14.90 size 69.70 x 14.90 children 2.50,1.50 11.90x11.90 15.70,1.50 11.90x11.90
exact Pane padding 1.5 2.5 1.5 2.5: pref 14.90 x 10.00 min 5.00 x 3.00 size 14.90 x 10.00 children 1.30,2.60 8.60x4.40
exact Region padding 1.5 2.5 1.5 2.5: pref 5.00 x 3.00 min 5.00 x 3.00 size 5.00 x 3.00 children
exact Label padding 1.5 2.5 1.5 2.5: pref 12.69 x 19.00 min 12.69 x 19.00 size 12.69 x 19.00 children 2.50,14.50 7.69x16.00
exact Button padding 1.5 2.5 1.5 2.5: pref 12.69 x 19.00 min 12.69 x 19.00 size 12.69 x 19.00 children 2.50,14.50 7.69x16.00
exact StackPane padding 0.4 0.6 0.4 0.6: pref 13.10 x 12.70 min 13.10 x 12.70 size 13.10 x 12.70 children 0.60,0.40 11.90x11.90 0.60,0.40 11.90x11.90
exact HBox padding 0.4 0.6 0.4 0.6: pref 23.00 x 12.70 min 23.00 x 12.70 size 23.00 x 12.70 children 0.60,0.40 8.60x11.90 10.50,0.40 11.90x11.90
exact VBox padding 0.4 0.6 0.4 0.6: pref 13.10 x 18.40 min 13.10 x 18.40 size 13.10 x 18.40 children 0.60,0.40 11.90x4.40 0.60,6.10 11.90x11.90
exact BorderPane padding 0.4 0.6 0.4 0.6: pref 13.10 x 17.10 min 13.10 x 17.10 size 13.10 x 17.10 children 3.90,12.30 8.60x4.40 0.60,0.40 11.90x11.90 0.60,12.30 3.30x4.40
exact FlowPane padding 0.4 0.6 0.4 0.6: pref 401.20 x 12.70 min 13.10 x 12.70 size 401.20 x 12.70 children 0.60,0.40 8.60x11.90 10.50,0.40 11.90x11.90
exact GridPane padding 0.4 0.6 0.4 0.6: pref 23.00 x 18.40 min 23.00 x 18.40 size 23.00 x 18.40 children 0.60,0.40 8.60x4.40 10.50,6.10 11.90x11.90
exact AnchorPane padding 0.4 0.6 0.4 0.6: pref 11.10 x 7.80 min 11.10 x 7.80 size 11.10 x 7.80 children 1.90,3.00 8.60x4.40
exact TilePane padding 0.4 0.6 0.4 0.6: pref 65.90 x 12.70 min 13.10 x 12.70 size 65.90 x 12.70 children 0.60,0.40 11.90x11.90 13.80,0.40 11.90x11.90
exact Pane padding 0.4 0.6 0.4 0.6: pref 11.10 x 7.80 min 1.20 x 0.80 size 11.10 x 7.80 children 1.30,2.60 8.60x4.40
exact Region padding 0.4 0.6 0.4 0.6: pref 1.20 x 0.80 min 1.20 x 0.80 size 1.20 x 0.80 children
exact Label padding 0.4 0.6 0.4 0.6: pref 8.89 x 16.80 min 8.89 x 16.80 size 8.89 x 16.80 children 0.60,13.40 7.69x16.00
exact Button padding 0.4 0.6 0.4 0.6: pref 8.89 x 16.80 min 8.89 x 16.80 size 8.89 x 16.80 children 0.60,13.40 7.69x16.00
)fx";

    std::string javafx(const std::string& name)
    {
        const std::string all = JAVAFX;
        const auto at = all.find("\n" + name + ": ");
        if (at == std::string::npos)
            return "(JavaFX has no line " + name + ")";
        const auto from = at + name.size() + 3;
        return all.substr(from, all.find('\n', from) - from);
    }
    std::string n(double v)
    {
        const auto text = std::format("{:.2f}", v);
        return text == "-0.00" ? "0.00" : text;
    }
    std::shared_ptr<Region> leaf(double w, double h)
    {
        auto region = std::make_shared<Region>();
        region->setPadding(Insets(h / 2, w / 2, h / 2, w / 2));
        return region;
    }
}

class LayoutSnapLikeJavaFX : public cnaui::test::UiTest
{
protected:
    std::map<std::string, std::string> known;
    static std::string tell(Region& p)
    {
        std::string text = "pref " + n(p.prefWidth(-1)) + " x " + n(p.prefHeight(-1)) + " min " + n(p.minWidth(-1)) + " x " + n(p.minHeight(-1));
        p.autosize();
        p.layout();
        text += " size " + n(p.getWidth()) + " x " + n(p.getHeight()) + " children";
        for (const auto& c : p.getChildrenUnmodifiable())
            text += " " + n(c->getLayoutX()) + "," + n(c->getLayoutY()) + " " + n(c->getLayoutBounds().getWidth()) + "x" + n(c->getLayoutBounds().getHeight());
        return text;
    }
};

TEST_F(LayoutSnapLikeJavaFX, PaddingsAndChildrenThatAreNoWholePixels)
{
    auto root = std::make_shared<Group>();
    show(std::make_shared<Pane>(root), 400, 400);
    const double paddings[][4] = {{0, 0, 0, 0}, {2.2, 2.2, 3.3, 3.3}, {4.3, 8.7, 4.3, 8.7}, {0.5, 0.5, 0.5, 0.5}, {1.5, 2.5, 1.5, 2.5}, {0.4, 0.6, 0.4, 0.6}};
    // A pane that does not snap to pixels still gives its children whole sizes here; that case is not compared.
    for (const bool snap : {true, false})
        for (const auto& pad : paddings)
        {
            const Insets insets(pad[0], pad[1], pad[2], pad[3]);
            std::vector<std::pair<std::string, std::shared_ptr<Region>>> all;
            all.emplace_back("StackPane", std::make_shared<StackPane>(leaf(8.6, 4.4), leaf(11.9, 11.9)));
            all.emplace_back("HBox", std::make_shared<HBox>(1.3, leaf(8.6, 4.4), leaf(11.9, 11.9)));
            all.emplace_back("VBox", std::make_shared<VBox>(1.3, leaf(8.6, 4.4), leaf(11.9, 11.9)));
            all.emplace_back("BorderPane", std::make_shared<BorderPane>(leaf(8.6, 4.4), leaf(11.9, 11.9), nullptr, nullptr, leaf(3.3, 3.3)));
            auto flow = std::make_shared<FlowPane>(1.3, 1.3);
            flow->getChildren().addAll({leaf(8.6, 4.4), leaf(11.9, 11.9)});
            all.emplace_back("FlowPane", flow);
            auto grid = std::make_shared<GridPane>();
            grid->setHgap(1.3);
            grid->setVgap(1.3);
            grid->add(leaf(8.6, 4.4), 0, 0);
            grid->add(leaf(11.9, 11.9), 1, 1);
            all.emplace_back("GridPane", grid);
            auto anchored = leaf(8.6, 4.4);
            auto anchor = std::make_shared<AnchorPane>();
            anchor->getChildren().add(anchored);
            AnchorPane::setLeftAnchor(*anchored, 1.3);
            AnchorPane::setTopAnchor(*anchored, 2.6);
            all.emplace_back("AnchorPane", anchor);
            auto tile = std::make_shared<TilePane>(1.3, 1.3);
            tile->getChildren().addAll({leaf(8.6, 4.4), leaf(11.9, 11.9)});
            all.emplace_back("TilePane", tile);
            auto placed = leaf(8.6, 4.4);
            auto plain = std::make_shared<Pane>(placed);
            placed->relocate(1.3, 2.6);
            all.emplace_back("Pane", plain);
            all.emplace_back("Region", std::make_shared<Region>());
            auto label = std::make_shared<control::Label>("x");
            all.emplace_back("Label", label);
            auto button = std::make_shared<control::Button>("x");
            button->setStyle("-fx-padding: " + javaText(pad[0]) + " " + javaText(pad[1]) + " " + javaText(pad[2]) + " " + javaText(pad[3]) + ";");
            all.emplace_back("Button", button);
            for (const auto& [kind, p] : all)
            {
                p->setSnapToPixel(snap);
                if (kind != "Button")
                    p->setPadding(insets);
                root->getChildren().setAll({p});
                frame();
                const std::string name = std::string(snap ? "snap " : "exact ") + kind + " padding " + javaText(pad[0]) + " " + javaText(pad[1]) + " " + javaText(pad[2]) + " " + javaText(pad[3]);
                std::string ours = tell(*p);
                std::string expected = javafx(name);
                if (kind == "Label" || kind == "Button") // the text inside is no child here; its place is not compared
                {
                    ours = ours.substr(0, ours.find(" children"));
                    expected = expected.substr(0, expected.find(" children"));
                }
                if (const auto different = known.find(name); different != known.end())
                    EXPECT_EQ(ours, different->second) << name << ", where JavaFX has: " << expected;
                else
                    EXPECT_EQ(ours, expected) << name;
            }
        }
}

// JavaFX 21, tools/javafx-probes/LabelSnapLab.java (labelsnap-fx.txt, without the place of the text): a label that does
// not snap to pixels has lines as high as one that does, 16 with DejaVu Sans 13, and only counts its padding as it is.
TEST_F(LayoutSnapLikeJavaFX, LabelsThatDoNotSnapToPixels)
{
    const char* const JAVAFX_LABELS = R"fx('x' snap true padding 0.0: pref 7.69 x 16.00 min 7.69 x 16.00 baseline 13.00
'x' snap true padding 2.2: pref 12.69 x 21.00 min 12.69 x 21.00 baseline 15.00
'x' snap false padding 0.0: pref 7.69 x 16.00 min 7.69 x 16.00 baseline 13.00
'x' snap false padding 2.2: pref 13.19 x 21.50 min 13.19 x 21.50 baseline 15.20
'one|two|three' snap true padding 0.0: pref 34.68 x 48.00 min 12.40 x 16.00 baseline 13.00
'one|two|three' snap true padding 2.2: pref 39.68 x 53.00 min 17.40 x 21.00 baseline 15.00
'one|two|three' snap false padding 0.0: pref 34.68 x 48.00 min 12.40 x 16.00 baseline 13.00
'one|two|three' snap false padding 2.2: pref 40.18 x 53.50 min 17.90 x 21.50 baseline 15.20
)fx";
    auto root = std::make_shared<VBox>();
    root->setFillWidth(false);
    std::vector<std::shared_ptr<control::Label>> labels;
    for (const char* text : {"x", "one\ntwo\nthree"})
        for (const bool snap : {true, false})
            for (const char* padding : {"0", "2.2 2.2 3.3 3.3"})
            {
                auto l = std::make_shared<control::Label>(text);
                l->setSnapToPixel(snap);
                l->setStyle(std::string("-fx-padding: ") + padding + ";");
                labels.push_back(l);
                root->getChildren().add(l);
            }
    show(root, 300, 600);
    std::string log;
    for (const auto& l : labels)
    {
        std::string text = l->getText();
        std::ranges::replace(text, '\n', '|');
        log += std::format("'{}' snap {} padding {}: pref {:.2f} x {:.2f} min {:.2f} x {:.2f} baseline {:.2f}\n", text, l->isSnapToPixel(), javaText(l->getPadding().getTop()),
                           l->prefWidth(-1), l->prefHeight(-1), l->minWidth(-1), l->minHeight(-1), l->getBaselineOffset());
    }
    EXPECT_EQ(log, JAVAFX_LABELS);
}
