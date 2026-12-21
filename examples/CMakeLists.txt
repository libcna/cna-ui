# SPDX-License-Identifier: MIT
# Each example is one directory with a main.cpp.
function(cnaui_add_example name)
    add_executable(cnaui_example_${name} ${name}/main.cpp)
    target_link_libraries(cnaui_example_${name} PRIVATE cnaui::cnaui cnaui_build_flags)
    set_target_properties(cnaui_example_${name} PROPERTIES OUTPUT_NAME ${name})
    cna_deploy_runtime(cnaui_example_${name})
endfunction()

cnaui_add_example(hello-world)
cnaui_add_example(button-label)
cnaui_add_example(embedded-game)
cnaui_add_example(text-input)
cnaui_add_example(menus-sliders)
cnaui_add_example(panes)
cnaui_add_example(lists)
cnaui_add_example(tables)
cnaui_add_example(dialogs)
cnaui_add_example(pickers)
