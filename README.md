# SystemColors

Changes the colors of Android 12 and newer, One UI included. Written in C, with `NativeActivity` and a UI drawn entirely with Vulkan.

- **Editor:** one color makes the whole palette.
- **Styles:** 11 ways of making the palette from that color, in the 2021, 2025 and
  2026 versions of Material You. Classic does the same math as `tests/oneui_colors.sh`,
  the script where this app came from.
- **Color by color:** tap any of the 65 colors of the palette to change only that
  one. It gets a dot and stays the same when you change the main color.
- **Quick panel** (only in One UI): a preview of it with the new colors, before
  applying them.
- **Themes:** save the palette with a name to open, update or delete it later.
- **Apply and Restore:** the original colors are kept, to go back to them.
- **Settings** (the icon at the top): choose between root and Shizuku, or let the app
  decide. If none is active, a dialog asks for one when the app opens.

Needs Android 12 or newer, Vulkan and either root (Magisk, KernelSU or APatch) or
Shizuku, which has limits (see below). Themes are kept in the app's data:
uninstalling the app or clearing its data deletes them all.

## Styles and versions

They are Android's, from a C port of Google's
[material-color-utilities](https://github.com/material-foundation/material-color-utilities)
(Apache 2.0, license in `libs/material-color-utilities`).

- **2021:** the original rules.
- **2025:** changes Neutral, Tonal Spot, Vibrant and Expressive. The others stay
  the same.
- **2026:** same as 2025, plus the CMF style, which only exists in it.

In some 2025 and 2026 styles the palette depends on whether the device is in light
or dark mode when you apply it. Themes saved before version 2.1 open as Classic.

## What it changes

| | Root | Shizuku |
| --- | --- | --- |
| **One UI** | the whole system, color by color | what follows Material You, not Samsung's apps nor the quick settings |
| **Other Androids** | the whole system, color by color | the whole system, from the main color and the style |

The app finds out by itself which one it is in.

**Root in One UI.** Calls Samsung's own function (`applyWallpaperColor`, in the
`overlay` service). The backup is in `/data/adb/oneui_paleta_original.txt`, the same file
the script uses.

**Root in other Androids.** Does the same as Shizuku and then adds an overlay
(`com.android.shell:SystemColors`) with each color of the palette. In Android 14 and
newer it also has the colors for each use, such as `system_primary_light`, taken from the
palette.

Android forgets that overlay when it restarts, so the app leaves a script in
`/data/adb/service.d/system_colors.sh`, which Magisk, KernelSU and APatch run at each
start. Restore deletes it. It does nothing if something else changed the color, and
deletes itself if the app was uninstalled.

**Shizuku.** Writes the color and the style to Android's theme setting
(`theme_customization_overlay_packages`), and Android makes the palette. So:

- only the main color and the style count, not single colors nor the version;
- Classic, Fidelity, Content and CMF need root. Neutral, Vibrant, Rainbow, Expressive
  and Fruit Salad need Android 13, and Monochrome needs Android 14;
- it depends on the device having Material You: some manufacturers left it out.

Except for root in One UI, the backup is in the app's data, in `material_backup.txt`:
restore before uninstalling. If Shizuku itself was started with root, everything works as
with root.

## Building

With [vapk](https://github.com/trindadedev13/vapk), Ruby, CMake 3.22+, a JDK and
`aapt2`, `d8`, `zip`, `zipalign` and `apksigner` in the `PATH`:

```bash
git submodule update --init             # downloads VulkUI to libs/vulkui
export ANDROID_HOME=/path/to/sdk        # with platforms/android-34/android.jar
export ANDROID_NDK_HOME=/path/to/ndk
vapk run .
```

The APK is `.build/signed.apk`. vapk compiles the Java classes and calls
`android.rb`, which calls CMake for the C code.

## Signing

The key is not in the repository. To build on your computer, put yours in the root of
the project as `release.keystore` (`.gitignore` already ignores it) and set the
password:

```bash
export KEYSTORE_PASSWORD=...
export KEYSTORE_ALIAS=...   # only if it is not release
export KEY_PASSWORD=...     # only if it differs from the password of the file
```

The APK only updates an installed app if both were signed with the same key.

The workflow `.github/workflows/build.yml` builds and signs on every push to `main`,
or with the **Run workflow** button in the Actions tab. The APK is under **Artifacts**,
in the page of the run. It uses these secrets (Settings > Secrets and variables >
Actions):

| Secret | Value |
| --- | --- |
| `KEYSTORE_BASE64` | the key as text: `base64 -w0 release.keystore` |
| `KEYSTORE_PASSWORD` | the password of the key |
| `KEYSTORE_ALIAS` | optional, if it is not `release` |
| `KEY_PASSWORD` | optional, if it differs from the password of the file |

## Texts

They are in `res/values/strings.xml` (English) and `res/values-pt/strings.xml`.
`cmake/GenerateR.cmake` reads the XML and generates `R.h`, with a constant for each
text:

```c
strings_get(R_string_apply)
strings_format(buf, sizeof buf, R_string_theme_default_name, 3)
```

For a new text, add it to both XML files and use the constant. For another language,
create `res/values-xx/strings.xml`.

## Code

| Folder in `src` | What it has |
| --- | --- |
| `android/` | entry point, strings and Shizuku |
| `ui/` | pages (`*_page.c`), sheets (`*_sheet.c`) and dialogs (`*_dialog.c`) |
| `theme/` | the palette being edited and the saved themes |
| `palette/` | color math, the Classic style and reading the palette |
| `material/` | Material You styles and versions |
| `root/` | `su` or Shizuku, what is done with each and the thread that does it |

`settings.c` keeps what was chosen in the settings.

The buttons, text, Vulkan and `NativeActivity` parts come from
[VulkUI](https://github.com/trindadedev13/VulkUI), a separate project that is a git
submodule in `libs/vulkui`, in the version 1.0 (the tag `v1.0`).

Two things can't be done in C, and are in `java/`: Shizuku only talks to a
`ContentProvider`, and only Java can give Android an overlay with many colors at once
(`ColorOverlay`, which root starts with `app_process`). The rest is C.

The package was `dev.oneui.cores` up to version 2.4 and `mo.syscolors` in 2.5. Android
sees them as different apps: restore the colors in the old one and uninstall it.

A new `.c` file goes in the list in `CMakeLists.txt`.

## Tests on the computer

```bash
cmake -B build -DTEST_FONT=/path/to/Roboto-Regular.ttf
cmake --build build && ctest --test-dir build --output-on-failure
```

They compare the app with the original script (with fake `su` and `service`) and the
styles with Google's code, simulate Shizuku and an Android that is not One UI, test the themes and use the interface with
taps. The interface test needs a Vulkan driver with
`VK_EXT_headless_surface`, such as lavapipe, and the validation layers.

## License

[GPLv3](LICENSE). The styles and versions in `src/material` are a port of Google's
material-color-utilities, which is under the Apache License 2.0
(`libs/material-color-utilities/LICENSE`).
