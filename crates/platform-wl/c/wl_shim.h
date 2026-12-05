#ifndef KLIO_WL_SHIM_H
#define KLIO_WL_SHIM_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

typedef struct KlioApp KlioApp;
typedef struct KlioWin KlioWin;
typedef struct KlioLayout KlioLayout;

enum KlioWinKind {
    KLIO_WIN_XDG = 0,
    KLIO_WIN_LAYER_OVERLAY = 1,
};

enum KlioMod {
    KLIO_MOD_SHIFT = 1 << 0,
    KLIO_MOD_CTRL  = 1 << 1,
    KLIO_MOD_ALT   = 1 << 2,
    KLIO_MOD_SUPER = 1 << 3,
};

enum KlioCursor {
    KLIO_CURSOR_DEFAULT = 0,
    KLIO_CURSOR_TEXT    = 1,
    KLIO_CURSOR_POINTER = 2,
};

typedef struct KlioCallbacks {
    void *userdata;
    void (*on_configure)(void *ud, uint64_t win_id, int32_t width, int32_t height, uint32_t scale_120, bool fullscreen);
    void (*on_close)(void *ud, uint64_t win_id);
    void (*on_focus)(void *ud, uint64_t win_id, bool focused);
    void (*on_key)(void *ud, uint64_t win_id, uint32_t keysym, uint32_t mods, const char *utf8, size_t utf8_len, bool pressed);
    void (*on_ime_commit)(void *ud, uint64_t win_id, const char *utf8, size_t utf8_len);
    void (*on_pointer_motion)(void *ud, uint64_t win_id, double x, double y);
    void (*on_pointer_button)(void *ud, uint64_t win_id, uint32_t button, bool pressed, uint32_t mods, double x, double y);
    void (*on_pointer_scroll)(void *ud, uint64_t win_id, double dx, double dy, uint32_t mods);
    void (*on_repeat_info)(void *ud, int32_t rate, int32_t delay_ms);
} KlioCallbacks;

// App lifecycle
KlioApp *klio_app_new(const KlioCallbacks *cbs);
void klio_app_destroy(KlioApp *app);
int klio_app_get_fd(KlioApp *app);
int klio_app_prepare_read(KlioApp *app);
int klio_app_read_events(KlioApp *app);
void klio_app_cancel_read(KlioApp *app);
int klio_app_dispatch_pending(KlioApp *app);
int klio_app_flush(KlioApp *app);
bool klio_app_has_layer_shell(KlioApp *app);

// Window lifecycle
KlioWin *klio_win_create(KlioApp *app, uint64_t win_id, int kind, const char *app_id, const char *title, int32_t width, int32_t height);
void klio_win_destroy(KlioWin *win);
void klio_win_set_title(KlioWin *win, const char *title);
void klio_win_start_move(KlioWin *win);
void klio_win_minimize(KlioWin *win);
void klio_win_set_fullscreen(KlioWin *win, bool fullscreen);
void klio_win_set_cursor(KlioApp *app, int cursor_kind);

// Clipboard & Primary Selection
void klio_clipboard_set(KlioApp *app, const char *utf8, size_t len, bool primary);
// Caller frees returned buffer with klio_free_bytes
char *klio_clipboard_get(KlioApp *app, bool primary, size_t *out_len);
void klio_free_bytes(char *ptr);

// Painting (Cairo on wl_shm buffer)
typedef struct KlioCanvas {
    void *cr; // cairo_t *
    int32_t width;
    int32_t height;
    uint32_t scale_120;
} KlioCanvas;

bool klio_win_begin_paint(KlioWin *win, KlioCanvas *out_canvas);
void klio_win_end_paint(KlioWin *win, KlioCanvas *canvas);

// Drawing primitives
void klio_draw_rect(void *cr, double x, double y, double w, double h, uint32_t rgb, double alpha);
void klio_draw_round_rect(void *cr, double x, double y, double w, double h, double r, uint32_t rgb, double alpha);
void klio_draw_circle(void *cr, double cx, double cy, double r, uint32_t rgb, double alpha);
void klio_draw_line(void *cr, double x1, double y1, double x2, double y2, double lw, uint32_t rgb, double alpha);
void klio_clip_rect(void *cr, double x, double y, double w, double h);
void klio_save(void *cr);
void klio_restore(void *cr);
void klio_translate(void *cr, double tx, double ty);
void klio_scale(void *cr, double sx, double sy);
void klio_stroke_round_rect(void *cr, double x, double y, double w, double h, double r, double lw, uint32_t rgb, double alpha);
void klio_clip_round_rect(void *cr, double x, double y, double w, double h, double r);
void klio_stroke_circle(void *cr, double cx, double cy, double r, double lw, uint32_t rgb, double alpha);
void klio_path_begin(void *cr);
void klio_path_move(void *cr, double x, double y);
void klio_path_line(void *cr, double x, double y);
void klio_path_curve(void *cr, double x1, double y1, double x2, double y2, double x3, double y3);
void klio_path_close(void *cr);
void klio_path_stroke(void *cr, double lw, uint32_t rgb, double alpha);
bool klio_font_register(const char *path);

// Pango text layout helpers
KlioLayout *klio_layout_new(void *cr, const char *font_family, double font_size_pt, const char *text, size_t text_len, int32_t wrap_width_px);
void klio_layout_free(KlioLayout *layout);
void klio_layout_set_subpixel(KlioLayout *layout);
void klio_layout_get_size(KlioLayout *layout, double *out_w, double *out_h);
void klio_layout_draw(void *cr, KlioLayout *layout, double x, double y, uint32_t rgb, double alpha);
void klio_layout_index_to_pos(KlioLayout *layout, int byte_idx, double *out_x, double *out_y, double *out_h);
int klio_layout_xy_to_index(KlioLayout *layout, double x, double y);
void klio_layout_draw_selection(void *cr, KlioLayout *layout, double ox, double oy, int start_byte, int end_byte, uint32_t rgb, double alpha);
int klio_hit_test(const char *font_family, double font_size_pt, const char *text, size_t text_len, int32_t wrap_width_px, double x, double y);
double klio_measure_line_height(const char *font_family, double font_size_pt);

#endif
