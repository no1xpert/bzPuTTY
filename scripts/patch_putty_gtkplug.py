#!/usr/bin/env python3
"""
[EN] Adds minimal bzputty hooks to the PuTTY 0.85 Unix GTK3 source: GtkPlug embedding
(PUTTY_PLUG_XID), title sync (PUTTY_EMIT_TITLE) and connection-error popup suppression
(PUTTY_NO_FATAL_POPUP). Without those environment variables PuTTY behaves exactly like
the original. Use --dry-run to preview and --revert to undo.

[KO] PuTTY 0.85 Unix GTK3 소스에 최소 GtkPlug 임베딩 훅을 추가하는 패치 스크립트.
- 창 생성 파일(main-gtk-application.c, main-gtk-simple.c): BZPUTTY_HOOK_CREATE
- 창 제목 파일(window.c): BZPUTTY_HOOK_TITLE (GTK_IS_PLUG 기반, 파일 간 전역 공유 불필요)
- 연결 치명 오류 팝업 억제(window.c): PUTTY_NO_FATAL_POPUP=1 일 때만 팝업 대신
  stdout 으로 "BZ_FATAL:<메시지>" 를 출력하고 창을 닫음
- PUTTY_PLUG_XID / PUTTY_NO_FATAL_POPUP 환경변수가 없을 때는 기존 PuTTY와 100% 동일하게 동작
"""

import argparse
import re
import shutil
import sys
from pathlib import Path

PLUG_HEADER_NAME = "bzputty_plug.h"

PLUG_HEADER_CONTENT = r'''#ifndef BZPUTTY_PLUG_H
#define BZPUTTY_PLUG_H

/*
 * Minimal XEmbed (GtkPlug) wrapper for PuTTY 0.8x GTK3 frontend.
 * - Define BZPUTTY_HOOK_CREATE in main-gtk-application.c / main-gtk-simple.c
 * - Define BZPUTTY_HOOK_TITLE  in window.c
 */

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <gtk/gtk.h>

#ifdef GDK_WINDOWING_X11
#include <gdk/gdkx.h>
#include <gtk/gtkx.h>
#endif

#ifdef BZPUTTY_HOOK_CREATE

static gboolean bzputty_plug_attempted = FALSE;

G_GNUC_UNUSED
static unsigned long bzputty_parse_plug_xid(void)
{
    const char *env = g_getenv("PUTTY_PLUG_XID");
    char *end = NULL;
    unsigned long xid;

    if (!env || env[0] == '\0')
        return 0;

    errno = 0;
    xid = strtoul(env, &end, 0);
    if (errno != 0 || end == env || *end != '\0' || xid == 0) {
        fprintf(stderr, "bzputty: invalid PUTTY_PLUG_XID='%s'\n", env);
        return 0;
    }
    return xid;
}

#ifdef GDK_WINDOWING_X11
G_GNUC_UNUSED
static void bzputty_on_plug_realize(GtkWidget *widget, gpointer user_data)
{
    GdkWindow *gwin;
    (void)user_data;

    gwin = gtk_widget_get_window(widget);
    if (gwin && GDK_IS_X11_WINDOW(gwin)) {
        fprintf(stdout, "BZ_PLUG_XID:%lu\n",
                (unsigned long)gdk_x11_window_get_xid(gwin));
        fflush(stdout);
        if (ferror(stdout))
            clearerr(stdout);
    }
}
#endif

G_GNUC_UNUSED
static GtkWidget *bzputty_create_plug_if_requested(void)
{
    unsigned long xid;

    if (bzputty_plug_attempted)
        return NULL;
    bzputty_plug_attempted = TRUE;

    xid = bzputty_parse_plug_xid();
    if (xid == 0)
        return NULL;

#ifdef GDK_WINDOWING_X11
    {
        GdkDisplay *display = gdk_display_get_default();
        if (display && GDK_IS_X11_DISPLAY(display)) {
            GtkWidget *plug = gtk_plug_new((Window)xid);
            if (plug != NULL) {
                g_signal_connect(plug, "realize",
                                 G_CALLBACK(bzputty_on_plug_realize), NULL);
                return plug;
            }
        } else {
            fprintf(stderr,
                    "bzputty: PUTTY_PLUG_XID requires X11 display; "
                    "falling back to standalone window.\n");
        }
    }
#else
    fprintf(stderr,
            "bzputty: built without GDK_WINDOWING_X11; "
            "falling back to standalone window.\n");
#endif
    return NULL;
}

G_GNUC_UNUSED
static GtkWidget *bzputty_gtk_window_new(GtkWindowType type)
{
    if (type == GTK_WINDOW_TOPLEVEL) {
        GtkWidget *plug = bzputty_create_plug_if_requested();
        if (plug != NULL)
            return plug;
    }
    return gtk_window_new(type);
}

#define gtk_window_new bzputty_gtk_window_new

#if GTK_CHECK_VERSION(3, 4, 0)
G_GNUC_UNUSED
static GtkWidget *bzputty_gtk_application_window_new(GtkApplication *app)
{
    GtkWidget *plug = bzputty_create_plug_if_requested();
    if (plug != NULL) {
        if (app)
            gtk_application_add_window(app, GTK_WINDOW(plug));
        return plug;
    }
    return gtk_application_window_new(app);
}

G_GNUC_UNUSED
static void bzputty_gtk_application_window_set_show_menubar(
    GtkApplicationWindow *win, gboolean show_menubar)
{
    if (win && GTK_IS_APPLICATION_WINDOW(win)) {
        gtk_application_window_set_show_menubar(win, show_menubar);
    }
}

#define gtk_application_window_new bzputty_gtk_application_window_new
#define gtk_application_window_set_show_menubar \
    bzputty_gtk_application_window_set_show_menubar
#endif /* GTK_CHECK_VERSION(3, 4, 0) */

#endif /* BZPUTTY_HOOK_CREATE */

#ifdef BZPUTTY_HOOK_TITLE

static int bzputty_emit_title_flag = -1;

G_GNUC_UNUSED
static void bzputty_emit_title_line(const char *title)
{
    const char *p;

    if (bzputty_emit_title_flag == -1) {
        const char *env = g_getenv("PUTTY_EMIT_TITLE");
        bzputty_emit_title_flag = (env && strcmp(env, "1") == 0) ? 1 : 0;
    }
    if (!bzputty_emit_title_flag || !title)
        return;

    fputs("BZ_TITLE:", stdout);
    for (p = title; *p != '\0'; p++) {
        fputc((*p == '\n' || *p == '\r') ? ' ' : *p, stdout);
    }
    fputc('\n', stdout);
    fflush(stdout);
    if (ferror(stdout))
        clearerr(stdout);
}

G_GNUC_UNUSED
static void bzputty_gtk_window_set_title(GtkWindow *win, const char *title)
{
    gtk_window_set_title(win, title);
#ifdef GDK_WINDOWING_X11
    if (win && GTK_IS_PLUG(win)) {
        bzputty_emit_title_line(title);
    }
#endif
}

#define gtk_window_set_title bzputty_gtk_window_set_title

/*
 * PUTTY_NO_FATAL_POPUP=1: report a connection-fatal error to the parent as a
 * single "BZ_FATAL:<message>" line on stdout instead of showing a modal dialog.
 * Returns true when the popup was suppressed (caller must then tear down).
 */
G_GNUC_UNUSED
static bool bzputty_suppress_fatal_popup(const char *msg)
{
    const char *env = g_getenv("PUTTY_NO_FATAL_POPUP");
    const char *p;

    if (!env || strcmp(env, "1") != 0)
        return false;

    fputs("BZ_FATAL:", stdout);
    for (p = msg ? msg : ""; *p != '\0'; p++)
        fputc((*p == '\n' || *p == '\r') ? ' ' : *p, stdout);
    fputc('\n', stdout);
    fflush(stdout);
    if (ferror(stdout))
        clearerr(stdout);
    return true;
}

#endif /* BZPUTTY_HOOK_TITLE */

#endif /* BZPUTTY_PLUG_H */
'''

PATTERNS = {
    "gtk_window_new": re.compile(r"\bgtk_window_new\s*\("),
    "gtk_application_window_new": re.compile(r"\bgtk_application_window_new\s*\("),
    "gtk_window_set_title": re.compile(r"\bgtk_window_set_title\s*\("),
}

DECL_START_RE = re.compile(
    r"^(static|extern|typedef|struct|enum|union|const|void|int|char|bool|"
    r"unsigned|signed|size_t|ssize_t|gboolean|gint|guint|gchar|"
    r"GtkWidget|Gdk\w+|Pango\w+|Bool|G_DEFINE_\w+|G_GNUC_\w+)\b"
)


def scan_unix_dir(unix_dir: Path):
    findings = {}
    for c_file in sorted(unix_dir.glob("*.c")):
        text = c_file.read_text(encoding="utf-8", errors="replace")
        file_hits = {}
        for name, pat in PATTERNS.items():
            lines = [
                idx + 1
                for idx, line in enumerate(text.splitlines())
                if pat.search(line)
            ]
            if lines:
                file_hits[name] = lines
        if file_hits:
            findings[c_file] = file_hits
    return findings


def find_safe_insert_index(lines):
    depth = 0
    in_block_comment = False
    last_top_include_or_endif = None
    saw_any_include = False
    block_had_include = False

    for idx, raw in enumerate(lines):
        stripped = raw.strip()

        if in_block_comment:
            if "*/" in stripped:
                in_block_comment = False
            continue
        if stripped.startswith("/*") and "*/" not in stripped:
            in_block_comment = True
            continue
        if not stripped or stripped.startswith("//"):
            continue

        if re.match(r"^#\s*(if|ifdef|ifndef)\b", stripped):
            if depth == 0:
                block_had_include = False
            depth += 1
            continue
        if re.match(r"^#\s*endif\b", stripped):
            depth = max(0, depth - 1)
            if depth == 0 and block_had_include:
                last_top_include_or_endif = idx + 1
                block_had_include = False
            continue
        if re.match(r"^#\s*include\b", stripped):
            saw_any_include = True
            if depth == 0:
                last_top_include_or_endif = idx + 1
            else:
                block_had_include = True
            continue
        if stripped.startswith("#"):
            continue

        if depth == 0 and saw_any_include and DECL_START_RE.match(stripped):
            return (
                last_top_include_or_endif
                if last_top_include_or_endif is not None
                else idx
            )

    return last_top_include_or_endif


FATAL_FUNC_RE = re.compile(
    r"(static void gtk_seat_connection_fatal\(Seat \*seat, const char \*msg\)\s*\{\s*"
    r"GtkFrontend \*inst = container_of\(seat, GtkFrontend, seat\);\n)"
)
FATAL_MARK = "bzputty_suppress_fatal_popup("
FATAL_HOOK = (
    "    if (bzputty_suppress_fatal_popup(msg)) {\n"
    "        inst->exited = true;   /* suppress normal exit handling */\n"
    "        queue_toplevel_callback(connection_fatal_callback, inst);\n"
    "        queue_toplevel_callback(post_fatal_message_box_toplevel, inst);\n"
    "        return;\n"
    "    }\n"
)


def patch_fatal_popup(path: Path, dry_run: bool):
    """window.c 의 gtk_seat_connection_fatal() 에 팝업 억제 훅 삽입."""
    text = path.read_text(encoding="utf-8", errors="replace")
    if FATAL_MARK in text:
        print(f"  - unix/{path.name}: 팝업 억제 훅 이미 적용됨")
        return True
    m = FATAL_FUNC_RE.search(text)
    if not m:
        print(f"[오류] unix/{path.name}: gtk_seat_connection_fatal() 을 찾지 못했습니다.", file=sys.stderr)
        return False
    print(f"  - unix/{path.name}: gtk_seat_connection_fatal() 팝업 억제 훅 삽입")
    if dry_run:
        return True
    backup = path.with_suffix(path.suffix + ".orig")
    if not backup.exists():
        shutil.copy2(path, backup)
        print(f"[백업] unix/{backup.name}")
    path.write_text(text[: m.end()] + FATAL_HOOK + text[m.end():], encoding="utf-8")
    print(f"[패치 완료] unix/{path.name} (팝업 억제)")
    return True


def print_app_diagnostics(path: Path):
    text = path.read_text(encoding="utf-8", errors="replace")
    hits = []
    for idx, line in enumerate(text.splitlines(), 1):
        if "GTK_APPLICATION_WINDOW" in line or "gtk_application_new" in line:
            hits.append(f"    L{idx}: {line.strip()}")
    if hits:
        print(f"  [점검] unix/{path.name} GtkApplication 관련 라인:")
        for h in hits:
            print(h)


def main():
    parser = argparse.ArgumentParser(description="PuTTY 0.85 GTK3 GtkPlug 최소 패처")
    parser.add_argument("putty_src", help="PuTTY 소스 루트 경로 (예: ~/PuTTY/putty-0.85)")
    parser.add_argument("--dry-run", action="store_true", help="수정 없이 계획만 출력")
    parser.add_argument("--revert", action="store_true", help=".orig 백업으로 원복하고 헤더 삭제")
    args = parser.parse_args()

    src_dir = Path(args.putty_src).expanduser().resolve()
    unix_dir = src_dir / "unix"
    if not unix_dir.is_dir():
        print(f"[오류] unix/ 디렉터리를 찾을 수 없습니다: {unix_dir}", file=sys.stderr)
        return 1

    header_path = unix_dir / PLUG_HEADER_NAME

    if args.revert:
        reverted = False
        for orig in sorted(unix_dir.glob("*.c.orig")):
            target = orig.with_suffix("")
            shutil.move(str(orig), str(target))
            print(f"[원복] unix/{target.name} <- unix/{orig.name}")
            reverted = True
        if header_path.exists():
            header_path.unlink()
            print(f"[삭제] {header_path}")
            reverted = True
        if not reverted:
            print("[안내] 원복할 백업 파일이나 헤더가 없습니다.")
        return 0

    findings = scan_unix_dir(unix_dir)
    print("=== unix/*.c GTK 창 API 검색 결과 ===")
    if not findings:
        print("[오류] GTK 창 API 호출을 찾지 못했습니다.", file=sys.stderr)
        return 1
    for path, hits in findings.items():
        summary = ", ".join(f"{k}@L{v}" for k, v in hits.items())
        print(f"  - unix/{path.name}: {summary}")

    plan = {}
    for path, hits in findings.items():
        if ("gtk_window_new" in hits or "gtk_application_window_new" in hits) and (
            "dialog" not in path.name and "cfg" not in path.name
        ):
            plan.setdefault(path, set()).add("BZPUTTY_HOOK_CREATE")

    window_c = unix_dir / "window.c"
    if window_c in findings and "gtk_window_set_title" in findings[window_c]:
        plan.setdefault(window_c, set()).add("BZPUTTY_HOOK_TITLE")

    if not any("BZPUTTY_HOOK_CREATE" in m for m in plan.values()):
        print("[오류] 창 생성 대상 파일(main-gtk-*.c)을 찾지 못했습니다.", file=sys.stderr)
        return 2

    print("\n=== 패치 계획 ===")
    include_line = f'#include "{PLUG_HEADER_NAME}"'
    pending = []
    for path in sorted(plan):
        macros = sorted(plan[path])
        content = path.read_text(encoding="utf-8", errors="replace")
        if include_line in content:
            print(f"  - unix/{path.name}: 이미 적용됨 ({', '.join(macros)})")
        else:
            lines = content.splitlines(keepends=True)
            idx = find_safe_insert_index(lines)
            if idx is None:
                print(
                    f"[오류] unix/{path.name} 에서 안전한 #include 삽입 위치를 찾지 못했습니다.",
                    file=sys.stderr,
                )
                return 1
            print(f"  - unix/{path.name}: L{idx + 1} 삽입 ({', '.join(macros)})")
            pending.append((path, macros, lines, idx))
        if path.name == "main-gtk-application.c":
            print_app_diagnostics(path)

    has_title_hook = window_c.exists() and "BZPUTTY_HOOK_TITLE" in plan.get(window_c, set())
    if args.dry_run:
        if has_title_hook:
            patch_fatal_popup(window_c, True)
        print("\n(--dry-run 모드: 실제 파일은 변경하지 않았습니다.)")
        return 0

    header_path.write_text(PLUG_HEADER_CONTENT, encoding="utf-8")
    print(f"\n[생성/갱신] {header_path}")

    for path, macros, lines, idx in pending:
        backup = path.with_suffix(path.suffix + ".orig")
        if not backup.exists():
            shutil.copy2(path, backup)
            print(f"[백업] unix/{backup.name}")
        block = "\n" + "".join(f"#define {m}\n" for m in macros) + f"{include_line}\n"
        lines.insert(idx, block)
        path.write_text("".join(lines), encoding="utf-8")
        print(f"[패치 완료] unix/{path.name}")

    # include 삽입이 끝난 뒤에 함수 본문 훅을 적용 (먼저 쓰면 위 루프가 덮어씀)
    if has_title_hook and not patch_fatal_popup(window_c, False):
        return 3

    return 0


if __name__ == "__main__":
    sys.exit(main())
