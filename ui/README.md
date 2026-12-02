# ui/

Put the C code exported from the **LVGL Editor** here.

When you export a project, the Editor drops a set of `.c`/`.h` files plus a
`CMakeLists.txt` (that builds a `lib-ui` target) and your assets into this
folder. The top-level `CMakeLists.txt` detects `ui/CMakeLists.txt`
automatically, links `lib-ui`, and defines `HAS_UI` so that `main.c` calls:

```c
#include "ui/ui.h"

ui_init("A:ui");
```

No screen is loaded yet. To show one, edit `src/main.c` and uncomment the
example call, with your screen's create function:

```c
lv_screen_load(your_screen_create());
```

Until you export something, this folder only contains this README and the
project still builds and runs (showing the LVGL widgets demo).
