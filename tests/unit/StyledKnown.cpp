// SPDX-License-Identifier: MIT
// What nodes tell once they are in a scene and styled, where that is something else than in JavaFX 21, on purpose.
// "*" stands for every class.
#include "GettersSupport.hpp"

const std::map<std::string, std::string>& cnaui::test::StyledLikeJavaFX::knownStyled()
{
    static const std::map<std::string, std::string> all{
        // The colours are those of the own style sheet of CNAUI, not those of the style sheet of JavaFX.
        {"* textFill", "0x1f2933ff"},
        {"Hyperlink textFill", "0x2f7dd1ff"},
        {"* tickLabelFill", "0x313e4bff"},
        // The cells of trees and tables have the padding that makes their rows as high as those of JavaFX with the font of
        // CNAUI, whose lines are lower.
        {"CheckBoxTableCell padding", "Insets [top=3.3, right=7.6, bottom=3.3, left=7.6]"},
        {"CheckBoxTreeCell padding", "Insets [top=3.8, right=7.6, bottom=3.8, left=3.3]"},
        {"CheckBoxTreeTableCell padding", "Insets [top=3.3, right=7.6, bottom=3.3, left=7.6]"},
        {"ChoiceBoxTableCell padding", "Insets [top=3.3, right=7.6, bottom=3.3, left=7.6]"},
        {"ChoiceBoxTreeCell padding", "Insets [top=3.8, right=7.6, bottom=3.8, left=3.3]"},
        {"ChoiceBoxTreeTableCell padding", "Insets [top=3.3, right=7.6, bottom=3.3, left=7.6]"},
        {"ComboBoxTableCell padding", "Insets [top=3.3, right=7.6, bottom=3.3, left=7.6]"},
        {"ComboBoxTreeCell padding", "Insets [top=3.8, right=7.6, bottom=3.8, left=3.3]"},
        {"ComboBoxTreeTableCell padding", "Insets [top=3.3, right=7.6, bottom=3.3, left=7.6]"},
        {"ProgressBarTableCell padding", "Insets [top=3.3, right=7.6, bottom=3.3, left=7.6]"},
        {"ProgressBarTreeTableCell padding", "Insets [top=3.3, right=7.6, bottom=3.3, left=7.6]"},
        {"TableCell padding", "Insets [top=3.3, right=7.6, bottom=3.3, left=7.6]"},
        {"TextFieldTableCell padding", "Insets [top=3.3, right=7.6, bottom=3.3, left=7.6]"},
        {"TextFieldTreeCell padding", "Insets [top=3.8, right=7.6, bottom=3.8, left=3.3]"},
        {"TextFieldTreeTableCell padding", "Insets [top=3.3, right=7.6, bottom=3.3, left=7.6]"},
        {"TreeCell padding", "Insets [top=3.8, right=7.6, bottom=3.8, left=3.3]"},
        {"TreeTableCell padding", "Insets [top=3.3, right=7.6, bottom=3.3, left=7.6]"},
        // The padding is at the control where JavaFX has it at a part inside, or the other way round.
        {"ChoiceBox padding", "Insets [top=0.0, right=0.0, bottom=0.0, left=8.7]"},
        {"DateCell padding", "Insets [top=4.3, right=7.6, bottom=4.3, left=7.6]"},
        {"Hyperlink padding", "Insets [top=3.3, right=3.3, bottom=3.3, left=3.3]"},
        {"MenuBar padding", "Insets [top=0.0, right=8.7, bottom=1.0, left=8.7]"},
        {"MenuButton padding", "Insets [top=4.3, right=6.5, bottom=4.3, left=8.7]"},
        {"Separator padding", "Insets [top=1.0, right=0.0, bottom=1.0, left=0.0]"},
        {"SplitMenuButton padding", "Insets [top=4.3, right=0.0, bottom=4.3, left=8.7]"},
        {"TextArea padding", "Insets [top=1.0, right=1.0, bottom=1.0, left=1.0]"},
        // The box of a check box or of a radio button keeps its distance from the text itself.
        {"CheckBox labelPadding", "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]"},
        {"RadioButton labelPadding", "Insets [top=0.0, right=0.0, bottom=0.0, left=0.0]"},
        // The text of a menu button is its child, not a label inside; a date cell is in the middle as in a date picker.
        {"CheckBoxTableCell alignment", "CENTER_LEFT"},
        {"DateCell alignment", "CENTER"},
        {"MenuButton alignment", "CENTER_LEFT"},
        // The text field inside has the focus, not the control around it.
        {"DatePicker focusTraversable", "false"},
        {"Spinner focusTraversable", "false"},
        // The whole row of a table takes the mouse.
        {"TableRow pickOnBounds", "true"},
        {"TreeTableRow pickOnBounds", "true"},
        // An axis is at the bottom until its chart places it.
        {"CategoryAxis side", "BOTTOM"},
        {"NumberAxis side", "BOTTOM"},
        // A tab is as high as what is in it; the style sheet of JavaFX gives it a fixed height.
        {"TabPane tabMaxHeight", "1.7976931348623157E308"},
        {"TabPane tabMinHeight", "0.0"},
    };
    return all;
}
