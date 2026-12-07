/**
 * @file port_menu.c
 * @brief Adapter connecting Sacred Odyssey port to shared menu-extras-vita (vita_menu).
 */
#include "port_menu.h"
#include "vita_menu.h"
#include "utils/logger.h"

#include <psp2/ctrl.h>
#include <psp2/touch.h>
#include <stddef.h>
#include <string.h>

extern void vglWaitVblankStart(GLboolean enable);
extern const unsigned char font8x8[256 * 8];
const struct {
    const unsigned char *glyphs;
} psvDebugScreenFont = { font8x8 };

#define BTN_L (SCE_CTRL_LTRIGGER | SCE_CTRL_L1)
#define BTN_R (SCE_CTRL_RTRIGGER | SCE_CTRL_R1)

static const vita_menu_action_t so_actions[A_COUNT] = {
    [A_ATTACK]   = { "Sword attack",          SCE_CTRL_CROSS,    A_ATTACK },
    [A_SHIELD]   = { "Shield / Defense",      SCE_CTRL_CIRCLE,   A_SHIELD },
    [A_MINIMAP]  = { "Map / Minimap",         SCE_CTRL_SQUARE,   A_MINIMAP },
    [A_HORSE]    = { "Mount / Dismount",      SCE_CTRL_TRIANGLE, A_HORSE },
    [A_LOCK_DEF] = { "Defense / Target lock", BTN_L,             A_LOCK_DEF },
    [A_MOUNT]    = { "Horse / Sprint",        BTN_R,             A_MOUNT },
    [A_PAUSE]    = { "Pause menu",            SCE_CTRL_START,    A_PAUSE },
    [A_MENU]     = { "In-game menu / Bag",    SCE_CTRL_SELECT,   A_MENU },
};

uint32_t g_bind[A_COUNT];
int g_touch_hidden = 1;
int g_vsync = 0;
int g_aspect_original = 0;
int g_filter_mode = FILTER_SMOOTH;

static uint32_t m_prev = 0;
static int m_need_release = 0;

static void sync_from_cfg(const vita_menu_config_t *cfg, int apply_gl) {
    if (!cfg) return;
    for (int a = 0; a < A_COUNT; a++)
        g_bind[a] = cfg->bindings[a];

    g_touch_hidden = !cfg->vbuttons_visible;
    g_vsync = 0;
    g_aspect_original = cfg->aspect_original ? 1 : 0;

    if (cfg->filter_nearest) {
        g_filter_mode = FILTER_NEAR;
    } else if (cfg->shader_mode == VITA_SHADER_SHARPEN) {
        g_filter_mode = FILTER_SHARP;
    } else {
        g_filter_mode = FILTER_SMOOTH;
    }

    if (apply_gl) {
        vglWaitVblankStart(GL_FALSE);
    }
}

static void on_menu_apply(const vita_menu_config_t *cfg, void *user_ctx) {
    (void)user_ctx;
    sync_from_cfg(cfg, 1);
}

void port_config_load(void) {
    vita_menu_desc_t desc = {
        .game_title = "SACRED ODYSSEY",
        .data_slug = "sacredodyssey",
        .app_version = "1.0.0",
        .github_repo = "MetalSyntax/Sacred-Odyssey-vita",
        .base_w = 800,
        .base_h = 480,
        .capabilities = VITA_CAP_VBUTTONS |
                        VITA_CAP_ASPECT |
                        VITA_CAP_FILTER |
                        VITA_CAP_MSAA |
                        VITA_CAP_SHADER |
                        VITA_CAP_FPS_COUNTER |
                        VITA_CAP_POWER_PROFILE |
                        VITA_CAP_GITHUB_UPDATE |
                        VITA_CAP_GITHUB_ISSUE,
        .actions = so_actions,
        .num_actions = A_COUNT,
        .on_apply = on_menu_apply,
        .user_ctx = NULL,
    };

    vita_menu_init(&desc);
    sync_from_cfg(vita_menu_get_config(), 0);
    l_info("[port_menu] config: touch=%s vsync=%d aspect=%d filter=%d msaa=%d",
           g_touch_hidden ? "hidden" : "shown", g_vsync, g_aspect_original,
           g_filter_mode, vita_menu_get_config()->msaa);
}

void port_config_save(void) {
    vita_menu_save();
}

void menu_open(void) {
    m_need_release = 1;
    m_prev = 0;
    vita_menu_open();
}

int menu_active(void) {
    return vita_menu_active();
}

int menu_quit_requested(void) {
    return 0;
}

int menu_frame(void) {
    SceCtrlData pad;
    SceTouchData touch;
    memset(&pad, 0, sizeof(pad));
    memset(&touch, 0, sizeof(touch));
    sceCtrlPeekBufferPositive(0, &pad, 1);
    if (sceTouchPeek(SCE_TOUCH_PORT_FRONT, &touch, 1) < 1)
        touch.reportNum = 0;

    uint32_t held = vita_menu_read_pad(&pad);
    if (m_need_release) {
        if ((held & (SCE_CTRL_START | SCE_CTRL_SELECT)) != 0) {
            m_prev = held;
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);
            vita_menu_render();
            vita_menu_mark_stable();
            return 1;
        }
        m_need_release = 0;
    }

    uint32_t pressed = held & ~m_prev;
    m_prev = held;
    vita_menu_update(held, pressed, &touch);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    vita_menu_render();
    vita_menu_mark_stable();
    return 1;
}

SceGxmMultisampleMode port_menu_msaa_mode(void) {
    return vita_menu_msaa_mode();
}

void port_menu_render(void) {
    vita_menu_render();
}

void port_menu_mark_stable(void) {
    vita_menu_mark_stable();
}
