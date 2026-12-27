// SPDX-License-Identifier: MIT
// The default appearance of CNAUI's controls. The rules and colors are CNAUI's own design; only the
// names of the looked-up colors follow the ones documented for JavaFX, so that applications can
// change them in the same way.
#include "Styles.hpp"

#include "CNAUI/detail/UserAgentStyles.hpp"

namespace cnaui::scene::control
{
    namespace
    {
        constexpr const char* css = R"css(
.root {
    -fx-base: #e9ecef;
    -fx-background: #f6f7f9;
    -fx-control-inner-background: #ffffff;
    -fx-control-inner-background-alt: #f3f5f8;
    -fx-accent: #2f7dd1;
    -fx-default-button: #cfe2f7;
    -fx-focus-color: #2f7dd1;
    -fx-faint-focus-color: #2f7dd13c;
    -fx-dark-text-color: #1f2933;
    -fx-mid-text-color: #394452;
    -fx-light-text-color: #ffffff;
    -fx-text-background-color: ladder(-fx-background, -fx-light-text-color 45%, -fx-dark-text-color 46%);
    -fx-text-base-color: ladder(-fx-color, -fx-light-text-color 45%, -fx-dark-text-color 46%);
    -fx-text-inner-color: ladder(-fx-control-inner-background, -fx-light-text-color 45%, -fx-dark-text-color 46%);
    -fx-selection-bar: -fx-accent;
    -fx-selection-bar-non-focused: #cdd4dc;
    -fx-selection-bar-text: ladder(-fx-selection-bar, -fx-light-text-color 60%, -fx-dark-text-color 61%);
    -fx-color: -fx-base;
    -fx-hover-base: derive(-fx-base, 35%);
    -fx-pressed-base: derive(-fx-base, -9%);
    -fx-outer-border: derive(-fx-color, -26%);
    -fx-box-border: derive(-fx-background, -22%);
    -fx-mark-color: derive(-fx-text-base-color, 12%);
    -fx-background-color: -fx-background;
}
.root:overlay { -fx-background-color: transparent; }

.label, .tab-label { -fx-text-fill: -fx-text-background-color; }
.label:disabled, .button:disabled, .toggle-button:disabled, .check-box:disabled, .radio-button:disabled, .hyperlink:disabled { -fx-opacity: 0.45; }

.button, .toggle-button {
    -fx-background-color: transparent, -fx-outer-border, -fx-color;
    -fx-background-insets: 0, 0, 1;
    -fx-background-radius: 5, 4, 3;
    -fx-padding: 0.333em 0.667em 0.333em 0.667em;
    -fx-text-fill: -fx-text-base-color;
    -fx-alignment: center;
}
.button:hover, .toggle-button:hover, .check-box:hover, .radio-button:hover { -fx-color: -fx-hover-base; }
.button:armed, .toggle-button:armed, .check-box:armed, .radio-button:armed { -fx-color: -fx-pressed-base; }
.button:focused, .toggle-button:focused {
    -fx-background-color: -fx-faint-focus-color, -fx-focus-color, -fx-color;
    -fx-background-insets: -2, 0, 1;
}
.button:default { -fx-base: -fx-default-button; }
.toggle-button:selected { -fx-color: derive(-fx-base, -16%); }

.hyperlink { -fx-text-fill: -fx-accent; -fx-padding: 0.166667em 0.25em 0.166667em 0.25em; -fx-underline: false;
    -fx-border-color: transparent; -fx-border-width: 1px; } /* with the border it is as large as in JavaFX: 30.99 x 22 for "Link" */
.hyperlink:hover { -fx-underline: true; }
.hyperlink:armed { -fx-text-fill: derive(-fx-accent, -30%); }
.hyperlink:visited { -fx-text-fill: #7a4fa3; }
.hyperlink:focused { -fx-background-color: -fx-focus-color, -fx-background; -fx-background-insets: 0, 1; -fx-background-radius: 3, 2; }

.check-box, .radio-button { -fx-text-fill: -fx-text-background-color; -fx-label-padding: 0 0 0 0.416667em; }
.check-box > .box, .radio-button > .radio {
    -fx-background-color: transparent, -fx-outer-border, -fx-control-inner-background;
    -fx-background-insets: 0, 0, 1;
    -fx-background-radius: 5, 3, 2;
    -fx-padding: 0.166667em 0.166667em 0.25em 0.25em;
}
/* As in JavaFX, the circle does not snap to pixels: it is 17.2 high at 13, where the box of a check box is 17.5 (MarkLab). */
.radio-button > .radio { -fx-background-radius: 1em; -fx-padding: 0.333333em; -fx-snap-to-pixel: false; }
.check-box:focused > .box, .radio-button:focused > .radio {
    -fx-background-color: -fx-faint-focus-color, -fx-focus-color, -fx-control-inner-background;
    -fx-background-insets: -2, 0, 1;
}
.check-box:armed > .box, .radio-button:armed > .radio { -fx-control-inner-background: derive(-fx-color, 0%); }
.check-box > .box > .mark { -fx-padding: 0.416667em 0.416667em 0.5em 0.5em; -fx-background-color: null; -fx-shape: "M0,5 L2,3 L4,5 L9,0 L11,2 L4,9 z"; }
.check-box:selected > .box > .mark, .check-box:indeterminate > .box > .mark { -fx-background-color: -fx-light-text-color; }
.check-box:selected > .box, .check-box:indeterminate > .box { -fx-control-inner-background: -fx-accent; }
.check-box:indeterminate > .box > .mark { -fx-shape: "M0,0 H10 V2 H0 z"; -fx-scale-shape: false; }
.radio-button > .radio > .dot { -fx-padding: 0.333333em; -fx-background-radius: 1em; -fx-background-color: null; }
.radio-button:selected > .radio { -fx-control-inner-background: -fx-accent; }
.radio-button:selected > .radio > .dot { -fx-background-color: -fx-light-text-color; }

.text-input {
    -fx-text-fill: -fx-text-inner-color;
    -fx-prompt-text-fill: derive(-fx-control-inner-background, -45%);
    -fx-highlight-fill: -fx-accent;
    -fx-highlight-text-fill: -fx-light-text-color;
    -fx-background-color: transparent, -fx-box-border, -fx-control-inner-background;
    -fx-background-insets: 0, 0, 1;
    -fx-background-radius: 5, 4, 3;
    -fx-padding: 0.333em 0.583em 0.333em 0.583em;
    -fx-cursor: text;
}
.text-input:focused {
    -fx-background-color: -fx-faint-focus-color, -fx-focus-color, -fx-control-inner-background;
    -fx-background-insets: -2, 0, 1;
    -fx-prompt-text-fill: transparent;
}
.text-input:disabled { -fx-opacity: 0.45; }
.text-area { -fx-padding: 1; }
.text-area > .scroll-pane { -fx-background-color: transparent; -fx-padding: 0; -fx-border-width: 0; -fx-border-color: null; }
.text-area > .scroll-pane > .viewport > .content { -fx-padding: 0.25em 0.583em 0.25em 0.583em; }

.scroll-bar { -fx-background-color: transparent; }
.scroll-bar > .track { -fx-background-color: derive(-fx-background, -5%); }
.scroll-bar > .thumb { -fx-background-color: derive(-fx-base, -24%); -fx-background-insets: 2; -fx-background-radius: 6; -fx-padding: 0.577em; } /* a bar of 15, as in JavaFX */
/* Inside a scroll pane or a list a bar is 14, as measured in JavaFX. */
.scroll-pane > .scroll-bar > .thumb, .virtual-flow > .scroll-bar > .thumb { -fx-padding: 7; }
.scroll-bar > .thumb:hover { -fx-background-color: derive(-fx-base, -36%); }
.scroll-bar > .thumb:pressed { -fx-background-color: -fx-accent; }
.scroll-bar > .increment-button, .scroll-bar > .decrement-button { -fx-background-color: derive(-fx-background, -5%); }
.scroll-bar > .increment-button:hover, .scroll-bar > .decrement-button:hover { -fx-background-color: derive(-fx-background, -12%); }
.scroll-bar > .increment-button > .increment-arrow, .scroll-bar > .decrement-button > .decrement-arrow { -fx-background-color: derive(-fx-base, -36%); -fx-padding: 3.5 2 3.5 2; }
.scroll-bar > .increment-button > .increment-arrow { -fx-shape: "M0,0 L4,4 L0,8 z"; }
.scroll-bar > .decrement-button > .decrement-arrow { -fx-shape: "M4,0 L4,8 L0,4 z"; }
.scroll-bar:vertical > .increment-button > .increment-arrow { -fx-shape: "M0,0 L8,0 L4,4 z"; -fx-padding: 2 3.5 2 3.5; }
.scroll-bar:vertical > .decrement-button > .decrement-arrow { -fx-shape: "M0,4 L4,0 L8,4 z"; -fx-padding: 2 3.5 2 3.5; }

.scroll-pane {
    -fx-background-color: -fx-box-border, -fx-background;
    -fx-background-insets: 0, 1;
    -fx-padding: 1;
}
.scroll-pane:focused { -fx-background-color: -fx-focus-color, -fx-background; }
.scroll-pane > .corner, .virtual-flow > .corner { -fx-background-color: derive(-fx-background, -5%); }

/* The line has the insets of JavaFX's, 2 1 1 1 or 3 all round, and colours the first of its three rows or the second of
   its six columns, as JavaFX does (tools/javafx-probes/SeparatorLab.java). */
.separator > .line {
    -fx-border-color: transparent; -fx-border-width: 2 1 1 1;
    -fx-background-color: -fx-box-border; -fx-background-insets: 0 0 2 0;
}
.separator:vertical > .line { -fx-border-width: 3; -fx-background-insets: 0 4 0 1; }

.progress-indicator { -fx-progress-color: -fx-accent; -fx-indeterminate-segment-count: 12; -fx-spin-enabled: true; }
/* The parts of JavaFX 21 with its paddings, which make the sizes (IndicatorTickLab), in CNAUI's colours. */
.progress-indicator > .determinate-indicator > .indicator { -fx-background-color: -fx-box-border, -fx-control-inner-background; -fx-background-insets: 0, 1; -fx-padding: 0.166667em; }
.progress-indicator > .determinate-indicator > .progress { -fx-background-color: -fx-progress-color; -fx-padding: 0.083333em; }
.progress-indicator > .determinate-indicator > .tick { -fx-background-color: white; -fx-padding: 0.666667em; -fx-shape: "M0,4.6 L1.5,3.1 L3.8,5.4 L8.5,0.7 L10,2.2 L3.8,8.4 z"; }
.progress-indicator > .determinate-indicator > .percentage { -fx-fill: -fx-text-background-color; -fx-font-size: 0.916667em; }
/* the part shares its class with the Spinner control; as in JavaFX it has no background (IndicatorPartsLab) */
.progress-indicator > .spinner, .progress-indicator > .spinner:focus-within { -fx-background-color: transparent; -fx-background-insets: 0; -fx-background-radius: 0; }
.progress-indicator > .spinner:disabled { -fx-opacity: 1; }
.progress-indicator > .spinner .segment { -fx-background-color: -fx-progress-color; }
.progress-bar { -fx-padding: 0; }
.progress-bar > .track { -fx-background-color: -fx-box-border, derive(-fx-background, -6%); -fx-background-insets: 0, 1; -fx-background-radius: 4, 3; }
.progress-bar > .bar { -fx-background-color: -fx-accent; -fx-background-insets: 2; -fx-background-radius: 3; -fx-padding: 0.754em; }

.slider > .track { -fx-background-color: -fx-box-border, derive(-fx-background, -6%); -fx-background-insets: 0, 1; -fx-background-radius: 3, 2; -fx-padding: 0.25em; }
.slider > .thumb { -fx-background-color: transparent, -fx-outer-border, -fx-color; -fx-background-insets: 0, 0, 1; -fx-background-radius: 1em; -fx-padding: 0.583333em; }
.slider > .thumb:hover { -fx-color: -fx-hover-base; }
.slider > .thumb:pressed { -fx-color: -fx-pressed-base; }
.slider:focused > .thumb { -fx-background-color: -fx-faint-focus-color, -fx-focus-color, -fx-color; -fx-background-insets: -2, 0, 1; }
.slider > .axis { -fx-tick-label-fill: derive(-fx-text-background-color, 20%); -fx-tick-length: 5; -fx-minor-tick-length: 3; }
.slider:disabled, .progress-bar:disabled, .progress-indicator:disabled { -fx-opacity: 0.45; }

.context-menu {
    -fx-background-color: -fx-box-border, -fx-control-inner-background;
    -fx-background-insets: 0, 1;
    -fx-background-radius: 5, 4;
    -fx-padding: 0.333333em 0.083333em 0.333333em 0.083333em;
    -fx-effect: dropshadow(gaussian, rgba(0, 0, 0, 0.25), 10, 0, 0, 2);
}
/* The sizes of the parts of a row are those measured in JavaFX (tools/javafx-probes/MenuWidthLab.java, at 9, 13 and 20). */
.menu-item { -fx-padding: 0.333333em 0.416667em 0.333333em 0.416667em; -fx-background: -fx-control-inner-background; }
.menu-item:focused { -fx-background: -fx-accent; -fx-background-color: -fx-accent; }
.menu-item:disabled { -fx-opacity: 0.45; }
.menu-item > .left-container { -fx-padding: 0.458333em 0.791667em 0.458333em 0.458333em; }
.menu-item > .graphic-container { -fx-padding: 0 0.333333em 0 0; }
.menu-item > .label { -fx-padding: 0 0.5em 0 0; }
.menu-item > .right-container { -fx-padding: 0 0 0 0.5em; }
.menu-item > .right-container > .arrow {
    -fx-background-color: -fx-text-background-color; -fx-shape: "M0,0 L4,4 L0,8 z";
    -fx-padding: 0.458333em 0.166667em 0.458333em 0.166667em;
}
.menu-item > .left-container > .check { -fx-background-color: -fx-text-background-color; -fx-shape: "M0,5 L2,3 L4,5 L9,0 L11,2 L4,9 z"; -fx-padding: 4 5 4 5; }
.menu-item > .left-container > .radio { -fx-background-color: -fx-text-background-color; -fx-background-radius: 1em; -fx-padding: 3.5; }
.menu-item > .accelerator-text { -fx-opacity: 0.65; }
.separator-menu-item { -fx-padding: 0; }

.menu-bar { -fx-background-color: -fx-box-border, derive(-fx-base, 20%); -fx-background-insets: 0, 0 0 1 0; -fx-padding: 0 0.667em 0 0.667em; -fx-spacing: 2; }
.menu-bar > .container > .menu-button {
    -fx-padding: 0.333333em 0.666667em 0.333333em 0.666667em; -fx-background: derive(-fx-base, 20%);
    -fx-background-color: transparent; -fx-background-insets: 0; -fx-background-radius: 0;
}
.menu-bar > .container > .menu-button:hover { -fx-background-color: derive(-fx-base, -6%); }
.menu-bar > .container > .menu-button:showing { -fx-background: -fx-accent; -fx-background-color: -fx-accent; }

.tooltip {
    -fx-background: #2d3640;
    -fx-text-fill: -fx-text-background-color;
    -fx-background-color: -fx-background;
    -fx-background-radius: 4;
    -fx-padding: 0.4em 0.65em 0.4em 0.65em;
    -fx-effect: dropshadow(gaussian, rgba(0, 0, 0, 0.3), 8, 0, 0, 2);
}

.menu-button, .split-menu-button {
    -fx-background-color: transparent, -fx-outer-border, -fx-color;
    -fx-background-insets: 0, 0, 1;
    -fx-background-radius: 5, 4, 3;
    -fx-text-fill: -fx-text-base-color;
}
/* As in JavaFX 21 (MenuButtonLabelLab): the button has no padding, its label and arrow button make the room. */
.menu-button, .split-menu-button { -fx-padding: 0; }
.menu-button { -fx-alignment: center; }
.menu-button > .label, .split-menu-button > .label { -fx-padding: 0.333333em 0.666667em 0.333333em 0.666667em; -fx-text-fill: -fx-text-base-color; }
.menu-bar > .container > .menu-button > .label { -fx-padding: 0; -fx-text-fill: -fx-text-background-color; }
/* as in JavaFX 21 (MenuBarArrowLab): an arrow button as narrow as nothing, which makes the title 27 high */
.menu-bar > .container > .menu-button > .arrow-button { -fx-padding: 0.5em 0 0.5em 0; }
.menu-bar > .container > .menu-button > .arrow-button > .arrow { -fx-padding: 0.166667em 0 0.25em 0; -fx-background-color: transparent; }
.menu-button:hover, .split-menu-button:hover { -fx-color: -fx-hover-base; }
.menu-button:armed, .menu-button:showing, .split-menu-button:armed { -fx-color: -fx-pressed-base; }
.menu-button:focused, .split-menu-button:focused { -fx-background-color: -fx-faint-focus-color, -fx-focus-color, -fx-color; -fx-background-insets: -2, 0, 1; }
.menu-button:disabled, .split-menu-button:disabled { -fx-opacity: 0.45; }
.menu-button > .arrow-button { -fx-padding: 0.5em 0.666667em 0.5em 0; }
.split-menu-button > .arrow-button { -fx-padding: 0.5em 0.666667em 0.5em 0.666667em; -fx-background-color: -fx-outer-border, -fx-color; -fx-background-insets: 1 1 1 0, 1 1 1 1; -fx-background-radius: 0 3 3 0; }
.split-menu-button > .arrow-button:hover { -fx-color: -fx-hover-base; }
.split-menu-button:showing > .arrow-button { -fx-color: -fx-pressed-base; }
.arrow-button > .arrow, .tab-down-button > .arrow { -fx-background-color: -fx-mark-color; -fx-shape: "M0,0 L8,0 L4,4 z"; -fx-padding: 0.166667em 0.333333em 0.166667em 0.333333em; }

.split-pane { -fx-background-color: -fx-box-border, -fx-control-inner-background; -fx-background-insets: 0, 1; -fx-padding: 1; }
.split-pane-divider { -fx-background-color: -fx-box-border, derive(-fx-background, -4%); -fx-padding: 0 2 0 2; }
.split-pane:horizontal > .split-pane-divider { -fx-background-insets: 0, 0 1 0 1; }
.split-pane:vertical > .split-pane-divider { -fx-background-insets: 0, 1 0 1 0; -fx-padding: 2 0 2 0; }
.split-pane-divider > .horizontal-grabber, .split-pane-divider > .vertical-grabber { -fx-background-color: derive(-fx-box-border, -15%); -fx-background-radius: 1; -fx-padding: 10 1 10 1; }
.split-pane-divider > .vertical-grabber { -fx-padding: 1 10 1 10; }
.split-pane-divider:hover > .horizontal-grabber, .split-pane-divider:hover > .vertical-grabber { -fx-background-color: -fx-accent; }

.titled-pane { -fx-text-fill: -fx-text-base-color; }
.titled-pane > .title { -fx-background-color: -fx-box-border, -fx-color; -fx-background-insets: 0, 1; -fx-background-radius: 3 3 0 0, 2 2 0 0; -fx-padding: 0.333em 0.75em 0.333em 0.75em; }
.titled-pane:collapsed > .title { -fx-background-radius: 3, 2; }
.titled-pane > .title:hover { -fx-color: -fx-hover-base; }
.titled-pane:focused > .title { -fx-background-color: -fx-focus-color, -fx-color; }
.titled-pane > .title > .arrow-button { -fx-padding: 0 0.583em 0 0; }
.titled-pane > .title > .arrow-button > .arrow { -fx-shape: "M0,0 L8,0 L4,4 z"; -fx-padding: 0.25em 0.3125em 0.25em 0.3125em; }
/* As measured in JavaFX 21 (tools/javafx-probes/CssHexTitledLab): no padding, a border of 1 at the right, the bottom and the left,
   the content in the middle. */
.titled-pane > .content { -fx-background-color: -fx-background; -fx-border-color: -fx-box-border; -fx-border-width: 0 1 1 1; -fx-padding: 0; }
/* A layout pane that is the content gets room around its children, as seen in JavaFX; other contents do not. */
.titled-pane > .content > AnchorPane, .titled-pane > .content > BorderPane, .titled-pane > .content > FlowPane,
.titled-pane > .content > GridPane, .titled-pane > .content > HBox, .titled-pane > .content > Pane,
.titled-pane > .content > StackPane, .titled-pane > .content > TilePane, .titled-pane > .content > VBox { -fx-padding: 0.8em; }
.titled-pane:disabled { -fx-opacity: 0.45; }

.tool-bar { -fx-background-color: -fx-box-border, derive(-fx-base, 20%); -fx-background-insets: 0, 0 0 1 0; -fx-padding: 0.417em 0.5em 0.417em 0.5em; }
.tool-bar:vertical { -fx-background-insets: 0, 0 1 0 0; -fx-padding: 0.5em 0.417em 0.5em 0.333em; }
.tool-bar > .container { -fx-spacing: 0.333em; }
.tool-bar-overflow-button { -fx-padding: 0 4 0 6; }
.tool-bar:vertical > .tool-bar-overflow-button { -fx-padding: 6 0 4 0; }
.tool-bar-overflow-button > .arrow { -fx-background-color: -fx-mark-color; -fx-shape: "M0,0 L4,4 L0,8 L1,8 L5,4 L1,0 z M5,0 L9,4 L5,8 L6,8 L10,4 L6,0 z"; -fx-max-width: 10; -fx-max-height: 8; -fx-padding: 4 5 4 5; }
.tool-bar-overflow { -fx-background-color: -fx-box-border, -fx-background; -fx-background-insets: 0, 1; -fx-background-radius: 5, 4; -fx-padding: 6; -fx-spacing: 6; -fx-effect: dropshadow(gaussian, rgba(0, 0, 0, 0.25), 10, 0, 0, 2); }

.tab-header-area { -fx-padding: 0.417em 0.417em 0 0.417em; }
.tab-pane:bottom > .tab-header-area { -fx-padding: 0 0.417em 0.417em 0.417em; }
.tab-header-background { -fx-background-color: -fx-box-border, derive(-fx-background, -7%); -fx-background-insets: 0, 0 0 1 0; }
.tab-pane:bottom > .tab-header-area > .tab-header-background { -fx-background-insets: 0, 1 0 0 0; }
.tab { -fx-background-color: transparent; -fx-padding: 0.385em 0.5em 0.385em 0.5em; } /* as wide as a tab of JavaFX */
.tab:hover { -fx-background-color: derive(-fx-background, -14%); -fx-background-radius: 4 4 0 0; }
.tab:selected { -fx-background-color: -fx-box-border, -fx-background; -fx-background-insets: 0, 1 1 0 1; -fx-background-radius: 4 4 0 0, 3 3 0 0; }
.tab:selected:bottom { -fx-background-insets: 0, 0 1 1 1; -fx-background-radius: 0 0 4 4, 0 0 3 3; }
.tab:hover:bottom { -fx-background-radius: 0 0 4 4; }
.tab:disabled > .tab-container > .tab-label { -fx-opacity: 0.45; }
.tab-pane:focused > .tab-header-area > .headers-region > .tab:selected > .tab-container > .tab-label { -fx-text-fill: derive(-fx-focus-color, -15%); }
.tab-content-area { -fx-background-color: -fx-background; }
.tab-close-button { -fx-background-color: -fx-mark-color; -fx-shape: "M0,1 L1,0 L4,3 L7,0 L8,1 L5,4 L8,7 L7,8 L4,5 L1,8 L0,7 L3,4 z"; -fx-padding: 4; -fx-max-width: 8; -fx-max-height: 8; }
.tab-close-button:hover { -fx-background-color: #d0393b; }
.tab-pane.floating > .tab-header-area > .tab-header-background { -fx-background-color: transparent; }
.tab-pane.floating > .tab-content-area { -fx-background-color: -fx-box-border, -fx-background; -fx-background-insets: 0, 1; -fx-padding: 1; }
.tab-down-button { -fx-padding: 0 6 0 6; }
.tab-down-button > .arrow { -fx-max-width: 8; -fx-max-height: 4; }

.list-view, .table-view, .tree-view, .tree-table-view { -fx-background-color: -fx-box-border, -fx-control-inner-background; -fx-background-insets: 0, 1; -fx-padding: 1; }
.list-view:focused, .table-view:focused, .tree-view:focused, .tree-table-view:focused { -fx-background-color: -fx-focus-color, -fx-control-inner-background; }
.list-cell, .tree-cell { -fx-padding: 0.292em 0.583em 0.292em 0.583em; -fx-background: -fx-control-inner-background; -fx-text-fill: -fx-text-background-color; }
.list-cell { -fx-padding: 0.25em 0.583em 0.25em 0.583em; } /* a cell of a list is 24 high through -fx-cell-size */
.list-cell:odd { -fx-background: -fx-control-inner-background-alt; }
.list-cell, .list-cell:odd { -fx-background-color: -fx-background; }
.list-cell:filled:selected, .tree-cell:filled:selected { -fx-background: -fx-selection-bar-non-focused; -fx-background-color: -fx-background; }
.list-view:focused > .virtual-flow > .clipped-container > .sheet > .list-cell:filled:selected,
.tree-view:focused > .virtual-flow > .clipped-container > .sheet > .tree-cell:filled:selected { -fx-background: -fx-selection-bar; }
.list-view:focused > .virtual-flow > .clipped-container > .sheet > .list-cell:focused { -fx-background-color: -fx-focus-color, -fx-background; -fx-background-insets: 0, 1; }
.list-view:horizontal > .virtual-flow > .clipped-container > .sheet > .list-cell { -fx-alignment: center; }
.list-view:disabled, .table-view:disabled, .tree-view:disabled { -fx-opacity: 0.45; }
/* A view that is a side of a split pane has no frame of its own, with the focus or without, as seen in JavaFX. */
.split-pane > .split-pane-content > .list-view, .split-pane > .split-pane-content > .table-view,
.split-pane > .split-pane-content > .tree-view, .split-pane > .split-pane-content > .tree-table-view {
    -fx-background-color: -fx-control-inner-background; -fx-background-insets: 0; -fx-padding: 0;
}
.cell:editing { -fx-padding: 0; }
.cell:editing > .text-field { -fx-padding: 0.2em 0.5em 0.2em 0.5em; }

.combo-box-base, .choice-box {
    -fx-background-color: transparent, -fx-outer-border, -fx-color;
    -fx-background-insets: 0, 0, 1;
    -fx-background-radius: 5, 4, 3;
    -fx-text-fill: -fx-text-base-color;
}
.combo-box-base:hover, .choice-box:hover { -fx-color: -fx-hover-base; }
.combo-box-base:showing, .choice-box:showing { -fx-color: -fx-pressed-base; }
.combo-box-base:focused, .choice-box:focused, .combo-box-base:editable:focus-within { -fx-background-color: -fx-faint-focus-color, -fx-focus-color, -fx-color; -fx-background-insets: -2, 0, 1; }
.combo-box-base:disabled, .choice-box:disabled, .spinner:disabled { -fx-opacity: 0.45; }
.combo-box-base > .arrow-button { -fx-padding: 0.5em 0.667em 0.5em 0.833em; }
.choice-box > .open-button { -fx-padding: 0.5em 0.667em 0.5em 0; }
.combo-box-base:editable > .arrow-button { -fx-padding: 0.333333em 0.666667em 0.333333em 0.666667em; -fx-background-color: -fx-outer-border, -fx-color; -fx-background-insets: 1 0 1 0, 1 1 1 1; -fx-background-radius: 0 3 3 0; }
.combo-box-base > .list-cell { -fx-padding: 0.333em 0.667em 0.333em 0.667em; -fx-background-color: transparent; -fx-background: -fx-color; -fx-text-fill: -fx-text-base-color; }
.combo-box-base > .text-field { -fx-background-color: -fx-control-inner-background; -fx-background-insets: 1 0 1 1; -fx-background-radius: 3 0 0 3; }
.choice-box > .label { -fx-padding: 0.333em 0.667em 0.333em 0.667em; -fx-text-fill: -fx-text-base-color; }
.open-button > .arrow { -fx-background-color: -fx-mark-color; -fx-shape: "M0,0 L8,0 L4,4 z"; -fx-padding: 0.166667em 0.333333em 0.166667em 0.333333em; }
.combo-box-list { -fx-effect: dropshadow(gaussian, rgba(0, 0, 0, 0.25), 10, 0, 0, 2); }
.combo-box-list > .virtual-flow > .clipped-container > .sheet > .list-cell, .combo-box-list > .virtual-flow > .clipped-container > .sheet > .list-cell:odd { -fx-background: -fx-control-inner-background; }
.combo-box-list > .virtual-flow > .clipped-container > .sheet > .list-cell:filled:hover { -fx-background: derive(-fx-accent, 75%); }
.combo-box-list > .virtual-flow > .clipped-container > .sheet > .list-cell:filled:selected { -fx-background: -fx-selection-bar; }

.spinner { -fx-background-color: transparent, -fx-outer-border, -fx-control-inner-background; -fx-background-insets: 0, 0, 1; -fx-background-radius: 5, 4, 3; }
.spinner:focus-within { -fx-background-color: -fx-faint-focus-color, -fx-focus-color, -fx-control-inner-background; -fx-background-insets: -2, 0, 1; }
.spinner > .text-field { -fx-background-color: transparent; }
.spinner > .increment-arrow-button, .spinner > .decrement-arrow-button { -fx-background-color: -fx-outer-border, -fx-color; -fx-padding: 0.25em 0.667em 0.25em 0.667em; }
.spinner > .increment-arrow-button { -fx-background-insets: 1 1 0 0, 1 1 0 1; -fx-background-radius: 0 3 0 0; }
.spinner > .decrement-arrow-button { -fx-background-insets: 0 1 1 0, 1 1 1 1; -fx-background-radius: 0 0 3 0; }
.spinner > .increment-arrow-button:hover, .spinner > .decrement-arrow-button:hover { -fx-color: -fx-hover-base; }
.spinner > .increment-arrow-button:pressed, .spinner > .decrement-arrow-button:pressed { -fx-color: -fx-pressed-base; }
.spinner.arrows-on-left-vertical > .increment-arrow-button { -fx-background-insets: 1 0 0 1, 1 1 0 1; -fx-background-radius: 3 0 0 0; }
.spinner.arrows-on-left-vertical > .decrement-arrow-button { -fx-background-insets: 0 0 1 1, 1 1 1 1; -fx-background-radius: 0 0 0 3; }
.spinner.arrows-on-right-horizontal > .increment-arrow-button, .spinner.split-arrows-horizontal > .increment-arrow-button { -fx-background-insets: 1 1 1 0, 1 1 1 1; -fx-background-radius: 0 3 3 0; }
.spinner.arrows-on-right-horizontal > .decrement-arrow-button, .spinner.arrows-on-left-horizontal > .increment-arrow-button { -fx-background-insets: 1 0 1 0, 1 0 1 1; -fx-background-radius: 0; }
.spinner.arrows-on-left-horizontal > .decrement-arrow-button, .spinner.split-arrows-horizontal > .decrement-arrow-button { -fx-background-insets: 1 0 1 1, 1 1 1 1; -fx-background-radius: 3 0 0 3; }
.spinner.split-arrows-vertical > .increment-arrow-button { -fx-background-insets: 1 1 0 1, 1 1 1 1; -fx-background-radius: 3 3 0 0; }
.spinner.split-arrows-vertical > .decrement-arrow-button { -fx-background-insets: 0 1 1 1, 1 1 1 1; -fx-background-radius: 0 0 3 3; }
.spinner.split-arrows-vertical > .text-field { -fx-alignment: center; }
.increment-arrow-button > .increment-arrow { -fx-background-color: -fx-mark-color; -fx-shape: "M0,4 L4,0 L8,4 z"; -fx-padding: 2 4 2 4; }
.decrement-arrow-button > .decrement-arrow { -fx-background-color: -fx-mark-color; -fx-shape: "M0,0 L8,0 L4,4 z"; -fx-padding: 2 4 2 4; }

.tree-cell, .tree-table-row-cell { -fx-indent: 1em; }
.tree-cell { -fx-background-color: -fx-background; -fx-padding: 0.25em; } /* with it a row is 22 high, as in JavaFX */
.tree-view:focused > .virtual-flow > .clipped-container > .sheet > .tree-cell:focused { -fx-background-color: -fx-focus-color, -fx-background; -fx-background-insets: 0, 1; }
.tree-disclosure-node { -fx-padding: 4 6 4 8; }
.tree-disclosure-node > .arrow { -fx-background-color: derive(-fx-text-background-color, 30%); -fx-shape: "M0,0 L4,4 L0,8 z"; -fx-padding: 0.333333em 0.229167em 0.333333em 0.229167em; }

.column-header-background, .column-header-background > .filler { -fx-background-color: -fx-box-border, -fx-color; -fx-background-insets: 0, 0 0 1 0; }
.column-header, .show-hide-columns-button, .column-drag-header { -fx-background-color: -fx-box-border, -fx-color; -fx-background-insets: 0, 0 1 1 0; }
.column-header:hover { -fx-color: -fx-hover-base; }
.column-header:pressed { -fx-color: -fx-pressed-base; }
.column-header { -fx-size: 2em; -fx-padding: 0.166667em; }
.column-header > .label { -fx-alignment: center; -fx-font-weight: bold; -fx-text-fill: -fx-text-base-color; }
.column-header > .arrow, .show-hide-column-image { -fx-background-color: -fx-mark-color; -fx-shape: "M0,0 L8,0 L4,4 z"; -fx-padding: 2 4 2 4; }
.column-header > .sort-order { -fx-font-size: 0.8em; -fx-text-fill: -fx-mark-color; }
.show-hide-columns-button { -fx-padding: 0.166667em; }
.show-hide-column-image { -fx-padding: 0.25em; } /* the button can become 11.4 wide at 13, as in JavaFX */
.column-drag-header { -fx-opacity: 0.7; -fx-alignment: center; }
.column-resize-line { -fx-background-color: -fx-accent; }
.column-overlay { -fx-background-color: rgba(0, 0, 0, 0.08); }

.table-row-cell, .tree-table-row-cell { -fx-background: -fx-control-inner-background; -fx-background-color: -fx-background; -fx-padding: 0; -fx-text-fill: -fx-text-background-color; }
.table-row-cell:odd, .tree-table-row-cell:odd { -fx-background: -fx-control-inner-background-alt; }
.table-row-cell:filled:selected, .tree-table-row-cell:filled:selected { -fx-background: -fx-selection-bar-non-focused; }
.table-view:focused > .virtual-flow > .clipped-container > .sheet > .table-row-cell:filled:selected,
.tree-table-view:focused > .virtual-flow > .clipped-container > .sheet > .tree-table-row-cell:filled:selected { -fx-background: -fx-selection-bar; }
.table-view:focused > .virtual-flow > .clipped-container > .sheet > .table-row-cell:focused,
.tree-table-view:focused > .virtual-flow > .clipped-container > .sheet > .tree-table-row-cell:focused { -fx-background-color: -fx-focus-color, -fx-background; -fx-background-insets: 0, 1; }
.table-cell { -fx-padding: 0.166667em; }
.tree-table-cell { -fx-padding: 0.25em 0.166667em 0.083333em 0.166667em; }
.check-box-table-cell { -fx-alignment: center; -fx-padding: 0; }
.table-cell, .tree-table-cell { -fx-background-color: transparent; -fx-text-fill: -fx-text-background-color; -fx-border-color: transparent derive(-fx-background, -9%) transparent transparent; }
.table-cell:selected, .tree-table-cell:selected { -fx-background: -fx-selection-bar-non-focused; -fx-background-color: -fx-background; }
.table-view:focused > .virtual-flow > .clipped-container > .sheet > .table-row-cell > .table-cell:selected,
.tree-table-view:focused > .virtual-flow > .clipped-container > .sheet > .tree-table-row-cell > .tree-table-cell:selected { -fx-background: -fx-selection-bar; }
.table-view:focused > .virtual-flow > .clipped-container > .sheet > .table-row-cell > .table-cell:focused,
.tree-table-view:focused > .virtual-flow > .clipped-container > .sheet > .tree-table-row-cell > .tree-table-cell:focused { -fx-background-color: -fx-focus-color, -fx-background; -fx-background-insets: 0, 1; }

.dialog-pane { -fx-background-color: -fx-background; -fx-padding: 0; }
.dialog-pane > .content, .dialog-pane > .expandable-content { -fx-padding: 0.833em; }
.dialog-pane > .label.content { -fx-alignment: top-left; }
.dialog-pane > .header-panel { -fx-background-color: -fx-box-border, linear-gradient(-fx-control-inner-background, derive(-fx-control-inner-background, -4%)); -fx-background-insets: 0, 0 0 1 0; -fx-padding: 0.833em; }
.dialog-pane > .header-panel > .label { -fx-font-size: 1.167em; -fx-alignment: center-left; }
.dialog-pane > .header-panel > .graphic-container { -fx-padding: 0 0 0 0.833em; -fx-min-height: 4em; }
.dialog-pane > .graphic-container { -fx-padding: 0.833em 0 0.833em 0.833em; -fx-alignment: top-center; }
.file-dialog .places { -fx-min-width: 9em; -fx-pref-width: 9em; }
.file-dialog .places > .button { -fx-background-color: transparent; -fx-alignment: center-left; -fx-padding: 0.35em 0.6em; }
.file-dialog .places > .button:hover { -fx-background-color: -fx-box-border, -fx-hover-base; -fx-background-insets: 0, 1; }
.file-dialog .up-icon { -fx-shape: "M 5 0 L 10 6 L 7 6 L 7 11 L 3 11 L 3 6 L 0 6 Z"; -fx-background-color: -fx-mark-color; -fx-min-width: 10; -fx-max-width: 10; -fx-min-height: 11; -fx-max-height: 11; }
.file-cell .icon { -fx-shape: "M 0 0 L 8 0 L 11 3 L 11 14 L 0 14 Z"; -fx-background-color: -fx-text-background-color, -fx-control-inner-background; -fx-background-insets: 0, 1; -fx-min-width: 11; -fx-max-width: 11; -fx-min-height: 14; -fx-max-height: 14; }
.file-cell .icon:directory { -fx-shape: "M 0 0 L 6 0 L 8 2 L 15 2 L 15 12 L 0 12 Z"; -fx-background-color: #d9a441; -fx-background-insets: 0; -fx-min-width: 15; -fx-max-width: 15; -fx-min-height: 12; -fx-max-height: 12; }
.file-cell .label { -fx-text-fill: -fx-text-background-color; }
.file-cell .size { -fx-opacity: 0.7; }
.dialog-pane > .button-bar { -fx-padding: 0.833em; }
.dialog-pane > .button-bar > .details-button { -fx-padding: 0.25em 0.333em 0.25em 0; }
.alert .graphic-container > .alert-icon { -fx-min-width: 48; -fx-min-height: 48; -fx-max-width: 48; -fx-max-height: 48; -fx-background-radius: 24; }
.alert-icon > .mark { -fx-background-color: white; }
.alert.information .graphic-container > .alert-icon { -fx-background-color: #2f7bd0; }
.alert.confirmation .graphic-container > .alert-icon { -fx-background-color: #2f7bd0; }
.alert.warning .graphic-container > .alert-icon { -fx-background-color: #e59a17; }
.alert.error .graphic-container > .alert-icon { -fx-background-color: #cf3a34; }
.alert.information .mark { -fx-shape: "M0,0 h5 v5 h-5 z M0,8 h5 v18 h-5 z"; -fx-max-width: 5; -fx-max-height: 26; -fx-min-width: 5; -fx-min-height: 26; }
.alert.warning .mark { -fx-shape: "M0,0 h5 v18 h-5 z M0,21 h5 v5 h-5 z"; -fx-max-width: 5; -fx-max-height: 26; -fx-min-width: 5; -fx-min-height: 26; }
.alert.error .mark { -fx-shape: "M0,3 L3,0 L10,7 L17,0 L20,3 L13,10 L20,17 L17,20 L10,13 L3,20 L0,17 L7,10 z"; -fx-max-width: 20; -fx-max-height: 20; -fx-min-width: 20; -fx-min-height: 20; }
.alert.confirmation .mark { -fx-shape: "M0,7 C0,3 3,0 8,0 C13,0 16,3 16,7 C16,12 10.5,12 10.5,18 L5.5,18 C5.5,11 11,11 11,7 C11,5.5 10,4.5 8,4.5 C6,4.5 5,5.5 5,7 z M5.5,21 h5 v5 h-5 z"; -fx-max-width: 16; -fx-max-height: 26; -fx-min-width: 16; -fx-min-height: 26; }

.date-picker-popup, .color-palette { -fx-background-color: -fx-box-border, -fx-control-inner-background; -fx-background-insets: 0, 1; -fx-padding: 1; -fx-effect: dropshadow(gaussian, rgba(0, 0, 0, 0.25), 10, 0, 0, 2); }
.month-year-pane { -fx-background-color: -fx-color; -fx-padding: 0.5em; -fx-alignment: center; }
.month-year-pane > .spinner { -fx-background-color: transparent; -fx-alignment: center; }
.month-year-pane > .spinner > .button { -fx-background-color: transparent; -fx-padding: 0.25em 0.4em 0.25em 0.4em; }
.month-year-pane > .spinner > .button:hover { -fx-background-color: derive(-fx-color, -10%); }
.left-button > .left-arrow, .left-arrow-button > .left-arrow { -fx-background-color: -fx-mark-color; -fx-shape: "M4,0 L0,4 L4,8 z"; -fx-padding: 4 2 4 2; }
.right-button > .right-arrow, .right-arrow-button > .right-arrow { -fx-background-color: -fx-mark-color; -fx-shape: "M0,0 L4,4 L0,8 z"; -fx-padding: 4 2 4 2; }
.calendar-grid { -fx-padding: 0.25em; -fx-hgap: 1; -fx-vgap: 1; }
.day-name-cell, .week-number-cell { -fx-alignment: center; -fx-font-size: 0.85em; -fx-text-fill: derive(-fx-text-background-color, 40%); -fx-padding: 0.25em; }
.date-cell { -fx-alignment: center; -fx-background: -fx-control-inner-background; -fx-background-color: -fx-background; -fx-text-fill: -fx-text-background-color; -fx-padding: 0.333em 0.583em 0.333em 0.583em; -fx-min-width: 2.5em; }
.date-cell.previous-month, .date-cell.next-month { -fx-opacity: 0.5; }
.date-cell.today { -fx-background-color: -fx-box-border, -fx-background; -fx-background-insets: 0, 1; }
.date-cell:hover { -fx-background: derive(-fx-accent, 75%); }
.date-cell:focused { -fx-background-color: -fx-focus-color, -fx-background; -fx-background-insets: 0, 1; }
.date-cell:selected { -fx-background: -fx-selection-bar; }
.date-cell:disabled { -fx-opacity: 0.3; }
.date-picker > .arrow-button > .arrow {
    -fx-padding: 0.416667em 0.416667em 0.333333em 0.333333em;
    -fx-shape: "M0,2 H10 V10 H0 Z M1,4 V9 H9 V4 Z M2,0 H3 V2 H2 Z M7,0 H8 V2 H7 Z";
}

.color-picker > .arrow-button { -fx-padding: 0.5em 0.666667em 0.5em 0; } /* 17.7 wide, as in JavaFX */
.color-picker > .color-picker-label { -fx-padding: 0.333em 0.667em 0.333em 0.667em; -fx-text-fill: -fx-text-base-color; }
.picker-color { -fx-background-color: -fx-box-border; -fx-padding: 0.5; } /* 13 by 13 around its square of 12, as in JavaFX */
.color-palette { -fx-padding: 0.833em; -fx-spacing: 0.5em; }
.color-picker-grid { -fx-hgap: 0; -fx-vgap: 0; }
.color-square { -fx-padding: 1; -fx-background-color: -fx-box-border; }
.color-square:hover, .color-square:selected { -fx-background-color: -fx-focus-color, -fx-control-inner-background, -fx-box-border; -fx-background-insets: -2, -1, 0; -fx-view-order: -1; }

.pagination { -fx-arrows-visible: true; -fx-page-information-visible: true; -fx-tooltip-visible: true; -fx-arrow-button-gap: 0; }
.pagination > .pagination-control { -fx-padding: 0; -fx-font-size: 0.917em; }
.pagination-control > .control-box { -fx-alignment: center; -fx-spacing: 2; -fx-padding: 0.416667em 0 0 0; }
.control-box > .button, .control-box > .number-button { -fx-padding: 0; -fx-min-width: 1.8em; -fx-min-height: 1.8em; }
.pagination-control > .page-information { -fx-font-size: 0.9em; -fx-padding: 0.42em 0 0 0; } /* a font of 10.7, as measured in JavaFX */
.pagination.bullet > .pagination-control > .control-box > .number-button { -fx-min-width: 1em; -fx-min-height: 1em; -fx-max-width: 1em; -fx-max-height: 1em; -fx-background-radius: 1em; -fx-text-fill: transparent; -fx-font-size: 0.6em; }
.pagination:focused > .pagination-control > .control-box > .number-button:selected { -fx-background-color: -fx-faint-focus-color, -fx-focus-color, -fx-color; -fx-background-insets: -2, 0, 1; -fx-color: -fx-accent; }

/* Mnemonics are shown while Alt is held. */
.mnemonic-underline { visibility: hidden; -fx-stroke-width: 1; }
:show-mnemonics .mnemonic-underline { visibility: visible; }

/* Charts. Applications change the colors through CHART_COLOR_1 to CHART_COLOR_8 (bubbles: the translucent CHART_BUBBLE_1 to
   CHART_BUBBLE_8, areas: CHART_AREA_1 to CHART_AREA_8), the classes of a series, or -fx-bar-fill, -fx-bubble-fill and
   -fx-pie-color of its nodes, as in JavaFX. The fill of an area is translucent by its colour and not by its opacity, as in
   JavaFX (tools/javafx-probes/AreaFillLab), so that a style sheet that gives it a fill of its own gets that fill. */
.chart {
    CHART_COLOR_1: #2f7dd1; CHART_COLOR_2: #e0762f; CHART_COLOR_3: #3a9d5d; CHART_COLOR_4: #c94f4f;
    CHART_COLOR_5: #8a63c7; CHART_COLOR_6: #c9a227; CHART_COLOR_7: #3aa6a6; CHART_COLOR_8: #7a8794;
    CHART_BUBBLE_1: #2f7dd1a6; CHART_BUBBLE_2: #e0762fa6; CHART_BUBBLE_3: #3a9d5da6; CHART_BUBBLE_4: #c94f4fa6;
    CHART_BUBBLE_5: #8a63c7a6; CHART_BUBBLE_6: #c9a227a6; CHART_BUBBLE_7: #3aa6a6a6; CHART_BUBBLE_8: #7a8794a6;
    CHART_AREA_1: #2f7dd14d; CHART_AREA_2: #e0762f4d; CHART_AREA_3: #3a9d5d4d; CHART_AREA_4: #c94f4f4d;
    CHART_AREA_5: #8a63c74d; CHART_AREA_6: #c9a2274d; CHART_AREA_7: #3aa6a64d; CHART_AREA_8: #7a87944d;
    -fx-padding: 5;
}
.default-color0 { -fx-chart-color: CHART_COLOR_1; }
.default-color1 { -fx-chart-color: CHART_COLOR_2; }
.default-color2 { -fx-chart-color: CHART_COLOR_3; }
.default-color3 { -fx-chart-color: CHART_COLOR_4; }
.default-color4 { -fx-chart-color: CHART_COLOR_5; }
.default-color5 { -fx-chart-color: CHART_COLOR_6; }
.default-color6 { -fx-chart-color: CHART_COLOR_7; }
.default-color7 { -fx-chart-color: CHART_COLOR_8; }
.default-color0.chart-bubble { -fx-bubble-fill: CHART_BUBBLE_1; }
.default-color1.chart-bubble { -fx-bubble-fill: CHART_BUBBLE_2; }
.default-color2.chart-bubble { -fx-bubble-fill: CHART_BUBBLE_3; }
.default-color3.chart-bubble { -fx-bubble-fill: CHART_BUBBLE_4; }
.default-color4.chart-bubble { -fx-bubble-fill: CHART_BUBBLE_5; }
.default-color5.chart-bubble { -fx-bubble-fill: CHART_BUBBLE_6; }
.default-color6.chart-bubble { -fx-bubble-fill: CHART_BUBBLE_7; }
.default-color7.chart-bubble { -fx-bubble-fill: CHART_BUBBLE_8; }
.default-color0.chart-series-area-fill { -fx-fill: CHART_AREA_1; }
.default-color1.chart-series-area-fill { -fx-fill: CHART_AREA_2; }
.default-color2.chart-series-area-fill { -fx-fill: CHART_AREA_3; }
.default-color3.chart-series-area-fill { -fx-fill: CHART_AREA_4; }
.default-color4.chart-series-area-fill { -fx-fill: CHART_AREA_5; }
.default-color5.chart-series-area-fill { -fx-fill: CHART_AREA_6; }
.default-color6.chart-series-area-fill { -fx-fill: CHART_AREA_7; }
.default-color7.chart-series-area-fill { -fx-fill: CHART_AREA_8; }
.chart-title { -fx-font-size: 1.4em; -fx-alignment: center; }
.chart-content { -fx-padding: 10; }
.chart-legend { -fx-padding: 6; -fx-background-color: -fx-box-border, -fx-control-inner-background; -fx-background-insets: 0, 1; -fx-background-radius: 4, 3; }
.chart-legend-item { -fx-graphic-text-gap: 4; }
.chart-plot-background { -fx-background-color: -fx-control-inner-background; }
.chart-alternative-row-fill, .chart-alternative-column-fill { -fx-fill: -fx-control-inner-background-alt; -fx-stroke: transparent; }
.chart-vertical-grid-lines, .chart-horizontal-grid-lines { -fx-stroke: derive(-fx-background, -10%); }
.chart-vertical-zero-line, .chart-horizontal-zero-line { -fx-stroke: derive(-fx-text-background-color, 30%); }
.axis { -fx-tick-label-font-size: 0.833em; -fx-tick-label-fill: derive(-fx-text-background-color, 20%); }
.axis-label { -fx-alignment: center; -fx-padding: 2 0 2 0; }
.axis-tick-mark, .axis-minor-tick-mark { -fx-fill: null; -fx-stroke: derive(-fx-background, -20%); }
.chart .axis:top { -fx-border-color: transparent transparent derive(-fx-background, -20%) transparent; }
.chart .axis:right { -fx-border-color: transparent transparent transparent derive(-fx-background, -20%); }
.chart .axis:bottom { -fx-border-color: derive(-fx-background, -20%) transparent transparent transparent; }
.chart .axis:left { -fx-border-color: transparent derive(-fx-background, -20%) transparent transparent; }
.chart-series-line, .chart-series-area-line { -fx-stroke: -fx-chart-color; -fx-stroke-width: 2.5; -fx-stroke-line-join: round; -fx-stroke-line-cap: round; -fx-fill: null; }
.chart-series-area-line { -fx-stroke-width: 1; }
.chart-series-area-fill { -fx-stroke: null; }
.chart-symbol { -fx-background-color: -fx-chart-color; -fx-background-radius: 5; -fx-padding: 5; }
.chart-line-symbol, .chart-area-symbol { -fx-background-color: -fx-chart-color, -fx-control-inner-background; -fx-background-insets: 0, 2; -fx-background-radius: 5, 3; -fx-padding: 5; }
.chart-area-symbol { -fx-padding: 3; -fx-background-insets: 0, 1; -fx-background-radius: 3, 2; }
.chart-bar { -fx-bar-fill: -fx-chart-color; -fx-background-color: derive(-fx-bar-fill, -20%), -fx-bar-fill; -fx-background-insets: 0, 1; }
.chart-bubble { -fx-background-color: derive(-fx-bubble-fill, -20%), -fx-bubble-fill; -fx-background-insets: 0, 1; -fx-background-radius: 50%; }
.chart-pie { -fx-pie-color: -fx-chart-color; -fx-background-color: -fx-pie-color; -fx-border-color: -fx-background; }
.chart-pie-label { -fx-fill: -fx-text-background-color; }
.chart-pie-label-line { -fx-stroke: derive(-fx-background, -45%); -fx-fill: null; }
.chart-legend-item-symbol.chart-pie, .chart-legend-item-symbol.chart-bubble { -fx-background-radius: 5; -fx-border-color: null; -fx-border-width: 0; -fx-opacity: 1; }
.chart-legend-item-symbol.chart-line-symbol, .chart-legend-item-symbol.chart-symbol { -fx-padding: 5; }
.chart-legend-item-symbol.area-legend-symbol { -fx-padding: 6; }
.chart-legend-item-symbol.bar-legend-symbol, .chart-legend-item-symbol.bubble-legend-symbol, .chart-legend-item-symbol.pie-legend-symbol { -fx-padding: 8; }
)css";
    }

    void installStyles()
    {
        static const bool installed = [] {
            detail::addUserAgentStylesheet(css);
            return true;
        }();
        (void)installed;
    }
}
