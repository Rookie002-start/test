if(NOT CONFIG_CPP OR CONFIG_STD_CPP_VERSION LESS 202002)
  message(FATAL_ERROR "NodeFlow requires CONFIG_CPP=y and C++20 or newer")
endif()

zephyr_include_directories(../include)

zephyr_library_named(new_framework)
zephyr_library_sources(../src/node_manager.cpp)
zephyr_library_sources_ifdef(CONFIG_NEW_FRAMEWORK_DIAGNOSTICS ../src/startup_diagnostics.cpp)
zephyr_library_sources_ifdef(CONFIG_NEW_FRAMEWORK_SAMPLE_CHANNEL ../src/sample_channel.cpp)
zephyr_library_sources_ifdef(CONFIG_NEW_FRAMEWORK_PERIODIC ../src/periodic.cpp)

zephyr_linker_sources(SECTIONS nodes.ld)
zephyr_linker_section(NAME nodeflow_node_area GROUP RODATA_REGION NOINPUT)
zephyr_linker_section_configure(
  SECTION nodeflow_node_area
  INPUT
    "._nodeflow_node.static.p_?_*"
    "._nodeflow_node.static.p_??_*"
    "._nodeflow_node.static.p_???_*"
    "._nodeflow_node.static.p_????_*"
    "._nodeflow_node.static.p_?????_*"
  SYMBOLS _nodeflow_node_list_start _nodeflow_node_list_end
  KEEP SORT NAME
)
