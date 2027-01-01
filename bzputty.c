#define _GNU_SOURCE

#define BZ_MAX_TABS_DEFAULT 30
#define BZ_MAX_TABS_LIMIT   99

#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <glib-unix.h>
#include <gtk/gtk.h>
#ifdef GDK_WINDOWING_X11
#include <gdk/gdkx.h>
#include <gtk/gtkx.h>
#endif
#include <pty.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <termios.h>
#include <unistd.h>

#define MAX_LOG_CHARS 200000

static const char *APP_CSS =
    "window, .bz-sidebar {\n"
    "    background-color: #162430;\n"
    "    color: #e2e8f0;\n"
    "}\n"
    ".bz-toolbar {\n"
    "    background-color: #0f1b24;\n"
    "    border-bottom: 1px solid #2b4255;\n"
    "    padding: 5px 8px;\n"
    "}\n"
    ".bz-broadcast {\n"
    "    background-color: #1b2836;\n"
    "    border-top: 1px solid #2b4255;\n"
    "    padding: 5px 8px;\n"
    "}\n"
    ".bz-panel {\n"
    "    background-color: #13202b;\n"
    "    border-bottom: 1px solid #2b4255;\n"
    "    padding: 10px;\n"
    "}\n"
    ".bz-mono {\n"
    "    font-family: \"JetBrainsMonoNL\", \"JetBrains Mono\", \"Consolas\", \"Cascadia Code\", monospace;\n"
    "}\n"
    ".bz-log {\n"
    "    background-color: #0b141c;\n"
    "    color: #dbeafe;\n"
    "    font-family: \"JetBrainsMonoNL\", \"JetBrains Mono\", \"Consolas\", \"Cascadia Code\", monospace;\n"
    "    font-size: 10pt;\n"
    "}\n"
    "treeview {\n"
    "    background-color: #13202b;\n"
    "    color: #e2e8f0;\n"
    "}\n"
    "treeview:selected {\n"
    "    background-color: #254863;\n"
    "    color: #ffffff;\n"
    "}\n"
    "notebook > header,\n"
    "notebook > header.top {\n"
    "    background-color: #0d1720;\n"
    "    background-image: none;\n"
    "    min-height: 0;\n"
    "    border: none;\n"
    "    border-bottom: 1px solid #223445;\n"
    "    box-shadow: none;\n"
    "    padding: 0;\n"
    "    margin: 0;\n"
    "}\n"
    "notebook > header > tabs,\n"
    "notebook > header.top > tabs {\n"
    "    margin: 0;\n"
    "    padding: 0;\n"
    "    min-height: 0;\n"
    "    background: transparent;\n"
    "}\n"
    "notebook > header > tabs > tab,\n"
    "notebook > header.top > tabs > tab {\n"
    "    background-color: #111d27;\n"
    "    background-image: none;\n"
    "    color: #94a3b8;\n"
    "    padding: 0;\n"
    "    margin: 0;\n"
    "    min-height: 0;\n"
    "    min-width: 0;\n"
    "    border: none;\n"
    "    border-right: 1px solid #1b2c3b;\n"
    "    border-radius: 0;\n"
    "    box-shadow: none;\n"
    "    outline: none;\n"
    "}\n"
    "notebook > header > tabs > tab:focus,\n"
    "notebook > header.top > tabs > tab:focus {\n"
    "    box-shadow: none;\n"
    "    outline: none;\n"
    "}\n"
    "notebook > header > tabs > tab:hover,\n"
    "notebook > header.top > tabs > tab:hover {\n"
    "    background-color: #182936;\n"
    "}\n"
    "notebook > header > tabs > tab:checked,\n"
    "notebook > header.top > tabs > tab:checked {\n"
    "    background-color: #28475f;\n"
    "    background-image: none;\n"
    "    color: #f8fafc;\n"
    "    border: none;\n"
    "    border-right: 1px solid #263c4f;\n"
    "    box-shadow: none;\n"
    "}\n"
    "notebook > stack {\n"
    "    background-color: #0b141c;\n"
    "    border: none;\n"
    "    margin: 0;\n"
    "    padding: 0;\n"
    "}\n"
    "notebook > header > tabs > arrow {\n"
    "    color: #94a3b8;\n"
    "    min-width: 16px;\n"
    "    min-height: 0;\n"
    "    padding: 0;\n"
    "}\n"
    ".bz-tab-inner {\n"
    "    min-width: 0;\n"
    "    padding: 2px 6px 2px 8px;\n"
    "    border: none;\n"
    "    border-top: 2px solid transparent;\n"
    "    border-bottom: 2px solid transparent;\n"
    "    background: transparent;\n"
    "}\n"
    "notebook > header > tabs > tab:checked .bz-tab-inner,\n"
    "notebook > header.top > tabs > tab:checked .bz-tab-inner {\n"
    "    border-bottom-color: #38bdf8;\n"
    "}\n"
    "notebook > header > tabs > tab:not(:checked) .bz-tab-inner,\n"
    "notebook > header.top > tabs > tab:not(:checked) .bz-tab-inner {\n"
    "    opacity: 0.72;\n"
    "}\n"
    ".bz-tab-num {\n"
    "    color: #64748b;\n"
    "    font-size: 8pt;\n"
    "    font-family: monospace;\n"
    "}\n"
    "notebook > header > tabs > tab:checked .bz-tab-num,\n"
    "notebook > header.top > tabs > tab:checked .bz-tab-num {\n"
    "    color: #38bdf8;\n"
    "    font-weight: bold;\n"
    "}\n"
    ".bz-goto { background-color: #0d1720; border: 1px solid #38bdf8; }\n"
    ".bz-goto list, .bz-goto row { background-color: #0d1720; color: #cbd5e1; }\n"
    ".bz-goto row:selected { background-color: #254863; color: #ffffff; }\n"
    ".bz-tab-title {\n"
    "    color: #94a3b8;\n"
    "    font-size: 9pt;\n"
    "    font-weight: normal;\n"
    "}\n"
    "notebook > header > tabs > tab:checked .bz-tab-title,\n"
    "notebook > header.top > tabs > tab:checked .bz-tab-title {\n"
    "    color: #f8fafc;\n"
    "    font-weight: bold;\n"
    "}\n"
    ".bz-tab-close {\n"
    "    min-height: 16px;\n"
    "    min-width: 16px;\n"
    "    padding: 0;\n"
    "    margin-left: 4px;\n"
    "    font-size: 9.5pt;\n"
    "    color: #94a3b8;\n"
    "    background: transparent;\n"
    "    background-image: none;\n"
    "    box-shadow: none;\n"
    "    border: none;\n"
    "    border-radius: 3px;\n"
    "}\n"
    ".bz-tab-close:hover {\n"
    "    color: #f8fafc;\n"
    "    background-color: #475569;\n"
    "}\n"
    ".bz-term-bg, .bz-dead-panel {\n"
    "    background-color: #0b141c;\n"
    "    color: #94a3b8;\n"
    "}\n"
    ".bz-side-btn {\n"
    "    padding: 2px 6px;\n"
    "    min-height: 26px;\n"
    "}\n"
    "combobox, combobox box {\n"
    "    color: #111827;\n"
    "}\n"
    "combobox button.combo {\n"
    "    background-color: #ffffff;\n"
    "    background-image: none;\n"
    "    color: #111827;\n"
    "    border: 1px solid #94a3b8;\n"
    "    border-radius: 3px;\n"
    "    box-shadow: none;\n"
    "    text-shadow: none;\n"
    "}\n"
    "combobox button.combo:hover,\n"
    "combobox button.combo:focus {\n"
    "    background-color: #f1f5f9;\n"
    "    background-image: none;\n"
    "    color: #0f172a;\n"
    "    border-color: #475569;\n"
    "}\n"
    "combobox button.combo:checked,\n"
    "combobox button.combo:active {\n"
    "    background-color: #e2e8f0;\n"
    "    background-image: none;\n"
    "    color: #0f172a;\n"
    "}\n"
    "combobox cellview, combobox label,\n"
    "combobox button.combo cellview, combobox button.combo label {\n"
    "    color: #111827;\n"
    "}\n"
    "combobox arrow, combobox button.combo arrow {\n"
    "    color: #1e293b;\n"
    "}\n"
    "combobox button.combo:disabled,\n"
    "combobox button.combo:disabled cellview,\n"
    "combobox button.combo:disabled label {\n"
    "    background-color: #e2e8f0;\n"
    "    color: #64748b;\n"
    "}\n"
    "window.popup, window.popup menu, menu {\n"
    "    background-color: #ffffff;\n"
    "    background-image: none;\n"
    "    color: #111827;\n"
    "    border: 1px solid #94a3b8;\n"
    "    padding: 3px 0;\n"
    "}\n"
    "menu menuitem, window.popup menu menuitem {\n"
    "    background-color: transparent;\n"
    "    background-image: none;\n"
    "    color: #111827;\n"
    "    padding: 4px 10px;\n"
    "}\n"
    "menu menuitem > cellview, menu menuitem > label, menu menuitem > accelerator,\n"
    "window.popup menu menuitem > cellview, window.popup menu menuitem > label {\n"
    "    color: #111827;\n"
    "}\n"
    "menu menuitem:hover, menu menuitem:selected,\n"
    "window.popup menu menuitem:hover, window.popup menu menuitem:selected {\n"
    "    background-color: #1f3649;\n"
    "    background-image: none;\n"
    "    color: #f8fafc;\n"
    "}\n"
    /* Child combinators only: a selected parent item must not recolour the
     * labels of its submenu (they are CSS descendants of that item). */
    "menu menuitem:hover > cellview, menu menuitem:hover > label,\n"
    "menu menuitem:selected > cellview, menu menuitem:selected > label,\n"
    "window.popup menu menuitem:hover > cellview, window.popup menu menuitem:hover > label,\n"
    "window.popup menu menuitem:selected > cellview, window.popup menu menuitem:selected > label {\n"
    "    color: #f8fafc;\n"
    "}\n"
    "menu menuitem:disabled, menu menuitem:disabled label {\n"
    "    color: #94a3b8;\n"
    "}\n"
    "menu separator {\n"
    "    background-color: #cbd5e1;\n"
    "    min-height: 1px;\n"
    "    margin: 3px 6px;\n"
    "}\n"
    "window.popup treeview.view {\n"
    "    background-color: #ffffff;\n"
    "    color: #111827;\n"
    "}\n"
    "window.popup treeview.view:selected {\n"
    "    background-color: #1f3649;\n"
    "    color: #f8fafc;\n"
    "}\n"
    ".bz-banner {\n"
    "    background-color: #2b211a;\n"
    "    color: #fed7aa;\n"
    "    border-bottom: 1px solid #9a3412;\n"
    "    padding: 6px 10px;\n"
    "}\n"
    ".bz-tab-dot { font-size: 7pt; }\n"
    ".bz-env-dev { color: #38bdf8; }\n"
    ".bz-env-staging { color: #a78bfa; }\n"
    ".bz-env-prod { color: #f87171; }\n"
    ".bz-env-default { color: #64748b; }\n"    ".bz-btn-primary {\n"
    "    background-color: #0284c7;\n"
    "    background-image: none;\n"
    "    color: #f8fafc;\n"
    "    border: 1px solid #0369a1;\n"
    "    border-radius: 3px;\n"
    "    box-shadow: none;\n"
    "    font-weight: bold;\n"
    "}\n"
    ".bz-btn-primary label {\n"
    "    color: #f8fafc;\n"
    "    font-weight: bold;\n"
    "}\n"
    ".bz-btn-primary:hover {\n"
    "    background-color: #0369a1;\n"
    "    background-image: none;\n"
    "}\n"
    ".bz-btn-primary:disabled {\n"
    "    background-color: #334155;\n"
    "    background-image: none;\n"
    "    border-color: #475569;\n"
    "}\n"
    ".bz-btn-primary:disabled label {\n"
    "    color: #94a3b8;\n"
    "}\n"
    ".bz-reply-idle {\n"
    "    background-color: #0f1a24;\n"
    "    border-top: 1px solid #223445;\n"
    "    padding: 6px 8px;\n"
    "}\n"
    ".bz-reply-lbl {\n"
    "    color: #cbd5e1;\n"
    "    font-weight: bold;\n"
    "}\n"
    ".bz-reply-password {\n"
    "    background-color: #2b2110;\n"
    "    border-top: 2px solid #f59e0b;\n"
    "    border-bottom: 2px solid #f59e0b;\n"
    "    padding: 6px 8px;\n"
    "}\n"
    ".bz-reply-password .bz-reply-lbl {\n"
    "    color: #fcd34d;\n"
    "    font-weight: bold;\n"
    "}\n"
    ".bz-reply-password entry {\n"
    "    border: 2px solid #f59e0b;\n"
    "    background-color: #ffffff;\n"
    "    color: #111827;\n"
    "}\n"
    ".bz-reply-confirm {\n"
    "    background-color: #102436;\n"
    "    border-top: 2px solid #38bdf8;\n"
    "    border-bottom: 2px solid #38bdf8;\n"
    "    padding: 6px 8px;\n"
    "}\n"
    ".bz-reply-confirm .bz-reply-lbl {\n"
    "    color: #7dd3fc;\n"
    "    font-weight: bold;\n"
    "}\n"
    ".bz-reply-confirm entry {\n"
    "    border: 2px solid #38bdf8;\n"
    "    background-color: #ffffff;\n"
    "    color: #111827;\n"
    "}\n"
    ".bz-size-badge {\n"
    "    font-family: monospace;\n"
    "    font-size: 11px;\n"
    "    color: #e2e8f0;\n"
    "    background-color: #1e293b;\n"
    "    border: 1px solid #475569;\n"
    "    border-radius: 3px;\n"
    "    padding: 1px 6px;\n"
    "    margin-right: 4px;\n"
    "}\n"
    ".bz-toolbar button {\n"
    "    padding: 3px 8px;\n"
    "    min-width: 0;\n"
    "    min-height: 0;\n"
    "}\n"
    ".bz-toolbar entry {\n"
    "    min-width: 0;\n"
    "}\n"
    ".bz-env-closed {\n"
    "    color: #64748b;\n"
    "}\n"
    ".bz-env-error {\n"
    "    color: #ef4444;\n"
    "}\n"
    ".bz-tab-title.bz-tab-title-closed,\n"
    "notebook > header > tabs > tab:checked .bz-tab-title.bz-tab-title-closed,\n"
    "notebook > header.top > tabs > tab:checked .bz-tab-title.bz-tab-title-closed {\n"
    "    color: #94a3b8;\n"
    "}\n"
    ".bz-tab-title.bz-tab-title-error,\n"
    "notebook > header > tabs > tab:checked .bz-tab-title.bz-tab-title-error,\n"
    "notebook > header.top > tabs > tab:checked .bz-tab-title.bz-tab-title-error {\n"
    "    color: #fca5a5;\n"
    "}\n"
    ".bz-help, .bz-help viewport { background-color: #0d1720; color: #cbd5e1; }\n"
    ".bz-help-title { font-size: 14pt; font-weight: bold; color: #f8fafc; }\n"
    ".bz-help-h { font-weight: bold; color: #38bdf8; margin-top: 10px; }\n"
    ".bz-help-key { font-family: monospace; color: #f8fafc; background-color: #1f3649;\n"
    "    border-radius: 3px; padding: 1px 7px; }\n"
    ".bz-sb-overlay {\n"
    "    background-color: #0f172a;\n"
    "    border-top: 1px solid #1e293b;\n"
    "    border-bottom: 1px solid #1e293b;\n"
    "    border-right: 1px solid #475569;\n"
    "    padding-right: 1px;\n"
    "}\n";

typedef enum {
    TAB_TERMINAL = 0,
    TAB_PSCP     = 1
} TabKind;

enum {
    COL_DISPLAY = 0,
    COL_KIND,
    COL_NAME,
    COL_PROTO,
    COL_TARGET,
    COL_PORT,
    COL_ENV,
    COL_BM_IDX,
    N_COLS
};

typedef struct {
    char *name;
    char *host;
    char *user;
    char *proto;
    int   port;
} PuttySessInfo;

typedef struct {
    char *group;
    char *name;
    char *protocol;
    char *target;
    int   port;
    char *env_mode;
    char *remote_path;
    char *keyfile;
} Bookmark;

typedef struct AppState AppState;

typedef struct {
    int refcount;
    AppState *app;
    TabKind kind;

    char *title;
    gboolean custom_title;
    char *session_name; /* non-empty for putty -load */
    char *protocol;     /* ssh | telnet | serial | pscp */
    char *target;
    int   port;
    char *env_mode;     /* auto | dev | staging | prod | default */
    char *resolved_env;
    char *init_remote;
    char *init_keyfile;

    gboolean connected;
    gboolean closing;

    GtkWidget *container;
    GtkWidget *header_box;
    GtkWidget *header_evbox;
    GtkWidget *num_label;
    GtkWidget *dot_label;
    GtkWidget *title_label;
    GtkCssProvider *tab_css;

    /* Terminal (GtkSocket + patched PuTTY) */
    GtkWidget *term_stack;
    GtkWidget *socket;
    GtkWidget *dead_panel;
    GtkWidget *dead_label;
    GtkWidget *dead_retry_btn;
    GtkWidget *dead_close_btn;
    GtkWidget *dead_hint_label;
    GtkWidget *banner;
    GPid pid;
    int stdout_fd;
    guint stdout_watch_id;
    guint child_watch_id;
    GString *stdout_buf;
    unsigned long plug_xid;
    char *last_fatal_msg;

    /* PSCP transfer tab */
    GtkWidget *pscp_radio_up;
    GtkWidget *pscp_radio_down;
    GtkWidget *pscp_target;
    GtkWidget *pscp_port;
    GtkWidget *pscp_key;
    GtkWidget *pscp_local;
    GtkWidget *pscp_remote;
    GtkWidget *pscp_local_lbl;
    GtkWidget *pscp_remote_lbl;
    GtkWidget *pscp_proto_mode;
    GtkWidget *pscp_chk_rec;
    GtkWidget *pscp_chk_pres;
    GtkWidget *pscp_chk_comp;
    GtkWidget *pscp_chk_batch;
    GtkWidget *pscp_extra;
    GtkWidget *pscp_btn_run;
    GtkWidget *pscp_btn_stop;
    GtkWidget *pscp_log_view;
    GtkTextBuffer *pscp_log_buf;
    GtkWidget *pscp_reply_entry;
    GtkWidget *pscp_chk_hide_reply;
    GtkWidget *pscp_btn_reply;
    GtkWidget *pscp_lbl_tgt;
    GtkWidget *pscp_lbl_user;
    GtkWidget *pscp_user;
    GtkWidget *pscp_lbl_port;
    GtkWidget *pscp_lbl_key;
    GtkWidget *pscp_btn_file;
    GtkWidget *pscp_btn_dir;
    GtkWidget *pscp_btn_key;
    GtkWidget *pscp_reply_bar;
    GtkWidget *pscp_reply_lbl;

    GPid pscp_pid;
    int pscp_master_fd;
    guint pscp_io_id;
    guint pscp_watch_id;
    GByteArray *pscp_raw;
    gboolean pscp_running;
    gboolean pscp_pending_cr;
    int pscp_esc_state; /* 0: normal, 1: ESC seen, 2: CSI */
    int pscp_prompt_mode; /* 0: none/idle, 1: password, 2: confirm (y/n) */
    char pscp_prompt_hint[160];
} TabSession;

struct AppState {
    GtkWidget *window;
    GtkWidget *paned;
    GtkWidget *sidebar;
    GtkWidget *notebook;
    GtkWidget *toolbar;
    GtkWidget *goto_win;
    gboolean toolbar_pref_hidden;
    gboolean toolbar_peek;
    int max_tabs;
    GtkWidget *empty_hint;
    GtkWidget *broadcast_bar;
    GtkWidget *status_bar;

    GtkWidget *qc_proto;
    GtkWidget *qc_target;
    GtkWidget *qc_port;
    GtkWidget *qc_btn_connect;
    GtkWidget *btn_sidebar;
    GtkWidget *btn_settings;   /* "Settings" menu button: Paths... / PuTTY Settings... */
    GtkWidget *lbl_settings;
    GtkWidget *mi_paths;
    GtkWidget *mi_cfg;
    GtkWidget *btn_help;
    GtkWidget *help_win;       /* help overlay (same style as the F9 session panel) */
    GtkWidget *help_box;
    guint help_sync_id;
    GtkWidget *btn_lang;
    GtkWidget *btn_b_add;
    GtkWidget *btn_b_ref;
    GtkWidget *lbl_bc_prompt;
    GtkWidget *btn_bc_send;
    GtkWidget *btn_broadcast;
    GtkWidget *broadcast_entry;
    GtkWidget *chk_broadcast_focus;

    GtkWidget *search_entry;
    GtkWidget *tree_view;
    GtkWidget *btn_edit_bm;
    GtkWidget *btn_del_bm;
    GtkWidget *tree_ctx_menu;
    GtkTreeStore *tree_store;

    GHashTable *tabs;        /* GtkWidget* container -> TabSession* */
    GArray *reap_pids;       /* GPid */
    guint reap_timer_id;

    GPtrArray *putty_sessions;   /* PuttySessInfo* */
    GHashTable *session_host_map;/* name -> host */
    GPtrArray *bookmarks;        /* Bookmark* */

    char *cli_putty;
    char *cli_pscp;
    char *cfg_putty;
    char *cfg_pscp;
    char *putty_bin;
    char *pscp_bin;
    char *xdotool_bin;
    char *cli_lang;
    char *cfg_lang;
    char *ui_lang;
    gboolean debug;
    GtkWidget *size_badge;
    int term_cell_w;
    int term_cell_h;
    int term_def_cols;
    int term_def_rows;
    int term_pad_x;
    int term_pad_y;
    int last_cols;
    int last_rows;
    int last_win_w;
    int last_win_h;
    guint size_idle_id;
    guint focus_idle_id;
    int focus_retry;
    int sb_saved_pos;
    int sb_saved_delta_w;
    int sb_restore_dx;
    int sb_expanded_win_x;
    gboolean sb_has_restore_dx;
    guint sb_restore_idle_id;
    GtkWidget *sb_overlay_win;
    int sb_overlay_width;
    guint sb_overlay_sync_id;
    guint sb_overlay_focus_id;
    int sb_last_x;
    int sb_last_y;
    int sb_last_w;
    int sb_last_h;
};

/* ---------- Forward declarations ---------- */
static void open_paths_dialog(AppState *app);
static void show_bin_error_dialog(AppState *app, const char *title, const char *detail);
static void open_tab(AppState *app, TabSession *tab);
static void close_tab(TabSession *tab, gboolean force);
static void reconnect_tab(TabSession *tab);
static void duplicate_tab(TabSession *tab);
static void open_pscp_for_tab(TabSession *src);
static void update_tab_appearance(TabSession *tab);
static void populate_tree(AppState *app);
static void set_status(AppState *app, const char *text);
static void renumber_tabs(AppState *app);
static void apply_toolbar_visibility(AppState *app);

static gboolean is_en(const AppState *app)
{
    return app && g_strcmp0(app->ui_lang, "en") == 0;
}

#define TR(app, ko, en) (is_en(app) ? (en) : (ko))

static const char *get_env_label_i18n(const AppState *app, const char *env)
{
    if (g_strcmp0(env, "dev") == 0)     return TR(app, "개발", "Dev");
    if (g_strcmp0(env, "staging") == 0) return TR(app, "검증", "Staging");
    if (g_strcmp0(env, "prod") == 0)    return TR(app, "운영", "Prod");
    return TR(app, "기본", "Default");
}

static char *truncate_utf8_label(const char *src, glong max_chars)
{
    if (!src || !*src) return g_strdup("");
    if (!g_utf8_validate(src, -1, NULL)) return g_strdup(src);
    glong len = g_utf8_strlen(src, -1);
    if (len <= max_chars || max_chars <= 2) return g_strdup(src);
    const char *end = g_utf8_offset_to_pointer(src, max_chars - 1);
    char *prefix = g_strndup(src, (gsize)(end - src));
    char *res = g_strdup_printf("%s…", prefix);
    g_free(prefix);
    return res;
}

static void apply_app_icon(GtkWindow *win)
{
    g_set_prgname("bzputty");
    gdk_set_program_class("bzputty");

    const char *data_dir = g_get_user_data_dir();
    char *exe_path = g_file_read_link("/proc/self/exe", NULL);
    char *exe_dir = exe_path ? g_path_get_dirname(exe_path) : NULL;

    char *candidates[12];
    int n = 0;
    candidates[n++] = g_build_filename(data_dir, "icons", "bzputty.png", NULL);
    candidates[n++] = g_build_filename(data_dir, "icons", "bzputty.svg", NULL);
    candidates[n++] = g_build_filename(data_dir, "icons", "bzputty-tabs.png", NULL);  /* legacy name */
    candidates[n++] = g_build_filename(data_dir, "icons", "bzputty-tabs.svg", NULL);  /* legacy name */
    candidates[n++] = g_build_filename(data_dir, "icons", "hicolor", "256x256", "apps", "bzputty.png", NULL);
    candidates[n++] = g_build_filename(data_dir, "icons", "hicolor", "scalable", "apps", "bzputty.svg", NULL);
    candidates[n++] = g_strdup("/opt/bzputty/share/icons/bzputty.png");
    candidates[n++] = g_strdup("/opt/bzputty/share/icons/bzputty.svg");
    if (exe_dir) {
        candidates[n++] = g_build_filename(exe_dir, "bzputty.png", NULL);
        candidates[n++] = g_build_filename(exe_dir, "bzputty.svg", NULL);
        candidates[n++] = g_build_filename(exe_dir, "..", "share", "icons", "bzputty.png", NULL);
        candidates[n++] = g_build_filename(exe_dir, "..", "share", "icons", "bzputty.svg", NULL);
    }

    const char *found = NULL;
    for (int i = 0; i < n; i++) {
        if (g_file_test(candidates[i], G_FILE_TEST_IS_REGULAR)) {
            found = candidates[i];
            break;
        }
    }

    if (found) {
        const int sizes[] = { 16, 24, 32, 48, 64, 128 };
        GList *list = NULL;
        for (gsize i = 0; i < G_N_ELEMENTS(sizes); i++) {
            GdkPixbuf *pb = gdk_pixbuf_new_from_file_at_size(found, sizes[i], sizes[i], NULL);
            if (pb) list = g_list_prepend(list, pb);
        }
        if (list) {
            list = g_list_reverse(list);
            gtk_window_set_default_icon_list(list);
            if (win) gtk_window_set_icon_list(win, list);
            g_list_free_full(list, g_object_unref);
        }
    } else {
        gtk_window_set_default_icon_name("bzputty");
    }

    for (int i = 0; i < n; i++) g_free(candidates[i]);
    g_free(exe_dir);
    g_free(exe_path);
}

static void resolve_ui_lang(AppState *app)
{
    const char *pick = NULL;
    if (app->cli_lang && (g_strcmp0(app->cli_lang, "ko") == 0 || g_strcmp0(app->cli_lang, "en") == 0)) {
        pick = app->cli_lang;
    } else {
        const char *env_l = g_getenv("BZPUTTY_LANG");
        if (env_l && (g_strcmp0(env_l, "ko") == 0 || g_strcmp0(env_l, "en") == 0)) {
            pick = env_l;
        } else if (app->cfg_lang && (g_strcmp0(app->cfg_lang, "ko") == 0 || g_strcmp0(app->cfg_lang, "en") == 0)) {
            pick = app->cfg_lang;
        } else {
            const char *sys_l = g_getenv("LC_ALL");
            if (!sys_l || !sys_l[0]) sys_l = g_getenv("LC_MESSAGES");
            if (!sys_l || !sys_l[0]) sys_l = g_getenv("LANG");
            if (sys_l && g_ascii_strncasecmp(sys_l, "en", 2) == 0) pick = "en";
            else pick = "ko";
        }
    }
    g_free(app->ui_lang);
    app->ui_lang = g_strdup(pick);
}

static gboolean on_term_bg_draw(GtkWidget *widget, cairo_t *cr, gpointer user_data)
{
    (void)widget;
    (void)user_data;
    cairo_set_source_rgb(cr, 11.0 / 255.0, 20.0 / 255.0, 28.0 / 255.0);
    cairo_paint(cr);
    return FALSE;
}

static void update_pscp_language(TabSession *tab);

static void lock_sidebar_add_btn_width(AppState *app);
static void rebuild_help_content(AppState *app);
static void hide_help_overlay(AppState *app, gboolean restore_focus);
static void on_toggle_help(GtkWidget *w, gpointer user_data);
static void on_toggle_sidebar(GtkWidget *w, gpointer user_data);

static void update_empty_hint(AppState *app)
{
    if (!app || !app->empty_hint || !app->notebook) return;
    gtk_label_set_markup(GTK_LABEL(app->empty_hint), is_en(app)
        ? "<span size='x-large' foreground='#8ea3b8'>No open sessions</span>\n\n"
          "<span foreground='#5f7388'>Type an address above and press Enter\n"
          "or press <b>F9</b> to pick a saved session  ·  <b>F1</b> for help\n\n"
          "Ctrl+Shift+T  Address bar   ·   Ctrl+Shift+W  Close tab\n"
          "Ctrl+Shift+D  Duplicate     ·   Ctrl+PgUp/PgDn  Switch tab\n"
          "Ctrl+Shift+H  Hide toolbar   ·   Ctrl+Shift+G  Go to tab\n"
          "Alt+1 … Alt+9, Alt+0  Jump to tab 1–10</span>"
        : "<span size='x-large' foreground='#8ea3b8'>열린 세션이 없습니다</span>\n\n"
          "<span foreground='#5f7388'>위 입력창에 주소를 입력하고 Enter 를 누르거나\n"
          "<b>F9</b> 로 저장된 세션을 선택하세요  ·  <b>F1</b> 도움말\n\n"
          "Ctrl+Shift+T  주소 입력   ·   Ctrl+Shift+W  탭 닫기\n"
          "Ctrl+Shift+D  탭 복제     ·   Ctrl+PgUp/PgDn  탭 전환\n"
          "Ctrl+Shift+H  메뉴바 숨김  ·   Ctrl+Shift+G  탭 찾기\n"
          "Alt+1 … Alt+9, Alt+0  1~10번 탭으로 이동</span>");
    gtk_widget_set_visible(app->empty_hint,
        gtk_notebook_get_n_pages(GTK_NOTEBOOK(app->notebook)) == 0);
}

static void on_nb_pages_changed(GtkNotebook *nb, GtkWidget *child, guint num, gpointer user_data)
{
    (void)nb; (void)child; (void)num;
    AppState *app = (AppState *)user_data;
    update_empty_hint(app);
    renumber_tabs(app);
    apply_toolbar_visibility(app);
}

static void apply_ui_language(AppState *app)
{
    if (!app->window) return;
    if (app->btn_sidebar)
        gtk_button_set_label(GTK_BUTTON(app->btn_sidebar), TR(app, "세션 (F9)", "Sessions (F9)"));
    if (app->qc_target)
        gtk_entry_set_placeholder_text(GTK_ENTRY(app->qc_target),
                                       TR(app, "user@host 또는 /dev/ttyUSB0", "user@host or /dev/ttyUSB0"));
    if (app->qc_proto && app->qc_btn_connect) {
        char *p = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(app->qc_proto));
        if (g_strcmp0(p, "pscp") == 0)
            gtk_button_set_label(GTK_BUTTON(app->qc_btn_connect), TR(app, "전송 탭", "Transfer"));
        else
            gtk_button_set_label(GTK_BUTTON(app->qc_btn_connect), TR(app, "접속", "Connect"));
        g_free(p);
    }
    if (app->lbl_settings)
        gtk_label_set_text(GTK_LABEL(app->lbl_settings), TR(app, "설정 ▾", "Settings ▾"));
    if (app->mi_paths) {
        gtk_menu_item_set_label(GTK_MENU_ITEM(app->mi_paths), TR(app, "경로 설정...", "Paths..."));
        gtk_widget_set_tooltip_text(app->mi_paths,
            TR(app, "putty / pscp 실행 파일 경로 지정", "Set the putty / pscp executable paths"));
    }
    if (app->mi_cfg) {
        gtk_menu_item_set_label(GTK_MENU_ITEM(app->mi_cfg), TR(app, "PuTTY 설정...", "PuTTY Settings..."));
        gtk_widget_set_tooltip_text(app->mi_cfg,
            TR(app, "단독 PuTTY 설정 창 열기 (세션 추가/수정용)", "Open the standalone PuTTY settings window (add/edit sessions)"));
    }
    if (app->btn_help)
        gtk_widget_set_tooltip_text(app->btn_help, TR(app, "도움말 (F1)", "Help (F1)"));
    rebuild_help_content(app);
    if (app->btn_broadcast)
        gtk_button_set_label(GTK_BUTTON(app->btn_broadcast), TR(app, "다중 전송", "Broadcast"));
    if (app->btn_lang) {
        gtk_button_set_label(GTK_BUTTON(app->btn_lang), TR(app, "EN", "한"));
        gtk_widget_set_tooltip_text(app->btn_lang,
                                    TR(app, "Switch UI to English", "한국어 UI로 전환"));
    }
    if (app->search_entry)
        gtk_entry_set_placeholder_text(GTK_ENTRY(app->search_entry),
                                       TR(app, "세션 검색...", "Search sessions..."));
    if (app->btn_b_add) {
        gtk_button_set_label(GTK_BUTTON(app->btn_b_add), TR(app, "+ 추가", "+ Add"));
        gtk_widget_set_tooltip_text(app->btn_b_add,
                                    TR(app, "새 북마크 추가", "Add new bookmark"));
        lock_sidebar_add_btn_width(app);
    }
    if (app->btn_edit_bm) {
        gtk_button_set_label(GTK_BUTTON(app->btn_edit_bm), TR(app, "수정", "Edit"));
        gtk_widget_set_tooltip_text(app->btn_edit_bm,
                                    TR(app, "선택한 북마크 수정", "Edit selected bookmark"));
    }
    if (app->btn_del_bm) {
        gtk_button_set_label(GTK_BUTTON(app->btn_del_bm), TR(app, "삭제", "Delete"));
        gtk_widget_set_tooltip_text(app->btn_del_bm,
                                    TR(app, "선택한 북마크 삭제", "Delete selected bookmark"));
    }
    if (app->btn_b_ref) {
        gtk_button_set_label(GTK_BUTTON(app->btn_b_ref), TR(app, "새로고침", "Refresh"));
        gtk_widget_set_tooltip_text(app->btn_b_ref,
                                    TR(app, "세션 및 북마크 목록 다시 읽기", "Reload sessions and bookmarks"));
    }
    if (app->lbl_bc_prompt)
        gtk_label_set_text(GTK_LABEL(app->lbl_bc_prompt),
                           TR(app, "전체 터미널 탭 명령:", "Broadcast command:"));
    if (app->broadcast_entry) {
        if (app->xdotool_bin)
            gtk_entry_set_placeholder_text(GTK_ENTRY(app->broadcast_entry),
                                           TR(app, "입력 후 Enter -> 연결된 모든 터미널 탭에 전송",
                                              "Press Enter to send to all connected terminal tabs"));
        else
            gtk_entry_set_placeholder_text(GTK_ENTRY(app->broadcast_entry),
                                           TR(app, "xdotool 미설치: sudo apt install xdotool",
                                              "xdotool not installed: sudo apt install xdotool"));
    }
    if (app->chk_broadcast_focus)
        gtk_button_set_label(GTK_BUTTON(app->chk_broadcast_focus),
                             TR(app, "포커스 전환 전송", "Switch focus to send"));
    if (app->btn_bc_send)
        gtk_button_set_label(GTK_BUTTON(app->btn_bc_send), TR(app, "전송", "Send"));

    if (app->tabs) {
        GHashTableIter iter;
        gpointer k, v;
        g_hash_table_iter_init(&iter, app->tabs);
        while (g_hash_table_iter_next(&iter, &k, &v)) {
            TabSession *t = (TabSession *)v;
            update_tab_appearance(t);
            update_pscp_language(t);
            if (t->dead_retry_btn)
                gtk_button_set_label(GTK_BUTTON(t->dead_retry_btn), TR(app, "재접속", "Reconnect"));
            if (t->dead_close_btn)
                gtk_button_set_label(GTK_BUTTON(t->dead_close_btn), TR(app, "탭 닫기", "Close Tab"));
            if (t->dead_hint_label)
                gtk_label_set_text(GTK_LABEL(t->dead_hint_label),
                                   TR(app, "연결이 종료되었습니다. 위 버튼으로 재접속하거나 탭을 닫을 수 있습니다.",
                                      "Connection ended. Click Reconnect or Close Tab above."));
        }
    }
    populate_tree(app);
    update_empty_hint(app);
}


/* ---------- Env helpers ---------- */
static void get_env_style(const char *env, const char **label_kr,
                          const char **hex_color, const char **css_cls)
{
    if (g_strcmp0(env, "dev") == 0) {
        *label_kr = "개발"; *hex_color = "#38bdf8"; *css_cls = "bz-env-dev";
    } else if (g_strcmp0(env, "staging") == 0) {
        *label_kr = "검증"; *hex_color = "#a78bfa"; *css_cls = "bz-env-staging";
    } else if (g_strcmp0(env, "prod") == 0) {
        *label_kr = "운영"; *hex_color = "#f87171"; *css_cls = "bz-env-prod";
    } else {
        *label_kr = "기본"; *hex_color = "#64748b"; *css_cls = "bz-env-default";
    }
}

static char *parse_short_host(const char *text)
{
    if (!text || !*text)
        return g_strdup("");
    const char *at = strrchr(text, '@');
    const char *start = at ? at + 1 : text;
    char *s = g_strstrip(g_strdup(start));
    if (s[0] != '[') {
        char *colon = strchr(s, ':');
        if (colon) *colon = '\0';
    }
    char *dot = strchr(s, '.');
    if (dot) *dot = '\0';
    return s;
}

static const char *infer_env(const char *host_or_label)
{
    char *short_h = parse_short_host(host_or_label);
    const char *res = "default";
    if (strlen(short_h) >= 8) {
        char ch = (char)g_ascii_tolower((guchar)short_h[7]);
        if (ch == 't') res = "dev";
        else if (ch == 'v') res = "staging";
        else if (ch == 'o') res = "prod";
    }
    g_free(short_h);
    return res;
}

/* ---------- Config & Executable Detection ---------- */
static gboolean is_exec_file(const char *path)
{
    return path && path[0] != '\0' &&
           g_file_test(path, G_FILE_TEST_IS_REGULAR) &&
           access(path, X_OK) == 0;
}

/* Host/device argument that is safe to hand to putty/pscp as a positional arg:
 * non-empty, not option-like ("-m", "-pw"...), no whitespace/control chars. */
static gboolean is_safe_host_arg(const char *s)
{
    if (!s || !*s || s[0] == '-') return FALSE;
    for (const unsigned char *p = (const unsigned char *)s; *p; p++)
        if (*p <= 0x20 || *p == 0x7f) return FALSE;
    return TRUE;
}

/* Write config data readable only by the owner (0600), atomically. */
static gboolean write_private_file(const char *path, const char *data, gsize len)
{
    if (!g_file_set_contents(path, data, (gssize)len, NULL)) return FALSE;
    chmod(path, 0600);
    return TRUE;
}

static char *config_dir_path(void)
{
    return g_build_filename(g_get_home_dir(), ".config", "bzputty", NULL);
}

static char *settings_file_path(void)
{
    char *dir = config_dir_path();
    char *p = g_build_filename(dir, "settings.conf", NULL);
    g_free(dir);
    return p;
}

static char *bookmarks_file_path(void)
{
    char *dir = config_dir_path();
    char *p = g_build_filename(dir, "bookmarks.conf", NULL);
    g_free(dir);
    return p;
}

static void load_settings(AppState *app)
{
    g_clear_pointer(&app->cfg_putty, g_free);
    g_clear_pointer(&app->cfg_pscp, g_free);
    g_clear_pointer(&app->cfg_lang, g_free);

    char *path = settings_file_path();
    GKeyFile *kf = g_key_file_new();
    if (g_key_file_load_from_file(kf, path, G_KEY_FILE_NONE, NULL)) {
        app->cfg_putty = g_key_file_get_string(kf, "paths", "putty_bin", NULL);
        app->cfg_pscp = g_key_file_get_string(kf, "paths", "pscp_bin", NULL);
        app->cfg_lang = g_key_file_get_string(kf, "ui", "lang", NULL);
    }
    g_key_file_free(kf);
    g_free(path);
}

static gboolean save_settings(AppState *app, const char *putty_p, const char *pscp_p)
{
    char *dir = config_dir_path();
    g_mkdir_with_parents(dir, 0700);
    g_free(dir);

    GKeyFile *kf = g_key_file_new();
    g_key_file_set_string(kf, "paths", "putty_bin", putty_p ? putty_p : "");
    g_key_file_set_string(kf, "paths", "pscp_bin", pscp_p ? pscp_p : "");
    g_key_file_set_string(kf, "ui", "lang", (app && app->ui_lang) ? app->ui_lang : "ko");

    gsize len = 0;
    char *data = g_key_file_to_data(kf, &len, NULL);
    char *path = settings_file_path();
    gboolean ok = write_private_file(path, data, len);
    g_free(path);
    g_free(data);
    g_key_file_free(kf);
    return ok;
}

static char *detect_putty_path(AppState *app)
{
    if (is_exec_file(app->cli_putty))
        return g_strdup(app->cli_putty);
    const char *env_bin = g_getenv("PUTTY_BIN");
    if (is_exec_file(env_bin))
        return g_strdup(env_bin);
    if (is_exec_file(app->cfg_putty))
        return g_strdup(app->cfg_putty);

    char *c1 = g_build_filename(g_get_home_dir(), "PuTTY", "putty-0.85", "build", "putty", NULL);
    if (is_exec_file(c1)) return c1;
    g_free(c1);

    char *c2 = g_build_filename(g_get_home_dir(), "PuTTY", "bzputty", "bin", "putty-plug", NULL);
    if (is_exec_file(c2)) return c2;
    g_free(c2);

    char *p1 = g_find_program_in_path("putty-plug");
    if (p1) return p1;
    char *p2 = g_find_program_in_path("putty");
    if (p2) return p2;

    return g_strdup("");
}

static char *detect_pscp_path(AppState *app)
{
    if (is_exec_file(app->cli_pscp))
        return g_strdup(app->cli_pscp);
    const char *env_bin = g_getenv("PSCP_BIN");
    if (is_exec_file(env_bin))
        return g_strdup(env_bin);
    if (is_exec_file(app->cfg_pscp))
        return g_strdup(app->cfg_pscp);

    /* Prefer pscp sitting next to resolved putty binary */
    if (app->putty_bin && app->putty_bin[0] != '\0') {
        char *dir = g_path_get_dirname(app->putty_bin);
        char *sib = g_build_filename(dir, "pscp", NULL);
        g_free(dir);
        if (is_exec_file(sib))
            return sib;
        g_free(sib);
    }

    char *c1 = g_build_filename(g_get_home_dir(), "PuTTY", "putty-0.85", "build", "pscp", NULL);
    if (is_exec_file(c1)) return c1;
    g_free(c1);

    char *p = g_find_program_in_path("pscp");
    if (p) return p;

    return g_strdup("");
}

static void refresh_bin_paths(AppState *app)
{
    g_clear_pointer(&app->putty_bin, g_free);
    g_clear_pointer(&app->pscp_bin, g_free);
    app->putty_bin = detect_putty_path(app);
    app->pscp_bin = detect_pscp_path(app);
}

/* ---------- Memory Helpers ---------- */
static void free_putty_sess(gpointer data)
{
    PuttySessInfo *s = (PuttySessInfo *)data;
    if (!s) return;
    g_free(s->name);
    g_free(s->host);
    g_free(s->user);
    g_free(s->proto);
    g_free(s);
}

static void free_bookmark(gpointer data)
{
    Bookmark *b = (Bookmark *)data;
    if (!b) return;
    g_free(b->group);
    g_free(b->name);
    g_free(b->protocol);
    g_free(b->target);
    g_free(b->env_mode);
    g_free(b->remote_path);
    g_free(b->keyfile);
    g_free(b);
}

static TabSession *tab_ref(TabSession *tab)
{
    if (tab) tab->refcount++;
    return tab;
}

static void tab_unref(TabSession *tab)
{
    if (!tab) return;
    tab->refcount--;
    if (tab->refcount > 0) return;

    g_free(tab->title);
    g_free(tab->session_name);
    g_free(tab->protocol);
    g_free(tab->target);
    g_free(tab->env_mode);
    g_free(tab->resolved_env);
    g_free(tab->init_remote);
    g_free(tab->init_keyfile);
    g_free(tab->last_fatal_msg);
    if (tab->stdout_buf) g_string_free(tab->stdout_buf, TRUE);
    if (tab->pscp_raw) g_byte_array_free(tab->pscp_raw, TRUE);
    g_clear_object(&tab->tab_css);
    g_free(tab);
}

/* ---------- Sessions & Bookmarks ---------- */
static void load_putty_sessions(AppState *app)
{
    g_ptr_array_set_size(app->putty_sessions, 0);
    g_hash_table_remove_all(app->session_host_map);

    char *dir_path = g_build_filename(g_get_home_dir(), ".putty", "sessions", NULL);
    GDir *dir = g_dir_open(dir_path, 0, NULL);
    if (!dir) {
        g_free(dir_path);
        return;
    }

    const char *fname;
    while ((fname = g_dir_read_name(dir)) != NULL) {
        char *full = g_build_filename(dir_path, fname, NULL);
        if (!g_file_test(full, G_FILE_TEST_IS_REGULAR)) {
            g_free(full);
            continue;
        }
        char *decoded = g_uri_unescape_string(fname, NULL);
        PuttySessInfo *info = g_new0(PuttySessInfo, 1);
        info->name = decoded ? decoded : g_strdup(fname);
        info->host = g_strdup("");
        info->user = g_strdup("");
        info->proto = g_strdup("ssh");
        info->port = 22;

        char *contents = NULL;
        if (g_file_get_contents(full, &contents, NULL, NULL)) {
            char **lines = g_strsplit(contents, "\n", -1);
            for (int i = 0; lines[i] != NULL; i++) {
                char *eq = strchr(lines[i], '=');
                if (!eq) continue;
                *eq = '\0';
                char *k = g_strstrip(lines[i]);
                char *v = g_strstrip(eq + 1);
                if (strcmp(k, "HostName") == 0) {
                    g_free(info->host);
                    info->host = g_strdup(v);
                } else if (strcmp(k, "UserName") == 0) {
                    g_free(info->user);
                    info->user = g_strdup(v);
                } else if (strcmp(k, "Protocol") == 0) {
                    g_free(info->proto);
                    info->proto = g_ascii_strdown(v, -1);
                } else if (strcmp(k, "PortNumber") == 0) {
                    int p = atoi(v);
                    if (p > 0 && p <= 65535) info->port = p;
                }
            }
            g_strfreev(lines);
            g_free(contents);
        }
        g_hash_table_replace(app->session_host_map, g_strdup(info->name), g_strdup(info->host));
        g_ptr_array_add(app->putty_sessions, info);
        g_free(full);
    }
    g_dir_close(dir);
    g_free(dir_path);
}

static void load_bookmarks(AppState *app)
{
    g_ptr_array_set_size(app->bookmarks, 0);
    char *path = bookmarks_file_path();
    GKeyFile *kf = g_key_file_new();
    if (!g_key_file_load_from_file(kf, path, G_KEY_FILE_NONE, NULL)) {
        g_key_file_free(kf);
        g_free(path);
        return;
    }

    gsize ngroups = 0;
    char **groups = g_key_file_get_groups(kf, &ngroups);
    for (gsize i = 0; i < ngroups; i++) {
        const char *g = groups[i];
        char *target = g_key_file_get_string(kf, g, "target", NULL);
        if (!target || !*target) {
            g_free(target);
            continue;
        }
        Bookmark *bm = g_new0(Bookmark, 1);
        bm->group = g_key_file_get_string(kf, g, "group", NULL);
        if (!bm->group || !*bm->group) { g_free(bm->group); bm->group = g_strdup("기본 그룹"); }
        bm->name = g_key_file_get_string(kf, g, "name", NULL);
        if (!bm->name || !*bm->name) { g_free(bm->name); bm->name = g_strdup(target); }
        bm->protocol = g_key_file_get_string(kf, g, "protocol", NULL);
        if (!bm->protocol || !*bm->protocol) { g_free(bm->protocol); bm->protocol = g_strdup("ssh"); }
        bm->target = target;
        GError *err = NULL;
        int port = g_key_file_get_integer(kf, g, "port", &err);
        bm->port = (err || port <= 0 || port > 65535) ? 22 : port;
        g_clear_error(&err);
        bm->env_mode = g_key_file_get_string(kf, g, "env", NULL);
        if (!bm->env_mode || !*bm->env_mode) { g_free(bm->env_mode); bm->env_mode = g_strdup("auto"); }
        bm->remote_path = g_key_file_get_string(kf, g, "remote_path", NULL);
        if (!bm->remote_path) bm->remote_path = g_strdup("");
        bm->keyfile = g_key_file_get_string(kf, g, "keyfile", NULL);
        if (!bm->keyfile) bm->keyfile = g_strdup("");
        g_ptr_array_add(app->bookmarks, bm);
    }
    g_strfreev(groups);
    g_key_file_free(kf);
    g_free(path);
}

static void save_bookmarks(AppState *app)
{
    char *dir = config_dir_path();
    g_mkdir_with_parents(dir, 0700);
    g_free(dir);

    GKeyFile *kf = g_key_file_new();
    for (guint i = 0; i < app->bookmarks->len; i++) {
        Bookmark *bm = g_ptr_array_index(app->bookmarks, i);
        char *grp = g_strdup_printf("bm_%u", i);
        g_key_file_set_string(kf, grp, "group", bm->group);
        g_key_file_set_string(kf, grp, "name", bm->name);
        g_key_file_set_string(kf, grp, "protocol", bm->protocol);
        g_key_file_set_string(kf, grp, "target", bm->target);
        g_key_file_set_integer(kf, grp, "port", bm->port);
        g_key_file_set_string(kf, grp, "env", bm->env_mode);
        g_key_file_set_string(kf, grp, "remote_path", bm->remote_path ? bm->remote_path : "");
        g_key_file_set_string(kf, grp, "keyfile", bm->keyfile ? bm->keyfile : "");
        g_free(grp);
    }
    gsize len = 0;
    char *data = g_key_file_to_data(kf, &len, NULL);
    char *path = bookmarks_file_path();
    write_private_file(path, data, len);
    g_free(path);
    g_free(data);
    g_key_file_free(kf);
}

static void refresh_sessions(AppState *app)
{
    load_putty_sessions(app);
    populate_tree(app);
    char *msg = g_strdup_printf(
        TR(app, "PuTTY: %s  |  PSCP: %s  |  세션 %u개 · 북마크 %u개",
           "PuTTY: %s  |  PSCP: %s  |  Sessions %u · Bookmarks %u"),
        is_exec_file(app->putty_bin) ? app->putty_bin : TR(app, "(미설정)", "(unset)"),
        is_exec_file(app->pscp_bin) ? app->pscp_bin : TR(app, "(미설정)", "(unset)"),
        app->putty_sessions->len,
        app->bookmarks->len);
    set_status(app, msg);
    g_free(msg);
}

static void init_term_metrics(AppState *app)
{
    app->term_def_cols = 80;
    app->term_def_rows = 24;
    app->term_pad_x = 18; /* scrollbar + inner border */
    app->term_pad_y = 6;
    app->last_cols = -1;
    app->last_rows = -1;
    app->last_win_w = -1;
    app->last_win_h = -1;

    char *font_str = g_strdup("Monospace 12");
    int font_h = 0;

    char *cfg_path = g_build_filename(
        g_get_home_dir(), ".putty", "sessions", "Default%20Settings", NULL);
    char *contents = NULL;
    if (g_file_get_contents(cfg_path, &contents, NULL, NULL) && contents) {
        char **lines = g_strsplit(contents, "\n", -1);
        for (int i = 0; lines && lines[i]; i++) {
            char *ln = g_strchomp(lines[i]);
            if (g_str_has_prefix(ln, "Font=")) {
                const char *val = ln + 5;
                if (g_str_has_prefix(val, "client:")) val += 7;
                if (val[0] && !g_str_has_prefix(val, "server:")) {
                    g_free(font_str);
                    font_str = g_strdup(val);
                }
            } else if (g_str_has_prefix(ln, "FontHeight=")) {
                int h = atoi(ln + 11);
                if (h > 4 && h < 72) font_h = h;
            } else if (g_str_has_prefix(ln, "TermWidth=")) {
                int w = atoi(ln + 10);
                if (w >= 20 && w <= 400) app->term_def_cols = w;
            } else if (g_str_has_prefix(ln, "TermHeight=")) {
                int h = atoi(ln + 11);
                if (h >= 10 && h <= 200) app->term_def_rows = h;
            } else if (g_str_has_prefix(ln, "Scrollbar=")) {
                int sb = atoi(ln + 10);
                app->term_pad_x = sb ? 18 : 4;
            }
        }
        g_strfreev(lines);
        g_free(contents);
    }
    g_free(cfg_path);

    const char *env_font = g_getenv("BZPUTTY_FONT");
    if (env_font && env_font[0]) {
        g_free(font_str);
        font_str = g_strdup(env_font);
        font_h = 0;
    }

    int cw = 8, ch = 17;
    PangoLayout *ly = gtk_widget_create_pango_layout(app->window, "MMMMMMMMMM");
    if (ly) {
        PangoFontDescription *fd = pango_font_description_from_string(font_str);
        if (fd) {
            if (font_h > 0 && pango_font_description_get_size(fd) == 0) {
                pango_font_description_set_size(fd, font_h * PANGO_SCALE);
            }
            pango_layout_set_font_description(ly, fd);
            pango_font_description_free(fd);
        }
        int pw = 0, ph = 0;
        pango_layout_get_pixel_size(ly, &pw, &ph);
        g_object_unref(ly);
        if (pw >= 40) cw = (pw + 5) / 10;
        if (ph >= 8)  ch = ph;
    }
    g_free(font_str);

    const char *ecw = g_getenv("BZPUTTY_CELL_W");
    const char *ech = g_getenv("BZPUTTY_CELL_H");
    if (ecw && atoi(ecw) >= 4 && atoi(ecw) <= 40) cw = atoi(ecw);
    if (ech && atoi(ech) >= 8 && atoi(ech) <= 64) ch = atoi(ech);

    app->term_cell_w = cw;
    app->term_cell_h = ch;
}

static void lock_sidebar_add_btn_width(AppState *app)
{
    if (!app || !app->btn_b_add) return;
    static const char *const cands[] = { "+ 추가", "+ Add", NULL };
    int max_w = 0;
    for (int i = 0; cands[i] != NULL; i++) {
        PangoLayout *ly = gtk_widget_create_pango_layout(app->btn_b_add, cands[i]);
        if (!ly) continue;
        int w = 0;
        pango_layout_get_pixel_size(ly, &w, NULL);
        g_object_unref(ly);
        if (w > max_w) max_w = w;
    }
    if (max_w > 0) {
        gtk_widget_set_size_request(app->btn_b_add, max_w + 18, -1);
    }
}

static void update_size_badge_min_width(AppState *app)
{
    if (!app || !app->size_badge) return;
    PangoLayout *ly = gtk_widget_create_pango_layout(app->size_badge, "199×60 | 2560×1440");
    if (!ly) return;
    int w = 0;
    pango_layout_get_pixel_size(ly, &w, NULL);
    g_object_unref(ly);
    if (w > 0) {
        gtk_widget_set_size_request(app->size_badge, w + 16, -1);
    }
}

static gboolean update_size_display_idle(gpointer user_data)
{
    AppState *app = (AppState *)user_data;
    app->size_idle_id = 0;
    if (!app->window || !app->notebook || app->term_cell_w <= 0 || app->term_cell_h <= 0)
        return G_SOURCE_REMOVE;

    int win_w = 0, win_h = 0;
    gtk_window_get_size(GTK_WINDOW(app->window), &win_w, &win_h);

    int term_w = 0, term_h = 0;
    int n_pages = gtk_notebook_get_n_pages(GTK_NOTEBOOK(app->notebook));
    int pnum = (n_pages > 0) ? gtk_notebook_get_current_page(GTK_NOTEBOOK(app->notebook)) : -1;
    GtkWidget *page = (pnum >= 0) ? gtk_notebook_get_nth_page(GTK_NOTEBOOK(app->notebook), pnum) : NULL;

    if (page) {
        GtkWidget *sock = GTK_WIDGET(g_object_get_data(G_OBJECT(page), "bz-term-sock"));
        GtkAllocation alloc;
        if (sock && gtk_widget_get_mapped(sock)) {
            gtk_widget_get_allocation(sock, &alloc);
            term_w = alloc.width - app->term_pad_x;
            term_h = alloc.height - app->term_pad_y;
        } else if (gtk_widget_get_mapped(page)) {
            gtk_widget_get_allocation(page, &alloc);
            term_w = alloc.width - app->term_pad_x;
            term_h = alloc.height - app->term_pad_y;
        }
    }

    if (term_w < 40 || term_h < 40) {
        GtkAllocation nb_alloc;
        gtk_widget_get_allocation(app->notebook, &nb_alloc);
        int tab_bar_h = (n_pages == 0 || !gtk_notebook_get_show_tabs(GTK_NOTEBOOK(app->notebook))) ? 34 : 0;
        term_w = nb_alloc.width - app->term_pad_x;
        term_h = nb_alloc.height - tab_bar_h - app->term_pad_y;
    }

    if (term_w < 20 || term_h < 20)
        return G_SOURCE_REMOVE;

    int cols = term_w / app->term_cell_w;
    int rows = term_h / app->term_cell_h;
    if (cols < 1) cols = 1;
    if (rows < 1) rows = 1;

    if (cols == app->last_cols && rows == app->last_rows &&
        win_w == app->last_win_w && win_h == app->last_win_h)
        return G_SOURCE_REMOVE;

    app->last_cols = cols;
    app->last_rows = rows;
    app->last_win_w = win_w;
    app->last_win_h = win_h;

    if (app->size_badge) {
        char btxt[96];
        g_snprintf(btxt, sizeof(btxt), "%d×%d | %d×%d", cols, rows, win_w, win_h);
        gtk_label_set_text(GTK_LABEL(app->size_badge), btxt);
    }
    char ttxt[128];
    g_snprintf(ttxt, sizeof(ttxt), "bzPuTTY — %d×%d (%d×%d)", cols, rows, win_w, win_h);
    gtk_window_set_title(GTK_WINDOW(app->window), ttxt);

    return G_SOURCE_REMOVE;
}

static void schedule_size_update(AppState *app)
{
    if (!app || !app->window) return;
    if (app->size_idle_id == 0) {
        app->size_idle_id = g_idle_add_full(
            G_PRIORITY_DEFAULT_IDLE, update_size_display_idle, app, NULL);
    }
}

static void on_win_size_alloc(GtkWidget *w, GtkAllocation *alloc, gpointer user_data)
{
    (void)w; (void)alloc;
    schedule_size_update((AppState *)user_data);
}

static gboolean on_win_configure(GtkWidget *w, GdkEventConfigure *ev, gpointer user_data)
{
    (void)w; (void)ev;
    schedule_size_update((AppState *)user_data);
    return FALSE;
}

static void on_paned_pos_notify(GObject *obj, GParamSpec *pspec, gpointer user_data)
{
    (void)obj; (void)pspec;
    schedule_size_update((AppState *)user_data);
}

static gboolean is_tab_active(TabSession *tab)
{
    if (!tab || !tab->app || !tab->app->notebook || !tab->container)
        return FALSE;
    int pnum = gtk_notebook_get_current_page(GTK_NOTEBOOK(tab->app->notebook));
    if (pnum < 0) return FALSE;
    return gtk_notebook_get_nth_page(GTK_NOTEBOOK(tab->app->notebook), pnum) == tab->container;
}

static gboolean focus_active_term_idle(gpointer user_data)
{
    AppState *app = (AppState *)user_data;
    app->focus_idle_id = 0;
    if (!app->window || !app->notebook ||
        !gtk_window_is_active(GTK_WINDOW(app->window)))
        return G_SOURCE_REMOVE;

    int pnum = gtk_notebook_get_current_page(GTK_NOTEBOOK(app->notebook));
    if (pnum < 0) return G_SOURCE_REMOVE;
    GtkWidget *page = gtk_notebook_get_nth_page(GTK_NOTEBOOK(app->notebook), pnum);
    if (!page) return G_SOURCE_REMOVE;

    GtkWidget *sock = GTK_WIDGET(g_object_get_data(G_OBJECT(page), "bz-term-sock"));
    if (!sock || !GTK_IS_SOCKET(sock)) return G_SOURCE_REMOVE;
    if (!gtk_widget_get_mapped(sock)) {
        /* The page switch is not mapped yet (e.g. coming back from a PSCP tab):
         * retry shortly instead of silently losing keyboard focus. */
        if (app->focus_retry++ < 20)
            app->focus_idle_id = g_timeout_add(30, focus_active_term_idle, app);
        return G_SOURCE_REMOVE;
    }
    app->focus_retry = 0;
    if (!gtk_widget_get_can_focus(sock))
        return G_SOURCE_REMOVE;

    /* Reset GTK toplevel focus first so GtkSocket re-emits XEMBED_FOCUS_IN */
    gtk_window_set_focus(GTK_WINDOW(app->window), NULL);
    gtk_widget_grab_focus(sock);

    GdkWindow *plug_win = gtk_socket_get_plug_window(GTK_SOCKET(sock));
    if (plug_win && gdk_window_is_viewable(plug_win)) {
        GdkDisplay *dpy = gdk_window_get_display(plug_win);
        gdk_x11_display_error_trap_push(dpy);
        gdk_window_focus(plug_win, GDK_CURRENT_TIME);
        gdk_x11_display_error_trap_pop_ignored(dpy);
    }
    return G_SOURCE_REMOVE;
}

static void schedule_term_focus(AppState *app)
{
    if (!app) return;
    app->focus_retry = 0;
    if (app->focus_idle_id == 0)
        app->focus_idle_id = g_idle_add_full(
            G_PRIORITY_DEFAULT_IDLE, focus_active_term_idle, app, NULL);
}

static void on_nb_switch_page(GtkNotebook *nb, GtkWidget *page, guint pnum, gpointer user_data)
{
    (void)nb; (void)page; (void)pnum;
    AppState *app = (AppState *)user_data;
    schedule_size_update(app);
    schedule_term_focus(app);
}

/* ---------- Tab numbering, quick jump, toolbar toggle ---------- */
static void renumber_tabs(AppState *app)
{
    if (!app || !app->notebook || !app->tabs) return;
    int n = gtk_notebook_get_n_pages(GTK_NOTEBOOK(app->notebook));
    for (int i = 0; i < n; i++) {
        GtkWidget *page = gtk_notebook_get_nth_page(GTK_NOTEBOOK(app->notebook), i);
        TabSession *t = g_hash_table_lookup(app->tabs, page);
        if (!t || !t->num_label) continue;
        char buf[8];
        g_snprintf(buf, sizeof(buf), "%d", i + 1);
        gtk_label_set_text(GTK_LABEL(t->num_label), buf);
        if (t->header_evbox) {
            char *tip = (i < 10)
                ? g_strdup_printf("Alt+%d", (i + 1) % 10)
                : g_strdup_printf("Ctrl+Shift+G \u2192 %d", i + 1);
            gtk_widget_set_tooltip_text(t->header_evbox, tip);
            g_free(tip);
        }
    }
}

static void goto_tab_index(AppState *app, int idx)
{
    int n = gtk_notebook_get_n_pages(GTK_NOTEBOOK(app->notebook));
    if (idx < 0 || idx >= n) return;
    gtk_notebook_set_current_page(GTK_NOTEBOOK(app->notebook), idx);
    schedule_term_focus(app);
}

static void apply_toolbar_visibility(AppState *app)
{
    if (!app || !app->toolbar || !app->notebook) return;
    int n = gtk_notebook_get_n_pages(GTK_NOTEBOOK(app->notebook));
    /* Always visible with no tab open (nothing else to click), or while peeking. */
    gtk_widget_set_visible(app->toolbar, !app->toolbar_pref_hidden || app->toolbar_peek || n == 0);
}

static void toggle_toolbar(AppState *app)
{
    if (gtk_notebook_get_n_pages(GTK_NOTEBOOK(app->notebook)) == 0) {
        set_status(app, TR(app, "열린 탭이 없을 때는 메뉴바가 항상 표시됩니다.",
                           "The toolbar is always shown while no tab is open."));
        return;
    }
    app->toolbar_peek = FALSE;
    app->toolbar_pref_hidden = !app->toolbar_pref_hidden;
    apply_toolbar_visibility(app);
    set_status(app, app->toolbar_pref_hidden
        ? TR(app, "메뉴바 숨김 — Ctrl+Shift+H 으로 다시 표시, Ctrl+Shift+T 로 주소 입력",
             "Toolbar hidden — Ctrl+Shift+H to show, Ctrl+Shift+T to type an address")
        : TR(app, "메뉴바 표시", "Toolbar shown"));
    schedule_term_focus(app);
}

typedef struct {
    AppState *app;
    GtkWidget *win;
    GtkWidget *entry;
    GtkWidget *list;
} GotoCtx;

static void goto_finish(GotoCtx *c, int idx)
{
    AppState *app = c->app;
    gtk_widget_destroy(c->win);   /* frees ctx via "destroy" */
    if (idx >= 0) goto_tab_index(app, idx);
}

static gboolean goto_filter(GtkListBoxRow *row, gpointer user_data)
{
    GotoCtx *c = (GotoCtx *)user_data;
    const char *q = gtk_entry_get_text(GTK_ENTRY(c->entry));
    if (!q || !*q) return TRUE;
    const char *hay = g_object_get_data(G_OBJECT(row), "hay");
    char *ql = g_utf8_strdown(q, -1);
    gboolean ok = hay && strstr(hay, ql) != NULL;
    g_free(ql);
    return ok;
}

static void goto_select_first_visible(GotoCtx *c)
{
    for (int i = 0; ; i++) {
        GtkListBoxRow *r = gtk_list_box_get_row_at_index(GTK_LIST_BOX(c->list), i);
        if (!r) break;
        if (gtk_widget_get_child_visible(GTK_WIDGET(r))) {
            gtk_list_box_select_row(GTK_LIST_BOX(c->list), r);
            return;
        }
    }
    gtk_list_box_unselect_all(GTK_LIST_BOX(c->list));
}

static void goto_on_entry_changed(GtkEditable *e, gpointer user_data)
{
    (void)e;
    GotoCtx *c = (GotoCtx *)user_data;
    gtk_list_box_invalidate_filter(GTK_LIST_BOX(c->list));
    goto_select_first_visible(c);
}

static void goto_move(GotoCtx *c, int dir)
{
    GtkListBoxRow *cur = gtk_list_box_get_selected_row(GTK_LIST_BOX(c->list));
    int i = cur ? gtk_list_box_row_get_index(cur) : (dir > 0 ? -1 : (int)1e6);
    for (int step = 0; step < 1000; step++) {
        i += dir;
        if (i < 0) return;
        GtkListBoxRow *r = gtk_list_box_get_row_at_index(GTK_LIST_BOX(c->list), i);
        if (!r) return;
        if (gtk_widget_get_child_visible(GTK_WIDGET(r))) {
            gtk_list_box_select_row(GTK_LIST_BOX(c->list), r);
            return;
        }
    }
}

static void goto_on_activate(GtkWidget *w, gpointer user_data)
{
    (void)w;
    GotoCtx *c = (GotoCtx *)user_data;
    const char *q = gtk_entry_get_text(GTK_ENTRY(c->entry));
    int n = gtk_notebook_get_n_pages(GTK_NOTEBOOK(c->app->notebook));
    if (q && *q) {
        gboolean digits = TRUE;
        for (const char *p = q; *p; p++) if (!g_ascii_isdigit(*p)) { digits = FALSE; break; }
        if (digits) {                      /* "15" + Enter -> tab 15 */
            int num = atoi(q);
            if (num >= 1 && num <= n) { goto_finish(c, num - 1); return; }
        }
    }
    GtkListBoxRow *r = gtk_list_box_get_selected_row(GTK_LIST_BOX(c->list));
    goto_finish(c, r ? GPOINTER_TO_INT(g_object_get_data(G_OBJECT(r), "idx")) : -1);
}

static void goto_on_row_activated(GtkListBox *lb, GtkListBoxRow *row, gpointer user_data)
{
    (void)lb;
    goto_finish((GotoCtx *)user_data, GPOINTER_TO_INT(g_object_get_data(G_OBJECT(row), "idx")));
}

static gboolean goto_on_key(GtkWidget *w, GdkEventKey *ev, gpointer user_data)
{
    (void)w;
    GotoCtx *c = (GotoCtx *)user_data;
    if (ev->keyval == GDK_KEY_Escape) { goto_finish(c, -1); return TRUE; }
    if (ev->keyval == GDK_KEY_Down)   { goto_move(c, +1); return TRUE; }
    if (ev->keyval == GDK_KEY_Up)     { goto_move(c, -1); return TRUE; }
    return FALSE;
}

static void goto_on_destroy(GtkWidget *w, gpointer user_data)
{
    (void)w;
    GotoCtx *c = (GotoCtx *)user_data;
    c->app->goto_win = NULL;
    g_free(c);
}

/* Ctrl+Shift+G: small "go to tab" picker (type a number or part of a name). */
static void open_goto_tab(AppState *app)
{
    if (app->goto_win) { gtk_window_present(GTK_WINDOW(app->goto_win)); return; }
    int n = gtk_notebook_get_n_pages(GTK_NOTEBOOK(app->notebook));
    if (n == 0) return;

    GotoCtx *c = g_new0(GotoCtx, 1);
    c->app = app;
    c->win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    app->goto_win = c->win;
    gtk_window_set_transient_for(GTK_WINDOW(c->win), GTK_WINDOW(app->window));
    gtk_window_set_modal(GTK_WINDOW(c->win), TRUE);
    gtk_window_set_decorated(GTK_WINDOW(c->win), FALSE);
    gtk_window_set_type_hint(GTK_WINDOW(c->win), GDK_WINDOW_TYPE_HINT_DIALOG);
    gtk_window_set_position(GTK_WINDOW(c->win), GTK_WIN_POS_CENTER_ON_PARENT);
    gtk_window_set_default_size(GTK_WINDOW(c->win), 440, 320);
    gtk_style_context_add_class(gtk_widget_get_style_context(c->win), "bz-goto");

    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_container_set_border_width(GTK_CONTAINER(box), 8);
    gtk_container_add(GTK_CONTAINER(c->win), box);

    c->entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(c->entry),
        TR(app, "탭 번호 또는 이름 입력 후 Enter (Esc 취소)",
           "Type a tab number or name, then Enter (Esc to cancel)"));
    gtk_box_pack_start(GTK_BOX(box), c->entry, FALSE, FALSE, 0);

    GtkWidget *sw = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sw), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_vexpand(sw, TRUE);
    c->list = gtk_list_box_new();
    gtk_list_box_set_selection_mode(GTK_LIST_BOX(c->list), GTK_SELECTION_SINGLE);
    gtk_container_add(GTK_CONTAINER(sw), c->list);
    gtk_box_pack_start(GTK_BOX(box), sw, TRUE, TRUE, 0);

    int cur = gtk_notebook_get_current_page(GTK_NOTEBOOK(app->notebook));
    for (int i = 0; i < n; i++) {
        GtkWidget *page = gtk_notebook_get_nth_page(GTK_NOTEBOOK(app->notebook), i);
        TabSession *t = g_hash_table_lookup(app->tabs, page);
        if (!t) continue;
        const char *tgt = (t->target && t->target[0]) ? t->target : "";
        char *e1 = g_markup_escape_text(t->title ? t->title : "", -1);
        char *e2 = g_markup_escape_text(tgt, -1);
        char *mk = g_strdup_printf("<b>%2d</b>  %s%s  <span foreground='#8ea3b8'>%s%s</span>",
                                   i + 1, i == cur ? "\u25cf " : "", e1,
                                   t->kind == TAB_PSCP ? "[PSCP] " : "", e2);
        GtkWidget *lbl = gtk_label_new(NULL);
        gtk_label_set_markup(GTK_LABEL(lbl), mk);
        gtk_label_set_xalign(GTK_LABEL(lbl), 0.0f);
        gtk_label_set_ellipsize(GTK_LABEL(lbl), PANGO_ELLIPSIZE_END);
        gtk_widget_set_margin_start(lbl, 6);
        gtk_widget_set_margin_end(lbl, 6);
        gtk_widget_set_margin_top(lbl, 3);
        gtk_widget_set_margin_bottom(lbl, 3);
        GtkWidget *row = gtk_list_box_row_new();
        gtk_container_add(GTK_CONTAINER(row), lbl);
        char *raw = g_strdup_printf("%d %s %s", i + 1, t->title ? t->title : "", tgt);
        char *hay = g_utf8_strdown(raw, -1);
        g_free(raw);
        g_object_set_data(G_OBJECT(row), "idx", GINT_TO_POINTER(i));
        g_object_set_data_full(G_OBJECT(row), "hay", hay, g_free);
        gtk_list_box_insert(GTK_LIST_BOX(c->list), row, -1);
        g_free(mk); g_free(e1); g_free(e2);
    }
    gtk_list_box_set_filter_func(GTK_LIST_BOX(c->list), goto_filter, c, NULL);
    g_signal_connect(c->entry, "changed", G_CALLBACK(goto_on_entry_changed), c);
    g_signal_connect(c->entry, "activate", G_CALLBACK(goto_on_activate), c);
    g_signal_connect(c->entry, "key-press-event", G_CALLBACK(goto_on_key), c);
    g_signal_connect(c->win, "key-press-event", G_CALLBACK(goto_on_key), c);
    g_signal_connect(c->list, "row-activated", G_CALLBACK(goto_on_row_activated), c);
    g_signal_connect(c->win, "destroy", G_CALLBACK(goto_on_destroy), c);

    gtk_widget_show_all(c->win);
    GtkListBoxRow *cr = gtk_list_box_get_row_at_index(GTK_LIST_BOX(c->list), cur);
    if (cr) gtk_list_box_select_row(GTK_LIST_BOX(c->list), cr);
    gtk_widget_grab_focus(c->entry);
}

static void on_term_sock_alloc(GtkWidget *w, GtkAllocation *alloc, gpointer user_data)
{
    (void)w; (void)alloc;
    TabSession *tab = (TabSession *)user_data;
    if (tab && tab->app) schedule_size_update(tab->app);
}

static void on_app_destroy(GtkWidget *w, gpointer user_data)
{
    (void)w;
    AppState *app = (AppState *)user_data;
    if (app && app->size_idle_id) {
        g_source_remove(app->size_idle_id);
        app->size_idle_id = 0;
    }
    if (app && app->sb_overlay_sync_id) {
        g_source_remove(app->sb_overlay_sync_id);
        app->sb_overlay_sync_id = 0;
    }
    if (app && app->sb_overlay_focus_id) {
        g_source_remove(app->sb_overlay_focus_id);
        app->sb_overlay_focus_id = 0;
    }
    if (app && app->sb_overlay_win) {
        GtkWidget *ov = app->sb_overlay_win;
        app->sb_overlay_win = NULL;
        gtk_widget_destroy(ov);
    }
    if (app && app->focus_idle_id) {
        g_source_remove(app->focus_idle_id);
        app->focus_idle_id = 0;
    }
    if (app && app->sb_restore_idle_id) {
        g_source_remove(app->sb_restore_idle_id);
        app->sb_restore_idle_id = 0;
    }
    gtk_main_quit();
}

static void set_status(AppState *app, const char *text)
{
    if (app->status_bar)
        gtk_label_set_text(GTK_LABEL(app->status_bar), text);
}

/* ---------- File Chooser & Path Settings Dialog ---------- */
static void on_browse_clicked(GtkButton *btn, gpointer user_data)
{
    GtkEntry *entry = GTK_ENTRY(user_data);
    gboolean is_folder = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(btn), "is-folder"));
    const char *dlg_title = g_object_get_data(G_OBJECT(btn), "dlg-title");
    AppState *bapp = g_object_get_data(G_OBJECT(btn), "app");
    GtkWidget *top = gtk_widget_get_toplevel(GTK_WIDGET(btn));

    GtkFileChooserAction action = is_folder
        ? GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER
        : GTK_FILE_CHOOSER_ACTION_OPEN;

    GtkWidget *dlg = gtk_file_chooser_dialog_new(
        dlg_title ? dlg_title : TR(bapp, "선택", "Select"),
        GTK_IS_WINDOW(top) ? GTK_WINDOW(top) : NULL,
        action,
        TR(bapp, "_취소", "_Cancel"), GTK_RESPONSE_CANCEL,
        TR(bapp, "_선택", "_Select"), GTK_RESPONSE_ACCEPT,
        NULL);

    const char *cur = gtk_entry_get_text(entry);
    if (cur && cur[0] != '\0') {
        if (g_file_test(cur, G_FILE_TEST_IS_DIR))
            gtk_file_chooser_set_current_folder(GTK_FILE_CHOOSER(dlg), cur);
        else {
            char *dir = g_path_get_dirname(cur);
            if (g_file_test(dir, G_FILE_TEST_IS_DIR))
                gtk_file_chooser_set_current_folder(GTK_FILE_CHOOSER(dlg), dir);
            g_free(dir);
        }
    }

    if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_ACCEPT) {
        char *chosen = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dlg));
        if (chosen) {
            gtk_entry_set_text(entry, chosen);
            g_free(chosen);
        }
    }
    gtk_widget_destroy(dlg);
}

typedef struct {
    AppState *app;
    GtkWidget *e_putty;
    GtkWidget *e_pscp;
} PathDlgCtx;

static void on_auto_detect_paths(GtkButton *btn, gpointer user_data)
{
    (void)btn;
    PathDlgCtx *ctx = (PathDlgCtx *)user_data;
    char *saved_pu = ctx->app->cfg_putty;
    char *saved_ps = ctx->app->cfg_pscp;
    ctx->app->cfg_putty = NULL;
    ctx->app->cfg_pscp = NULL;
    char *old_pu = ctx->app->putty_bin;
    char *det_pu = detect_putty_path(ctx->app);
    ctx->app->putty_bin = det_pu;
    char *det_ps = detect_pscp_path(ctx->app);
    ctx->app->putty_bin = old_pu;
    ctx->app->cfg_putty = saved_pu;
    ctx->app->cfg_pscp = saved_ps;

    gtk_entry_set_text(GTK_ENTRY(ctx->e_putty), det_pu);
    gtk_entry_set_text(GTK_ENTRY(ctx->e_pscp), det_ps);
    g_free(det_pu);
    g_free(det_ps);
}

static void open_paths_dialog(AppState *app)
{
    GtkWidget *dlg = gtk_dialog_new_with_buttons(
        TR(app, "PuTTY / PSCP 실행 파일 경로 설정", "PuTTY / PSCP Executable Paths"),
        GTK_WINDOW(app->window),
        GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
        TR(app, "_취소", "_Cancel"), GTK_RESPONSE_CANCEL,
        TR(app, "_저장", "_Save"), GTK_RESPONSE_OK,
        NULL);
    gtk_window_set_default_size(GTK_WINDOW(dlg), 620, -1);

    GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dlg));
    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_column_spacing(GTK_GRID(grid), 8);
    gtk_grid_set_row_spacing(GTK_GRID(grid), 10);
    gtk_widget_set_margin_start(grid, 14);
    gtk_widget_set_margin_end(grid, 14);
    gtk_widget_set_margin_top(grid, 12);
    gtk_widget_set_margin_bottom(grid, 12);
    gtk_box_pack_start(GTK_BOX(content), grid, TRUE, TRUE, 0);

    GtkWidget *hint = gtk_label_new(TR(app,
        "기본 탐색 경로에서 실행되지 않거나 별도 빌드 바이너리를 사용할 때 절대 경로를 지정하세요.\n"
        "설정은 ~/.config/bzputty/settings.conf 에 저장됩니다.",
        "Set absolute paths if the binaries are not found automatically or you use a separate build.\n"
        "Settings are saved in ~/.config/bzputty/settings.conf."));
    gtk_label_set_xalign(GTK_LABEL(hint), 0.0f);
    gtk_grid_attach(GTK_GRID(grid), hint, 0, 0, 3, 1);

    GtkWidget *e_putty = gtk_entry_new();
    gtk_entry_set_text(GTK_ENTRY(e_putty), app->putty_bin ? app->putty_bin : "");
    gtk_widget_set_hexpand(e_putty, TRUE);
    gtk_style_context_add_class(gtk_widget_get_style_context(e_putty), "bz-mono");
    GtkWidget *b_putty = gtk_button_new_with_label(TR(app, "찾아보기...", "Browse..."));
    g_object_set_data(G_OBJECT(b_putty), "dlg-title", (gpointer)TR(app, "putty 실행 파일 선택", "Select putty executable"));
    g_object_set_data(G_OBJECT(b_putty), "app", app);
    g_signal_connect(b_putty, "clicked", G_CALLBACK(on_browse_clicked), e_putty);

    gtk_grid_attach(GTK_GRID(grid), gtk_label_new(TR(app, "putty 경로:", "putty path:")), 0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), e_putty, 1, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), b_putty, 2, 1, 1, 1);

    GtkWidget *e_pscp = gtk_entry_new();
    gtk_entry_set_text(GTK_ENTRY(e_pscp), app->pscp_bin ? app->pscp_bin : "");
    gtk_widget_set_hexpand(e_pscp, TRUE);
    gtk_style_context_add_class(gtk_widget_get_style_context(e_pscp), "bz-mono");
    GtkWidget *b_pscp = gtk_button_new_with_label(TR(app, "찾아보기...", "Browse..."));
    g_object_set_data(G_OBJECT(b_pscp), "dlg-title", (gpointer)TR(app, "pscp 실행 파일 선택", "Select pscp executable"));
    g_object_set_data(G_OBJECT(b_pscp), "app", app);
    g_signal_connect(b_pscp, "clicked", G_CALLBACK(on_browse_clicked), e_pscp);

    gtk_grid_attach(GTK_GRID(grid), gtk_label_new(TR(app, "pscp 경로:", "pscp path:")), 0, 2, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), e_pscp, 1, 2, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), b_pscp, 2, 2, 1, 1);

    PathDlgCtx ctx = { app, e_putty, e_pscp };
    GtkWidget *btn_auto = gtk_button_new_with_label(TR(app, "자동 탐색으로 채우기", "Auto-detect"));
    g_signal_connect(btn_auto, "clicked", G_CALLBACK(on_auto_detect_paths), &ctx);
    gtk_grid_attach(GTK_GRID(grid), btn_auto, 1, 3, 2, 1);

    gtk_widget_show_all(dlg);
    if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_OK) {
        char *pu = g_strstrip(g_strdup(gtk_entry_get_text(GTK_ENTRY(e_putty))));
        char *ps = g_strstrip(g_strdup(gtk_entry_get_text(GTK_ENTRY(e_pscp))));
        save_settings(app, pu, ps);
        load_settings(app);
        refresh_bin_paths(app);
        refresh_sessions(app);
        g_free(pu);
        g_free(ps);
    }
    gtk_widget_destroy(dlg);
}

static void show_bin_error_dialog(AppState *app, const char *title, const char *detail)
{
    GtkWidget *dlg = gtk_message_dialog_new(
        GTK_WINDOW(app->window),
        GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
        GTK_MESSAGE_ERROR,
        GTK_BUTTONS_NONE,
        "%s", title);
    gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(dlg), "%s", detail);
    gtk_dialog_add_buttons(GTK_DIALOG(dlg),
                           TR(app, "_닫기", "_Close"), GTK_RESPONSE_CLOSE,
                           TR(app, "경로 설정 열기...", "Open Paths..."), 100,
                           NULL);
    int resp = gtk_dialog_run(GTK_DIALOG(dlg));
    gtk_widget_destroy(dlg);
    if (resp == 100)
        open_paths_dialog(app);
}

/* ---------- Process Reaping ---------- */
static gboolean on_reap_timer(gpointer user_data)
{
    AppState *app = (AppState *)user_data;
    for (gint i = (gint)app->reap_pids->len - 1; i >= 0; i--) {
        GPid pid = g_array_index(app->reap_pids, GPid, i);
        int st = 0;
        pid_t r = waitpid(pid, &st, WNOHANG);
        if (r != 0) {
            g_array_remove_index_fast(app->reap_pids, (guint)i);
        }
    }
    return G_SOURCE_CONTINUE;
}

/* ---------- Tab Appearance & Lifecycle ---------- */
static const char *resolve_tab_env(TabSession *tab)
{
    if (tab->env_mode &&
        (strcmp(tab->env_mode, "dev") == 0 ||
         strcmp(tab->env_mode, "staging") == 0 ||
         strcmp(tab->env_mode, "prod") == 0 ||
         strcmp(tab->env_mode, "default") == 0)) {
        return tab->env_mode;
    }
    const char *hint = (tab->target && tab->target[0]) ? tab->target : NULL;
    if (!hint && tab->session_name && tab->session_name[0]) {
        hint = g_hash_table_lookup(tab->app->session_host_map, tab->session_name);
    }
    const char *env = infer_env(hint ? hint : "");
    if (strcmp(env, "default") == 0)
        env = infer_env(tab->title ? tab->title : "");
    return env;
}

static void update_tab_appearance(TabSession *tab)
{
    if (!tab->dot_label || !tab->title_label || !tab->header_box)
        return;

    const char *env = resolve_tab_env(tab);
    g_free(tab->resolved_env);
    tab->resolved_env = g_strdup(env);

    const char *label_kr, *hex_color, *css_cls;
    get_env_style(env, &label_kr, &hex_color, &css_cls);

    gboolean is_closed = (tab->kind != TAB_PSCP && !tab->connected);
    gboolean has_fatal = (is_closed && tab->last_fatal_msg && tab->last_fatal_msg[0]);
    GtkStyleContext *dctx = gtk_widget_get_style_context(tab->dot_label);
    gtk_style_context_remove_class(dctx, "bz-env-dev");
    gtk_style_context_remove_class(dctx, "bz-env-staging");
    gtk_style_context_remove_class(dctx, "bz-env-prod");
    gtk_style_context_remove_class(dctx, "bz-env-default");
    gtk_style_context_remove_class(dctx, "bz-env-closed");
    gtk_style_context_remove_class(dctx, "bz-env-error");
    gtk_style_context_add_class(dctx, is_closed ? (has_fatal ? "bz-env-error" : "bz-env-closed") : css_cls);
    /* The status dot only appears when it means something: a non-default
     * environment (dev/staging/prod) or a closed/failed session. */
    gtk_widget_set_visible(tab->dot_label, is_closed || g_strcmp0(env, "default") != 0);
    GtkStyleContext *tctx = gtk_widget_get_style_context(tab->title_label);
    gtk_style_context_remove_class(tctx, "bz-tab-title-closed");
    gtk_style_context_remove_class(tctx, "bz-tab-title-error");
    if (is_closed)
        gtk_style_context_add_class(tctx, has_fatal ? "bz-tab-title-error" : "bz-tab-title-closed");
    (void)label_kr;
    const char *env_lbl = get_env_label_i18n(tab->app, env);
    char *dot_tip = has_fatal
        ? (is_en(tab->app)
            ? g_strdup_printf("Status: Closed (%s)", tab->last_fatal_msg)
            : g_strdup_printf("상태: 종료 (%s)", tab->last_fatal_msg))
        : (is_closed
            ? g_strdup(TR(tab->app, "상태: 종료됨", "Status: Closed"))
            : (is_en(tab->app)
                ? g_strdup_printf("Env: %s", env_lbl)
                : g_strdup_printf("환경: %s", env_lbl)));
    gtk_widget_set_tooltip_text(tab->dot_label, dot_tip);
    g_free(dot_tip);

    char *raw_disp;
    if (tab->kind == TAB_PSCP) {
        const char *ptitle = tab->title;
        if (!tab->custom_title &&
            (!ptitle || !ptitle[0] ||
             g_strcmp0(ptitle, "파일 전송") == 0 ||
             g_strcmp0(ptitle, "Transfer") == 0)) {
            ptitle = TR(tab->app, "파일 전송", "Transfer");
        }
        raw_disp = g_strdup_printf("[PSCP]%s %s",
                                   tab->pscp_running ? "*" : "",
                                   ptitle);
    } else if (tab->connected) {
        raw_disp = g_strdup(tab->title ? tab->title : "");
    } else {
        raw_disp = g_strdup_printf("%s %s", TR(tab->app, "[종료]", "[Closed]"),
                                   tab->title ? tab->title : "");
    }
    char *disp = truncate_utf8_label(raw_disp, 28);
    gtk_label_set_text(GTK_LABEL(tab->title_label), disp);
    g_free(disp);
    g_free(raw_disp);

    char *tip = g_strdup_printf("%s (%s / %s)",
                                tab->title ? tab->title : "",
                                env_lbl,
                                tab->protocol ? tab->protocol : "");
    gtk_widget_set_tooltip_text(tab->title_label, tip);
    g_free(tip);

    if (!tab->tab_css) {
        tab->tab_css = gtk_css_provider_new();
        gtk_style_context_add_provider(
            gtk_widget_get_style_context(tab->header_box),
            GTK_STYLE_PROVIDER(tab->tab_css),
            GTK_STYLE_PROVIDER_PRIORITY_USER);
    }
    char *css;
    if (is_closed) {
        if (has_fatal) {
            css = g_strdup(".bz-tab-inner { border-top: 2px solid #ef4444;"
                           " background-color: rgba(239, 68, 68, 0.14);" 
                           " border-radius: 3px 3px 0 0; }");
        } else {
            css = g_strdup(".bz-tab-inner { border-top: 2px solid #64748b;"
                           " background-color: rgba(100, 116, 139, 0.14);"
                           " border-radius: 3px 3px 0 0; }");
        }
    } else {
        css = g_strdup_printf(".bz-tab-inner { border-top: 2px solid %s; }", hex_color);
    }
    gtk_css_provider_load_from_data(tab->tab_css, css, -1, NULL);
    g_free(css);
}

static gboolean focus_tab_socket_idle(gpointer user_data)
{
    TabSession *tab = (TabSession *)user_data;
    if (!tab->closing && tab->kind == TAB_TERMINAL &&
        tab->socket && tab->connected && gtk_widget_get_mapped(tab->socket)) {
        gtk_widget_grab_focus(tab->socket);
    }
    tab_unref(tab);
    return G_SOURCE_REMOVE;
}

static void cleanup_terminal_proc(TabSession *tab)
{
    if (tab->stdout_watch_id != 0) {
        g_source_remove(tab->stdout_watch_id);
        tab->stdout_watch_id = 0;
        tab_unref(tab);
    }
    if (tab->stdout_fd >= 0) {
        close(tab->stdout_fd);
        tab->stdout_fd = -1;
    }
    if (tab->child_watch_id != 0) {
        g_source_remove(tab->child_watch_id);
        tab->child_watch_id = 0;
        tab_unref(tab);
        if (tab->pid > 0) {
            kill(tab->pid, SIGTERM);
            g_array_append_val(tab->app->reap_pids, tab->pid);
            tab->pid = 0;
        }
    } else if (tab->pid > 0) {
        kill(tab->pid, SIGTERM);
        g_array_append_val(tab->app->reap_pids, tab->pid);
        tab->pid = 0;
    }
}

static void cleanup_pscp_proc(TabSession *tab)
{
    if (tab->pscp_io_id != 0) {
        g_source_remove(tab->pscp_io_id);
        tab->pscp_io_id = 0;
        tab_unref(tab);
    }
    if (tab->pscp_master_fd >= 0) {
        close(tab->pscp_master_fd);
        tab->pscp_master_fd = -1;
    }
    if (tab->pscp_watch_id != 0) {
        g_source_remove(tab->pscp_watch_id);
        tab->pscp_watch_id = 0;
        tab_unref(tab);
        if (tab->pscp_pid > 0) {
            kill(tab->pscp_pid, SIGTERM);
            g_array_append_val(tab->app->reap_pids, tab->pscp_pid);
            tab->pscp_pid = 0;
        }
    } else if (tab->pscp_pid > 0) {
        kill(tab->pscp_pid, SIGTERM);
        g_array_append_val(tab->app->reap_pids, tab->pscp_pid);
        tab->pscp_pid = 0;
    }
    tab->pscp_running = FALSE;
}

static void on_banner_retry(GtkButton *btn, gpointer user_data)
{
    (void)btn;
    reconnect_tab((TabSession *)user_data);
}

static void on_banner_close(GtkButton *btn, gpointer user_data)
{
    (void)btn;
    close_tab((TabSession *)user_data, TRUE);
}

static GtkWidget *build_dead_panel(TabSession *tab, const char *message)
{
    GtkWidget *panel = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_style_context_add_class(gtk_widget_get_style_context(panel), "bz-dead-panel");
    g_signal_connect(panel, "draw", G_CALLBACK(on_term_bg_draw), NULL);

    GtkWidget *banner = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_style_context_add_class(gtk_widget_get_style_context(banner), "bz-banner");

    GtkWidget *lbl = gtk_label_new(message);
    gtk_label_set_xalign(GTK_LABEL(lbl), 0.0f);
    gtk_box_pack_start(GTK_BOX(banner), lbl, TRUE, TRUE, 0);

    GtkWidget *btn_retry = gtk_button_new_with_label(TR(tab->app, "재접속", "Reconnect"));
    g_signal_connect(btn_retry, "clicked", G_CALLBACK(on_banner_retry), tab);
    gtk_box_pack_start(GTK_BOX(banner), btn_retry, FALSE, FALSE, 0);

    GtkWidget *btn_close = gtk_button_new_with_label(TR(tab->app, "탭 닫기", "Close Tab"));
    g_signal_connect(btn_close, "clicked", G_CALLBACK(on_banner_close), tab);
    gtk_box_pack_start(GTK_BOX(banner), btn_close, FALSE, FALSE, 0);

    GtkWidget *center = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_style_context_add_class(gtk_widget_get_style_context(center), "bz-term-bg");
    gtk_widget_set_hexpand(center, TRUE);
    gtk_widget_set_vexpand(center, TRUE);

    GtkWidget *hint = gtk_label_new(
        TR(tab->app, "연결이 종료되었습니다. 위 버튼으로 재접속하거나 탭을 닫을 수 있습니다.",
           "Connection ended. Click Reconnect or Close Tab above."));
    gtk_widget_set_halign(hint, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(hint, GTK_ALIGN_CENTER);
    gtk_box_pack_start(GTK_BOX(center), hint, TRUE, TRUE, 0);

    gtk_box_pack_start(GTK_BOX(panel), banner, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(panel), center, TRUE, TRUE, 0);

    tab->banner = banner;
    tab->dead_panel = panel;
    tab->dead_label = lbl;
    tab->dead_retry_btn = btn_retry;
    tab->dead_close_btn = btn_close;
    tab->dead_hint_label = hint;
    return panel;
}

static void show_disconnected_banner(TabSession *tab, const char *message)
{
    if (tab->socket)
        gtk_widget_hide(tab->socket);

    if (tab->term_stack && tab->dead_panel) {
        if (tab->dead_label && message)
            gtk_label_set_text(GTK_LABEL(tab->dead_label), message);
        gtk_stack_set_visible_child_name(GTK_STACK(tab->term_stack), "dead");
        gtk_widget_queue_draw(tab->container);
        return;
    }

    if (tab->dead_panel) {
        if (tab->dead_label && message)
            gtk_label_set_text(GTK_LABEL(tab->dead_label), message);
        gtk_widget_queue_draw(tab->container);
        return;
    }

    GtkWidget *panel = build_dead_panel(tab, message);
    gtk_box_pack_start(GTK_BOX(tab->container), panel, TRUE, TRUE, 0);
    gtk_widget_show_all(panel);
    gtk_widget_queue_draw(tab->container);
}

/* ---------- Terminal Spawn & XEmbed Callbacks ---------- */
static gboolean on_putty_stdout(gint fd, GIOCondition cond, gpointer user_data)
{
    TabSession *tab = (TabSession *)user_data;
    gboolean eof = FALSE;

    if (cond & G_IO_IN) {
        char buf[4096];
        for (;;) {
            ssize_t n = read(fd, buf, sizeof(buf));
            if (n > 0) {
                g_string_append_len(tab->stdout_buf, buf, n);
                char *nl;
                while ((nl = strchr(tab->stdout_buf->str, '\n')) != NULL) {
                    gsize line_len = (gsize)(nl - tab->stdout_buf->str);
                    char *line = g_strndup(tab->stdout_buf->str, line_len);
                    g_string_erase(tab->stdout_buf, 0, (gssize)(line_len + 1));
                    g_strstrip(line);
                    if (g_str_has_prefix(line, "BZ_TITLE:")) {
                        const char *t = line + 9;
                        while (*t == ' ') t++;
                        if (*t && !tab->custom_title) {
                            g_free(tab->title);
                            tab->title = g_strdup(t);
                            update_tab_appearance(tab);
                        }
                    } else if (g_str_has_prefix(line, "BZ_PLUG_XID:")) {
                        unsigned long x = strtoul(line + 12, NULL, 10);
                        if (x > 0) tab->plug_xid = x;
                    } else if (g_str_has_prefix(line, "BZ_FATAL:")) {
                        const char *msg = line + 9;
                        while (*msg == ' ') msg++;
                        if (*msg) {
                            g_free(tab->last_fatal_msg);
                            tab->last_fatal_msg = g_strdup(msg);
                            if (!tab->connected && !tab->closing) {
                                char *bm = is_en(tab->app)
                                    ? g_strdup_printf("Session closed: %s", msg)
                                    : g_strdup_printf("세션이 종료되었습니다: %s", msg);
                                show_disconnected_banner(tab, bm);
                                g_free(bm);
                                update_tab_appearance(tab);
                            }
                        }
                    }
                    g_free(line);
                }
            } else if (n == 0) {
                eof = TRUE;
                break;
            } else {
                if (errno == EINTR) continue;
                if (errno == EAGAIN || errno == EWOULDBLOCK) break;
                eof = TRUE;
                break;
            }
        }
    }

    if (eof || (cond & (G_IO_HUP | G_IO_ERR))) {
        close(fd);
        tab->stdout_fd = -1;
        tab->stdout_watch_id = 0;
        tab_unref(tab);
        return G_SOURCE_REMOVE;
    }
    return G_SOURCE_CONTINUE;
}

static void on_putty_exit(GPid pid, gint status, gpointer user_data)
{
    (void)status;
    TabSession *tab = (TabSession *)user_data;
    g_spawn_close_pid(pid);
    tab->pid = 0;
    tab->child_watch_id = 0;
    tab->connected = FALSE;
    tab->plug_xid = 0;
    if (!tab->closing) {
        if (tab->socket) gtk_widget_hide(tab->socket);
        update_tab_appearance(tab);
        if (tab->last_fatal_msg && tab->last_fatal_msg[0]) {
            char *bm = is_en(tab->app)
                ? g_strdup_printf("Session closed: %s", tab->last_fatal_msg)
                : g_strdup_printf("세션이 종료되었습니다: %s", tab->last_fatal_msg);
            show_disconnected_banner(tab, bm);
            g_free(bm);
        } else {
            show_disconnected_banner(tab, TR(tab->app, "세션이 종료되었습니다.", "Session disconnected."));
        }
    }
    tab_unref(tab);
}

static void on_plug_added(GtkSocket *socket, gpointer user_data)
{
    (void)socket;
    TabSession *tab = (TabSession *)user_data;
    g_free(tab->last_fatal_msg);
    tab->last_fatal_msg = NULL;
    tab->connected = TRUE;
    if (tab->term_stack)
        gtk_stack_set_visible_child_name(GTK_STACK(tab->term_stack), "term");
    if (tab->socket) gtk_widget_show(tab->socket);
    update_tab_appearance(tab);
    g_idle_add(focus_tab_socket_idle, tab_ref(tab));
}

static gboolean on_plug_removed(GtkSocket *socket, gpointer user_data)
{
    (void)socket;
    TabSession *tab = (TabSession *)user_data;
    tab->connected = FALSE;
    tab->plug_xid = 0;
    if (tab->closing) return FALSE;
    if (tab->socket) gtk_widget_hide(tab->socket);
    update_tab_appearance(tab);
    show_disconnected_banner(tab, TR(tab->app, "세션이 종료되었습니다.", "Session disconnected."));
    return TRUE;
}

static void clear_container_children(GtkWidget *container)
{
    GList *children = gtk_container_get_children(GTK_CONTAINER(container));
    for (GList *l = children; l != NULL; l = l->next) {
        gtk_container_remove(GTK_CONTAINER(container), GTK_WIDGET(l->data));
    }
    g_list_free(children);
}

static void spawn_into_tab(TabSession *tab)
{
    AppState *app = tab->app;
    if (tab->socket) {
        g_signal_handlers_disconnect_by_data(tab->socket, tab);
    }
    clear_container_children(tab->container);
    tab->banner = NULL;
    tab->term_stack = NULL;
    tab->socket = NULL;
    tab->dead_panel = NULL;
    tab->dead_label = NULL;
    tab->dead_retry_btn = NULL;
    tab->dead_close_btn = NULL;
    tab->dead_hint_label = NULL;
    tab->plug_xid = 0;

    gtk_style_context_add_class(gtk_widget_get_style_context(tab->container), "bz-term-bg");

    if (!is_exec_file(app->putty_bin)) {
        show_disconnected_banner(
            tab,
            TR(app, "putty 실행 파일을 찾을 수 없습니다. [경로 설정]에서 지정하세요.",
               "putty executable not found. Configure it in [Paths]."));
        show_bin_error_dialog(
            app,
            TR(app, "putty 실행 파일을 찾을 수 없습니다", "putty executable not found"),
            TR(app, "경로 설정 창에서 putty 실행 파일 위치를 지정해 주세요.",
               "Set the putty binary path in the Paths dialog."));
        return;
    }

    if (!(tab->session_name && tab->session_name[0]) && !is_safe_host_arg(tab->target)) {
        show_disconnected_banner(
            tab,
            TR(app, "대상 주소가 올바르지 않습니다 ('-'로 시작하거나 공백/제어문자 포함).",
               "Invalid target (starts with '-' or contains whitespace/control characters)."));
        return;
    }

#ifndef GDK_WINDOWING_X11
    show_disconnected_banner(
        tab,
        TR(app, "이 빌드는 X11(GtkSocket/GtkPlug)을 지원하지 않습니다.",
           "This build does not support X11 (GtkSocket/GtkPlug)."));
    return;
#else
    GtkWidget *stack = gtk_stack_new();
    gtk_stack_set_transition_type(GTK_STACK(stack), GTK_STACK_TRANSITION_TYPE_NONE);
    gtk_widget_set_hexpand(stack, TRUE);
    gtk_widget_set_vexpand(stack, TRUE);
    tab->term_stack = stack;

    GtkWidget *term_wrap = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_style_context_add_class(gtk_widget_get_style_context(term_wrap), "bz-term-bg");
    g_signal_connect(term_wrap, "draw", G_CALLBACK(on_term_bg_draw), NULL);

    GtkWidget *sock = gtk_socket_new();
    gtk_widget_set_hexpand(sock, TRUE);
    gtk_widget_set_vexpand(sock, TRUE);
    gtk_widget_set_can_focus(sock, TRUE);
    g_signal_connect(sock, "plug-added", G_CALLBACK(on_plug_added), tab);
    g_signal_connect(sock, "plug-removed", G_CALLBACK(on_plug_removed), tab);
    gtk_box_pack_start(GTK_BOX(term_wrap), sock, TRUE, TRUE, 0);
    g_object_set_data(G_OBJECT(tab->container), "bz-term-sock", sock);
    g_signal_connect(sock, "size-allocate", G_CALLBACK(on_term_sock_alloc), tab);
    tab->socket = sock;

    GtkWidget *dead = build_dead_panel(tab, TR(app, "세션이 종료되었습니다.", "Session disconnected."));

    gtk_stack_add_named(GTK_STACK(stack), term_wrap, "term");
    gtk_stack_add_named(GTK_STACK(stack), dead, "dead");
    gtk_box_pack_start(GTK_BOX(tab->container), stack, TRUE, TRUE, 0);
    gtk_widget_show_all(stack);
    gtk_stack_set_visible_child_name(GTK_STACK(stack), "term");

    if (!gtk_widget_get_realized(sock))
        gtk_widget_realize(sock);

    Window xid = gtk_socket_get_id(GTK_SOCKET(sock));
    if (xid == 0) {
        show_disconnected_banner(
            tab,
            TR(app, "GtkSocket XID 확보 실패 (X11 세션인지 확인하세요).",
               "Failed to get GtkSocket XID (check X11 session)."));
        return;
    }

    char port_str[16];
    g_snprintf(port_str, sizeof(port_str), "%d", tab->port);
    char *argv[6] = { NULL };
    int ai = 0;
    argv[ai++] = app->putty_bin;
    if (tab->session_name && tab->session_name[0]) {
        argv[ai++] = "-load";
        argv[ai++] = tab->session_name;
    } else if (g_strcmp0(tab->protocol, "serial") == 0) {
        argv[ai++] = "-serial";
        argv[ai++] = tab->target;
    } else if (g_strcmp0(tab->protocol, "telnet") == 0) {
        argv[ai++] = "-telnet";
        argv[ai++] = "-P";
        argv[ai++] = port_str;
        argv[ai++] = tab->target;
    } else {
        argv[ai++] = "-ssh";
        argv[ai++] = "-P";
        argv[ai++] = port_str;
        argv[ai++] = tab->target;
    }
    argv[ai] = NULL;

    char xid_str[32];
    g_snprintf(xid_str, sizeof(xid_str), "%lu", (unsigned long)xid);

    char **envp = g_get_environ();
    envp = g_environ_setenv(envp, "GDK_BACKEND", "x11", TRUE);
    envp = g_environ_setenv(envp, "GTK_OVERLAY_SCROLLING", "0", TRUE);
    envp = g_environ_setenv(envp, "PUTTY_PLUG_XID", xid_str, TRUE);
    envp = g_environ_setenv(envp, "PUTTY_EMIT_TITLE", "1", TRUE);
    envp = g_environ_setenv(envp, "PUTTY_NO_FATAL_POPUP", "1", TRUE);

    /* Ensure UTF-8 CTYPE for Korean rendering when parent locale is C/POSIX */
    const char *c_ctype = g_getenv("LC_CTYPE");
    const char *c_lang = g_getenv("LANG");
    const char *loc_chk = (c_ctype && c_ctype[0]) ? c_ctype : c_lang;
    char *loc_low = loc_chk ? g_ascii_strdown(loc_chk, -1) : g_strdup("");
    if (!strstr(loc_low, "utf-8") && !strstr(loc_low, "utf8")) {
        envp = g_environ_setenv(envp, "LC_CTYPE", "ko_KR.UTF-8", TRUE);
    }
    g_free(loc_low);

    GSpawnFlags flags = G_SPAWN_DO_NOT_REAP_CHILD;
    if (!app->debug) flags |= G_SPAWN_STDERR_TO_DEV_NULL;

    GPid pid = 0;
    int out_fd = -1;
    GError *err = NULL;
    gboolean ok = g_spawn_async_with_pipes(
        NULL, argv, envp, flags, NULL, NULL,
        &pid, NULL, &out_fd, NULL, &err);
    g_strfreev(envp);

    if (!ok) {
        char *msg = g_strdup_printf(TR(app, "실행 실패: %s", "Launch failed: %s"),
                                    err ? err->message : "unknown");
        show_disconnected_banner(tab, msg);
        show_bin_error_dialog(app, TR(app, "putty 실행에 실패했습니다", "Failed to launch putty"), msg);
        g_free(msg);
        g_clear_error(&err);
        return;
    }

    tab->pid = pid;
    tab->connected = TRUE;
    tab->stdout_fd = out_fd;
    if (!tab->stdout_buf) tab->stdout_buf = g_string_new("");
    else g_string_truncate(tab->stdout_buf, 0);

    int fl = fcntl(out_fd, F_GETFL, 0);
    if (fl >= 0) fcntl(out_fd, F_SETFL, fl | O_NONBLOCK);

    tab->stdout_watch_id = g_unix_fd_add(
        out_fd, G_IO_IN | G_IO_HUP | G_IO_ERR,
        on_putty_stdout, tab_ref(tab));
    tab->child_watch_id = g_child_watch_add(pid, on_putty_exit, tab_ref(tab));

    char *st = g_strdup_printf(TR(app, "연결 시작: %s (%s, socket=%s)",
                                  "Started: %s (%s, socket=%s)"),
                               tab->title, app->putty_bin, xid_str);
    set_status(app, st);
    g_free(st);
    g_idle_add(focus_tab_socket_idle, tab_ref(tab));
#endif
}

/* ---------- PSCP Transfer Tab (PTY-backed) ---------- */
static void pscp_append_text_raw(TabSession *tab, const char *data, gsize len)
{
    GtkTextBuffer *buf = tab->pscp_log_buf;
    if (!buf || len == 0) return;

    GString *seg = g_string_new("");
    GtkTextIter end;
    gtk_text_buffer_get_end_iter(buf, &end);

    for (gsize i = 0; i < len; i++) {
        unsigned char ch = (unsigned char)data[i];
        if (tab->pscp_esc_state == 1) {
            if (ch == '[') tab->pscp_esc_state = 2;
            else tab->pscp_esc_state = 0;
            continue;
        }
        if (tab->pscp_esc_state == 2) {
            if (ch >= '@' && ch <= '~') tab->pscp_esc_state = 0;
            continue;
        }
        if (ch == 0x1b) {
            tab->pscp_esc_state = 1;
            continue;
        }
        if (ch == '\r') {
            if (seg->len > 0) {
                gtk_text_buffer_insert(buf, &end, seg->str, (gint)seg->len);
                g_string_truncate(seg, 0);
            }
            tab->pscp_pending_cr = TRUE;
            continue;
        }
        if (ch == '\n') {
            tab->pscp_pending_cr = FALSE;
            g_string_append_c(seg, '\n');
            continue;
        }
        if (tab->pscp_pending_cr) {
            if (seg->len > 0) {
                gtk_text_buffer_insert(buf, &end, seg->str, (gint)seg->len);
                g_string_truncate(seg, 0);
            }
            GtkTextIter line_start = end;
            gtk_text_iter_set_line_offset(&line_start, 0);
            gtk_text_buffer_delete(buf, &line_start, &end);
            tab->pscp_pending_cr = FALSE;
        }
        g_string_append_c(seg, (char)ch);
    }

    if (seg->len > 0) {
        gtk_text_buffer_insert(buf, &end, seg->str, (gint)seg->len);
    }
    g_string_free(seg, TRUE);

    /* Cap log buffer size */
    gint total = gtk_text_buffer_get_char_count(buf);
    if (total > MAX_LOG_CHARS) {
        GtkTextIter s, cut;
        gtk_text_buffer_get_start_iter(buf, &s);
        gtk_text_buffer_get_iter_at_offset(buf, &cut, total - (MAX_LOG_CHARS * 3 / 4));
        gtk_text_buffer_delete(buf, &s, &cut);
    }

    gtk_text_buffer_get_end_iter(buf, &end);
    GtkTextMark *mark = gtk_text_buffer_get_insert(buf);
    gtk_text_buffer_place_cursor(buf, &end);
    gtk_text_view_scroll_to_mark(GTK_TEXT_VIEW(tab->pscp_log_view), mark, 0.0, FALSE, 0.0, 1.0);
}

static void pscp_log_line(TabSession *tab, const char *line)
{
    pscp_append_text_raw(tab, line, strlen(line));
    pscp_append_text_raw(tab, "\n", 1);
}

static void pscp_flush_utf8(TabSession *tab)
{
    if (!tab->pscp_raw) return;
    while (tab->pscp_raw->len > 0) {
        const char *data = (const char *)tab->pscp_raw->data;
        gsize len = tab->pscp_raw->len;
        const char *end = NULL;
        gboolean valid = g_utf8_validate(data, (gssize)len, &end);
        gsize good = (gsize)(end - data);
        if (good > 0) {
            pscp_append_text_raw(tab, data, good);
            g_byte_array_remove_range(tab->pscp_raw, 0, (guint)good);
            continue;
        }
        if (!valid) {
            guint8 lead = tab->pscp_raw->data[0];
            gsize need = 1;
            if ((lead & 0xE0) == 0xC0) need = 2;
            else if ((lead & 0xF0) == 0xE0) need = 3;
            else if ((lead & 0xF8) == 0xF0) need = 4;
            if (need > 1 && len < need)
                break; /* Incomplete UTF-8 tail; wait for next read */
            pscp_append_text_raw(tab, "?", 1);
            g_byte_array_remove_range(tab->pscp_raw, 0, 1);
        } else {
            break;
        }
    }
}

static void apply_pscp_prompt_ui(TabSession *tab)
{
    if (!tab || tab->kind != TAB_PSCP || !tab->pscp_reply_bar) return;
    AppState *app = tab->app;

    GtkStyleContext *ctx = gtk_widget_get_style_context(tab->pscp_reply_bar);
    gtk_style_context_remove_class(ctx, "bz-reply-password");
    gtk_style_context_remove_class(ctx, "bz-reply-confirm");

    if (!tab->pscp_running) {
        gtk_label_set_text(GTK_LABEL(tab->pscp_reply_lbl),
                           TR(app, "응답 입력:", "Reply:"));
        gtk_entry_set_placeholder_text(
            GTK_ENTRY(tab->pscp_reply_entry),
            TR(app, "전송 실행 중 비밀번호 / 확인(y/n) 요청 시 활성화됩니다",
               "Enabled during transfer when password or y/n is requested"));
        gtk_widget_set_sensitive(tab->pscp_reply_bar, FALSE);
        return;
    }

    gtk_widget_set_sensitive(tab->pscp_reply_bar, TRUE);
    if (tab->pscp_prompt_mode == 1) {
        gtk_style_context_add_class(ctx, "bz-reply-password");
        gtk_label_set_text(GTK_LABEL(tab->pscp_reply_lbl),
                           TR(app, "비밀번호:", "Password:"));
        char *ph = (tab->pscp_prompt_hint[0])
            ? g_strdup_printf(TR(app, "%s → 입력 후 Enter", "%s → enter and press Enter"),
                              tab->pscp_prompt_hint)
            : g_strdup(TR(app, "원격 비밀번호 입력 후 Enter (또는 응답 전송)",
                          "Enter remote password and press Enter"));
        gtk_entry_set_placeholder_text(GTK_ENTRY(tab->pscp_reply_entry), ph);
        g_free(ph);
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(tab->pscp_chk_hide_reply), TRUE);
        gtk_entry_set_visibility(GTK_ENTRY(tab->pscp_reply_entry), FALSE);
        if (is_tab_active(tab)) { gtk_widget_grab_focus(tab->pscp_reply_entry); }
    } else if (tab->pscp_prompt_mode == 2) {
        gtk_style_context_add_class(ctx, "bz-reply-confirm");
        gtk_label_set_text(GTK_LABEL(tab->pscp_reply_lbl),
                           TR(app, "확인 (y/n):", "Confirm (y/n):"));
        gtk_entry_set_placeholder_text(
            GTK_ENTRY(tab->pscp_reply_entry),
            TR(app, "y 또는 n 입력 후 Enter (또는 응답 전송)",
               "Type y or n and press Enter (or Send Reply)"));
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(tab->pscp_chk_hide_reply), FALSE);
        gtk_entry_set_visibility(GTK_ENTRY(tab->pscp_reply_entry), TRUE);
        if (is_tab_active(tab)) { gtk_widget_grab_focus(tab->pscp_reply_entry); }
    } else {
        gtk_label_set_text(GTK_LABEL(tab->pscp_reply_lbl),
                           TR(app, "응답 입력:", "Reply:"));
        gtk_entry_set_placeholder_text(
            GTK_ENTRY(tab->pscp_reply_entry),
            TR(app, "pscp 프롬프트(비밀번호 / y / n) 대기 중 입력 후 Enter",
               "Type response when prompted (password / y / n), then Enter"));
    }
}

static void update_pscp_dir_labels(TabSession *tab)
{
    if (!tab || tab->kind != TAB_PSCP || !tab->pscp_radio_up) return;
    AppState *app = tab->app;
    gboolean is_up = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(tab->pscp_radio_up));
    if (tab->pscp_local_lbl) {
        gtk_label_set_text(GTK_LABEL(tab->pscp_local_lbl),
                           is_up ? TR(app, "로컬 원본:", "Local source:")
                                 : TR(app, "로컬 저장:", "Local dest:"));
    }
    if (tab->pscp_remote_lbl) {
        gtk_label_set_text(GTK_LABEL(tab->pscp_remote_lbl),
                           is_up ? TR(app, "원격 경로:", "Remote dest:")
                                 : TR(app, "원격 원본:", "Remote source:"));
    }
}

static void lock_pscp_label_col_width(TabSession *tab)
{
    if (!tab || !tab->app || !tab->pscp_lbl_tgt) return;

    static const char *const cands_en[] = {
        "Host / Target:",
        "Local source:",
        "Local dest:",
        "Remote dest:",
        "Remote source:",
        "Key (.ppk):",
        NULL
    };
    static const char *const cands_ko[] = {
        "원격 대상:",
        "로컬 원본:",
        "로컬 저장:",
        "원격 경로:",
        "원격 원본:",
        "키 (.ppk):",
        NULL
    };
    const char *const *cands = is_en(tab->app) ? cands_en : cands_ko;

    int max_w = 0;
    for (int i = 0; cands[i] != NULL; i++) {
        PangoLayout *ly = gtk_widget_create_pango_layout(tab->pscp_lbl_tgt, cands[i]);
        if (!ly) continue;
        int w = 0;
        pango_layout_get_pixel_size(ly, &w, NULL);
        g_object_unref(ly);
        if (w > max_w) max_w = w;
    }
    if (max_w <= 0) return;
    max_w += 6; /* font hinting / theme safety margin */

    GtkWidget *lbls[] = {
        tab->pscp_lbl_tgt,
        tab->pscp_local_lbl,
        tab->pscp_remote_lbl,
        tab->pscp_lbl_key
    };
    for (gsize i = 0; i < G_N_ELEMENTS(lbls); i++) {
        if (lbls[i]) {
            gtk_widget_set_size_request(lbls[i], max_w, -1);
        }
    }
}

static void update_pscp_language(TabSession *tab)
{
    if (!tab || tab->kind != TAB_PSCP || !tab->pscp_radio_up) return;
    AppState *app = tab->app;

    gtk_button_set_label(GTK_BUTTON(tab->pscp_radio_up),
                         TR(app, "업로드 (로컬 → 원격)", "Upload (Local → Remote)"));
    gtk_button_set_label(GTK_BUTTON(tab->pscp_radio_down),
                         TR(app, "다운로드 (원격 → 로컬)", "Download (Remote → Local)"));

    if (tab->pscp_proto_mode) {
        const char *old_id = gtk_combo_box_get_active_id(GTK_COMBO_BOX(tab->pscp_proto_mode));
        char *keep = g_strdup(old_id ? old_id : "auto");
        gtk_combo_box_text_remove_all(GTK_COMBO_BOX_TEXT(tab->pscp_proto_mode));
        gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(tab->pscp_proto_mode), "auto",
                                  TR(app, "자동 (SFTP/SCP)", "Auto (SFTP/SCP)"));
        gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(tab->pscp_proto_mode), "sftp",
                                  TR(app, "SFTP 강제 (-sftp)", "Force SFTP (-sftp)"));
        gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(tab->pscp_proto_mode), "scp",
                                  TR(app, "SCP 강제 (-scp)", "Force SCP (-scp)"));
        if (!gtk_combo_box_set_active_id(GTK_COMBO_BOX(tab->pscp_proto_mode), keep))
            gtk_combo_box_set_active_id(GTK_COMBO_BOX(tab->pscp_proto_mode), "auto");
        g_free(keep);
    }

    if (tab->pscp_lbl_tgt)
        gtk_label_set_text(GTK_LABEL(tab->pscp_lbl_tgt), TR(app, "원격 대상:", "Host / Target:"));
    if (tab->pscp_target)
        gtk_entry_set_placeholder_text(GTK_ENTRY(tab->pscp_target),
                                       TR(app, "호스트/IP 또는 저장 세션명",
                                          "host/IP or saved session"));
    if (tab->pscp_lbl_user)
        gtk_label_set_text(GTK_LABEL(tab->pscp_lbl_user), TR(app, "사용자:", "User:"));
    if (tab->pscp_user) {
        const char *u = g_get_user_name();
        char *uph = is_en(app)
            ? g_strdup_printf("root (blank=%s)", u)
            : g_strdup_printf("root (비우면 %s)", u);
        gtk_entry_set_placeholder_text(GTK_ENTRY(tab->pscp_user), uph);
        g_free(uph);
    }
    if (tab->pscp_lbl_port)
        gtk_label_set_text(GTK_LABEL(tab->pscp_lbl_port), TR(app, "포트:", "Port:"));
    update_pscp_dir_labels(tab);
    if (tab->pscp_local)
        gtk_entry_set_placeholder_text(GTK_ENTRY(tab->pscp_local),
                                       TR(app, "/path/to/file.tar.gz 또는 폴더",
                                          "/path/to/file.tar.gz or folder"));
    if (tab->pscp_remote)
        gtk_entry_set_placeholder_text(GTK_ENTRY(tab->pscp_remote),
                                       TR(app, "예: /tmp/ (비우면 홈 디렉터리)",
                                          "e.g. /tmp/ (blank = home dir)"));
    if (tab->pscp_lbl_key)
        gtk_label_set_text(GTK_LABEL(tab->pscp_lbl_key), TR(app, "키 (.ppk):", "Key (.ppk):"));
    if (tab->pscp_key)
        gtk_entry_set_placeholder_text(GTK_ENTRY(tab->pscp_key),
                                       TR(app, "선택 사항 (비우면 비밀번호/에이전트)",
                                          "Optional (blank = password/agent)"));

    if (tab->pscp_btn_file) {
        gtk_button_set_label(GTK_BUTTON(tab->pscp_btn_file), TR(app, "파일...", "File..."));
        g_object_set_data(G_OBJECT(tab->pscp_btn_file), "dlg-title",
                          (gpointer)TR(app, "로컬 파일 선택", "Select Local File"));
    }
    if (tab->pscp_btn_dir) {
        gtk_button_set_label(GTK_BUTTON(tab->pscp_btn_dir), TR(app, "폴더...", "Folder..."));
        g_object_set_data(G_OBJECT(tab->pscp_btn_dir), "dlg-title",
                          (gpointer)TR(app, "로컬 폴더 선택", "Select Local Folder"));
    }
    if (tab->pscp_btn_key) {
        gtk_button_set_label(GTK_BUTTON(tab->pscp_btn_key), TR(app, "선택...", "Browse..."));
        g_object_set_data(G_OBJECT(tab->pscp_btn_key), "dlg-title",
                          (gpointer)TR(app, "PPK 개인키 선택", "Select PPK Private Key"));
    }

    if (tab->pscp_chk_rec)
        gtk_button_set_label(GTK_BUTTON(tab->pscp_chk_rec), TR(app, "재귀 (-r)", "Recursive (-r)"));
    if (tab->pscp_chk_pres)
        gtk_button_set_label(GTK_BUTTON(tab->pscp_chk_pres), TR(app, "속성 (-p)", "Preserve (-p)"));
    if (tab->pscp_chk_comp)
        gtk_button_set_label(GTK_BUTTON(tab->pscp_chk_comp), TR(app, "압축 (-C)", "Compress (-C)"));
    if (tab->pscp_chk_batch)
        gtk_button_set_label(GTK_BUTTON(tab->pscp_chk_batch), TR(app, "비대화형 (-batch)", "Batch (-batch)"));
    if (tab->pscp_extra)
        gtk_entry_set_placeholder_text(GTK_ENTRY(tab->pscp_extra),
                                       TR(app, "추가 옵션 (예: -hostkey ...)",
                                          "Extra options (e.g. -hostkey ...)"));
    if (tab->pscp_btn_run)
        gtk_button_set_label(GTK_BUTTON(tab->pscp_btn_run),
                             TR(app, "파일 전송 실행", "Run Transfer"));
    if (tab->pscp_btn_stop)
        gtk_button_set_label(GTK_BUTTON(tab->pscp_btn_stop),
                             TR(app, "전송 중지", "Stop"));
    if (tab->pscp_chk_hide_reply)
        gtk_button_set_label(GTK_BUTTON(tab->pscp_chk_hide_reply), TR(app, "숨김", "Hide"));
    if (tab->pscp_btn_reply)
        gtk_button_set_label(GTK_BUTTON(tab->pscp_btn_reply),
                             TR(app, "응답 전송", "Send Reply"));
    lock_pscp_label_col_width(tab);
    apply_pscp_prompt_ui(tab);
}

static void pscp_detect_prompt(TabSession *tab)
{
    if (!tab || !tab->pscp_running || !tab->pscp_log_buf) return;
    GtkTextBuffer *buf = tab->pscp_log_buf;
    GtkTextIter end, ls;
    gtk_text_buffer_get_end_iter(buf, &end);
    ls = end;
    gtk_text_iter_set_line_offset(&ls, 0);
    char *tail = gtk_text_buffer_get_text(buf, &ls, &end, FALSE);
    if (!tail) return;
    g_strchomp(tail);
    if (!tail[0]) {
        g_free(tail);
        return;
    }

    char *low = g_ascii_strdown(tail, -1);
    int new_mode = 0;
    if (strstr(low, "password:") ||
        (strstr(low, "passphrase") && strchr(low, ':'))) {
        new_mode = 1;
    } else if (strstr(low, "store key") ||
               strstr(low, "update cached key") ||
               strstr(low, "(y/n") ||
               strstr(low, "[y/n") ||
               strstr(low, "yes/no") ||
               strstr(low, "enter \"y\"") ||
               strstr(low, "return to cancel")) {
        new_mode = 2;
    }
    g_free(low);

    if (new_mode != 0 &&
        (new_mode != tab->pscp_prompt_mode ||
         g_strcmp0(tail, tab->pscp_prompt_hint) != 0)) {
        tab->pscp_prompt_mode = new_mode;
        g_strlcpy(tab->pscp_prompt_hint, tail, sizeof(tab->pscp_prompt_hint));
        apply_pscp_prompt_ui(tab);
        if (new_mode == 1) {
            set_status(tab->app,
                       TR(tab->app, "PSCP 비밀번호 입력 대기 중 (하단 [비밀번호:] 입력칸)",
                          "PSCP waiting for password (bottom [Password:] bar)"));
        } else {
            set_status(tab->app,
                       TR(tab->app, "PSCP 확인 입력(y/n) 대기 중 (하단 입력칸)",
                          "PSCP waiting for confirmation (bottom bar)"));
        }
    }
    g_free(tail);
}

static gboolean on_pscp_io(gint fd, GIOCondition cond, gpointer user_data)
{
    TabSession *tab = (TabSession *)user_data;
    gboolean eof = FALSE;

    if (cond & G_IO_IN) {
        char buf[4096];
        for (;;) {
            ssize_t n = read(fd, buf, sizeof(buf));
            if (n > 0) {
                g_byte_array_append(tab->pscp_raw, (const guint8 *)buf, (guint)n);
                pscp_flush_utf8(tab);
                pscp_detect_prompt(tab);
            } else if (n == 0) {
                eof = TRUE;
                break;
            } else {
                if (errno == EINTR) continue;
                if (errno == EAGAIN || errno == EWOULDBLOCK) break;
                eof = TRUE; /* Linux PTY returns EIO when slave closes */
                break;
            }
        }
    }

    if (eof || (cond & (G_IO_HUP | G_IO_ERR))) {
        close(fd);
        tab->pscp_master_fd = -1;
        tab->pscp_io_id = 0;
        tab_unref(tab);
        return G_SOURCE_REMOVE;
    }
    return G_SOURCE_CONTINUE;
}

static void on_pscp_exit(GPid pid, gint status, gpointer user_data)
{
    TabSession *tab = (TabSession *)user_data;
    g_spawn_close_pid(pid);
    tab->pscp_pid = 0;
    tab->pscp_watch_id = 0;
    tab->pscp_running = FALSE;
    tab->pscp_prompt_mode = 0;
    tab->pscp_prompt_hint[0] = '\0';

    if (!tab->closing) {
        int code = WIFEXITED(status) ? WEXITSTATUS(status) : -1;
        char *msg = g_strdup_printf(
            "\n[%s] %s: %d",
            code == 0 ? TR(tab->app, "전송 완료", "Done")
                      : TR(tab->app, "종료/오류", "Exited/Error"),
            TR(tab->app, "종료 코드", "Exit code"),
            code);
        pscp_log_line(tab, msg);
        set_status(tab->app, msg + 1);
        g_free(msg);

        gtk_entry_set_text(GTK_ENTRY(tab->pscp_reply_entry), "");
        gtk_widget_set_sensitive(tab->pscp_btn_run, TRUE);
        gtk_widget_set_sensitive(tab->pscp_btn_stop, FALSE);
        apply_pscp_prompt_ui(tab);
        update_tab_appearance(tab);
    }
    tab_unref(tab);
}

static void on_pscp_dir_toggled(GtkToggleButton *btn, gpointer user_data)
{
    (void)btn;
    update_pscp_dir_labels((TabSession *)user_data);
}

static void on_pscp_hide_toggled(GtkToggleButton *btn, gpointer user_data)
{
    TabSession *tab = (TabSession *)user_data;
    gtk_entry_set_visibility(GTK_ENTRY(tab->pscp_reply_entry),
                             !gtk_toggle_button_get_active(btn));
}

static void on_pscp_send_reply(GtkWidget *w, gpointer user_data)
{
    (void)w;
    TabSession *tab = (TabSession *)user_data;
    if (tab->pscp_master_fd < 0) return;

    const char *txt = gtk_entry_get_text(GTK_ENTRY(tab->pscp_reply_entry));
    char *line = g_strdup_printf("%s\n", txt ? txt : "");
    size_t len = strlen(line);
    size_t off = 0;
    while (off < len) {
        ssize_t n = write(tab->pscp_master_fd, line + off, len - off);
        if (n > 0) off += (size_t)n;
        else if (n < 0 && errno == EINTR) continue;
        else break;
    }
    memset(line, 0, len);
    g_free(line);
    gtk_entry_set_text(GTK_ENTRY(tab->pscp_reply_entry), "");

    tab->pscp_prompt_mode = 0;
    tab->pscp_prompt_hint[0] = '\0';
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(tab->pscp_chk_hide_reply), TRUE);
    apply_pscp_prompt_ui(tab);
}

static void on_pscp_stop(GtkButton *btn, gpointer user_data)
{
    (void)btn;
    TabSession *tab = (TabSession *)user_data;
    if (tab->pscp_pid > 0) {
        kill(tab->pscp_pid, SIGTERM);
        pscp_log_line(tab, TR(tab->app, "\n[전송 중지 요청]", "\n[Stop requested]"));
    }
}

static void on_pscp_run(GtkButton *btn, gpointer user_data)
{
    (void)btn;
    TabSession *tab = (TabSession *)user_data;
    AppState *app = tab->app;
    if (tab->pscp_running) return;

    if (!is_exec_file(app->pscp_bin)) {
        show_bin_error_dialog(
            app,
            TR(app, "pscp 실행 파일을 찾을 수 없습니다", "pscp executable not found"),
            TR(app, "경로 설정 창에서 pscp 실행 파일 위치를 지정해 주세요.",
               "Configure the pscp binary path in the Paths dialog."));
        return;
    }

    char *target = g_strstrip(g_strdup(gtk_entry_get_text(GTK_ENTRY(tab->pscp_target))));
    char *user   = tab->pscp_user
        ? g_strstrip(g_strdup(gtk_entry_get_text(GTK_ENTRY(tab->pscp_user))))
        : g_strdup("");
    char *port_s = g_strstrip(g_strdup(gtk_entry_get_text(GTK_ENTRY(tab->pscp_port))));
    char *key    = g_strstrip(g_strdup(gtk_entry_get_text(GTK_ENTRY(tab->pscp_key))));
    char *local  = g_strstrip(g_strdup(gtk_entry_get_text(GTK_ENTRY(tab->pscp_local))));
    char *remote = g_strstrip(g_strdup(gtk_entry_get_text(GTK_ENTRY(tab->pscp_remote))));
    char *extra  = g_strstrip(g_strdup(gtk_entry_get_text(GTK_ENTRY(tab->pscp_extra))));
    gboolean is_up = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(tab->pscp_radio_up));

    int port = atoi(port_s);
    if (!target[0] || !local[0] || (!is_up && !remote[0]) || port <= 0 || port > 65535) {
        pscp_log_line(tab, TR(app,
            "[입력 오류] 대상 호스트, 포트(1~65535), 로컬 경로(다운로드 시 원격 경로 포함)를 확인하세요.",
            "[Input Error] Check host/target, port (1-65535), and local/remote paths."));
        g_free(target); g_free(user); g_free(port_s); g_free(key); g_free(local); g_free(remote); g_free(extra);
        return;
    }
    if (key[0] && !g_file_test(key, G_FILE_TEST_IS_REGULAR)) {
        pscp_log_line(tab, TR(app,
            "[입력 오류] 지정한 인증 키(.ppk) 파일을 찾을 수 없습니다.",
            "[Input Error] Specified .ppk key file does not exist."));
        g_free(target); g_free(user); g_free(port_s); g_free(key); g_free(local); g_free(remote); g_free(extra);
        return;
    }
    if (user[0] && (strchr(user, ' ') || strchr(user, '\t') || strchr(user, '@'))) {
        pscp_log_line(tab, TR(app,
            "[입력 오류] 사용자 이름에는 공백이나 '@'를 넣지 마세요.",
            "[Input Error] Username must not contain spaces or '@'."));
        g_free(target); g_free(user); g_free(port_s); g_free(key); g_free(local); g_free(remote); g_free(extra);
        return;
    }
    if (!remote[0]) {
        g_free(remote);
        remote = g_strdup(".");
    }

    const char *at_pos = strchr(target, '@');
    const char *eff_user = user[0] ? user : NULL;
    const char *eff_host = target;
    gboolean user_override_at = FALSE;
    if (at_pos && at_pos > target && at_pos[1] != '\0' && eff_user) {
        eff_host = at_pos + 1;
        user_override_at = TRUE;
    }

    if (!is_safe_host_arg(target) || !is_safe_host_arg(eff_host) ||
        (eff_user && !is_safe_host_arg(eff_user))) {
        pscp_log_line(tab, TR(app,
            "[입력 오류] 호스트/사용자는 '-'로 시작하거나 공백·제어문자를 포함할 수 없습니다.",
            "[Input Error] Host/user must not start with '-' or contain whitespace/control characters."));
        g_free(target); g_free(user); g_free(port_s); g_free(key); g_free(local); g_free(remote); g_free(extra);
        return;
    }
    if (local[0] == '-') {  /* keep a local path like "-r" from being parsed as an option */
        char *safe_local = g_strconcat("./", local, NULL);
        g_free(local);
        local = safe_local;
    }

    GPtrArray *argv = g_ptr_array_new_with_free_func(g_free);
    g_ptr_array_add(argv, g_strdup(app->pscp_bin));

    const char *mode_id = gtk_combo_box_get_active_id(GTK_COMBO_BOX(tab->pscp_proto_mode));
    if (g_strcmp0(mode_id, "sftp") == 0) g_ptr_array_add(argv, g_strdup("-sftp"));
    else if (g_strcmp0(mode_id, "scp") == 0) g_ptr_array_add(argv, g_strdup("-scp"));

    if (eff_user) {
        g_ptr_array_add(argv, g_strdup("-l"));
        g_ptr_array_add(argv, g_strdup(eff_user));
    }
    g_ptr_array_add(argv, g_strdup("-P"));
    g_ptr_array_add(argv, g_strdup_printf("%d", port));
    if (key[0]) {
        g_ptr_array_add(argv, g_strdup("-i"));
        g_ptr_array_add(argv, g_strdup(key));
    }
    if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(tab->pscp_chk_rec)))
        g_ptr_array_add(argv, g_strdup("-r"));
    if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(tab->pscp_chk_pres)))
        g_ptr_array_add(argv, g_strdup("-p"));
    if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(tab->pscp_chk_comp)))
        g_ptr_array_add(argv, g_strdup("-C"));
    if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(tab->pscp_chk_batch)))
        g_ptr_array_add(argv, g_strdup("-batch"));

    if (extra[0]) {
        int e_argc = 0;
        char **e_argv = NULL;
        GError *perr = NULL;
        if (!g_shell_parse_argv(extra, &e_argc, &e_argv, &perr)) {
            const char *emsg = perr ? perr->message : "";
            char *em = is_en(app)
                ? g_strdup_printf("[Option Parse Error] %s", emsg)
                : g_strdup_printf("[옵션 파싱 오류] %s", emsg);
            pscp_log_line(tab, em);
            g_free(em);
            g_clear_error(&perr);
            g_ptr_array_free(argv, TRUE);
            g_free(target); g_free(user); g_free(port_s); g_free(key); g_free(local); g_free(remote); g_free(extra);
            return;
        }
        for (int i = 0; i < e_argc; i++) {
            if (strcmp(e_argv[i], "-pw") == 0) {  /* would leak via ps(1) and the log */
                pscp_log_line(tab, TR(app,
                    "[입력 오류] -pw 는 프로세스 목록에 비밀번호가 노출되므로 사용할 수 없습니다. 전송 중 하단 입력창이나 .ppk 키를 사용하세요.",
                    "[Input Error] -pw is blocked (password would be visible in the process list). Use the reply bar or a .ppk key."));
                g_strfreev(e_argv);
                g_ptr_array_free(argv, TRUE);
                g_free(target); g_free(user); g_free(port_s); g_free(key); g_free(local); g_free(remote); g_free(extra);
                return;
            }
            g_ptr_array_add(argv, g_strdup(e_argv[i]));
        }
        g_strfreev(e_argv);
    }

    char *remote_spec = g_strdup_printf("%s:%s", eff_host, remote);
    if (is_up) {
        g_ptr_array_add(argv, g_strdup(local));
        g_ptr_array_add(argv, remote_spec);
    } else {
        g_ptr_array_add(argv, remote_spec);
        g_ptr_array_add(argv, g_strdup(local));
    }
    g_ptr_array_add(argv, NULL);

    g_free(tab->target);
    tab->target = eff_user
        ? g_strdup_printf("%s@%s", eff_user, eff_host)
        : g_strdup(target);
    tab->port = port;
    if (!tab->custom_title) {
        g_free(tab->title);
        tab->title = g_strdup(tab->target);
    }

    gtk_text_buffer_set_text(tab->pscp_log_buf, "", 0);
    tab->pscp_pending_cr = FALSE;
    tab->pscp_esc_state = 0;
    tab->pscp_prompt_mode = 0;
    tab->pscp_prompt_hint[0] = '\0';
    if (!tab->pscp_raw) tab->pscp_raw = g_byte_array_new();
    else g_byte_array_set_size(tab->pscp_raw, 0);

    if (user_override_at) {
        char *ov = is_en(app)
            ? g_strdup_printf("[Note] User field '%s' overrides user@ prefix in Host/Target.", eff_user)
            : g_strdup_printf("[안내] 사용자 입력란(%s)이 원격 대상의 user@ 접두사보다 우선 적용됩니다.", eff_user);
        pscp_log_line(tab, ov);
        g_free(ov);
    } else if (!eff_user && !strchr(target, '@')) {
        const char *u = g_get_user_name();
        char *hint = is_en(app)
            ? g_strdup_printf("[Note] No remote user specified — unless this is a saved session, defaults to local user '%s'.", u)
            : g_strdup_printf("[안내] 원격 사용자 미지정 — 저장 세션이 아니라면 로컬 계정(%s)으로 접속합니다.", u);
        pscp_log_line(tab, hint);
        g_free(hint);
    }

    char *cmd_preview = g_strjoinv(" ", (char **)argv->pdata);
    char *hdr = g_strdup_printf("$ %s", cmd_preview);
    pscp_log_line(tab, hdr);
    g_free(hdr);
    g_free(cmd_preview);

    struct winsize ws = { .ws_row = 24, .ws_col = 110, .ws_xpixel = 0, .ws_ypixel = 0 };
    int master_fd = -1;
    pid_t pid = forkpty(&master_fd, NULL, NULL, &ws);
    if (pid < 0) {
        char *em = g_strdup_printf("[forkpty] %s", g_strerror(errno));
        pscp_log_line(tab, em);
        g_free(em);
        g_ptr_array_free(argv, TRUE);
        g_free(target); g_free(user); g_free(port_s); g_free(key); g_free(local); g_free(remote); g_free(extra);
        return;
    }

    if (pid == 0) {
        unsetenv("PUTTY_PLUG_XID");
        unsetenv("PUTTY_EMIT_TITLE");
        unsetenv("PUTTY_NO_FATAL_POPUP");
        execvp((const char *)argv->pdata[0], (char *const *)argv->pdata);
        fprintf(stderr, "execvp(%s) failed: %s\n",
                (const char *)argv->pdata[0], strerror(errno));
        _exit(127);
    }

    int fl = fcntl(master_fd, F_GETFL, 0);
    if (fl >= 0) fcntl(master_fd, F_SETFL, fl | O_NONBLOCK);

    tab->pscp_pid = (GPid)pid;
    tab->pscp_master_fd = master_fd;
    tab->pscp_running = TRUE;
    tab->pscp_io_id = g_unix_fd_add(
        master_fd, G_IO_IN | G_IO_HUP | G_IO_ERR,
        on_pscp_io, tab_ref(tab));
    tab->pscp_watch_id = g_child_watch_add((GPid)pid, on_pscp_exit, tab_ref(tab));

    gtk_widget_set_sensitive(tab->pscp_btn_run, FALSE);
    gtk_widget_set_sensitive(tab->pscp_btn_stop, TRUE);
    apply_pscp_prompt_ui(tab);
    update_tab_appearance(tab);
    if (is_tab_active(tab)) { gtk_widget_grab_focus(tab->pscp_reply_entry); }

    g_ptr_array_free(argv, TRUE);
    g_free(target); g_free(user); g_free(port_s); g_free(key); g_free(local); g_free(remote); g_free(extra);
}

static void build_pscp_tab_ui(TabSession *tab)
{
    GtkWidget *root = tab->container;

    GtkWidget *panel = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_style_context_add_class(gtk_widget_get_style_context(panel), "bz-panel");
    gtk_box_pack_start(GTK_BOX(root), panel, FALSE, FALSE, 0);

    /* Direction + Mode row */
    GtkWidget *dir_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    tab->pscp_radio_up = gtk_radio_button_new_with_label(NULL, "업로드 (로컬 → 원격)");
    tab->pscp_radio_down = gtk_radio_button_new_with_label_from_widget(
        GTK_RADIO_BUTTON(tab->pscp_radio_up), "다운로드 (원격 → 로컬)");
    g_signal_connect(tab->pscp_radio_up, "toggled", G_CALLBACK(on_pscp_dir_toggled), tab);
    gtk_box_pack_start(GTK_BOX(dir_row), tab->pscp_radio_up, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(dir_row), tab->pscp_radio_down, FALSE, FALSE, 0);

    tab->pscp_proto_mode = gtk_combo_box_text_new();
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(tab->pscp_proto_mode), "auto", "자동 (SFTP/SCP)");
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(tab->pscp_proto_mode), "sftp", "SFTP 강제 (-sftp)");
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(tab->pscp_proto_mode), "scp", "SCP 강제 (-scp)");
    gtk_combo_box_set_active_id(GTK_COMBO_BOX(tab->pscp_proto_mode), "auto");
    gtk_box_pack_end(GTK_BOX(dir_row), tab->pscp_proto_mode, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(panel), dir_row, FALSE, FALSE, 0);

    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_column_spacing(GTK_GRID(grid), 6);
    gtk_grid_set_row_spacing(GTK_GRID(grid), 5);
    gtk_box_pack_start(GTK_BOX(panel), grid, FALSE, FALSE, 0);

    /* Row 0: Host/Target + User + Port */
    tab->pscp_lbl_tgt = gtk_label_new("원격 대상:");
    gtk_label_set_xalign(GTK_LABEL(tab->pscp_lbl_tgt), 0.0f);

    GtkWidget *tgt_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    tab->pscp_target = gtk_entry_new();
    gtk_entry_set_width_chars(GTK_ENTRY(tab->pscp_target), 10);
    gtk_widget_set_hexpand(tab->pscp_target, TRUE);
    gtk_style_context_add_class(gtk_widget_get_style_context(tab->pscp_target), "bz-mono");
    gtk_box_pack_start(GTK_BOX(tgt_row), tab->pscp_target, TRUE, TRUE, 0);

    tab->pscp_lbl_user = gtk_label_new("사용자:");
    gtk_box_pack_start(GTK_BOX(tgt_row), tab->pscp_lbl_user, FALSE, FALSE, 0);
    tab->pscp_user = gtk_entry_new();
    gtk_entry_set_width_chars(GTK_ENTRY(tab->pscp_user), 10);
    gtk_style_context_add_class(gtk_widget_get_style_context(tab->pscp_user), "bz-mono");
    gtk_box_pack_start(GTK_BOX(tgt_row), tab->pscp_user, FALSE, FALSE, 0);

    if (tab->target && tab->target[0]) {
        const char *at = strchr(tab->target, '@');
        if (at && at > tab->target && at[1] != '\0') {
            char *init_u = g_strndup(tab->target, (gsize)(at - tab->target));
            gtk_entry_set_text(GTK_ENTRY(tab->pscp_user), init_u);
            gtk_entry_set_text(GTK_ENTRY(tab->pscp_target), at + 1);
            g_free(init_u);
        } else {
            gtk_entry_set_text(GTK_ENTRY(tab->pscp_target), tab->target);
        }
    }

    tab->pscp_lbl_port = gtk_label_new("포트:");
    gtk_box_pack_start(GTK_BOX(tgt_row), tab->pscp_lbl_port, FALSE, FALSE, 0);
    tab->pscp_port = gtk_entry_new();
    char pbuf[16];
    g_snprintf(pbuf, sizeof(pbuf), "%d", tab->port > 0 ? tab->port : 22);
    gtk_entry_set_text(GTK_ENTRY(tab->pscp_port), pbuf);
    gtk_entry_set_width_chars(GTK_ENTRY(tab->pscp_port), 5);
    gtk_style_context_add_class(gtk_widget_get_style_context(tab->pscp_port), "bz-mono");
    gtk_box_pack_start(GTK_BOX(tgt_row), tab->pscp_port, FALSE, FALSE, 0);

    gtk_grid_attach(GTK_GRID(grid), tab->pscp_lbl_tgt, 0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), tgt_row, 1, 0, 3, 1);

    /* Row 1: Local path + file/folder pickers */
    tab->pscp_local_lbl = gtk_label_new("로컬 원본:");
    gtk_label_set_xalign(GTK_LABEL(tab->pscp_local_lbl), 0.0f);
    tab->pscp_local = gtk_entry_new();
    gtk_entry_set_width_chars(GTK_ENTRY(tab->pscp_local), 10);
    gtk_widget_set_hexpand(tab->pscp_local, TRUE);
    gtk_style_context_add_class(gtk_widget_get_style_context(tab->pscp_local), "bz-mono");
    tab->pscp_btn_file = gtk_button_new_with_label("파일...");
    g_signal_connect(tab->pscp_btn_file, "clicked", G_CALLBACK(on_browse_clicked), tab->pscp_local);
    tab->pscp_btn_dir = gtk_button_new_with_label("폴더...");
    g_object_set_data(G_OBJECT(tab->pscp_btn_dir), "is-folder", GINT_TO_POINTER(1));
    g_signal_connect(tab->pscp_btn_dir, "clicked", G_CALLBACK(on_browse_clicked), tab->pscp_local);

    gtk_grid_attach(GTK_GRID(grid), tab->pscp_local_lbl, 0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), tab->pscp_local, 1, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), tab->pscp_btn_file, 2, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), tab->pscp_btn_dir, 3, 1, 1, 1);

    /* Row 2: Remote path */
    tab->pscp_remote_lbl = gtk_label_new("원격 경로:");
    gtk_label_set_xalign(GTK_LABEL(tab->pscp_remote_lbl), 0.0f);
    tab->pscp_remote = gtk_entry_new();
    gtk_entry_set_width_chars(GTK_ENTRY(tab->pscp_remote), 10);
    if (tab->init_remote && tab->init_remote[0])
        gtk_entry_set_text(GTK_ENTRY(tab->pscp_remote), tab->init_remote);
    else
        gtk_entry_set_text(GTK_ENTRY(tab->pscp_remote), "/tmp/");
    gtk_widget_set_hexpand(tab->pscp_remote, TRUE);
    gtk_style_context_add_class(gtk_widget_get_style_context(tab->pscp_remote), "bz-mono");

    gtk_grid_attach(GTK_GRID(grid), tab->pscp_remote_lbl, 0, 2, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), tab->pscp_remote, 1, 2, 3, 1);

    /* Row 3: .ppk keyfile */
    tab->pscp_lbl_key = gtk_label_new("키 (.ppk):");
    gtk_label_set_xalign(GTK_LABEL(tab->pscp_lbl_key), 0.0f);
    tab->pscp_key = gtk_entry_new();
    gtk_entry_set_width_chars(GTK_ENTRY(tab->pscp_key), 10);
    if (tab->init_keyfile && tab->init_keyfile[0])
        gtk_entry_set_text(GTK_ENTRY(tab->pscp_key), tab->init_keyfile);
    gtk_widget_set_hexpand(tab->pscp_key, TRUE);
    gtk_style_context_add_class(gtk_widget_get_style_context(tab->pscp_key), "bz-mono");
    tab->pscp_btn_key = gtk_button_new_with_label("선택...");
    g_signal_connect(tab->pscp_btn_key, "clicked", G_CALLBACK(on_browse_clicked), tab->pscp_key);

    gtk_grid_attach(GTK_GRID(grid), tab->pscp_lbl_key, 0, 3, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), tab->pscp_key, 1, 3, 2, 1);
    gtk_grid_attach(GTK_GRID(grid), tab->pscp_btn_key, 3, 3, 1, 1);

    /* Options row (compact checkboxes) */
    GtkWidget *chk_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    tab->pscp_chk_rec = gtk_check_button_new_with_label("재귀 (-r)");
    tab->pscp_chk_pres = gtk_check_button_new_with_label("속성 (-p)");
    tab->pscp_chk_comp = gtk_check_button_new_with_label("압축 (-C)");
    tab->pscp_chk_batch = gtk_check_button_new_with_label("비대화형 (-batch)");
    gtk_box_pack_start(GTK_BOX(chk_row), tab->pscp_chk_rec, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(chk_row), tab->pscp_chk_pres, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(chk_row), tab->pscp_chk_comp, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(chk_row), tab->pscp_chk_batch, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(panel), chk_row, FALSE, FALSE, 0);

    /* Extra options + Run/Stop row */
    GtkWidget *act_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    tab->pscp_extra = gtk_entry_new();
    gtk_entry_set_width_chars(GTK_ENTRY(tab->pscp_extra), 10);
    gtk_style_context_add_class(gtk_widget_get_style_context(tab->pscp_extra), "bz-mono");
    gtk_box_pack_start(GTK_BOX(act_row), tab->pscp_extra, TRUE, TRUE, 0);

    tab->pscp_btn_run = gtk_button_new_with_label("파일 전송 실행");
    gtk_style_context_add_class(gtk_widget_get_style_context(tab->pscp_btn_run), "bz-btn-primary");
    g_signal_connect(tab->pscp_btn_run, "clicked", G_CALLBACK(on_pscp_run), tab);
    tab->pscp_btn_stop = gtk_button_new_with_label("전송 중지");
    gtk_widget_set_sensitive(tab->pscp_btn_stop, FALSE);
    g_signal_connect(tab->pscp_btn_stop, "clicked", G_CALLBACK(on_pscp_stop), tab);
    gtk_box_pack_start(GTK_BOX(act_row), tab->pscp_btn_run, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(act_row), tab->pscp_btn_stop, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(panel), act_row, FALSE, FALSE, 0);

    /* Log console */
    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll),
                                   GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    tab->pscp_log_view = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(tab->pscp_log_view), FALSE);
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(tab->pscp_log_view), TRUE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(tab->pscp_log_view), GTK_WRAP_WORD_CHAR);
    gtk_style_context_add_class(gtk_widget_get_style_context(tab->pscp_log_view), "bz-log");
    tab->pscp_log_buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(tab->pscp_log_view));
    gtk_container_add(GTK_CONTAINER(scroll), tab->pscp_log_view);
    gtk_box_pack_start(GTK_BOX(root), scroll, TRUE, TRUE, 0);

    /* Interactive reply bar (disabled until transfer runs; highlighted on password/y/n) */
    tab->pscp_reply_bar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_style_context_add_class(gtk_widget_get_style_context(tab->pscp_reply_bar), "bz-reply-idle");

    tab->pscp_reply_lbl = gtk_label_new("응답 입력:");
    gtk_style_context_add_class(gtk_widget_get_style_context(tab->pscp_reply_lbl), "bz-reply-lbl");
    gtk_box_pack_start(GTK_BOX(tab->pscp_reply_bar), tab->pscp_reply_lbl, FALSE, FALSE, 0);

    tab->pscp_reply_entry = gtk_entry_new();
    gtk_entry_set_width_chars(GTK_ENTRY(tab->pscp_reply_entry), 10);
    gtk_entry_set_visibility(GTK_ENTRY(tab->pscp_reply_entry), FALSE);
    gtk_style_context_add_class(gtk_widget_get_style_context(tab->pscp_reply_entry), "bz-mono");
    g_signal_connect(tab->pscp_reply_entry, "activate", G_CALLBACK(on_pscp_send_reply), tab);
    gtk_box_pack_start(GTK_BOX(tab->pscp_reply_bar), tab->pscp_reply_entry, TRUE, TRUE, 0);

    tab->pscp_chk_hide_reply = gtk_check_button_new_with_label("숨김");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(tab->pscp_chk_hide_reply), TRUE);
    g_signal_connect(tab->pscp_chk_hide_reply, "toggled", G_CALLBACK(on_pscp_hide_toggled), tab);
    gtk_box_pack_start(GTK_BOX(tab->pscp_reply_bar), tab->pscp_chk_hide_reply, FALSE, FALSE, 0);

    tab->pscp_btn_reply = gtk_button_new_with_label("응답 전송");
    g_signal_connect(tab->pscp_btn_reply, "clicked", G_CALLBACK(on_pscp_send_reply), tab);
    gtk_box_pack_start(GTK_BOX(tab->pscp_reply_bar), tab->pscp_btn_reply, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root), tab->pscp_reply_bar, FALSE, FALSE, 0);

    update_pscp_language(tab);

    pscp_log_line(tab, TR(tab->app,
        "PSCP 준비 완료. 경로·옵션을 확인한 뒤 상단 [파일 전송 실행]을 누르세요.",
        "PSCP ready. Check paths and options, then click [Run Transfer] above."));
    pscp_log_line(tab, TR(tab->app,
        "비밀번호나 호스트 키 확인(y/n) 요청이 뜨면 하단 입력칸이 강조되며 자동으로 커서가 이동합니다.",
        "When prompted for a password or host key (y/n), the bottom reply bar highlights and focuses automatically."));
    if (!is_exec_file(tab->app->pscp_bin)) {
        pscp_log_line(tab, TR(tab->app,
            "[주의] pscp 실행 파일 경로가 미설정 상태입니다. 상단 [경로 설정]에서 지정하세요.",
            "[Warning] pscp path is unset. Set it in [Paths] above."));
    }
    gtk_widget_show_all(root);
}

/* ---------- Tab Creation / Actions ---------- */
static gboolean confirm_close_tab(TabSession *tab)
{
    const char *msg = NULL;
    const char *sub = NULL;
    if (tab->kind == TAB_PSCP && tab->pscp_running) {
        msg = TR(tab->app, "진행 중인 PSCP 전송을 중단하고 탭을 닫을까요?", "Stop the running PSCP transfer and close the tab?");
        sub = TR(tab->app, "실행 중인 파일 전송 프로세스가 종료됩니다.", "The running file transfer process will be terminated.");
    } else if (tab->kind == TAB_TERMINAL && tab->connected &&
               g_strcmp0(tab->resolved_env, "prod") == 0) {
        msg = TR(tab->app, "운영(prod) 탭을 닫을까요?", "Close the production (prod) tab?");
        sub = TR(tab->app, "진행 중인 원격 세션이 종료됩니다.", "The active remote session will be terminated.");
    }
    if (!msg) return TRUE;

    GtkWidget *dlg = gtk_message_dialog_new(
        GTK_WINDOW(tab->app->window),
        GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
        GTK_MESSAGE_WARNING,
        GTK_BUTTONS_YES_NO,
        "%s (%s)", msg, tab->title ? tab->title : "");
    gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(dlg), "%s", sub);
    int resp = gtk_dialog_run(GTK_DIALOG(dlg));
    gtk_widget_destroy(dlg);
    return resp == GTK_RESPONSE_YES;
}

static void close_tab(TabSession *tab, gboolean force)
{
    if (!force && !confirm_close_tab(tab))
        return;

    tab->closing = TRUE;
    AppState *app = tab->app;
    if (tab->kind == TAB_TERMINAL) cleanup_terminal_proc(tab);
    else cleanup_pscp_proc(tab);

    gint page = gtk_notebook_page_num(GTK_NOTEBOOK(app->notebook), tab->container);
    if (page >= 0) gtk_notebook_remove_page(GTK_NOTEBOOK(app->notebook), page);

    if (g_hash_table_remove(app->tabs, tab->container))
        tab_unref(tab);
}

static void close_other_tabs(TabSession *keep)
{
    GPtrArray *list = g_ptr_array_new();
    GHashTableIter iter;
    gpointer k, v;
    g_hash_table_iter_init(&iter, keep->app->tabs);
    while (g_hash_table_iter_next(&iter, &k, &v)) {
        if (v != keep) g_ptr_array_add(list, tab_ref((TabSession *)v));
    }
    for (guint i = 0; i < list->len; i++) {
        TabSession *t = g_ptr_array_index(list, i);
        if (!t->closing) close_tab(t, FALSE);
        tab_unref(t);
    }
    g_ptr_array_free(list, TRUE);
}

static TabSession *new_tab_session(AppState *app, TabKind kind, const char *title,
                                   const char *session_name, const char *protocol,
                                   const char *target, int port, const char *env_mode,
                                   const char *init_remote, const char *init_keyfile)
{
    TabSession *t = g_new0(TabSession, 1);
    t->refcount = 1;
    t->app = app;
    t->kind = kind;
    t->title = g_strdup(title ? title : "");
    t->session_name = g_strdup(session_name ? session_name : "");
    t->protocol = g_strdup(protocol ? protocol : (kind == TAB_PSCP ? "pscp" : "ssh"));
    t->target = g_strdup(target ? target : "");
    t->port = (port > 0 && port <= 65535) ? port : 22;
    t->env_mode = g_strdup(env_mode ? env_mode : "auto");
    t->resolved_env = g_strdup("default");
    t->init_remote = g_strdup(init_remote ? init_remote : "");
    t->init_keyfile = g_strdup(init_keyfile ? init_keyfile : "");
    t->stdout_fd = -1;
    t->pscp_master_fd = -1;
    return t;
}

static void reconnect_tab(TabSession *tab)
{
    if (tab->kind != TAB_TERMINAL) return;
    cleanup_terminal_proc(tab);
    tab->closing = FALSE;
    spawn_into_tab(tab);
    update_tab_appearance(tab);
}

static void duplicate_tab(TabSession *tab)
{
    const char *remote = (tab->kind == TAB_PSCP && tab->pscp_remote)
        ? gtk_entry_get_text(GTK_ENTRY(tab->pscp_remote)) : tab->init_remote;
    const char *key = (tab->kind == TAB_PSCP && tab->pscp_key)
        ? gtk_entry_get_text(GTK_ENTRY(tab->pscp_key)) : tab->init_keyfile;
    TabSession *dup = new_tab_session(
        tab->app, tab->kind, tab->title, tab->session_name,
        tab->protocol, tab->target, tab->port, tab->env_mode, remote, key);
    open_tab(tab->app, dup);
}

static void open_pscp_for_tab(TabSession *src)
{
    const char *tgt = (src->target && src->target[0]) ? src->target : src->session_name;
    TabSession *ps = new_tab_session(
        src->app, TAB_PSCP, tgt && tgt[0] ? tgt : "파일 전송",
        "", "pscp", tgt, src->port, src->env_mode, "/tmp/", "");
    open_tab(src->app, ps);
}

static void prompt_rename_tab(TabSession *tab)
{
    GtkWidget *dlg = gtk_dialog_new_with_buttons(
        TR(tab->app, "탭 이름 변경", "Rename Tab"), GTK_WINDOW(tab->app->window),
        GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
        TR(tab->app, "_취소", "_Cancel"), GTK_RESPONSE_CANCEL,
        TR(tab->app, "_확인", "_OK"), GTK_RESPONSE_OK,
        NULL);
    GtkWidget *entry = gtk_entry_new();
    gtk_entry_set_text(GTK_ENTRY(entry), tab->title ? tab->title : "");
    gtk_entry_set_activates_default(GTK_ENTRY(entry), TRUE);
    gtk_widget_set_margin_start(entry, 12);
    gtk_widget_set_margin_end(entry, 12);
    gtk_widget_set_margin_top(entry, 10);
    gtk_widget_set_margin_bottom(entry, 10);
    gtk_box_pack_start(GTK_BOX(gtk_dialog_get_content_area(GTK_DIALOG(dlg))),
                       entry, TRUE, TRUE, 0);
    gtk_dialog_set_default_response(GTK_DIALOG(dlg), GTK_RESPONSE_OK);
    gtk_widget_show_all(dlg);
    if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_OK) {
        char *nm = g_strstrip(g_strdup(gtk_entry_get_text(GTK_ENTRY(entry))));
        if (nm[0]) {
            g_free(tab->title);
            tab->title = nm;
            tab->custom_title = TRUE;
            update_tab_appearance(tab);
        } else {
            g_free(nm);
        }
    }
    gtk_widget_destroy(dlg);
}

static void on_tab_close_clicked(GtkButton *btn, gpointer user_data)
{
    (void)btn;
    close_tab((TabSession *)user_data, FALSE);
}

static void on_menu_dup(GtkMenuItem *mi, gpointer u) { (void)mi; duplicate_tab((TabSession *)u); }
static void on_menu_rec(GtkMenuItem *mi, gpointer u) { (void)mi; reconnect_tab((TabSession *)u); }
static void on_menu_ren(GtkMenuItem *mi, gpointer u) { (void)mi; prompt_rename_tab((TabSession *)u); }
static void on_menu_pscp(GtkMenuItem *mi, gpointer u) { (void)mi; open_pscp_for_tab((TabSession *)u); }
static void on_menu_close(GtkMenuItem *mi, gpointer u) { (void)mi; close_tab((TabSession *)u, FALSE); }
static void on_menu_others(GtkMenuItem *mi, gpointer u) { (void)mi; close_other_tabs((TabSession *)u); }

static void on_menu_set_env(GtkMenuItem *mi, gpointer user_data)
{
    TabSession *tab = (TabSession *)user_data;
    const char *mode = g_object_get_data(G_OBJECT(mi), "env-mode");
    if (mode) {
        g_free(tab->env_mode);
        tab->env_mode = g_strdup(mode);
        update_tab_appearance(tab);
    }
}

static gboolean on_tab_header_press(GtkWidget *w, GdkEventButton *ev, gpointer user_data)
{
    (void)w;
    TabSession *tab = (TabSession *)user_data;
    if (ev->button == 2) {
        close_tab(tab, FALSE);
        return TRUE;
    }
    if (ev->button == 3) {
        GtkWidget *menu = gtk_menu_new();
        GtkWidget *mi;

        mi = gtk_menu_item_new_with_label(TR(tab->app, "복제 (Ctrl+Shift+D)", "Duplicate (Ctrl+Shift+D)"));
        g_signal_connect(mi, "activate", G_CALLBACK(on_menu_dup), tab);
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), mi);

        if (tab->kind == TAB_TERMINAL) {
            mi = gtk_menu_item_new_with_label(TR(tab->app, "재접속 (Ctrl+Shift+R)", "Reconnect (Ctrl+Shift+R)"));
            g_signal_connect(mi, "activate", G_CALLBACK(on_menu_rec), tab);
            gtk_menu_shell_append(GTK_MENU_SHELL(menu), mi);

            mi = gtk_menu_item_new_with_label(TR(tab->app, "이 호스트로 PSCP 파일 전송 (Ctrl+Shift+P)", "PSCP Transfer (Ctrl+Shift+P)"));
            g_signal_connect(mi, "activate", G_CALLBACK(on_menu_pscp), tab);
            gtk_menu_shell_append(GTK_MENU_SHELL(menu), mi);
        }

        mi = gtk_menu_item_new_with_label(TR(tab->app, "탭 이름 변경...", "Rename Tab..."));
        g_signal_connect(mi, "activate", G_CALLBACK(on_menu_ren), tab);
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), mi);

        GtkWidget *env_mi = gtk_menu_item_new_with_label(TR(tab->app, "환경 색상 지정", "Tab Environment Color"));
        GtkWidget *env_sub = gtk_menu_new();
        const struct { const char *m; const char *lbl; } modes[] = {
            {"auto", TR(tab->app, "자동 (호스트명 8번째 문자)", "Auto (8th char of hostname)")},
            {"dev", TR(tab->app, "개발 (하늘색)", "Dev (sky blue)")},
            {"staging", TR(tab->app, "검증 (보라색)", "Staging (purple)")},
            {"prod", TR(tab->app, "운영 (빨간색)", "Prod (red)")},
            {"default", TR(tab->app, "기본 (슬레이트)", "Default (slate)")},
        };
        for (size_t i = 0; i < G_N_ELEMENTS(modes); i++) {
            GtkWidget *sm = gtk_menu_item_new_with_label(modes[i].lbl);
            g_object_set_data(G_OBJECT(sm), "env-mode", (gpointer)modes[i].m);
            g_signal_connect(sm, "activate", G_CALLBACK(on_menu_set_env), tab);
            gtk_menu_shell_append(GTK_MENU_SHELL(env_sub), sm);
        }
        gtk_menu_item_set_submenu(GTK_MENU_ITEM(env_mi), env_sub);
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), env_mi);

        gtk_menu_shell_append(GTK_MENU_SHELL(menu), gtk_separator_menu_item_new());
        mi = gtk_menu_item_new_with_label(TR(tab->app, "탭 닫기", "Close Tab"));
        g_signal_connect(mi, "activate", G_CALLBACK(on_menu_close), tab);
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), mi);
        mi = gtk_menu_item_new_with_label(TR(tab->app, "다른 탭 모두 닫기", "Close Other Tabs"));
        g_signal_connect(mi, "activate", G_CALLBACK(on_menu_others), tab);
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), mi);

        gtk_widget_show_all(menu);
        gtk_menu_popup_at_pointer(GTK_MENU(menu), (GdkEvent *)ev);
        return TRUE;
    }
    return FALSE;
}

static void open_tab(AppState *app, TabSession *tab)
{
    if ((int)g_hash_table_size(app->tabs) >= app->max_tabs) {
        char *m = g_strdup_printf(
            TR(app, "탭은 최대 %d개까지 열 수 있습니다. 사용하지 않는 탭을 닫아 주세요.",
               "You can open up to %d tabs. Please close some tabs first."), app->max_tabs);
        set_status(app, m);
        GtkWidget *d = gtk_message_dialog_new(GTK_WINDOW(app->window), GTK_DIALOG_MODAL,
                                              GTK_MESSAGE_WARNING, GTK_BUTTONS_OK, "%s", m);
        gtk_dialog_run(GTK_DIALOG(d));
        gtk_widget_destroy(d);
        g_free(m);
        tab_unref(tab);   /* never added to app->tabs */
        return;
    }
    app->toolbar_peek = FALSE;

    GtkWidget *container = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    tab->container = container;

    GtkWidget *evbox = gtk_event_box_new();
    gtk_event_box_set_visible_window(GTK_EVENT_BOX(evbox), FALSE);
    GtkWidget *hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
    gtk_style_context_add_class(gtk_widget_get_style_context(hbox), "bz-tab-inner");
    gtk_container_add(GTK_CONTAINER(evbox), hbox);

    GtkWidget *num = gtk_label_new("");
    gtk_label_set_width_chars(GTK_LABEL(num), 2);
    gtk_label_set_xalign(GTK_LABEL(num), 1.0f);
    gtk_widget_set_valign(num, GTK_ALIGN_CENTER);
    gtk_style_context_add_class(gtk_widget_get_style_context(num), "bz-tab-num");

    GtkWidget *dot = gtk_label_new("●");
    gtk_widget_set_valign(dot, GTK_ALIGN_CENTER);
    gtk_style_context_add_class(gtk_widget_get_style_context(dot), "bz-tab-dot");
    gtk_widget_set_no_show_all(dot, TRUE);   /* shown only when it carries information */

    GtkWidget *lbl = gtk_label_new(tab->title);
    gtk_label_set_xalign(GTK_LABEL(lbl), 0.0f);
    gtk_label_set_single_line_mode(GTK_LABEL(lbl), TRUE);
    gtk_label_set_ellipsize(GTK_LABEL(lbl), PANGO_ELLIPSIZE_END);   /* keep many tabs visible */
    gtk_label_set_width_chars(GTK_LABEL(lbl), 10);
    gtk_label_set_max_width_chars(GTK_LABEL(lbl), 16);
    gtk_widget_set_valign(lbl, GTK_ALIGN_CENTER);
    gtk_style_context_add_class(gtk_widget_get_style_context(lbl), "bz-tab-title");

    GtkWidget *btn_close = gtk_button_new_with_label("×");
    gtk_button_set_relief(GTK_BUTTON(btn_close), GTK_RELIEF_NONE);
    gtk_widget_set_can_focus(btn_close, FALSE);
    gtk_widget_set_valign(btn_close, GTK_ALIGN_CENTER);
    gtk_style_context_add_class(gtk_widget_get_style_context(btn_close), "bz-tab-close");
    g_signal_connect(btn_close, "clicked", G_CALLBACK(on_tab_close_clicked), tab);

    gtk_box_pack_start(GTK_BOX(hbox), num, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(hbox), dot, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(hbox), lbl, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(hbox), btn_close, FALSE, FALSE, 0);
    g_signal_connect(evbox, "button-press-event", G_CALLBACK(on_tab_header_press), tab);
    gtk_widget_show_all(evbox);

    tab->header_box = hbox;
    tab->header_evbox = evbox;
    tab->num_label = num;
    tab->dot_label = dot;
    tab->title_label = lbl;

    g_hash_table_insert(app->tabs, container, tab);
    gint page = gtk_notebook_append_page(GTK_NOTEBOOK(app->notebook), container, evbox);
    gtk_notebook_set_tab_reorderable(GTK_NOTEBOOK(app->notebook), container, TRUE);
    gtk_widget_show_all(container);
    gtk_notebook_set_current_page(GTK_NOTEBOOK(app->notebook), page);

    if (tab->kind == TAB_PSCP) build_pscp_tab_ui(tab);
    else spawn_into_tab(tab);

    update_tab_appearance(tab);
}

/* ---------- Sidebar & Bookmark Dialog ---------- */
static void populate_tree(AppState *app)
{
    char *query_raw = g_strstrip(g_strdup(gtk_entry_get_text(GTK_ENTRY(app->search_entry))));
    char *query = g_ascii_strdown(query_raw, -1);
    g_free(query_raw);

    gtk_tree_store_clear(app->tree_store);

    GHashTable *group_iters = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, g_free);
    for (guint i = 0; i < app->bookmarks->len; i++) {
        Bookmark *bm = g_ptr_array_index(app->bookmarks, i);
        char *ln = g_ascii_strdown(bm->name, -1);
        char *lt = g_ascii_strdown(bm->target, -1);
        gboolean match = (!query[0] || strstr(ln, query) || strstr(lt, query));
        g_free(ln); g_free(lt);
        if (!match) continue;

        GtkTreeIter *pit = g_hash_table_lookup(group_iters, bm->group);
        if (!pit) {
            pit = g_new(GtkTreeIter, 1);
            char *gtitle = g_strdup_printf("[%s]", bm->group);
            gtk_tree_store_append(app->tree_store, pit, NULL);
            gtk_tree_store_set(app->tree_store, pit,
                               COL_DISPLAY, gtitle, COL_KIND, "group",
                               COL_NAME, "", COL_PROTO, "", COL_TARGET, "",
                               COL_PORT, 0, COL_ENV, "auto", COL_BM_IDX, -1, -1);
            g_free(gtitle);
            g_hash_table_insert(group_iters, g_strdup(bm->group), pit);
        }
        GtkTreeIter cit;
        char *disp = g_strcmp0(bm->protocol, "pscp") == 0
            ? g_strdup_printf("[PSCP] %s", bm->name)
            : g_strdup(bm->name);
        gtk_tree_store_append(app->tree_store, &cit, pit);
        gtk_tree_store_set(app->tree_store, &cit,
                           COL_DISPLAY, disp, COL_KIND, "bookmark",
                           COL_NAME, bm->name, COL_PROTO, bm->protocol,
                           COL_TARGET, bm->target, COL_PORT, bm->port,
                           COL_ENV, bm->env_mode, COL_BM_IDX, (gint)i, -1);
        g_free(disp);
    }
    g_hash_table_destroy(group_iters);

    GtkTreeIter p_root;
    gboolean p_added = FALSE;
    for (guint i = 0; i < app->putty_sessions->len; i++) {
        PuttySessInfo *s = g_ptr_array_index(app->putty_sessions, i);
        char *ln = g_ascii_strdown(s->name, -1);
        char *lh = g_ascii_strdown(s->host, -1);
        gboolean match = (!query[0] || strstr(ln, query) || strstr(lh, query));
        g_free(ln); g_free(lh);
        if (!match) continue;

        if (!p_added) {
            gtk_tree_store_append(app->tree_store, &p_root, NULL);
            gtk_tree_store_set(app->tree_store, &p_root,
                               COL_DISPLAY, TR(app, "[PuTTY 저장 세션]", "[PuTTY Sessions]"), COL_KIND, "group",
                               COL_NAME, "", COL_PROTO, "", COL_TARGET, "",
                               COL_PORT, 0, COL_ENV, "auto", COL_BM_IDX, -1, -1);
            p_added = TRUE;
        }
        char *disp = s->host[0] ? g_strdup_printf("%s (%s)", s->name, s->host) : g_strdup(s->name);
        GtkTreeIter cit;
        gtk_tree_store_append(app->tree_store, &cit, &p_root);
        gtk_tree_store_set(app->tree_store, &cit,
                           COL_DISPLAY, disp, COL_KIND, "putty",
                           COL_NAME, s->name, COL_PROTO, s->proto,
                           COL_TARGET, s->host, COL_PORT, s->port,
                           COL_ENV, "auto", COL_BM_IDX, -1, -1);
        g_free(disp);
    }

    gtk_tree_view_expand_all(GTK_TREE_VIEW(app->tree_view));
    g_free(query);
}

static void on_search_changed(GtkSearchEntry *e, gpointer user_data)
{
    (void)e;
    populate_tree((AppState *)user_data);
}

static void on_tree_sel_changed(GtkTreeSelection *sel, gpointer user_data)
{
    AppState *app = (AppState *)user_data;
    GtkTreeModel *m = NULL;
    GtkTreeIter it;
    gboolean is_bm = FALSE;
    if (gtk_tree_selection_get_selected(sel, &m, &it)) {
        char *kind = NULL;
        gtk_tree_model_get(m, &it, COL_KIND, &kind, -1);
        is_bm = (g_strcmp0(kind, "bookmark") == 0);
        g_free(kind);
    }
    if (app->btn_edit_bm) gtk_widget_set_sensitive(app->btn_edit_bm, is_bm);
    gtk_widget_set_sensitive(app->btn_del_bm, is_bm);
}

static void on_tree_row_activated(GtkTreeView *tv, GtkTreePath *path,
                                  GtkTreeViewColumn *col, gpointer user_data)
{
    (void)col;
    AppState *app = (AppState *)user_data;
    GtkTreeModel *m = gtk_tree_view_get_model(tv);
    GtkTreeIter it;
    if (!gtk_tree_model_get_iter(m, &it, path)) return;

    char *kind = NULL, *name = NULL, *proto = NULL, *target = NULL, *env = NULL;
    int port = 22, bm_idx = -1;
    gtk_tree_model_get(m, &it,
                       COL_KIND, &kind, COL_NAME, &name, COL_PROTO, &proto,
                       COL_TARGET, &target, COL_PORT, &port,
                       COL_ENV, &env, COL_BM_IDX, &bm_idx, -1);

    if (g_strcmp0(kind, "group") == 0) {
        if (gtk_tree_view_row_expanded(tv, path))
            gtk_tree_view_collapse_row(tv, path);
        else
            gtk_tree_view_expand_row(tv, path, FALSE);
    } else if (g_strcmp0(kind, "putty") == 0) {
        TabSession *t = new_tab_session(app, TAB_TERMINAL, name, name, proto, target, port, "auto", "", "");
        open_tab(app, t);
    } else if (g_strcmp0(kind, "bookmark") == 0) {
        const char *rem = "", *key = "";
        if (bm_idx >= 0 && (guint)bm_idx < app->bookmarks->len) {
            Bookmark *bm = g_ptr_array_index(app->bookmarks, (guint)bm_idx);
            rem = bm->remote_path;
            key = bm->keyfile;
        }
        TabKind tk = (g_strcmp0(proto, "pscp") == 0) ? TAB_PSCP : TAB_TERMINAL;
        TabSession *t = new_tab_session(app, tk, name, "", proto, target, port, env, rem, key);
        open_tab(app, t);
    }

    g_free(kind); g_free(name); g_free(proto); g_free(target); g_free(env);
}

static void on_bm_proto_changed(GtkComboBoxText *cb, gpointer user_data)
{
    GtkSpinButton *sp = GTK_SPIN_BUTTON(user_data);
    char *p = gtk_combo_box_text_get_active_text(cb);
    if (g_strcmp0(p, "telnet") == 0) {
        gtk_spin_button_set_value(sp, 23);
        gtk_widget_set_sensitive(GTK_WIDGET(sp), TRUE);
    } else if (g_strcmp0(p, "serial") == 0) {
        gtk_widget_set_sensitive(GTK_WIDGET(sp), FALSE);
    } else {
        gtk_spin_button_set_value(sp, 22);
        gtk_widget_set_sensitive(GTK_WIDGET(sp), TRUE);
    }
    g_free(p);
}

static void set_bm_proto_active(GtkComboBoxText *cb, const char *proto)
{
    int idx = 0;
    if (g_strcmp0(proto, "telnet") == 0) idx = 1;
    else if (g_strcmp0(proto, "serial") == 0) idx = 2;
    else if (g_strcmp0(proto, "pscp") == 0) idx = 3;
    gtk_combo_box_set_active(GTK_COMBO_BOX(cb), idx);
}

static void open_bookmark_dialog(AppState *app, gint edit_idx)
{
    gboolean is_edit = (edit_idx >= 0 && (guint)edit_idx < app->bookmarks->len);
    Bookmark *orig = is_edit ? g_ptr_array_index(app->bookmarks, (guint)edit_idx) : NULL;

    GtkWidget *dlg = gtk_dialog_new_with_buttons(
        is_edit ? TR(app, "북마크 수정", "Edit Bookmark")
                : TR(app, "북마크 추가", "Add Bookmark"),
        GTK_WINDOW(app->window),
        GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
        TR(app, "_취소", "_Cancel"), GTK_RESPONSE_CANCEL,
        is_edit ? TR(app, "_저장", "_Save") : TR(app, "_추가", "_Add"), GTK_RESPONSE_OK,
        NULL);
    gtk_window_set_default_size(GTK_WINDOW(dlg), 460, -1);

    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_column_spacing(GTK_GRID(grid), 8);
    gtk_grid_set_row_spacing(GTK_GRID(grid), 8);
    gtk_widget_set_margin_start(grid, 12);
    gtk_widget_set_margin_end(grid, 12);
    gtk_widget_set_margin_top(grid, 12);
    gtk_widget_set_margin_bottom(grid, 12);
    gtk_box_pack_start(GTK_BOX(gtk_dialog_get_content_area(GTK_DIALOG(dlg))),
                       grid, TRUE, TRUE, 0);

    GtkWidget *e_grp = gtk_entry_new();
    gtk_entry_set_text(GTK_ENTRY(e_grp),
                       is_edit ? orig->group : TR(app, "기본 그룹", "Default Group"));

    GtkWidget *e_name = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(e_name),
                                   TR(app, "예: dev-web01", "e.g. dev-web01"));
    if (is_edit) gtk_entry_set_text(GTK_ENTRY(e_name), orig->name);

    GtkWidget *c_proto = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(c_proto), "ssh");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(c_proto), "telnet");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(c_proto), "serial");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(c_proto), "pscp");
    set_bm_proto_active(GTK_COMBO_BOX_TEXT(c_proto), is_edit ? orig->protocol : "ssh");

    GtkWidget *e_tgt = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(e_tgt),
                                   TR(app, "user@host 또는 /dev/ttyUSB0",
                                      "user@host or /dev/ttyUSB0"));
    if (is_edit) gtk_entry_set_text(GTK_ENTRY(e_tgt), orig->target);

    GtkWidget *s_port = gtk_spin_button_new_with_range(1, 65535, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(s_port), is_edit ? orig->port : 22);
    if (is_edit && g_strcmp0(orig->protocol, "serial") == 0)
        gtk_widget_set_sensitive(s_port, FALSE);
    g_signal_connect(c_proto, "changed", G_CALLBACK(on_bm_proto_changed), s_port);

    GtkWidget *c_env = gtk_combo_box_text_new();
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(c_env), "auto",
                              TR(app, "자동 (호스트명 8번째 문자)", "Auto (8th char of hostname)"));
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(c_env), "dev",
                              TR(app, "개발 (하늘색)", "Dev (Sky Blue)"));
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(c_env), "staging",
                              TR(app, "검증 (보라색)", "Staging (Purple)"));
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(c_env), "prod",
                              TR(app, "운영 (빨간색)", "Prod (Red)"));
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(c_env), "default",
                              TR(app, "기본 (슬레이트)", "Default (Slate)"));
    if (!is_edit || !gtk_combo_box_set_active_id(GTK_COMBO_BOX(c_env), orig->env_mode))
        gtk_combo_box_set_active_id(GTK_COMBO_BOX(c_env), "auto");

    GtkWidget *e_rem = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(e_rem),
                                   TR(app, "PSCP 기본 원격 경로 (예: /tmp/)",
                                      "Default PSCP remote path (e.g. /tmp/)"));
    if (is_edit && orig->remote_path) gtk_entry_set_text(GTK_ENTRY(e_rem), orig->remote_path);

    GtkWidget *e_key = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(e_key),
                                   TR(app, "PSCP용 .ppk 키 경로 (선택)",
                                      ".ppk key path for PSCP (optional)"));
    if (is_edit && orig->keyfile) gtk_entry_set_text(GTK_ENTRY(e_key), orig->keyfile);
    GtkWidget *b_key = gtk_button_new_with_label(TR(app, "선택...", "Browse..."));
    g_object_set_data(G_OBJECT(b_key), "dlg-title",
                      (gpointer)TR(app, "PPK 개인키 선택", "Select PPK Private Key"));
    g_signal_connect(b_key, "clicked", G_CALLBACK(on_browse_clicked), e_key);

    const char *labels[] = {
        TR(app, "그룹", "Group"),
        TR(app, "표시 이름", "Display Name"),
        TR(app, "프로토콜", "Protocol"),
        TR(app, "접속 대상", "Host / Target"),
        TR(app, "포트", "Port"),
        TR(app, "환경 색상", "Env Color"),
        TR(app, "원격 경로(PSCP)", "Remote Path (PSCP)"),
        TR(app, "키 파일(PSCP)", "Key File (PSCP)")
    };
    GtkWidget *widgets[] = { e_grp, e_name, c_proto, e_tgt, s_port, c_env, e_rem, e_key };
    for (int i = 0; i < 8; i++) {
        GtkWidget *l = gtk_label_new(labels[i]);
        gtk_label_set_xalign(GTK_LABEL(l), 0.0f);
        gtk_widget_set_hexpand(widgets[i], TRUE);
        gtk_grid_attach(GTK_GRID(grid), l, 0, i, 1, 1);
        if (i == 7) {
            gtk_grid_attach(GTK_GRID(grid), widgets[i], 1, i, 1, 1);
            gtk_grid_attach(GTK_GRID(grid), b_key, 2, i, 1, 1);
        } else {
            gtk_grid_attach(GTK_GRID(grid), widgets[i], 1, i, 2, 1);
        }
    }

    gtk_widget_show_all(dlg);
    if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_OK) {
        char *tgt = g_strstrip(g_strdup(gtk_entry_get_text(GTK_ENTRY(e_tgt))));
        if (tgt[0]) {
            char *grp = g_strstrip(g_strdup(gtk_entry_get_text(GTK_ENTRY(e_grp))));
            if (!grp[0]) {
                g_free(grp);
                grp = g_strdup(TR(app, "기본 그룹", "Default Group"));
            }
            char *nm = g_strstrip(g_strdup(gtk_entry_get_text(GTK_ENTRY(e_name))));
            if (!nm[0]) { g_free(nm); nm = g_strdup(tgt); }
            char *proto = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(c_proto));
            if (!proto) proto = g_strdup("ssh");
            const char *env_id = gtk_combo_box_get_active_id(GTK_COMBO_BOX(c_env));
            char *env = g_strdup(env_id ? env_id : "auto");
            char *rem = g_strstrip(g_strdup(gtk_entry_get_text(GTK_ENTRY(e_rem))));
            char *key = g_strstrip(g_strdup(gtk_entry_get_text(GTK_ENTRY(e_key))));
            int port = (int)gtk_spin_button_get_value(GTK_SPIN_BUTTON(s_port));

            Bookmark *bm = is_edit ? orig : g_new0(Bookmark, 1);
            if (is_edit) {
                g_free(bm->group); g_free(bm->name); g_free(bm->protocol);
                g_free(bm->target); g_free(bm->env_mode);
                g_free(bm->remote_path); g_free(bm->keyfile);
            }
            bm->group = grp;
            bm->name = nm;
            bm->protocol = proto;
            bm->target = tgt;
            bm->port = port;
            bm->env_mode = env;
            bm->remote_path = rem;
            bm->keyfile = key;
            if (!is_edit) g_ptr_array_add(app->bookmarks, bm);

            save_bookmarks(app);
            populate_tree(app);
            char *msg = g_strdup_printf("%s: %s",
                                        is_edit ? TR(app, "북마크 수정됨", "Bookmark updated")
                                                : TR(app, "북마크 추가됨", "Bookmark added"),
                                        bm->name);
            set_status(app, msg);
            g_free(msg);
        } else {
            set_status(app, TR(app, "접속 대상이 비어 있어 저장하지 않았습니다.",
                               "Target is empty; bookmark not saved."));
            g_free(tgt);
        }
    }
    gtk_widget_destroy(dlg);
}

static void duplicate_bookmark_by_index(AppState *app, gint idx)
{
    if (idx < 0 || (guint)idx >= app->bookmarks->len) return;
    Bookmark *src = g_ptr_array_index(app->bookmarks, (guint)idx);
    Bookmark *cp = g_new0(Bookmark, 1);
    cp->group = g_strdup(src->group);
    cp->name = g_strdup_printf("%s %s", src->name, TR(app, "(복사)", "(Copy)"));
    cp->protocol = g_strdup(src->protocol);
    cp->target = g_strdup(src->target);
    cp->port = src->port;
    cp->env_mode = g_strdup(src->env_mode);
    cp->remote_path = g_strdup(src->remote_path ? src->remote_path : "");
    cp->keyfile = g_strdup(src->keyfile ? src->keyfile : "");
    g_ptr_array_add(app->bookmarks, cp);
    save_bookmarks(app);
    populate_tree(app);
    char *msg = g_strdup_printf("%s: %s",
                                TR(app, "북마크 복제됨", "Bookmark duplicated"), cp->name);
    set_status(app, msg);
    g_free(msg);
}

static void delete_bookmark_by_index(AppState *app, gint idx)
{
    if (idx < 0 || (guint)idx >= app->bookmarks->len) return;
    Bookmark *bm = g_ptr_array_index(app->bookmarks, (guint)idx);
    char *prompt = g_strdup_printf(
        is_en(app) ? "Delete bookmark '%s'?" : "북마크 '%s' 을(를) 삭제할까요?",
        bm->name);
    GtkWidget *dlg = gtk_message_dialog_new(
        GTK_WINDOW(app->window),
        GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
        GTK_MESSAGE_QUESTION,
        GTK_BUTTONS_YES_NO,
        "%s", prompt);
    g_free(prompt);
    int resp = gtk_dialog_run(GTK_DIALOG(dlg));
    gtk_widget_destroy(dlg);
    if (resp != GTK_RESPONSE_YES) return;

    char *removed = g_strdup(bm->name);
    g_ptr_array_remove_index(app->bookmarks, (guint)idx);
    save_bookmarks(app);
    populate_tree(app);
    char *msg = g_strdup_printf("%s: %s",
                                TR(app, "북마크 삭제됨", "Bookmark deleted"), removed);
    set_status(app, msg);
    g_free(removed);
}

static void open_bookmark_by_index(AppState *app, gint idx, gboolean force_pscp)
{
    if (idx < 0 || (guint)idx >= app->bookmarks->len) return;
    Bookmark *bm = g_ptr_array_index(app->bookmarks, (guint)idx);
    gboolean is_pscp = force_pscp || (g_strcmp0(bm->protocol, "pscp") == 0);
    TabKind tk = is_pscp ? TAB_PSCP : TAB_TERMINAL;
    const char *proto = is_pscp ? "pscp" : bm->protocol;
    const char *rem = (bm->remote_path && bm->remote_path[0])
        ? bm->remote_path : (is_pscp ? "/tmp/" : "");
    TabSession *t = new_tab_session(
        app, tk, bm->name, "", proto, bm->target, bm->port,
        bm->env_mode, rem, bm->keyfile);
    open_tab(app, t);
}

static gint get_selected_bookmark_index(AppState *app)
{
    GtkTreeModel *m = NULL;
    GtkTreeIter it;
    if (!gtk_tree_selection_get_selected(
            gtk_tree_view_get_selection(GTK_TREE_VIEW(app->tree_view)), &m, &it))
        return -1;
    char *kind = NULL;
    gint idx = -1;
    gtk_tree_model_get(m, &it, COL_KIND, &kind, COL_BM_IDX, &idx, -1);
    gboolean is_bm = (g_strcmp0(kind, "bookmark") == 0);
    g_free(kind);
    return is_bm ? idx : -1;
}

static void on_add_bookmark(GtkButton *btn, gpointer user_data)
{
    (void)btn;
    open_bookmark_dialog((AppState *)user_data, -1);
}

static void on_edit_bookmark(GtkButton *btn, gpointer user_data)
{
    (void)btn;
    AppState *app = (AppState *)user_data;
    gint idx = get_selected_bookmark_index(app);
    if (idx >= 0) open_bookmark_dialog(app, idx);
}

static void on_del_bookmark(GtkButton *btn, gpointer user_data)
{
    (void)btn;
    AppState *app = (AppState *)user_data;
    gint idx = get_selected_bookmark_index(app);
    if (idx >= 0) delete_bookmark_by_index(app, idx);
}

static void on_bm_ctx_open(GtkMenuItem *mi, gpointer u)
{
    open_bookmark_by_index((AppState *)u, GPOINTER_TO_INT(g_object_get_data(G_OBJECT(mi), "bm-idx")), FALSE);
}
static void on_bm_ctx_pscp(GtkMenuItem *mi, gpointer u)
{
    open_bookmark_by_index((AppState *)u, GPOINTER_TO_INT(g_object_get_data(G_OBJECT(mi), "bm-idx")), TRUE);
}
static void on_bm_ctx_edit(GtkMenuItem *mi, gpointer u)
{
    open_bookmark_dialog((AppState *)u, GPOINTER_TO_INT(g_object_get_data(G_OBJECT(mi), "bm-idx")));
}
static void on_bm_ctx_dup(GtkMenuItem *mi, gpointer u)
{
    duplicate_bookmark_by_index((AppState *)u, GPOINTER_TO_INT(g_object_get_data(G_OBJECT(mi), "bm-idx")));
}
static void on_bm_ctx_del(GtkMenuItem *mi, gpointer u)
{
    delete_bookmark_by_index((AppState *)u, GPOINTER_TO_INT(g_object_get_data(G_OBJECT(mi), "bm-idx")));
}
static void on_bm_ctx_add(GtkMenuItem *mi, gpointer u)
{
    (void)mi;
    open_bookmark_dialog((AppState *)u, -1);
}
static void on_bm_ctx_refresh(GtkMenuItem *mi, gpointer u)
{
    (void)mi;
    refresh_sessions((AppState *)u);
}
static void on_bm_ctx_open_putty(GtkMenuItem *mi, gpointer u)
{
    AppState *app = (AppState *)u;
    const char *name = g_object_get_data(G_OBJECT(mi), "sess-name");
    const char *proto = g_object_get_data(G_OBJECT(mi), "sess-proto");
    const char *target = g_object_get_data(G_OBJECT(mi), "sess-target");
    int port = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(mi), "sess-port"));
    if (!name || !name[0]) return;
    TabSession *t = new_tab_session(app, TAB_TERMINAL, name, name, proto, target, port, "auto", "", "");
    open_tab(app, t);
}
static void on_bm_ctx_pscp_putty(GtkMenuItem *mi, gpointer u)
{
    AppState *app = (AppState *)u;
    const char *name = g_object_get_data(G_OBJECT(mi), "sess-name");
    const char *target = g_object_get_data(G_OBJECT(mi), "sess-target");
    int port = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(mi), "sess-port"));
    const char *tgt = (target && target[0]) ? target : name;
    if (!tgt || !tgt[0]) return;
    TabSession *t = new_tab_session(app, TAB_PSCP, tgt, "", "pscp", tgt,
                                    port > 0 ? port : 22, "auto", "/tmp/", "");
    open_tab(app, t);
}

static gboolean on_tree_button_press(GtkWidget *w, GdkEventButton *ev, gpointer user_data)
{
    AppState *app = (AppState *)user_data;
    if (ev->type != GDK_BUTTON_PRESS || ev->button != 3)
        return FALSE;

    GtkTreeView *tv = GTK_TREE_VIEW(w);
    GtkTreePath *path = NULL;
    gboolean has_row = gtk_tree_view_get_path_at_pos(
        tv, (gint)ev->x, (gint)ev->y, &path, NULL, NULL, NULL);

    GtkTreeSelection *sel = gtk_tree_view_get_selection(tv);
    char *kind = NULL, *name = NULL, *proto = NULL, *target = NULL;
    int port = 22, bm_idx = -1;
    if (has_row && path) {
        gtk_tree_selection_select_path(sel, path);
        GtkTreeModel *m = gtk_tree_view_get_model(tv);
        GtkTreeIter it;
        if (gtk_tree_model_get_iter(m, &it, path)) {
            gtk_tree_model_get(m, &it,
                               COL_KIND, &kind, COL_NAME, &name, COL_PROTO, &proto,
                               COL_TARGET, &target, COL_PORT, &port, COL_BM_IDX, &bm_idx, -1);
        }
        gtk_tree_path_free(path);
    }

    if (app->tree_ctx_menu) gtk_widget_destroy(app->tree_ctx_menu);
    GtkWidget *menu = gtk_menu_new();
    app->tree_ctx_menu = menu;
    g_signal_connect(menu, "destroy", G_CALLBACK(gtk_widget_destroyed), &app->tree_ctx_menu);

    GtkWidget *mi;
    if (g_strcmp0(kind, "bookmark") == 0 && bm_idx >= 0) {
        mi = gtk_menu_item_new_with_label(
            g_strcmp0(proto, "pscp") == 0 ? TR(app, "PSCP 전송 탭 열기", "Open PSCP Tab") : TR(app, "접속", "Connect"));
        g_object_set_data(G_OBJECT(mi), "bm-idx", GINT_TO_POINTER(bm_idx));
        g_signal_connect(mi, "activate", G_CALLBACK(on_bm_ctx_open), app);
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), mi);

        if (g_strcmp0(proto, "ssh") == 0) {
            mi = gtk_menu_item_new_with_label(TR(app, "이 호스트로 PSCP 파일 전송", "Open PSCP Transfer"));
            g_object_set_data(G_OBJECT(mi), "bm-idx", GINT_TO_POINTER(bm_idx));
            g_signal_connect(mi, "activate", G_CALLBACK(on_bm_ctx_pscp), app);
            gtk_menu_shell_append(GTK_MENU_SHELL(menu), mi);
        }

        gtk_menu_shell_append(GTK_MENU_SHELL(menu), gtk_separator_menu_item_new());

        mi = gtk_menu_item_new_with_label(TR(app, "북마크 수정...", "Edit Bookmark..."));
        g_object_set_data(G_OBJECT(mi), "bm-idx", GINT_TO_POINTER(bm_idx));
        g_signal_connect(mi, "activate", G_CALLBACK(on_bm_ctx_edit), app);
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), mi);

        mi = gtk_menu_item_new_with_label(TR(app, "북마크 복제", "Duplicate Bookmark"));
        g_object_set_data(G_OBJECT(mi), "bm-idx", GINT_TO_POINTER(bm_idx));
        g_signal_connect(mi, "activate", G_CALLBACK(on_bm_ctx_dup), app);
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), mi);

        mi = gtk_menu_item_new_with_label(TR(app, "북마크 삭제", "Delete Bookmark"));
        g_object_set_data(G_OBJECT(mi), "bm-idx", GINT_TO_POINTER(bm_idx));
        g_signal_connect(mi, "activate", G_CALLBACK(on_bm_ctx_del), app);
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), mi);
    } else if (g_strcmp0(kind, "putty") == 0 && name && name[0]) {
        mi = gtk_menu_item_new_with_label(TR(app, "세션 열기", "Open Session"));
        g_object_set_data_full(G_OBJECT(mi), "sess-name", g_strdup(name), g_free);
        g_object_set_data_full(G_OBJECT(mi), "sess-proto", g_strdup(proto ? proto : "ssh"), g_free);
        g_object_set_data_full(G_OBJECT(mi), "sess-target", g_strdup(target ? target : ""), g_free);
        g_object_set_data(G_OBJECT(mi), "sess-port", GINT_TO_POINTER(port));
        g_signal_connect(mi, "activate", G_CALLBACK(on_bm_ctx_open_putty), app);
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), mi);

        mi = gtk_menu_item_new_with_label(TR(app, "이 호스트로 PSCP 파일 전송", "Open PSCP Transfer"));
        g_object_set_data_full(G_OBJECT(mi), "sess-name", g_strdup(name), g_free);
        g_object_set_data_full(G_OBJECT(mi), "sess-target", g_strdup(target ? target : ""), g_free);
        g_object_set_data(G_OBJECT(mi), "sess-port", GINT_TO_POINTER(port));
        g_signal_connect(mi, "activate", G_CALLBACK(on_bm_ctx_pscp_putty), app);
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), mi);

        gtk_menu_shell_append(GTK_MENU_SHELL(menu), gtk_separator_menu_item_new());

        mi = gtk_menu_item_new_with_label(TR(app, "+ 새 북마크 추가...", "+ Add Bookmark..."));
        g_signal_connect(mi, "activate", G_CALLBACK(on_bm_ctx_add), app);
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), mi);

        mi = gtk_menu_item_new_with_label(TR(app, "새로고침", "Refresh"));
        g_signal_connect(mi, "activate", G_CALLBACK(on_bm_ctx_refresh), app);
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), mi);
    } else {
        mi = gtk_menu_item_new_with_label(TR(app, "+ 새 북마크 추가...", "+ Add Bookmark..."));
        g_signal_connect(mi, "activate", G_CALLBACK(on_bm_ctx_add), app);
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), mi);

        mi = gtk_menu_item_new_with_label(TR(app, "새로고침", "Refresh"));
        g_signal_connect(mi, "activate", G_CALLBACK(on_bm_ctx_refresh), app);
        gtk_menu_shell_append(GTK_MENU_SHELL(menu), mi);
    }

    g_free(kind); g_free(name); g_free(proto); g_free(target);
    gtk_widget_show_all(menu);
    gtk_menu_popup_at_pointer(GTK_MENU(menu), (GdkEvent *)ev);
    return TRUE;
}

/* ---------- Toolbar & Quick Connect ---------- */
static void open_quick_connect(AppState *app);

static gboolean qc_open_pscp_idle(gpointer user_data)
{
    AppState *app = (AppState *)user_data;
    open_quick_connect(app);   /* reads "pscp" from the selector */
    gtk_combo_box_set_active(GTK_COMBO_BOX(app->qc_proto), 0);
    return G_SOURCE_REMOVE;
}

static void on_qc_proto_changed(GtkComboBoxText *cb, gpointer user_data)
{
    AppState *app = (AppState *)user_data;
    char *p = gtk_combo_box_text_get_active_text(cb);
    if (g_strcmp0(p, "telnet") == 0) {
        gtk_entry_set_text(GTK_ENTRY(app->qc_port), "23");
        gtk_widget_set_sensitive(app->qc_port, TRUE);
        gtk_button_set_label(GTK_BUTTON(app->qc_btn_connect), TR(app, "접속", "Connect"));
    } else if (g_strcmp0(p, "serial") == 0) {
        gtk_widget_set_sensitive(app->qc_port, FALSE);
        gtk_button_set_label(GTK_BUTTON(app->qc_btn_connect), TR(app, "접속", "Connect"));
    } else if (g_strcmp0(p, "pscp") == 0) {
        /* Picking pscp opens the transfer tab right away (no extra "Transfer" click),
         * then the selector returns to ssh so the bar stays a plain connect bar. */
        gtk_entry_set_text(GTK_ENTRY(app->qc_port), "22");
        gtk_widget_set_sensitive(app->qc_port, TRUE);
        g_idle_add(qc_open_pscp_idle, app);
    } else {
        gtk_entry_set_text(GTK_ENTRY(app->qc_port), "22");
        gtk_widget_set_sensitive(app->qc_port, TRUE);
        gtk_button_set_label(GTK_BUTTON(app->qc_btn_connect), TR(app, "접속", "Connect"));
    }
    g_free(p);
}

static void open_quick_connect(AppState *app)
{
    char *proto = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(app->qc_proto));
    char *target = g_strstrip(g_strdup(gtk_entry_get_text(GTK_ENTRY(app->qc_target))));
    int port = 22;

    if (g_strcmp0(proto, "pscp") == 0) {
        port = atoi(gtk_entry_get_text(GTK_ENTRY(app->qc_port)));
        if (port <= 0 || port > 65535) port = 22;
        TabSession *t = new_tab_session(
            app, TAB_PSCP, target[0] ? target : "파일 전송",
            "", "pscp", target, port, "auto", "/tmp/", "");
        open_tab(app, t);
        g_free(proto); g_free(target);
        return;
    }

    if (!target[0]) {
        gtk_widget_grab_focus(app->qc_target);
        g_free(proto); g_free(target);
        return;
    }
    if (g_strcmp0(proto, "serial") != 0) {
        port = atoi(gtk_entry_get_text(GTK_ENTRY(app->qc_port)));
        if (port <= 0 || port > 65535) {
            set_status(app, TR(app, "포트 번호가 올바르지 않습니다 (1~65535).", "Invalid port number (1-65535)."));
            g_free(proto); g_free(target);
            return;
        }
    }
    TabSession *t = new_tab_session(app, TAB_TERMINAL, target, "", proto, target, port, "auto", "", "");
    open_tab(app, t);
    g_free(proto);
    g_free(target);
}

static void on_qc_activate(GtkWidget *w, gpointer u) { (void)w; open_quick_connect((AppState *)u); }
static void on_refresh_clicked(GtkButton *b, gpointer u) { (void)b; refresh_sessions((AppState *)u); }
static void on_paths_clicked(GtkButton *b, gpointer u) { (void)b; open_paths_dialog((AppState *)u); }

static void on_toggle_lang(GtkButton *b, gpointer u)
{
    (void)b;
    AppState *app = (AppState *)u;
    gboolean to_en = !is_en(app);
    g_free(app->ui_lang);
    app->ui_lang = g_strdup(to_en ? "en" : "ko");
    g_free(app->cfg_lang);
    app->cfg_lang = g_strdup(app->ui_lang);
    save_settings(app, app->cfg_putty ? app->cfg_putty : app->putty_bin,
                  app->cfg_pscp ? app->cfg_pscp : app->pscp_bin);
    apply_ui_language(app);
    refresh_sessions(app);
}

static gboolean overlay_focus_term_idle(gpointer user_data)
{
    AppState *app = (AppState *)user_data;
    app->sb_overlay_focus_id = 0;
    if (!app->window || !app->notebook ||
        !gtk_window_is_active(GTK_WINDOW(app->window)))
        return G_SOURCE_REMOVE;

    int pnum = gtk_notebook_get_current_page(GTK_NOTEBOOK(app->notebook));
    if (pnum < 0) return G_SOURCE_REMOVE;
    GtkWidget *page = gtk_notebook_get_nth_page(GTK_NOTEBOOK(app->notebook), pnum);
    if (!page) return G_SOURCE_REMOVE;

    GtkWidget *sock = GTK_WIDGET(g_object_get_data(G_OBJECT(page), "bz-term-sock"));
    if (sock && GTK_IS_SOCKET(sock) &&
        gtk_widget_get_mapped(sock) && gtk_widget_get_can_focus(sock)) {
        gtk_window_set_focus(GTK_WINDOW(app->window), NULL);
        gtk_widget_grab_focus(sock);
        GdkWindow *plug_win = gtk_socket_get_plug_window(GTK_SOCKET(sock));
        if (plug_win)
            gdk_window_focus(plug_win, GDK_CURRENT_TIME);
    } else {
        gtk_widget_child_focus(page, GTK_DIR_TAB_FORWARD);
    }
    return G_SOURCE_REMOVE;
}

static void sync_sidebar_overlay_geom(AppState *app, gboolean force)
{
    if (!app || !app->window || !app->sb_overlay_win || !app->sidebar)
        return;
    GdkWindow *mw = gtk_widget_get_window(app->window);
    if (!mw) return;

    GtkWidget *anchor = NULL;
    GtkAllocation aa = {0};
    if (app->paned && gtk_widget_get_mapped(app->paned)) {
        gtk_widget_get_allocation(app->paned, &aa);
        if (aa.height > 80) anchor = app->paned;
    }
    if (!anchor && app->notebook && gtk_widget_get_mapped(app->notebook)) {
        gtk_widget_get_allocation(app->notebook, &aa);
        anchor = app->notebook;
    }
    if (!anchor) return;

    int wx = 0, wy = 0, tx = 0, ty = 0;
    (void)gdk_window_get_origin(mw, &wx, &wy);
    if (!gtk_widget_translate_coordinates(anchor, app->window, 0, 0, &tx, &ty)) {
        tx = aa.x;
        ty = aa.y;
    }

    int win_w = 0;
    gtk_window_get_size(GTK_WINDOW(app->window), &win_w, NULL);

    int ov_w = (app->sb_overlay_width >= 180) ? app->sb_overlay_width : 277;
    if (win_w > 220 && ov_w > win_w - 40)
        ov_w = win_w - 40;

    int sb_min_w = 0, sb_min_h = 0;
    gtk_widget_get_preferred_width(app->sidebar, &sb_min_w, NULL);
    if (ov_w < sb_min_w + 2)
        ov_w = sb_min_w + 2;

    int inner_w = (ov_w > 2) ? (ov_w - 2) : ov_w;
    gtk_widget_get_preferred_height_for_width(app->sidebar, inner_w, &sb_min_h, NULL);
    int ov_h = (aa.height > 80) ? aa.height : 460;
    if (ov_h < sb_min_h + 2)
        ov_h = sb_min_h + 2;

    int target_x = wx + tx;
    int target_y = wy + ty;

    GdkWindow *ow = gtk_widget_get_window(app->sb_overlay_win);
    if (!force &&
        app->sb_last_x == target_x && app->sb_last_y == target_y &&
        app->sb_last_w == ov_w && app->sb_last_h == ov_h) {
        if (ow && gtk_widget_get_mapped(app->sb_overlay_win)) {
            int ox = 0, oy = 0, cw = 0, ch = 0;
            (void)gdk_window_get_origin(ow, &ox, &oy);
            gtk_window_get_size(GTK_WINDOW(app->sb_overlay_win), &cw, &ch);
            if (ox == target_x && oy == target_y && cw == ov_w && ch == ov_h)
                return;
        } else {
            return;
        }
    }

    GdkGeometry geom;
    memset(&geom, 0, sizeof(geom));
    geom.min_width  = ov_w;
    geom.max_width  = ov_w;
    geom.min_height = ov_h;
    geom.max_height = ov_h;
    gtk_window_set_geometry_hints(GTK_WINDOW(app->sb_overlay_win), NULL, &geom,
                                  GDK_HINT_MIN_SIZE | GDK_HINT_MAX_SIZE);
    gtk_window_set_default_size(GTK_WINDOW(app->sb_overlay_win), ov_w, ov_h);
    gtk_window_resize(GTK_WINDOW(app->sb_overlay_win), ov_w, ov_h);
    gtk_window_move(GTK_WINDOW(app->sb_overlay_win), target_x, target_y);

    app->sb_last_x = target_x;
    app->sb_last_y = target_y;
    app->sb_last_w = ov_w;
    app->sb_last_h = ov_h;

    const char *dbg = g_getenv("BZPUTTY_OVERLAY_DEBUG");
    if (dbg && g_strcmp0(dbg, "1") == 0) {
        int ox = 0, oy = 0, cw = 0, ch = 0;
        if (ow) (void)gdk_window_get_origin(ow, &ox, &oy);
        gtk_window_get_size(GTK_WINDOW(app->sb_overlay_win), &cw, &ch);
        g_printerr("[ov] main=(%d,%d) anchor=(%d,%d,%d,%d) target=(%d,%d,%d,%d) actual=(%d,%d,%d,%d) min=(%d,%d)\n",
                   wx, wy, tx, ty, aa.width, aa.height,
                   target_x, target_y, ov_w, ov_h,
                   ox, oy, cw, ch, sb_min_w, sb_min_h);
    }
}

static gboolean sync_sidebar_overlay_idle(gpointer user_data)
{
    AppState *app = (AppState *)user_data;
    app->sb_overlay_sync_id = 0;
    if (app->sb_overlay_win && gtk_widget_get_visible(app->sb_overlay_win))
        sync_sidebar_overlay_geom(app, FALSE);
    return G_SOURCE_REMOVE;
}

static void queue_sidebar_overlay_sync(AppState *app)
{
    if (app && app->sb_overlay_win && gtk_widget_get_visible(app->sb_overlay_win) &&
        app->sb_overlay_sync_id == 0) {
        app->sb_overlay_sync_id = g_idle_add_full(
            G_PRIORITY_DEFAULT_IDLE, sync_sidebar_overlay_idle, app, NULL);
    }
}

static void hide_sidebar_overlay(AppState *app, gboolean restore_focus)
{
    if (!app || !app->sb_overlay_win) return;
    if (app->sb_overlay_sync_id) {
        g_source_remove(app->sb_overlay_sync_id);
        app->sb_overlay_sync_id = 0;
    }
    if (!gtk_widget_get_visible(app->sb_overlay_win)) return;
    gtk_widget_hide(app->sb_overlay_win);
    if (restore_focus && app->window && gtk_widget_get_visible(app->window)) {
        gtk_window_present(GTK_WINDOW(app->window));
        if (app->sb_overlay_focus_id == 0) {
            app->sb_overlay_focus_id = g_idle_add_full(
                G_PRIORITY_DEFAULT_IDLE, overlay_focus_term_idle, app, NULL);
        }
    }
}

static void show_sidebar_overlay(AppState *app)
{
    if (!app || !app->sb_overlay_win || !app->window) return;
    hide_help_overlay(app, FALSE);
    gtk_widget_show(app->sidebar);
    app->sb_last_x = -999999;
    sync_sidebar_overlay_geom(app, TRUE);
    gtk_widget_show(app->sb_overlay_win);
    queue_sidebar_overlay_sync(app);
    gtk_window_present(GTK_WINDOW(app->sb_overlay_win));
    if (app->search_entry && gtk_widget_get_visible(app->search_entry))
        gtk_widget_grab_focus(app->search_entry);
}

static gboolean on_sb_overlay_map_event(GtkWidget *w, GdkEventAny *ev, gpointer user_data)
{
    (void)w; (void)ev;
    AppState *app = (AppState *)user_data;
    if (app && app->sb_overlay_win) {
        app->sb_last_x = -999999;
        queue_sidebar_overlay_sync(app);
    }
    return FALSE;
}

static gboolean on_sb_overlay_key_press(GtkWidget *w, GdkEventKey *ev, gpointer user_data)
{
    (void)w;
    AppState *app = (AppState *)user_data;
    if (!app || !ev) return FALSE;
    if (ev->keyval == GDK_KEY_Escape || ev->keyval == GDK_KEY_F9) {
        hide_sidebar_overlay(app, TRUE);
        return TRUE;
    }
    if (ev->keyval == GDK_KEY_F1) {      /* switch straight to the help panel */
        hide_sidebar_overlay(app, FALSE);
        on_toggle_help(NULL, app);
        return TRUE;
    }
    return FALSE;
}

static gboolean on_sb_overlay_delete(GtkWidget *w, GdkEvent *ev, gpointer user_data)
{
    (void)w; (void)ev;
    hide_sidebar_overlay((AppState *)user_data, TRUE);
    return TRUE;
}

static gboolean on_main_win_configure_overlay(GtkWidget *w, GdkEventConfigure *ev, gpointer user_data)
{
    (void)w; (void)ev;
    queue_sidebar_overlay_sync((AppState *)user_data);
    return FALSE;
}

static void on_anchor_size_allocate_overlay(GtkWidget *w, GdkRectangle *alloc, gpointer user_data)
{
    (void)w; (void)alloc;
    queue_sidebar_overlay_sync((AppState *)user_data);
}

static gboolean on_main_win_state_overlay(GtkWidget *w, GdkEventWindowState *ev, gpointer user_data)
{
    (void)w;
    AppState *app = (AppState *)user_data;
    if (!app || !app->sb_overlay_win) return FALSE;
    if ((ev->changed_mask & GDK_WINDOW_STATE_ICONIFIED) &&
        (ev->new_window_state & GDK_WINDOW_STATE_ICONIFIED)) {
        hide_sidebar_overlay(app, FALSE);
    }
    return FALSE;
}

static void on_nb_page_added_overlay(GtkNotebook *nb, GtkWidget *child, guint page_num, gpointer user_data)
{
    (void)nb; (void)child; (void)page_num;
    AppState *app = (AppState *)user_data;
    if (app && app->sb_overlay_win && gtk_widget_get_visible(app->sb_overlay_win)) {
        hide_sidebar_overlay(app, TRUE);
    }
}

static void setup_sidebar_overlay(AppState *app)
{
    if (!app || !app->window || !app->sidebar || !app->paned || !app->notebook)
        return;
    if (app->sb_overlay_win) return;

    int old_sb = gtk_paned_get_position(GTK_PANED(app->paned));
    int env_w = 0;
    const char *ew = g_getenv("BZPUTTY_OVERLAY_W");
    if (ew && ew[0]) env_w = atoi(ew);
    app->sb_overlay_width = (env_w >= 180 && env_w <= 600) ? env_w : 277;

    app->sb_last_x = -999999;
    app->sb_last_y = -999999;
    app->sb_last_w = 0;
    app->sb_last_h = 0;

    GtkWidget *parent = gtk_widget_get_parent(app->sidebar);
    if (parent) {
        g_object_ref(app->sidebar);
        gtk_container_remove(GTK_CONTAINER(parent), app->sidebar);
    }
    gtk_paned_set_position(GTK_PANED(app->paned), 0);

    GtkWidget *ov = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_decorated(GTK_WINDOW(ov), FALSE);
    gtk_window_set_resizable(GTK_WINDOW(ov), TRUE);
    gtk_window_set_position(GTK_WINDOW(ov), GTK_WIN_POS_NONE);
    gtk_window_set_gravity(GTK_WINDOW(ov), GDK_GRAVITY_NORTH_WEST);
    gtk_window_set_skip_taskbar_hint(GTK_WINDOW(ov), TRUE);
    gtk_window_set_skip_pager_hint(GTK_WINDOW(ov), TRUE);
    gtk_window_set_type_hint(GTK_WINDOW(ov), GDK_WINDOW_TYPE_HINT_UTILITY);
    gtk_window_set_transient_for(GTK_WINDOW(ov), GTK_WINDOW(app->window));
    gtk_window_set_accept_focus(GTK_WINDOW(ov), TRUE);
    gtk_window_set_focus_on_map(GTK_WINDOW(ov), TRUE);
    gtk_style_context_add_class(gtk_widget_get_style_context(ov), "bz-sb-overlay");

    gtk_widget_set_size_request(app->sidebar, -1, -1);
    gtk_widget_show(app->sidebar);
    gtk_container_add(GTK_CONTAINER(ov), app->sidebar);
    if (parent)
        g_object_unref(app->sidebar);

    g_signal_connect(ov, "map-event", G_CALLBACK(on_sb_overlay_map_event), app);
    g_signal_connect(ov, "key-press-event", G_CALLBACK(on_sb_overlay_key_press), app);
    g_signal_connect(ov, "delete-event", G_CALLBACK(on_sb_overlay_delete), app);
    g_signal_connect(app->window, "configure-event", G_CALLBACK(on_main_win_configure_overlay), app);
    g_signal_connect(app->window, "window-state-event", G_CALLBACK(on_main_win_state_overlay), app);
    g_signal_connect(app->paned, "size-allocate", G_CALLBACK(on_anchor_size_allocate_overlay), app);
    g_signal_connect(app->notebook, "size-allocate", G_CALLBACK(on_anchor_size_allocate_overlay), app);
    g_signal_connect(app->notebook, "page-added", G_CALLBACK(on_nb_page_added_overlay), app);

    app->sb_overlay_win = ov;
    gtk_widget_hide(ov);

    /* Shrink v8's sidebar-expanded default startup size (e.g. 1100 -> 823) */
    int def_w = 0, def_h = 0;
    gtk_window_get_default_size(GTK_WINDOW(app->window), &def_w, &def_h);
    if (def_w >= 1000 && def_h > 200) {
        int sub_w = (old_sb >= 200 && old_sb <= 400) ? (old_sb + 1) : 277;
        int new_w = def_w - sub_w;
        if (new_w >= 700) {
            gtk_window_set_default_size(GTK_WINDOW(app->window), new_w, def_h);
            gtk_window_resize(GTK_WINDOW(app->window), new_w, def_h);
        }
    }
}

static void on_toggle_sidebar(GtkWidget *w, gpointer user_data)
{
    (void)w;
    AppState *app = (AppState *)user_data;
    if (!app || !app->sb_overlay_win) return;
    if (gtk_widget_get_visible(app->sb_overlay_win))
        hide_sidebar_overlay(app, TRUE);
    else
        show_sidebar_overlay(app);
}


/* ---------- Help overlay (same panel style as the F9 session list) ---------- */
static const struct { const char *keys, *ko, *en; } HELP_KEYS[] = {
    { "F9",               "세션 목록 열기/닫기",                    "Open/close the session list" },
    { "F1",               "이 도움말 열기/닫기",                    "Open/close this help" },
    { "Ctrl+Shift+T",     "주소 입력줄로 이동 (숨겨져 있으면 임시 표시)", "Focus the address bar (shown temporarily if hidden)" },
    { "Ctrl+Shift+W",     "현재 탭 닫기",                          "Close the current tab" },
    { "Ctrl+Shift+D",     "현재 탭 복제",                          "Duplicate the current tab" },
    { "Ctrl+Shift+R",     "끊긴 세션 재접속",                       "Reconnect a closed session" },
    { "Ctrl+Shift+P",     "현재 서버로 PSCP 전송 탭 열기",           "Open a PSCP transfer tab for this host" },
    { "Ctrl+Shift+B",     "다중 전송 입력줄 켜기/끄기",              "Toggle the broadcast bar" },
    { "Ctrl+Shift+H",     "메뉴바 숨기기/보이기",                    "Hide/show the toolbar" },
    { "Ctrl+PgUp / PgDn", "이전 / 다음 탭",                         "Previous / next tab" },
    { "Alt+1 … Alt+0",    "1~10번 탭으로 이동",                      "Jump to tab 1–10" },
    { "Ctrl+Shift+G",     "번호나 이름으로 탭 찾기 (11번 이후)",       "Go to a tab by number or name (11 and up)" },
    { "Esc",              "패널 닫기 / 임시 주소줄 숨기기",           "Close a panel / hide the temporary address bar" },
};

static GtkWidget *help_text(const char *markup, const char *css_class)
{
    GtkWidget *l = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(l), markup);
    gtk_label_set_xalign(GTK_LABEL(l), 0.0f);
    gtk_label_set_line_wrap(GTK_LABEL(l), TRUE);
    gtk_label_set_line_wrap_mode(GTK_LABEL(l), PANGO_WRAP_WORD_CHAR);
    if (css_class)
        gtk_style_context_add_class(gtk_widget_get_style_context(l), css_class);
    return l;
}

/* Bulleted list with a hanging indent: the bullet sits in its own column, so
 * wrapped lines align with the text instead of the bullet. */
static GtkWidget *help_bullets(const char *text)
{
    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_column_spacing(GTK_GRID(grid), 8);
    gtk_grid_set_row_spacing(GTK_GRID(grid), 3);
    char **lines = g_strsplit(text, "\n", -1);
    int row = 0;
    for (char **l = lines; *l; l++) {
        const char *t = *l;
        if (g_str_has_prefix(t, "•")) t += strlen("•");
        while (*t == ' ') t++;
        if (!*t) continue;
        GtkWidget *b = gtk_label_new("•");
        gtk_widget_set_valign(b, GTK_ALIGN_START);
        gtk_widget_set_halign(b, GTK_ALIGN_END);
        GtkWidget *d = help_text(t, NULL);
        gtk_widget_set_hexpand(d, TRUE);
        gtk_grid_attach(GTK_GRID(grid), b, 0, row, 1, 1);
        gtk_grid_attach(GTK_GRID(grid), d, 1, row, 1, 1);
        row++;
    }
    g_strfreev(lines);
    return grid;
}

static void rebuild_help_content(AppState *app)
{
    if (!app || !app->help_box) return;
    GList *kids = gtk_container_get_children(GTK_CONTAINER(app->help_box));
    for (GList *l = kids; l; l = l->next)
        gtk_widget_destroy(GTK_WIDGET(l->data));
    g_list_free(kids);

    GtkWidget *box = app->help_box;
    gtk_box_pack_start(GTK_BOX(box), help_text(
        TR(app, "bzPuTTY 사용 안내", "bzPuTTY Help"), "bz-help-title"), FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(box), help_text(TR(app, "시작하기", "Getting started"), "bz-help-h"), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), help_bullets(TR(app,
        "•  위쪽 입력줄에 user@host 를 입력하고 Enter 를 누르면 접속합니다.\n"
        "•  F9 로 저장된 세션과 북마크를 고를 수 있습니다.\n"
        "•  프로토콜 목록에서 pscp 를 고르면 파일 전송 탭이 열립니다.",
        "•  Type user@host in the top field and press Enter to connect.\n"
        "•  Press F9 to pick a saved session or bookmark.\n"
        "•  Choose pscp in the protocol list to open a file transfer tab.")), FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(box), help_text(TR(app, "단축키", "Shortcuts"), "bz-help-h"), FALSE, FALSE, 0);
    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_column_spacing(GTK_GRID(grid), 12);
    gtk_grid_set_row_spacing(GTK_GRID(grid), 5);
    for (guint i = 0; i < G_N_ELEMENTS(HELP_KEYS); i++) {
        GtkWidget *k = gtk_label_new(HELP_KEYS[i].keys);
        gtk_label_set_xalign(GTK_LABEL(k), 0.0f);
        gtk_widget_set_halign(k, GTK_ALIGN_START);
        gtk_style_context_add_class(gtk_widget_get_style_context(k), "bz-help-key");
        GtkWidget *d = help_text(TR(app, HELP_KEYS[i].ko, HELP_KEYS[i].en), NULL);
        gtk_widget_set_hexpand(d, TRUE);
        gtk_grid_attach(GTK_GRID(grid), k, 0, (int)i, 1, 1);
        gtk_grid_attach(GTK_GRID(grid), d, 1, (int)i, 1, 1);
    }
    gtk_box_pack_start(GTK_BOX(box), grid, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(box), help_text(TR(app, "탭", "Tabs"), "bz-help-h"), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), help_bullets(TR(app,
        "•  탭 앞의 숫자가 번호입니다. 현재 탭만 밝게 강조됩니다. 최대 30개까지 열 수 있습니다.\n"
        "•  작은 색 점은 환경 표시입니다: 하늘색 dev, 보라색 staging, 빨간색 prod. 연결이 끊기면 빨강/주황으로 바뀝니다. 기본 환경은 점이 없습니다.\n"
        "•  탭을 우클릭하면 복제, 재접속, PSCP 전송, 이름 변경, 환경 색상 지정, 닫기 메뉴가 나옵니다.\n"
        "•  호스트명의 8번째 글자로 환경을 자동 판별하며, 우클릭 메뉴에서 직접 지정할 수도 있습니다.",
        "•  The number in front of each tab is its index. Only the current tab is highlighted. Up to 30 tabs can be open.\n"
        "•  The small colored dot shows the environment: sky blue dev, purple staging, red prod. It turns red/orange when the session ends. The default environment shows no dot.\n"
        "•  Right-click a tab for Duplicate, Reconnect, PSCP Transfer, Rename, Environment Color and Close.\n"
        "•  The environment is detected from the 8th character of the hostname; you can also set it from the right-click menu.")), FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(box), help_text(TR(app, "다중 전송", "Broadcast"), "bz-help-h"), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), help_bullets(TR(app,
        "•  입력한 명령을 연결된 모든 터미널 탭에 한 번에 보냅니다 (xdotool 필요).\n"
        "•  운영(prod) 탭이 포함되면 보내기 전에 내용을 보여 주고 한 번 더 확인합니다.",
        "•  Sends a command to every connected terminal tab at once (requires xdotool).\n"
        "•  If a production (prod) tab is included, the command is shown and confirmed before sending.")), FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(box), help_text(TR(app, "설정과 보안", "Settings and security"), "bz-help-h"), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), help_bullets(TR(app,
        "•  [설정] 메뉴: 경로 설정은 putty / pscp 실행 파일 위치, PuTTY 설정은 세션 추가·수정용 PuTTY 창을 엽니다.\n"
        "•  비밀번호는 저장하지 않습니다. 설정 파일은 본인만 읽을 수 있는 권한(0600)으로 저장됩니다.\n"
        "•  파일 전송에서 -pw 옵션은 막혀 있습니다. 전송 중 하단 입력창이나 .ppk 키를 사용하세요.",
        "•  Settings menu: Paths sets the putty / pscp executables; PuTTY Settings opens PuTTY to add or edit sessions.\n"
        "•  Passwords are never stored. Settings files are saved readable by you only (mode 0600).\n"
        "•  The -pw option is blocked for file transfers. Use the reply bar during a transfer or a .ppk key.")), FALSE, FALSE, 0);

    gtk_widget_show_all(box);
}

static void sync_help_geom(AppState *app)
{
    if (!app || !app->help_win || !app->window) return;
    GdkWindow *mw = gtk_widget_get_window(app->window);
    if (!mw) return;
    GtkWidget *anchor = (app->paned && gtk_widget_get_mapped(app->paned)) ? app->paned : app->notebook;
    if (!anchor || !gtk_widget_get_mapped(anchor)) return;

    GtkAllocation aa = {0};
    gtk_widget_get_allocation(anchor, &aa);
    int wx = 0, wy = 0, tx = 0, ty = 0, win_w = 0;
    (void)gdk_window_get_origin(mw, &wx, &wy);
    if (!gtk_widget_translate_coordinates(anchor, app->window, 0, 0, &tx, &ty)) {
        tx = aa.x; ty = aa.y;
    }
    gtk_window_get_size(GTK_WINDOW(app->window), &win_w, NULL);
    int w = (win_w > 0) ? MIN(580, win_w - 40) : 580;
    if (w < 320) w = 320;
    int h = (aa.height > 120) ? aa.height : 420;

    GdkGeometry geom;
    memset(&geom, 0, sizeof(geom));
    geom.min_width = geom.max_width = w;
    geom.min_height = geom.max_height = h;
    gtk_window_set_geometry_hints(GTK_WINDOW(app->help_win), NULL, &geom,
                                  GDK_HINT_MIN_SIZE | GDK_HINT_MAX_SIZE);
    gtk_window_set_default_size(GTK_WINDOW(app->help_win), w, h);
    gtk_window_resize(GTK_WINDOW(app->help_win), w, h);
    /* Right-aligned: the "?" button sits at the right end of the toolbar */
    int aw = (aa.width > 0) ? aa.width : win_w;
    gtk_window_move(GTK_WINDOW(app->help_win), wx + tx + MAX(0, aw - w), wy + ty);
}

static gboolean sync_help_idle(gpointer user_data)
{
    AppState *app = (AppState *)user_data;
    app->help_sync_id = 0;
    if (app->help_win && gtk_widget_get_visible(app->help_win))
        sync_help_geom(app);
    return G_SOURCE_REMOVE;
}

static void queue_help_sync(AppState *app)
{
    if (app && app->help_win && gtk_widget_get_visible(app->help_win) && app->help_sync_id == 0)
        app->help_sync_id = g_idle_add_full(G_PRIORITY_DEFAULT_IDLE, sync_help_idle, app, NULL);
}

static void hide_help_overlay(AppState *app, gboolean restore_focus)
{
    if (!app || !app->help_win) return;
    if (app->help_sync_id) {
        g_source_remove(app->help_sync_id);
        app->help_sync_id = 0;
    }
    if (!gtk_widget_get_visible(app->help_win)) return;
    gtk_widget_hide(app->help_win);
    if (restore_focus && app->window && gtk_widget_get_visible(app->window)) {
        gtk_window_present(GTK_WINDOW(app->window));
        if (app->sb_overlay_focus_id == 0)
            app->sb_overlay_focus_id = g_idle_add_full(
                G_PRIORITY_DEFAULT_IDLE, overlay_focus_term_idle, app, NULL);
    }
}

static gboolean on_help_key_press(GtkWidget *w, GdkEventKey *ev, gpointer user_data)
{
    (void)w;
    AppState *app = (AppState *)user_data;
    if (ev->keyval == GDK_KEY_Escape || ev->keyval == GDK_KEY_F1) {
        hide_help_overlay(app, TRUE);
        return TRUE;
    }
    if (ev->keyval == GDK_KEY_F9) {      /* switch straight to the session list */
        hide_help_overlay(app, FALSE);
        on_toggle_sidebar(NULL, app);
        return TRUE;
    }
    return FALSE;
}

static gboolean on_help_delete(GtkWidget *w, GdkEvent *ev, gpointer user_data)
{
    (void)w; (void)ev;
    hide_help_overlay((AppState *)user_data, TRUE);
    return TRUE;
}

static gboolean on_help_main_configure(GtkWidget *w, GdkEventConfigure *ev, gpointer user_data)
{
    (void)w; (void)ev;
    queue_help_sync((AppState *)user_data);
    return FALSE;
}

static void on_help_anchor_alloc(GtkWidget *w, GdkRectangle *a, gpointer user_data)
{
    (void)w; (void)a;
    queue_help_sync((AppState *)user_data);
}

static void ensure_help_overlay(AppState *app)
{
    if (app->help_win) return;
    GtkWidget *ov = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_decorated(GTK_WINDOW(ov), FALSE);
    gtk_window_set_resizable(GTK_WINDOW(ov), TRUE);
    gtk_window_set_position(GTK_WINDOW(ov), GTK_WIN_POS_NONE);
    gtk_window_set_gravity(GTK_WINDOW(ov), GDK_GRAVITY_NORTH_WEST);
    gtk_window_set_skip_taskbar_hint(GTK_WINDOW(ov), TRUE);
    gtk_window_set_skip_pager_hint(GTK_WINDOW(ov), TRUE);
    gtk_window_set_type_hint(GTK_WINDOW(ov), GDK_WINDOW_TYPE_HINT_UTILITY);
    gtk_window_set_transient_for(GTK_WINDOW(ov), GTK_WINDOW(app->window));
    gtk_window_set_accept_focus(GTK_WINDOW(ov), TRUE);
    gtk_window_set_focus_on_map(GTK_WINDOW(ov), TRUE);
    gtk_style_context_add_class(gtk_widget_get_style_context(ov), "bz-sb-overlay");

    GtkWidget *sw = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sw), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_style_context_add_class(gtk_widget_get_style_context(sw), "bz-help");
    app->help_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_style_context_add_class(gtk_widget_get_style_context(app->help_box), "bz-help");
    gtk_widget_set_margin_start(app->help_box, 16);
    gtk_widget_set_margin_end(app->help_box, 16);
    gtk_widget_set_margin_top(app->help_box, 12);
    gtk_widget_set_margin_bottom(app->help_box, 14);
    gtk_container_add(GTK_CONTAINER(sw), app->help_box);
    gtk_container_add(GTK_CONTAINER(ov), sw);

    g_signal_connect(ov, "key-press-event", G_CALLBACK(on_help_key_press), app);
    g_signal_connect(ov, "delete-event", G_CALLBACK(on_help_delete), app);
    g_signal_connect(app->window, "configure-event", G_CALLBACK(on_help_main_configure), app);
    if (app->notebook)
        g_signal_connect(app->notebook, "size-allocate", G_CALLBACK(on_help_anchor_alloc), app);
    app->help_win = ov;
    rebuild_help_content(app);
}

static void on_toggle_help(GtkWidget *w, gpointer user_data)
{
    (void)w;
    AppState *app = (AppState *)user_data;
    if (!app || !app->window) return;
    ensure_help_overlay(app);
    if (gtk_widget_get_visible(app->help_win)) {
        hide_help_overlay(app, TRUE);
        return;
    }
    hide_sidebar_overlay(app, FALSE);
    sync_help_geom(app);
    gtk_widget_show_all(app->help_win);
    sync_help_geom(app);
    queue_help_sync(app);
    gtk_window_present(GTK_WINDOW(app->help_win));
}

static void on_open_standalone_putty(GtkButton *b, gpointer user_data)
{
    (void)b;
    AppState *app = (AppState *)user_data;
    if (!is_exec_file(app->putty_bin)) {
        show_bin_error_dialog(app,
            TR(app, "putty 실행 파일을 찾을 수 없습니다", "putty executable not found"),
            TR(app, "경로 설정 창에서 putty 실행 파일 위치를 지정해 주세요.",
                    "Set the putty executable location in the Paths dialog."));
        return;
    }
    char *argv[] = { app->putty_bin, NULL };
    char **envp = g_get_environ();
    envp = g_environ_unsetenv(envp, "PUTTY_PLUG_XID");
    envp = g_environ_unsetenv(envp, "PUTTY_EMIT_TITLE");
    envp = g_environ_unsetenv(envp, "PUTTY_NO_FATAL_POPUP");
    GPid pid = 0;
    GError *err = NULL;
    GSpawnFlags flags = G_SPAWN_DO_NOT_REAP_CHILD;
    if (!app->debug) flags |= G_SPAWN_STDERR_TO_DEV_NULL;
    if (g_spawn_async(NULL, argv, envp, flags, NULL, NULL, &pid, &err)) {
        g_array_append_val(app->reap_pids, pid);
    } else {
        show_bin_error_dialog(app, TR(app, "putty 실행 실패", "Failed to start putty"), err ? err->message : "");
        g_clear_error(&err);
    }
    g_strfreev(envp);
}

static void on_toggle_broadcast(GtkToggleButton *btn, gpointer user_data)
{
    AppState *app = (AppState *)user_data;
    if (gtk_toggle_button_get_active(btn)) {
        gtk_widget_show_all(app->broadcast_bar);
        gtk_widget_grab_focus(app->broadcast_entry);
    } else {
        gtk_widget_hide(app->broadcast_bar);
    }
}

static unsigned long get_tab_xid(TabSession *tab)
{
    if (tab->plug_xid) return tab->plug_xid;
#ifdef GDK_WINDOWING_X11
    if (tab->socket) {
        GdkWindow *pw = gtk_socket_get_plug_window(GTK_SOCKET(tab->socket));
        if (pw && GDK_IS_X11_WINDOW(pw))
            return (unsigned long)gdk_x11_window_get_xid(pw);
    }
#endif
    return 0;
}

static void send_broadcast(AppState *app)
{
    if (!app->xdotool_bin) return;
    const char *cmd = gtk_entry_get_text(GTK_ENTRY(app->broadcast_entry));
    if (!cmd || !*cmd) return;

    {   /* Guard against sending a command to production sessions by accident. */
        int n_tabs = 0, n_prod = 0;
        GHashTableIter it;
        gpointer ik, iv;
        g_hash_table_iter_init(&it, app->tabs);
        while (g_hash_table_iter_next(&it, &ik, &iv)) {
            TabSession *t = (TabSession *)iv;
            if (t->kind != TAB_TERMINAL || !t->connected) continue;
            n_tabs++;
            if (strcmp(resolve_tab_env(t), "prod") == 0) n_prod++;
        }
        if (n_tabs == 0) {
            set_status(app, TR(app, "다중 전송: 연결된 터미널 탭이 없습니다.",
                               "Broadcast: no connected terminal tabs."));
            return;
        }
        if (n_prod > 0) {
            GtkWidget *dlg = gtk_message_dialog_new(
                GTK_WINDOW(app->window), GTK_DIALOG_MODAL, GTK_MESSAGE_WARNING,
                GTK_BUTTONS_NONE,
                TR(app, "운영(prod) 탭 %d개를 포함해 %d개 탭에 전송합니다.",
                   "Send to %d tab(s), including %d prod tab(s)."),
                is_en(app) ? n_tabs : n_prod, is_en(app) ? n_prod : n_tabs);
            gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(dlg), "%s", cmd);
            gtk_dialog_add_button(GTK_DIALOG(dlg), TR(app, "취소", "Cancel"), GTK_RESPONSE_CANCEL);
            gtk_dialog_add_button(GTK_DIALOG(dlg), TR(app, "전송", "Send"), GTK_RESPONSE_OK);
            gtk_dialog_set_default_response(GTK_DIALOG(dlg), GTK_RESPONSE_CANCEL);
            int resp = gtk_dialog_run(GTK_DIALOG(dlg));
            gtk_widget_destroy(dlg);
            if (resp != GTK_RESPONSE_OK) return;
        }
    }

    gboolean use_focus = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->chk_broadcast_focus));
    char *prev_win = NULL;
    if (use_focus) {
        char *a[] = { app->xdotool_bin, "getactivewindow", NULL };
        char *out = NULL;
        int st = 0;
        if (g_spawn_sync(NULL, a, NULL, G_SPAWN_STDERR_TO_DEV_NULL, NULL, NULL, &out, NULL, &st, NULL) && st == 0 && out) {
            prev_win = g_strstrip(out);
        } else {
            g_free(out);
        }
    }

    int sent = 0;
    GHashTableIter iter;
    gpointer k, v;
    g_hash_table_iter_init(&iter, app->tabs);
    while (g_hash_table_iter_next(&iter, &k, &v)) {
        TabSession *tab = (TabSession *)v;
        if (tab->kind != TAB_TERMINAL || !tab->connected) continue;
        unsigned long xid = get_tab_xid(tab);
        if (!xid) continue;

        char xid_s[32];
        g_snprintf(xid_s, sizeof(xid_s), "%lu", xid);
        if (use_focus) {
            char *a1[] = { app->xdotool_bin, "windowactivate", "--sync", xid_s, NULL };
            char *a2[] = { app->xdotool_bin, "type", "--clearmodifiers", "--delay", "5", "--", (char *)cmd, NULL };
            char *a3[] = { app->xdotool_bin, "key", "Return", NULL };
            g_spawn_sync(NULL, a1, NULL, G_SPAWN_STDOUT_TO_DEV_NULL | G_SPAWN_STDERR_TO_DEV_NULL, NULL, NULL, NULL, NULL, NULL, NULL);
            g_spawn_sync(NULL, a2, NULL, G_SPAWN_STDOUT_TO_DEV_NULL | G_SPAWN_STDERR_TO_DEV_NULL, NULL, NULL, NULL, NULL, NULL, NULL);
            g_spawn_sync(NULL, a3, NULL, G_SPAWN_STDOUT_TO_DEV_NULL | G_SPAWN_STDERR_TO_DEV_NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        } else {
            char *a1[] = { app->xdotool_bin, "type", "--window", xid_s, "--clearmodifiers", "--delay", "5", "--", (char *)cmd, NULL };
            char *a2[] = { app->xdotool_bin, "key", "--window", xid_s, "Return", NULL };
            g_spawn_sync(NULL, a1, NULL, G_SPAWN_STDOUT_TO_DEV_NULL | G_SPAWN_STDERR_TO_DEV_NULL, NULL, NULL, NULL, NULL, NULL, NULL);
            g_spawn_sync(NULL, a2, NULL, G_SPAWN_STDOUT_TO_DEV_NULL | G_SPAWN_STDERR_TO_DEV_NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        }
        sent++;
    }

    if (use_focus && prev_win && prev_win[0]) {
        char *a[] = { app->xdotool_bin, "windowactivate", prev_win, NULL };
        g_spawn_sync(NULL, a, NULL, G_SPAWN_STDOUT_TO_DEV_NULL | G_SPAWN_STDERR_TO_DEV_NULL, NULL, NULL, NULL, NULL, NULL, NULL);
    }
    g_free(prev_win);

    gtk_entry_set_text(GTK_ENTRY(app->broadcast_entry), "");
    char *msg = g_strdup_printf(TR(app, "다중 전송 완료: %d개 터미널 탭",
                                   "Broadcast sent to %d terminal tab(s)"), sent);
    set_status(app, msg);
    g_free(msg);
}

static void on_broadcast_activate(GtkWidget *w, gpointer u) { (void)w; send_broadcast((AppState *)u); }

static TabSession *get_current_tab(AppState *app)
{
    gint idx = gtk_notebook_get_current_page(GTK_NOTEBOOK(app->notebook));
    if (idx < 0) return NULL;
    GtkWidget *page = gtk_notebook_get_nth_page(GTK_NOTEBOOK(app->notebook), idx);
    return g_hash_table_lookup(app->tabs, page);
}

static void on_switch_page(GtkNotebook *nb, GtkWidget *page, guint num, gpointer user_data)
{
    (void)nb; (void)num;
    AppState *app = (AppState *)user_data;
    TabSession *tab = g_hash_table_lookup(app->tabs, page);
    if (tab && tab->container) gtk_widget_queue_draw(tab->container);
    /* keyboard focus is restored by on_nb_switch_page()/focus_active_term_idle() */
}

/* Dummy accelerator: registering keys in an accel group makes GtkSocket ask the
 * embedded PuTTY to forward them to us, so the shortcuts also work while the
 * terminal has keyboard focus. The real handling is in on_window_key_press(). */
static gboolean shortcut_forward_stub(GtkAccelGroup *g, GObject *o, guint k, GdkModifierType m, gpointer u)
{
    (void)g; (void)o; (void)k; (void)m; (void)u;
    return FALSE;
}

static void register_forwarded_shortcuts(AppState *app)
{
    static const struct { guint key; GdkModifierType mod; } keys[] = {
        { GDK_KEY_F9, 0 }, { GDK_KEY_F1, 0 },
        { GDK_KEY_1, GDK_MOD1_MASK }, { GDK_KEY_2, GDK_MOD1_MASK }, { GDK_KEY_3, GDK_MOD1_MASK },
        { GDK_KEY_4, GDK_MOD1_MASK }, { GDK_KEY_5, GDK_MOD1_MASK }, { GDK_KEY_6, GDK_MOD1_MASK },
        { GDK_KEY_7, GDK_MOD1_MASK }, { GDK_KEY_8, GDK_MOD1_MASK }, { GDK_KEY_9, GDK_MOD1_MASK },
        { GDK_KEY_0, GDK_MOD1_MASK },
        { GDK_KEY_g, GDK_CONTROL_MASK | GDK_SHIFT_MASK }, { GDK_KEY_h, GDK_CONTROL_MASK | GDK_SHIFT_MASK },
        { GDK_KEY_Page_Down, GDK_CONTROL_MASK }, { GDK_KEY_Page_Up, GDK_CONTROL_MASK },
        { GDK_KEY_t, GDK_CONTROL_MASK | GDK_SHIFT_MASK }, { GDK_KEY_w, GDK_CONTROL_MASK | GDK_SHIFT_MASK },
        { GDK_KEY_d, GDK_CONTROL_MASK | GDK_SHIFT_MASK }, { GDK_KEY_r, GDK_CONTROL_MASK | GDK_SHIFT_MASK },
        { GDK_KEY_p, GDK_CONTROL_MASK | GDK_SHIFT_MASK }, { GDK_KEY_b, GDK_CONTROL_MASK | GDK_SHIFT_MASK },
    };
    GtkAccelGroup *ag = gtk_accel_group_new();
    for (guint i = 0; i < G_N_ELEMENTS(keys); i++)
        gtk_accel_group_connect(ag, keys[i].key, keys[i].mod, 0,
                                g_cclosure_new(G_CALLBACK(shortcut_forward_stub), NULL, NULL));
    gtk_window_add_accel_group(GTK_WINDOW(app->window), ag);
    g_object_unref(ag);
}

static gboolean on_window_key_press(GtkWidget *w, GdkEventKey *ev, gpointer user_data)
{
    (void)w;
    AppState *app = (AppState *)user_data;
    guint state = ev->state & (GDK_CONTROL_MASK | GDK_SHIFT_MASK);
    guint key = ev->keyval;

    /* Non-Latin layout/IME (e.g. Korean 한/영): use the base-group (Latin) key
     * of the physical key so Ctrl+Shift+<letter> shortcuts still match. */
    if (key > 0x7f || key == 0) {
        guint base = 0;
        GdkKeymap *km = gdk_keymap_get_for_display(gdk_display_get_default());
        if (gdk_keymap_translate_keyboard_state(km, ev->hardware_keycode,
                                                (GdkModifierType)0, 0, &base, NULL, NULL, NULL) && base)
            key = base;
    }

    if (key == GDK_KEY_F9) {
        on_toggle_sidebar(NULL, app);
        return TRUE;
    }
    if (key == GDK_KEY_F1) {
        on_toggle_help(NULL, app);
        return TRUE;
    }
    if (key == GDK_KEY_Escape && app->toolbar_peek) {   /* end temporary toolbar peek */
        app->toolbar_peek = FALSE;
        apply_toolbar_visibility(app);
        schedule_term_focus(app);
        return TRUE;
    }
    /* Alt+1..9 -> tab 1..9, Alt+0 -> tab 10 (11+: Ctrl+Shift+G) */
    if ((ev->state & (GDK_CONTROL_MASK | GDK_SHIFT_MASK | GDK_MOD1_MASK)) == GDK_MOD1_MASK &&
        key >= GDK_KEY_0 && key <= GDK_KEY_9) {
        int idx = (key == GDK_KEY_0) ? 9 : (int)(key - GDK_KEY_1);
        goto_tab_index(app, idx);
        return TRUE;
    }
    if (state == GDK_CONTROL_MASK) {
        if (key == GDK_KEY_Page_Down) { gtk_notebook_next_page(GTK_NOTEBOOK(app->notebook)); return TRUE; }
        if (key == GDK_KEY_Page_Up)   { gtk_notebook_prev_page(GTK_NOTEBOOK(app->notebook)); return TRUE; }
    }
    if (state == (GDK_CONTROL_MASK | GDK_SHIFT_MASK)) {
        TabSession *cur = get_current_tab(app);
        if (key == GDK_KEY_T || key == GDK_KEY_t) {
            if (app->toolbar_pref_hidden) { app->toolbar_peek = TRUE; apply_toolbar_visibility(app); }
            gtk_widget_grab_focus(app->qc_target);
            return TRUE;
        }
        if (key == GDK_KEY_G || key == GDK_KEY_g) { open_goto_tab(app); return TRUE; }
        if (key == GDK_KEY_H || key == GDK_KEY_h) { toggle_toolbar(app); return TRUE; }
        if ((key == GDK_KEY_W || key == GDK_KEY_w) && cur) { close_tab(cur, FALSE); return TRUE; }
        if ((key == GDK_KEY_D || key == GDK_KEY_d) && cur) { duplicate_tab(cur); return TRUE; }
        if ((key == GDK_KEY_R || key == GDK_KEY_r) && cur && cur->kind == TAB_TERMINAL) { reconnect_tab(cur); return TRUE; }
        if ((key == GDK_KEY_P || key == GDK_KEY_p) && cur && cur->kind == TAB_TERMINAL) { open_pscp_for_tab(cur); return TRUE; }
        if (key == GDK_KEY_B || key == GDK_KEY_b) {
            gboolean a = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(app->btn_broadcast));
            gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(app->btn_broadcast), !a);
            return TRUE;
        }
    }
    return FALSE;
}

static gboolean on_window_delete(GtkWidget *w, GdkEvent *ev, gpointer user_data)
{
    (void)w; (void)ev;
    AppState *app = (AppState *)user_data;
    int active = 0;
    GHashTableIter iter;
    gpointer k, v;
    g_hash_table_iter_init(&iter, app->tabs);
    while (g_hash_table_iter_next(&iter, &k, &v)) {
        TabSession *t = (TabSession *)v;
        if ((t->kind == TAB_TERMINAL && t->connected) ||
            (t->kind == TAB_PSCP && t->pscp_running))
            active++;
    }
    if (active > 0) {
        GtkWidget *dlg = gtk_message_dialog_new(
            GTK_WINDOW(app->window),
            GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
            GTK_MESSAGE_QUESTION,
            GTK_BUTTONS_YES_NO,
            TR(app, "활성 세션/전송 %d개가 열려 있습니다. 종료할까요?",
                    "%d active session(s)/transfer(s) are open. Quit?"), active);
        int resp = gtk_dialog_run(GTK_DIALOG(dlg));
        gtk_widget_destroy(dlg);
        if (resp != GTK_RESPONSE_YES) return TRUE;
    }

    GPtrArray *list = g_ptr_array_new();
    g_hash_table_iter_init(&iter, app->tabs);
    while (g_hash_table_iter_next(&iter, &k, &v)) {
        g_ptr_array_add(list, tab_ref((TabSession *)v));
    }
    for (guint i = 0; i < list->len; i++) {
        TabSession *t = g_ptr_array_index(list, i);
        if (!t->closing) close_tab(t, TRUE);
        tab_unref(t);
    }
    g_ptr_array_free(list, TRUE);
    return FALSE;
}

/* ---------- UI Build ---------- */
static void build_ui(AppState *app)
{
    GtkCssProvider *provider = gtk_css_provider_new();
    gtk_css_provider_load_from_data(provider, APP_CSS, -1, NULL);
    gtk_style_context_add_provider_for_screen(
        gdk_screen_get_default(),
        GTK_STYLE_PROVIDER(provider),
        GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    g_object_unref(provider);

    app->window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(app->window), "bzPuTTY");
    init_term_metrics(app);
    int def_win_w = 276 + 6 + app->term_def_cols * app->term_cell_w + app->term_pad_x;
    int def_win_h = 106 + app->term_def_rows * app->term_cell_h + app->term_pad_y;
    gtk_window_set_default_size(GTK_WINDOW(app->window), def_win_w, def_win_h);
    g_signal_connect(app->window, "delete-event", G_CALLBACK(on_window_delete), app);
    g_signal_connect(app->window, "destroy", G_CALLBACK(on_app_destroy), app);
    g_signal_connect(app->window, "key-press-event", G_CALLBACK(on_window_key_press), app);
    register_forwarded_shortcuts(app);

    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_container_add(GTK_CONTAINER(app->window), root);

    /* Top toolbar */
    GtkWidget *toolbar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    app->toolbar = toolbar;
    gtk_style_context_add_class(gtk_widget_get_style_context(toolbar), "bz-toolbar");
    gtk_box_pack_start(GTK_BOX(root), toolbar, FALSE, FALSE, 0);

    GtkWidget *btn_sb = gtk_button_new_with_label("세션 (F9)");
    app->btn_sidebar = btn_sb;
    g_signal_connect(btn_sb, "clicked", G_CALLBACK(on_toggle_sidebar), app);
    gtk_box_pack_start(GTK_BOX(toolbar), btn_sb, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(toolbar), gtk_separator_new(GTK_ORIENTATION_VERTICAL), FALSE, FALSE, 2);

    app->qc_proto = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app->qc_proto), "ssh");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app->qc_proto), "telnet");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app->qc_proto), "serial");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app->qc_proto), "pscp");
    gtk_combo_box_set_active(GTK_COMBO_BOX(app->qc_proto), 0);
    g_signal_connect(app->qc_proto, "changed", G_CALLBACK(on_qc_proto_changed), app);
    gtk_box_pack_start(GTK_BOX(toolbar), app->qc_proto, FALSE, FALSE, 0);

    app->qc_target = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(app->qc_target), "user@host 또는 /dev/ttyUSB0");
    gtk_entry_set_width_chars(GTK_ENTRY(app->qc_target), 10);
    gtk_style_context_add_class(gtk_widget_get_style_context(app->qc_target), "bz-mono");
    g_signal_connect(app->qc_target, "activate", G_CALLBACK(on_qc_activate), app);
    gtk_box_pack_start(GTK_BOX(toolbar), app->qc_target, TRUE, TRUE, 0);

    app->qc_port = gtk_entry_new();
    gtk_entry_set_text(GTK_ENTRY(app->qc_port), "22");
    gtk_entry_set_width_chars(GTK_ENTRY(app->qc_port), 6);
    gtk_style_context_add_class(gtk_widget_get_style_context(app->qc_port), "bz-mono");
    g_signal_connect(app->qc_port, "activate", G_CALLBACK(on_qc_activate), app);
    gtk_box_pack_start(GTK_BOX(toolbar), app->qc_port, FALSE, FALSE, 0);

    app->qc_btn_connect = gtk_button_new_with_label("접속");
    g_signal_connect(app->qc_btn_connect, "clicked", G_CALLBACK(on_qc_activate), app);
    gtk_box_pack_start(GTK_BOX(toolbar), app->qc_btn_connect, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(toolbar), gtk_separator_new(GTK_ORIENTATION_VERTICAL), FALSE, FALSE, 2);

    /* One "Settings" menu instead of two loose buttons */
    app->btn_settings = gtk_menu_button_new();
    app->lbl_settings = gtk_label_new("설정 ▾");
    gtk_container_add(GTK_CONTAINER(app->btn_settings), app->lbl_settings);
    GtkWidget *set_menu = gtk_menu_new();
    app->mi_paths = gtk_menu_item_new_with_label("경로 설정...");
    g_signal_connect(app->mi_paths, "activate", G_CALLBACK(on_paths_clicked), app);
    gtk_menu_shell_append(GTK_MENU_SHELL(set_menu), app->mi_paths);
    app->mi_cfg = gtk_menu_item_new_with_label("PuTTY 설정...");
    g_signal_connect(app->mi_cfg, "activate", G_CALLBACK(on_open_standalone_putty), app);
    gtk_menu_shell_append(GTK_MENU_SHELL(set_menu), app->mi_cfg);
    gtk_widget_show_all(set_menu);
    gtk_menu_button_set_popup(GTK_MENU_BUTTON(app->btn_settings), set_menu);
    gtk_box_pack_start(GTK_BOX(toolbar), app->btn_settings, FALSE, FALSE, 0);

    app->btn_broadcast = gtk_toggle_button_new_with_label("다중 전송");
    g_signal_connect(app->btn_broadcast, "toggled", G_CALLBACK(on_toggle_broadcast), app);
    gtk_box_pack_start(GTK_BOX(toolbar), app->btn_broadcast, FALSE, FALSE, 0);

    app->btn_lang = gtk_button_new_with_label("EN");
    g_signal_connect(app->btn_lang, "clicked", G_CALLBACK(on_toggle_lang), app);
    gtk_box_pack_start(GTK_BOX(toolbar), app->btn_lang, FALSE, FALSE, 0);

    app->btn_help = gtk_button_new_with_label("?");
    g_signal_connect(app->btn_help, "clicked", G_CALLBACK(on_toggle_help), app);
    gtk_box_pack_start(GTK_BOX(toolbar), app->btn_help, FALSE, FALSE, 0);

    /* Center Paned */
    app->paned = gtk_paned_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_paned_set_position(GTK_PANED(app->paned), 276);
    gtk_box_pack_start(GTK_BOX(root), app->paned, TRUE, TRUE, 0);

    /* Left sidebar */
    app->sidebar = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    gtk_style_context_add_class(gtk_widget_get_style_context(app->sidebar), "bz-sidebar");
    gtk_widget_set_margin_start(app->sidebar, 6);
    gtk_widget_set_margin_end(app->sidebar, 4);
    gtk_widget_set_margin_top(app->sidebar, 6);
    gtk_widget_set_margin_bottom(app->sidebar, 6);

    app->search_entry = gtk_search_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(app->search_entry), "세션 검색...");
    g_signal_connect(app->search_entry, "search-changed", G_CALLBACK(on_search_changed), app);
    gtk_box_pack_start(GTK_BOX(app->sidebar), app->search_entry, FALSE, FALSE, 0);

    app->tree_store = gtk_tree_store_new(
        N_COLS, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING,
        G_TYPE_STRING, G_TYPE_INT, G_TYPE_STRING, G_TYPE_INT);
    app->tree_view = gtk_tree_view_new_with_model(GTK_TREE_MODEL(app->tree_store));
    gtk_tree_view_set_headers_visible(GTK_TREE_VIEW(app->tree_view), FALSE);
    GtkCellRenderer *ren = gtk_cell_renderer_text_new();
    GtkTreeViewColumn *col = gtk_tree_view_column_new_with_attributes("Session", ren, "text", COL_DISPLAY, NULL);
    gtk_tree_view_append_column(GTK_TREE_VIEW(app->tree_view), col);
    g_signal_connect(app->tree_view, "row-activated", G_CALLBACK(on_tree_row_activated), app);
    g_signal_connect(app->tree_view, "button-press-event", G_CALLBACK(on_tree_button_press), app);
    g_signal_connect(gtk_tree_view_get_selection(GTK_TREE_VIEW(app->tree_view)),
                     "changed", G_CALLBACK(on_tree_sel_changed), app);

    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll),
                                   GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_container_add(GTK_CONTAINER(scroll), app->tree_view);
    gtk_box_pack_start(GTK_BOX(app->sidebar), scroll, TRUE, TRUE, 0);

    GtkWidget *btn_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
    GtkWidget *b_add = gtk_button_new_with_label("+ 추가");
    app->btn_b_add = b_add;
    gtk_widget_set_tooltip_text(b_add, "새 북마크 추가");
    gtk_style_context_add_class(gtk_widget_get_style_context(b_add), "bz-side-btn");
    g_signal_connect(b_add, "clicked", G_CALLBACK(on_add_bookmark), app);

    app->btn_edit_bm = gtk_button_new_with_label("수정");
    gtk_widget_set_tooltip_text(app->btn_edit_bm, "선택한 북마크 수정");
    gtk_style_context_add_class(gtk_widget_get_style_context(app->btn_edit_bm), "bz-side-btn");
    gtk_widget_set_sensitive(app->btn_edit_bm, FALSE);
    g_signal_connect(app->btn_edit_bm, "clicked", G_CALLBACK(on_edit_bookmark), app);

    app->btn_del_bm = gtk_button_new_with_label("삭제");
    gtk_widget_set_tooltip_text(app->btn_del_bm, "선택한 북마크 삭제");
    gtk_style_context_add_class(gtk_widget_get_style_context(app->btn_del_bm), "bz-side-btn");
    gtk_widget_set_sensitive(app->btn_del_bm, FALSE);
    g_signal_connect(app->btn_del_bm, "clicked", G_CALLBACK(on_del_bookmark), app);

    GtkWidget *b_ref = gtk_button_new_with_label("새로고침");
    app->btn_b_ref = b_ref;
    gtk_widget_set_tooltip_text(b_ref, "세션 및 북마크 목록 다시 읽기");
    gtk_style_context_add_class(gtk_widget_get_style_context(b_ref), "bz-side-btn");
    g_signal_connect(b_ref, "clicked", G_CALLBACK(on_refresh_clicked), app);

    gtk_box_pack_start(GTK_BOX(btn_row), b_add, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(btn_row), app->btn_edit_bm, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(btn_row), app->btn_del_bm, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(btn_row), b_ref, FALSE, FALSE, 0);
    gtk_box_set_homogeneous(GTK_BOX(btn_row), FALSE);
    gtk_widget_set_hexpand(app->btn_b_add, FALSE);
    if (app->btn_edit_bm) gtk_widget_set_hexpand(app->btn_edit_bm, FALSE);
    if (app->btn_del_bm) gtk_widget_set_hexpand(app->btn_del_bm, FALSE);
    if (app->btn_b_ref) gtk_widget_set_hexpand(app->btn_b_ref, FALSE);
    lock_sidebar_add_btn_width(app);
    gtk_box_pack_start(GTK_BOX(app->sidebar), btn_row, FALSE, FALSE, 0);
    gtk_paned_pack1(GTK_PANED(app->paned), app->sidebar, FALSE, FALSE);

    /* Right Notebook */
    app->notebook = gtk_notebook_new();
    gtk_notebook_set_scrollable(GTK_NOTEBOOK(app->notebook), TRUE);
    gtk_notebook_set_show_border(GTK_NOTEBOOK(app->notebook), FALSE);
    g_signal_connect(app->notebook, "switch-page", G_CALLBACK(on_switch_page), app);
    {   /* Notebook + centered start hint shown only while no tab is open */
        GtkWidget *ov = gtk_overlay_new();
        gtk_container_add(GTK_CONTAINER(ov), app->notebook);
        app->empty_hint = gtk_label_new(NULL);
        gtk_label_set_justify(GTK_LABEL(app->empty_hint), GTK_JUSTIFY_CENTER);
        gtk_widget_set_halign(app->empty_hint, GTK_ALIGN_CENTER);
        gtk_widget_set_valign(app->empty_hint, GTK_ALIGN_CENTER);
        gtk_widget_set_no_show_all(app->empty_hint, TRUE);
        gtk_overlay_add_overlay(GTK_OVERLAY(ov), app->empty_hint);
        gtk_overlay_set_overlay_pass_through(GTK_OVERLAY(ov), app->empty_hint, TRUE);
        g_signal_connect(app->notebook, "page-added", G_CALLBACK(on_nb_pages_changed), app);
        g_signal_connect(app->notebook, "page-removed", G_CALLBACK(on_nb_pages_changed), app);
        g_signal_connect(app->notebook, "page-reordered", G_CALLBACK(on_nb_pages_changed), app);
        gtk_paned_pack2(GTK_PANED(app->paned), ov, TRUE, TRUE);
        update_empty_hint(app);
    }

    /* Broadcast bar (hidden initially) */
    app->broadcast_bar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_style_context_add_class(gtk_widget_get_style_context(app->broadcast_bar), "bz-broadcast");
    app->lbl_bc_prompt = gtk_label_new("전체 터미널 탭 명령:");
    gtk_box_pack_start(GTK_BOX(app->broadcast_bar), app->lbl_bc_prompt, FALSE, FALSE, 0);
    app->broadcast_entry = gtk_entry_new();
    gtk_style_context_add_class(gtk_widget_get_style_context(app->broadcast_entry), "bz-mono");
    if (app->xdotool_bin) {
        gtk_entry_set_placeholder_text(GTK_ENTRY(app->broadcast_entry),
                                       "입력 후 Enter -> 연결된 모든 터미널 탭에 전송");
    } else {
        gtk_entry_set_placeholder_text(GTK_ENTRY(app->broadcast_entry),
                                       "xdotool 미설치: sudo apt install xdotool");
        gtk_widget_set_sensitive(app->broadcast_entry, FALSE);
    }
    g_signal_connect(app->broadcast_entry, "activate", G_CALLBACK(on_broadcast_activate), app);
    gtk_box_pack_start(GTK_BOX(app->broadcast_bar), app->broadcast_entry, TRUE, TRUE, 0);

    app->chk_broadcast_focus = gtk_check_button_new_with_label("포커스 전환 전송");
    gtk_box_pack_start(GTK_BOX(app->broadcast_bar), app->chk_broadcast_focus, FALSE, FALSE, 0);
    GtkWidget *b_send = gtk_button_new_with_label("전송");
    app->btn_bc_send = b_send;
    gtk_widget_set_sensitive(b_send, app->xdotool_bin != NULL);
    g_signal_connect(b_send, "clicked", G_CALLBACK(on_broadcast_activate), app);
    gtk_box_pack_start(GTK_BOX(app->broadcast_bar), b_send, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root), app->broadcast_bar, FALSE, FALSE, 0);

    /* Status bar */
    app->status_bar = gtk_label_new("");
    gtk_label_set_xalign(GTK_LABEL(app->status_bar), 0.0f);
    gtk_label_set_ellipsize(GTK_LABEL(app->status_bar), PANGO_ELLIPSIZE_END);
    gtk_widget_set_margin_start(app->status_bar, 8);
    gtk_widget_set_margin_end(app->status_bar, 8);
    gtk_widget_set_margin_top(app->status_bar, 2);
    gtk_widget_set_margin_bottom(app->status_bar, 2);
    GtkWidget *status_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_box_pack_start(GTK_BOX(status_row), app->status_bar, TRUE, TRUE, 0);
    gtk_label_set_ellipsize(GTK_LABEL(app->status_bar), PANGO_ELLIPSIZE_END);
    app->size_badge = gtk_label_new("80×24 | --×--");
    gtk_style_context_add_class(gtk_widget_get_style_context(app->size_badge), "bz-size-badge");
    gtk_label_set_xalign(GTK_LABEL(app->size_badge), 0.5f);
    update_size_badge_min_width(app);
    gtk_box_pack_end(GTK_BOX(status_row), app->size_badge, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root), status_row, FALSE, FALSE, 0);

    apply_app_icon(GTK_WINDOW(app->window));
    apply_ui_language(app);
    g_signal_connect(app->window, "size-allocate", G_CALLBACK(on_win_size_alloc), app);
    g_signal_connect(app->window, "configure-event", G_CALLBACK(on_win_configure), app);
    g_signal_connect(app->paned, "notify::position", G_CALLBACK(on_paned_pos_notify), app);
    g_signal_connect(app->notebook, "switch-page", G_CALLBACK(on_nb_switch_page), app);
    schedule_size_update(app);
    gtk_widget_show_all(app->window);
    setup_sidebar_overlay(app);
    gtk_widget_hide(app->broadcast_bar);
}

int main(int argc, char **argv)
{
    /* Force X11 backend before GTK init (required for GtkSocket/GtkPlug) */
    g_setenv("GDK_BACKEND", "x11", FALSE);
    g_setenv("GTK_OVERLAY_SCROLLING", "0", FALSE);

    AppState app = { 0 };
    GOptionEntry entries[] = {
        { "putty", 0, 0, G_OPTION_ARG_STRING, &app.cli_putty, "putty 실행 파일 경로", "PATH" },
        { "pscp",  0, 0, G_OPTION_ARG_STRING, &app.cli_pscp,  "pscp 실행 파일 경로",  "PATH" },
        { "lang",  0, 0, G_OPTION_ARG_STRING, &app.cli_lang,  "UI language (ko|en)", "LANG" },
        { "debug", 0, 0, G_OPTION_ARG_NONE,   &app.debug,     "Keep child stderr output", NULL },
        { NULL }
    };

    GError *err = NULL;
    if (!gtk_init_with_args(&argc, &argv, "- bzPuTTY (native GTK3)", entries, NULL, &err)) {
        fprintf(stderr, "초기화 오류: %s\n", err ? err->message : "unknown");
        g_clear_error(&err);
        return 1;
    }

    app.tabs = g_hash_table_new(g_direct_hash, g_direct_equal);
    app.reap_pids = g_array_new(FALSE, FALSE, sizeof(GPid));
    app.putty_sessions = g_ptr_array_new_with_free_func(free_putty_sess);
    app.session_host_map = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, g_free);
    app.bookmarks = g_ptr_array_new_with_free_func(free_bookmark);
    app.xdotool_bin = g_find_program_in_path("xdotool");
    app.max_tabs = BZ_MAX_TABS_DEFAULT;
    {
        const char *mt = g_getenv("BZPUTTY_MAX_TABS");
        int v = mt ? atoi(mt) : 0;
        if (v >= 1 && v <= BZ_MAX_TABS_LIMIT) app.max_tabs = v;
    }

    load_settings(&app);
    resolve_ui_lang(&app);
    refresh_bin_paths(&app);
    load_bookmarks(&app);

    build_ui(&app);
    refresh_sessions(&app);
    app.reap_timer_id = g_timeout_add(500, on_reap_timer, &app);

    if (!is_exec_file(app.putty_bin)) {
        show_bin_error_dialog(
            &app,
            TR(&app, "putty 실행 파일을 자동으로 찾지 못했습니다", "Could not find the putty executable automatically"),
            TR(&app, "경로 설정 창에서 putty(및 pscp) 바이너리 위치를 직접 지정해 주세요.",
                     "Set the putty (and pscp) binary locations in the Paths dialog."));
    }

    gtk_main();

    if (app.reap_timer_id) g_source_remove(app.reap_timer_id);
    g_hash_table_destroy(app.tabs);
    g_array_free(app.reap_pids, TRUE);
    g_ptr_array_free(app.putty_sessions, TRUE);
    g_hash_table_destroy(app.session_host_map);
    g_ptr_array_free(app.bookmarks, TRUE);
    g_free(app.cli_putty);
    g_free(app.cli_pscp);
    g_free(app.cfg_putty);
    g_free(app.cfg_pscp);
    g_free(app.putty_bin);
    g_free(app.pscp_bin);
    g_free(app.cli_lang);
    g_free(app.cfg_lang);
    g_free(app.ui_lang);
    g_free(app.xdotool_bin);
    return 0;
}