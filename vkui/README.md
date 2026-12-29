# VkUi

A small immediate-mode UI library in C, drawn with Vulkan. It was made for Android
programs written only in C (`NativeActivity`), but its core does not depend on Android.

![The gallery example: buttons, options, a slider, a color picker, a dialog and a keyboard](docs/gallery.png)

- Buttons, tabs, options, switches, sliders, color picker, text field and keyboard.
- Lists that scroll, cards that grow with what is in them, sheets and dialogs.
- Text with any TrueType font, and shapes with smooth edges at any density.
- No global variables, no dependencies to install, and only draws when something
  changes.
- `vulkan.h` and the NDK are all it needs. `libvulkan` is loaded at runtime.

## A whole program

```c
#include "vkui/android.h"

enum { ID_BUTTON = 1 };

static void frame(struct vkui *ui, void *user)
{
        const struct vkui_frame *f = vkui_current_frame(ui);
        struct vkui_rect r = { vkui_dp(ui, 24), f->height / 2,
                               f->width - vkui_dp(ui, 48),
                               vkui_dp(ui, VKUI_BUTTON_HEIGHT) };
        static int clicks;
        char label[32];

        snprintf(label, sizeof label, "Clicked %d times", clicks);
        if (vkui_button(ui, ID_BUTTON, r, label, VKUI_PRIMARY, true))
                ++clicks;
}

static const struct vkui_android_app app = { .frame = frame };

__attribute__((visibility("default"))) void
ANativeActivity_onCreate(ANativeActivity *activity, void *saved, size_t size)
{
        vkui_android_run(activity, &app);
}
```

There are no widget objects: each frame describes the whole interface again. A widget
function draws the widget, looks at the touch and returns what happened. When something
changed, the next frame already shows it.

[`examples/gallery`](examples/gallery) uses everything.

## Adding it to a project

Copy the folder (or add it as a submodule) and, in CMake:

```cmake
add_subdirectory(vkui)
target_link_libraries(my_app PRIVATE vkui::vkui)
```

It needs CMake 3.22 and a C11 compiler, and Android 8 (API 26) with Vulkan 1.0. The
headers also work in C++.

## The API

The headers are the documentation:

| Header | What it is for |
| --- | --- |
| [`vkui/vkui.h`](include/vkui/vkui.h) | everything that describes the interface |
| [`vkui/android.h`](include/vkui/android.h) | runs it in a `NativeActivity`: window, touch, back button, light and dark |
| [`vkui/vulkan.h`](include/vkui/vulkan.h) | connects it to any other Vulkan surface |

### Ids

Each widget that can be touched has a number, chosen by the program and different from
the others on the screen. Some take more than one, which the header says. Lists add the
index to a base:

```c
if (vkui_button(ui, ID_DELETE + i, r, "Delete", VKUI_DANGER, true))
```

### Layout

Widgets take a rectangle in pixels. A `struct vkui_column` hands them out from top to
bottom, and `vkui_split()` puts things side by side:

```c
struct vkui_column list = vkui_scroll_begin(ui, ID_LIST, area, vkui_dp(ui, 12));
struct vkui_column card = vkui_card_begin(ui, ID_CARD, &list, vkui_dp(ui, 10));
struct vkui_rect row = vkui_next(&card, vkui_dp(ui, VKUI_BUTTON_HEIGHT));

vkui_button(ui, ID_NO, vkui_split(row, 0, 2, gap), "No", VKUI_NORMAL, true);
vkui_button(ui, ID_YES, vkui_split(row, 1, 2, gap), "Yes", VKUI_PRIMARY, true);
vkui_card_end(ui, ID_CARD, &list, &card);
vkui_scroll_end(ui, ID_LIST, &list);
```

### Dialogs

Draw them last. What is behind stops reacting while they are there:

```c
if (asking) {
        if (!vkui_modal_begin(ui, ID_DIALOG, VKUI_DIALOG, max_width, height, &r)) {
                asking = false; /* a tap outside */
        } else {
                ...
                vkui_modal_end(ui);
        }
}
```

### Theme

`vkui_default_theme(dark, accent)` makes one from a color. It is a plain struct: change
what you want and call `vkui_set_theme()`.

### New widgets

The ones in the library only use the shapes, `vkui_clicked()`, `vkui_dragged()` and
`vkui_is_held()`, which are all public:

```c
bool heart(struct vkui *ui, vkui_id id, struct vkui_rect r)
{
        bool clicked = vkui_clicked(ui, id, r);

        vkui_draw_circle(ui, r.x + r.w / 2, r.y + r.h / 2, r.h / 2,
                         vkui_theme(ui)->accent);
        return clicked;
}
```

### Other platforms

Create the context with `vkui_create()` and a font, connect it with `vkui_attach()`, and
for each frame call `vkui_begin()`, the widgets, `vkui_end()` and `vkui_present()`.
[`tests/headless.c`](tests/headless.c) does it without a screen, and
[`src/android/loop.c`](src/android/loop.c) is the complete one.

## Limits

- Only Latin-1 characters; the others become `?`. No right-to-left text.
- One finger.
- The system keyboard does not work in a `NativeActivity`, so there is one here, only with
  the Latin alphabet.
- No screen reader support.
- Version 0.1: the API may still change.

## Building the example

With [vapk](https://github.com/trindadedev13/vapk) (`project.yml` says how to make a
key):

```bash
cd examples/gallery
export ANDROID_HOME=/path/to/sdk ANDROID_NDK_HOME=/path/to/ndk
vapk run .
```

## Tests

They run on a PC, without a screen. They need a Vulkan driver with
`VK_EXT_headless_surface` (lavapipe), the validation layers and a font:

```bash
cmake -B build -DVKUI_TESTS=ON -DVKUI_TEST_FONT=/path/to/Roboto-Regular.ttf
cmake --build build && ctest --test-dir build --output-on-failure
```

To test your own program in the same way, link `vkui_headless` and look for what is on the
screen with `vkui_find_text()`.

## Code

| Where | What it has |
| --- | --- |
| `src/context.c` | life cycle, frames and theme |
| `src/draw.c`, `text.c`, `color.c` | shapes, text and colors |
| `src/input.c`, `layout.c` | touch, scrolling, cards and dialogs |
| `src/widgets.c`, `color_picker.c`, `keyboard.c` | widgets |
| `src/gpu_*.c` | the Vulkan renderer |
| `src/android/` | the `NativeActivity` part |
| `shaders/` | run `build.sh` after changing one (uses `glslangValidator`) |

`third_party/stb_truetype.h` is by Sean Barrett (public domain or MIT).
