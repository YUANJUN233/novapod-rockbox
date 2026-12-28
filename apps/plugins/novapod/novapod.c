//
// Created by jam233 on 2026/12/27.
//
#include "plugin.h"

#define COLOR_BG         LCD_RGBPACK(255, 255, 255)
#define COLOR_TEXT       LCD_RGBPACK(28, 28, 30)
#define COLOR_SUBTEXT    LCD_RGBPACK(142, 142, 147)
#define COLOR_DIVIDER    LCD_RGBPACK(229, 229, 234)
#define COLOR_ACCENT     LCD_RGBPACK(0, 122, 255)
#define COLOR_WHITE      LCD_RGBPACK(255, 255, 255)

#define MENU_COUNT 5
static const char *menu_items[MENU_COUNT] = {
    "Library",
    "Playlists",
    "Albums",
    "Search",
    "Shuffle"
};

static void draw_main_menu(int selected)
{
    int i;
    int row_height = 30;
    int start_y = 38;

    /* 1. 铺满纯白背景 */
    rb->lcd_set_background(COLOR_BG);
    rb->lcd_clear_display();

    /* 2. 顶部极简标题栏 */
    rb->lcd_set_foreground(COLOR_TEXT);
    rb->lcd_putsxy(14, 10, "NovaPod");

    rb->lcd_set_foreground(COLOR_SUBTEXT);
    rb->lcd_putsxy(LCD_WIDTH - 62, 10, "Offline");

    /* 标题栏下方 1 像素极细分割线 */
    rb->lcd_set_foreground(COLOR_DIVIDER);
    rb->lcd_fillrect(14, 30, LCD_WIDTH - 28, 1);

    /* 3. 绘制 5 个菜单项 */
    for (i = 0; i < MENU_COUNT; i++) {
        int y = start_y + i * row_height;

        if (i == selected) {
            /* 选中行：苹果蓝圆角感高亮条 + 白色文字 */
            rb->lcd_set_foreground(COLOR_ACCENT);
            rb->lcd_fillrect(10, y, LCD_WIDTH - 20, row_height - 4);

            rb->lcd_set_background(COLOR_ACCENT);
            rb->lcd_set_foreground(COLOR_WHITE);
            rb->lcd_putsxy(20, y + 6, menu_items[i]);
            rb->lcd_putsxy(LCD_WIDTH - 26, y + 6, ">");
        } else {
            /* 普通行：白底黑字，留出呼吸感 */
            rb->lcd_set_background(COLOR_BG);
            rb->lcd_set_foreground(COLOR_TEXT);
            rb->lcd_putsxy(20, y + 6, menu_items[i]);
        }
    }

    /* 4. 底部极简提示条 */
    rb->lcd_set_background(COLOR_BG);
    rb->lcd_set_foreground(COLOR_DIVIDER);
    rb->lcd_fillrect(14, LCD_HEIGHT - 26, LCD_WIDTH - 28, 1);

    rb->lcd_set_foreground(COLOR_SUBTEXT);
    rb->lcd_putsxy(14, LCD_HEIGHT - 18, "Wheel: Move   Select: Open   Menu: Exit");

    /* 5. 把画好的帧缓冲一口气刷到屏幕上 */
    rb->lcd_update();
}

enum plugin_status plugin_start(const void *parameter)
{
    int selected = 0;
    bool running = true;
    int action;

    (void)parameter;

    /* 关闭系统自带状态栏，让 NovaPod 全屏接管 320x240 像素 */
    rb->viewportmanager_theme_enable(SCREEN_MAIN, false, NULL);

    while (running) {
        draw_main_menu(selected);

        /* 阻塞等待滚轮或按键事件（兼容模拟器键盘和真机 Click Wheel） */
        action = rb->get_action(CONTEXT_LIST, TIMEOUT_BLOCK);

        if (action == ACTION_STD_NEXT || action == ACTION_STD_NEXTREPEAT) {
            selected = selected + 1;
            if (selected >= MENU_COUNT) {
                selected = 0;
            }
        } else if (action == ACTION_STD_PREV || action == ACTION_STD_PREVREPEAT) {
            selected = selected - 1;
            if (selected < 0) {
                selected = MENU_COUNT - 1;
            }
        } else if (action == ACTION_STD_OK) {
            rb->splashf(HZ, "Open: %s", menu_items[selected]);
        } else if (action == ACTION_STD_CANCEL) {
            running = false;
        }
    }

    /* 退出前恢复 Rockbox 状态栏 */
    rb->viewportmanager_theme_undo(SCREEN_MAIN, false);
    return PLUGIN_OK;


}