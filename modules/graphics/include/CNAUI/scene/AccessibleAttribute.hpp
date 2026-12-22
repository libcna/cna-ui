// SPDX-License-Identifier: MIT
#pragma once

#include "CNAUI/detail/EnumClass.hpp"

namespace cnaui::scene
{
    /// What can be asked about a node with Node::queryAccessibleAttribute(). The comment of that method tells the type
    /// of each answer.
    class AccessibleAttribute
    {
    public:
        enum class Value
        {
            ACCELERATOR, BOUNDS, BOUNDS_FOR_RANGE, CARET_OFFSET, CHILDREN, COLUMN_AT_INDEX, CELL_AT_ROW_COLUMN, COLUMN_COUNT, COLUMN_INDEX,
            CONTENTS, DISABLED, DISCLOSURE_LEVEL, DATE, EDITABLE, EXPANDED, FOCUS_ITEM, FOCUS_NODE, FOCUSED, FONT, HEADER, HELP,
            HORIZONTAL_SCROLLBAR, INDETERMINATE, TOGGLE_STATE, ITEM_AT_INDEX, ITEM_COUNT, INDEX, LABELED_BY, LEAF, LINE_END,
            LINE_FOR_OFFSET, LINE_START, MIN_VALUE, MAX_VALUE, MNEMONIC, MULTIPLE_SELECTION, NODE_AT_POINT, OFFSET_AT_POINT, ORIENTATION,
            OVERFLOW_BUTTON, PARENT, PARENT_MENU, ROLE, ROLE_DESCRIPTION, ROW_AT_INDEX, ROW_COUNT, ROW_INDEX, SCENE, SELECTED,
            SELECTED_ITEMS, SELECTION_END, SELECTION_START, SUBMENU, TEXT, TREE_ITEM_AT_INDEX, TREE_ITEM_COUNT, TREE_ITEM_PARENT, VALUE,
            VERTICAL_SCROLLBAR, VISIBLE, VISITED
        };
        CNAUI_ENUM_CLASS(AccessibleAttribute)
        /// The answer to TOGGLE_STATE.
        enum class ToggleState { UNCHECKED, CHECKED, INDETERMINATE };
        static const AccessibleAttribute
            ACCELERATOR, BOUNDS, BOUNDS_FOR_RANGE, CARET_OFFSET, CHILDREN, COLUMN_AT_INDEX, CELL_AT_ROW_COLUMN, COLUMN_COUNT, COLUMN_INDEX,
            CONTENTS, DISABLED, DISCLOSURE_LEVEL, DATE, EDITABLE, EXPANDED, FOCUS_ITEM, FOCUS_NODE, FOCUSED, FONT, HEADER, HELP,
            HORIZONTAL_SCROLLBAR, INDETERMINATE, TOGGLE_STATE, ITEM_AT_INDEX, ITEM_COUNT, INDEX, LABELED_BY, LEAF, LINE_END,
            LINE_FOR_OFFSET, LINE_START, MIN_VALUE, MAX_VALUE, MNEMONIC, MULTIPLE_SELECTION, NODE_AT_POINT, OFFSET_AT_POINT, ORIENTATION,
            OVERFLOW_BUTTON, PARENT, PARENT_MENU, ROLE, ROLE_DESCRIPTION, ROW_AT_INDEX, ROW_COUNT, ROW_INDEX, SCENE, SELECTED,
            SELECTED_ITEMS, SELECTION_END, SELECTION_START, SUBMENU, TEXT, TREE_ITEM_AT_INDEX, TREE_ITEM_COUNT, TREE_ITEM_PARENT, VALUE,
            VERTICAL_SCROLLBAR, VISIBLE, VISITED;
    };
    inline constexpr AccessibleAttribute
        AccessibleAttribute::ACCELERATOR{Value::ACCELERATOR}, AccessibleAttribute::BOUNDS{Value::BOUNDS},
        AccessibleAttribute::BOUNDS_FOR_RANGE{Value::BOUNDS_FOR_RANGE}, AccessibleAttribute::CARET_OFFSET{Value::CARET_OFFSET},
        AccessibleAttribute::CHILDREN{Value::CHILDREN}, AccessibleAttribute::COLUMN_AT_INDEX{Value::COLUMN_AT_INDEX},
        AccessibleAttribute::CELL_AT_ROW_COLUMN{Value::CELL_AT_ROW_COLUMN}, AccessibleAttribute::COLUMN_COUNT{Value::COLUMN_COUNT},
        AccessibleAttribute::COLUMN_INDEX{Value::COLUMN_INDEX}, AccessibleAttribute::CONTENTS{Value::CONTENTS},
        AccessibleAttribute::DISABLED{Value::DISABLED}, AccessibleAttribute::DISCLOSURE_LEVEL{Value::DISCLOSURE_LEVEL},
        AccessibleAttribute::DATE{Value::DATE}, AccessibleAttribute::EDITABLE{Value::EDITABLE},
        AccessibleAttribute::EXPANDED{Value::EXPANDED}, AccessibleAttribute::FOCUS_ITEM{Value::FOCUS_ITEM},
        AccessibleAttribute::FOCUS_NODE{Value::FOCUS_NODE}, AccessibleAttribute::FOCUSED{Value::FOCUSED},
        AccessibleAttribute::FONT{Value::FONT}, AccessibleAttribute::HEADER{Value::HEADER}, AccessibleAttribute::HELP{Value::HELP},
        AccessibleAttribute::HORIZONTAL_SCROLLBAR{Value::HORIZONTAL_SCROLLBAR}, AccessibleAttribute::INDETERMINATE{Value::INDETERMINATE},
        AccessibleAttribute::TOGGLE_STATE{Value::TOGGLE_STATE}, AccessibleAttribute::ITEM_AT_INDEX{Value::ITEM_AT_INDEX},
        AccessibleAttribute::ITEM_COUNT{Value::ITEM_COUNT}, AccessibleAttribute::INDEX{Value::INDEX},
        AccessibleAttribute::LABELED_BY{Value::LABELED_BY}, AccessibleAttribute::LEAF{Value::LEAF},
        AccessibleAttribute::LINE_END{Value::LINE_END}, AccessibleAttribute::LINE_FOR_OFFSET{Value::LINE_FOR_OFFSET},
        AccessibleAttribute::LINE_START{Value::LINE_START}, AccessibleAttribute::MIN_VALUE{Value::MIN_VALUE},
        AccessibleAttribute::MAX_VALUE{Value::MAX_VALUE}, AccessibleAttribute::MNEMONIC{Value::MNEMONIC},
        AccessibleAttribute::MULTIPLE_SELECTION{Value::MULTIPLE_SELECTION}, AccessibleAttribute::NODE_AT_POINT{Value::NODE_AT_POINT},
        AccessibleAttribute::OFFSET_AT_POINT{Value::OFFSET_AT_POINT}, AccessibleAttribute::ORIENTATION{Value::ORIENTATION},
        AccessibleAttribute::OVERFLOW_BUTTON{Value::OVERFLOW_BUTTON}, AccessibleAttribute::PARENT{Value::PARENT},
        AccessibleAttribute::PARENT_MENU{Value::PARENT_MENU}, AccessibleAttribute::ROLE{Value::ROLE},
        AccessibleAttribute::ROLE_DESCRIPTION{Value::ROLE_DESCRIPTION}, AccessibleAttribute::ROW_AT_INDEX{Value::ROW_AT_INDEX},
        AccessibleAttribute::ROW_COUNT{Value::ROW_COUNT}, AccessibleAttribute::ROW_INDEX{Value::ROW_INDEX},
        AccessibleAttribute::SCENE{Value::SCENE}, AccessibleAttribute::SELECTED{Value::SELECTED},
        AccessibleAttribute::SELECTED_ITEMS{Value::SELECTED_ITEMS}, AccessibleAttribute::SELECTION_END{Value::SELECTION_END},
        AccessibleAttribute::SELECTION_START{Value::SELECTION_START}, AccessibleAttribute::SUBMENU{Value::SUBMENU},
        AccessibleAttribute::TEXT{Value::TEXT}, AccessibleAttribute::TREE_ITEM_AT_INDEX{Value::TREE_ITEM_AT_INDEX},
        AccessibleAttribute::TREE_ITEM_COUNT{Value::TREE_ITEM_COUNT}, AccessibleAttribute::TREE_ITEM_PARENT{Value::TREE_ITEM_PARENT},
        AccessibleAttribute::VALUE{Value::VALUE}, AccessibleAttribute::VERTICAL_SCROLLBAR{Value::VERTICAL_SCROLLBAR},
        AccessibleAttribute::VISIBLE{Value::VISIBLE}, AccessibleAttribute::VISITED{Value::VISITED};
}
