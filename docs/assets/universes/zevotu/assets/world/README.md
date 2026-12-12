# World data

Each `areas/*.csv` file declares one environment per travel destination.

Columns: `type,style,x,y,size,label`. Supported types: `building`, `tree`, `animal`, `vehicle`, `rock`, `water`, and `road`.

Road styles: `single-horizontal`, `single-vertical`, `dual-horizontal`, `curve`. Size scales segment length.

World canvas is 3600 x 2600 units per area, independent of monitor resolution.
This is a data-driven prototype: complex collision, road networks, biome transitions and pathfinding remain future tasks.
