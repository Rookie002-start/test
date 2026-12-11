#include <zephyr/linker/iterable_sections.h>

SECTION_PROLOGUE(nodeflow_node_area, ,)
{
	PLACE_SYMBOL_HERE(_nodeflow_node_list_start);
	KEEP(*(SORT_BY_NAME(._nodeflow_node.static.p_?_*)))
	KEEP(*(SORT_BY_NAME(._nodeflow_node.static.p_??_*)))
	KEEP(*(SORT_BY_NAME(._nodeflow_node.static.p_???_*)))
	KEEP(*(SORT_BY_NAME(._nodeflow_node.static.p_????_*)))
	KEEP(*(SORT_BY_NAME(._nodeflow_node.static.p_?????_*)))
	PLACE_SYMBOL_HERE(_nodeflow_node_list_end);
} GROUP_ROM_LINK_IN(RAMABLE_REGION, ROMABLE_REGION)
