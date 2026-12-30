# NoFireWalk

SKSE plugin that stops the player from walking into hearth fires in interior cells.

Requires SKSE and Address Library for SKSE Plugins. Skyrim VR is not supported.

Optional `SKSE/Plugins/NoFireWalk.ini`, one entry per line:

    fxfirewithember = 70

The key is part of the fire model's file name, the value is the radius at scale 1.0.
The log (`NoFireWalk.log` in the SKSE log folder) lists fire models found in each interior.

License: GPL-3.0. The files in `ports/`, `CMakePresets.json` and `vcpkg-configuration.json`
come from TMS_RPA by cashboxs (https://github.com/cashboxs/TMS_RPA).
