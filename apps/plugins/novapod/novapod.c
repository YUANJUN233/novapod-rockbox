//
// Created by jam233 on 2026/12/27.
//
#include "plugin.h"
#include "nova_link.h"

#define COLOR_ONLINE     LCD_RGBPACK(52, 199, 89)
#define COLOR_BG         LCD_RGBPACK(255, 255, 255)
#define COLOR_TEXT       LCD_RGBPACK(28, 28, 30)
#define COLOR_SUBTEXT    LCD_RGBPACK(142, 142, 147)
#define COLOR_DIVIDER    LCD_RGBPACK(229, 229, 234)
#define COLOR_ACCENT     LCD_RGBPACK(0, 122, 255)
#define COLOR_WHITE      LCD_RGBPACK(255, 255, 255)

#define MENU_COUNT 5
static const char* menu_items[MENU_COUNT] = {"Library", "Playlists", "Albums", "Search", "Shuffle"};

static void draw_main_menu(int selected, bool online) {
    int i;
    int row_height = 30;
    int start_y = 38;

    /* 1. 铺满纯白背景 */
    rb->lcd_set_background(COLOR_BG);
    rb->lcd_clear_display();

    /* 2. 顶部极简标题栏 */
    rb->lcd_set_foreground(COLOR_TEXT);
    rb->lcd_putsxy(14, 10, "NovaPod");

    if (online) {
        rb->lcd_set_foreground(COLOR_ONLINE);
        rb->lcd_putsxy(LCD_WIDTH - 56, 10, "Online");
    } else {
        rb->lcd_set_foreground(COLOR_SUBTEXT);
        rb->lcd_putsxy(LCD_WIDTH - 62, 10, "Offline");
    }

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

#define MAX_TRACKS 20
struct track_row {
    char id[24];
    char title[48];
    char artist[32];
};

static struct track_row g_tracks[MAX_TRACKS];
static uint8_t g_resp_buf[2048];

/* 把 Java 回传的 "id\ttitle\tartist\n" 解析进 g_tracks 数组 */
static int parse_track_list(const uint8_t* data, int len) {
    int count = 0;
    int field = 0; /* 0=id, 1=title, 2=artist */
    int pos = 0;
    int i;

    g_tracks[0].id[0] = '\0';
    g_tracks[0].title[0] = '\0';
    g_tracks[0].artist[0] = '\0';

    for (i = 0; i < len && count < MAX_TRACKS; i++) {
        char c = (char)data[i];
        if (c == '\r') {
            continue;
        } else if (c == '\t') {
            field = field + 1;
            pos = 0;
        } else if (c == '\n') {
            if (g_tracks[count].title[0] != '\0') {
                count = count + 1;
                if (count < MAX_TRACKS) {
                    g_tracks[count].id[0] = '\0';
                    g_tracks[count].title[0] = '\0';
                    g_tracks[count].artist[0] = '\0';
                }
            }
            field = 0;
            pos = 0;
        } else {
            if (field == 0 && pos < 23) {
                g_tracks[count].id[pos] = c;
                g_tracks[count].id[pos + 1] = '\0';
                pos = pos + 1;
            } else if (field == 1 && pos < 47) {
                g_tracks[count].title[pos] = c;
                g_tracks[count].title[pos + 1] = '\0';
                pos = pos + 1;
            } else if (field == 2 && pos < 31) {
                g_tracks[count].artist[pos] = c;
                g_tracks[count].artist[pos + 1] = '\0';
                pos = pos + 1;
            }
        }
    }
    return count;
}

static void draw_library_page(int count, int selected) {
    int i;
    int row_height = 28;
    int start_y = 38;

    rb->lcd_set_background(COLOR_BG);
    rb->lcd_clear_display();

    /* 顶栏 */
    rb->lcd_set_foreground(COLOR_TEXT);
    rb->lcd_putsxy(14, 10, "Library");
    rb->lcd_set_foreground(COLOR_SUBTEXT);
    rb->lcd_putsxyf(LCD_WIDTH - 68, 10, "%d songs", count);
    rb->lcd_set_foreground(COLOR_DIVIDER);
    rb->lcd_fillrect(14, 30, LCD_WIDTH - 28, 1);

    /* 歌曲列表（最多显示当前屏 6 首） */
    for (i = 0; i < count && i < 6; i++) {
        int y = start_y + i * row_height;
        if (i == selected) {
            rb->lcd_set_foreground(COLOR_ACCENT);
            rb->lcd_fillrect(10, y, LCD_WIDTH - 20, row_height - 3);
            rb->lcd_set_background(COLOR_ACCENT);
            rb->lcd_set_foreground(COLOR_WHITE);
            rb->lcd_putsxy(18, y + 6, g_tracks[i].title);
        } else {
            rb->lcd_set_background(COLOR_BG);
            rb->lcd_set_foreground(COLOR_TEXT);
            rb->lcd_putsxy(18, y + 6, g_tracks[i].title);
        }
    }

    /* 底栏显示当前选中歌曲的歌手名 */
    rb->lcd_set_background(COLOR_BG);
    rb->lcd_set_foreground(COLOR_DIVIDER);
    rb->lcd_fillrect(14, LCD_HEIGHT - 26, LCD_WIDTH - 28, 1);
    rb->lcd_set_foreground(COLOR_SUBTEXT);
    if (count > 0) {
        rb->lcd_putsxyf(14, LCD_HEIGHT - 18, "Artist: %s", g_tracks[selected].artist);
    }

    rb->lcd_update();
}

static void show_library_page(void) {
    struct nova_header resp;
    int count;
    int selected = 0;
    bool in_page = true;

    if (!nova_link_request(NOVA_CMD_LIST, NULL, 0, &resp, g_resp_buf, sizeof(g_resp_buf))) {
        rb->splash(HZ, "Failed to load Library");
        return;
    }

    count = parse_track_list(g_resp_buf, resp.length);
    if (count == 0) {
        rb->splash(HZ, "Library is empty");
        return;
    }

    while (in_page) {
        int action;
        draw_library_page(count, selected);
        action = rb->get_action(CONTEXT_LIST, TIMEOUT_BLOCK);

        if (action == ACTION_STD_NEXT || action == ACTION_STD_NEXTREPEAT) {
            selected = selected + 1;
            if (selected >= count) {
                selected = 0;
            }
        } else if (action == ACTION_STD_PREV || action == ACTION_STD_PREVREPEAT) {
            selected = selected - 1;
            if (selected < 0) {
                selected = count - 1;
            }
        } else if (action == ACTION_STD_OK) {
            int id_len = (int)rb->strlen(g_tracks[selected].id);
            struct nova_header play_resp;
            if (nova_link_request(NOVA_CMD_PLAY, (const uint8_t*)g_tracks[selected].id,
                                  (uint16_t)id_len, &play_resp, NULL, 0)) {
                rb->splashf(HZ, "Playing: %s", g_tracks[selected].title);
            } else {
                rb->splash(HZ, "Play failed");
            }
        } else if (action == ACTION_STD_CANCEL) {
            in_page = false;
        }
    }
}

enum plugin_status plugin_start(const void* parameter) {
    int selected = 0;
    bool running = true;
    int action;

    (void)parameter;

    /* 关闭系统自带状态栏，让 NovaPod 全屏接管 320x240 像素 */
    rb->viewportmanager_theme_enable(SCREEN_MAIN, false, NULL);

    bool online = false;
    struct nova_header resp;

    if (nova_link_connect("127.0.0.1", 9000)) {
        if (nova_link_request(NOVA_CMD_PING, NULL, 0, &resp, NULL, 0)) {
            if (resp.type == NOVA_TYPE_OK) {
                online = true;
            }
        }
    }

    while (running) {
        draw_main_menu(selected, online);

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
            if (selected == 0) {
                show_library_page();
            } else {
                rb->splashf(HZ, "Open: %s", menu_items[selected]);
            }
        } else if (action == ACTION_STD_CANCEL) {
            running = false;
        }
    }

    /* 退出前恢复 Rockbox 状态栏 */
    nova_link_close();
    rb->viewportmanager_theme_undo(SCREEN_MAIN, false);
    return PLUGIN_OK;
}