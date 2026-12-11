zephyr_include_directories(../include)

zephyr_library_named(new_framework)
zephyr_library_sources(../src/node_manager.c)
zephyr_library_sources_ifdef(CONFIG_NEW_FRAMEWORK_DIAGNOSTICS ../src/startup_diagnostics.c)
zephyr_library_sources_ifdef(CONFIG_NEW_FRAMEWORK_SAMPLE_CHANNEL ../src/sample_channel.c)
zephyr_library_sources_ifdef(CONFIG_NEW_FRAMEWORK_PERIODIC ../src/periodic.c)

zephyr_linker_sources(SECTIONS nodes.ld)
zephyr_iterable_section(NAME new_framework_node GROUP RODATA_REGION)
