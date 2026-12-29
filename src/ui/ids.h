#ifndef IDS_H
#define IDS_H

/* Widgets of the app, for VkUi. Lists add their index to a base value, so the
 * bases need room between them. */
enum widget_id {
        ID_PAGE = 1, /* the scrolling, one for each enum page */
        ID_MODAL = 10,
        ID_SETTINGS,
        ID_ACCESS_CARD,
        ID_APPLY,
        ID_RESTORE,
        ID_CLEAR_EDITS,
        ID_SAVE_THEME,
        /* sheet and dialog buttons */
        ID_SHEET_CANCEL,
        ID_SHEET_OK,
        ID_SHEET_EXTRA,
        ID_ERASE,
        /* bases */
        ID_TAB = 50,
        ID_SHOW = 60,
        ID_SPEC = 70,
        ID_STYLE = 80,
        ID_SEED_PICKER = 100,
        ID_COLOR_PICKER = 110,
        ID_ACCESS = 120, /* settings */
        ID_ACCESS_DIALOG = 130,
        ID_PRESET = 300,
        ID_KEY = 400, /* hex keypad */
        ID_KEYBOARD = 430, /* takes VKUI_KEYBOARD_IDS */
        ID_SWATCH = 500,
        ID_THEME_OPEN = 1000,
        ID_THEME_DELETE = 2000
};

#endif
