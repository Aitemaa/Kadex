# Klio Pad — PRD v2: Native Rust Notepad & Sticky Notes (Windows + Linux / Wayland / Niri)

## 1. Product Overview

**Klio Pad** *(CLI: `klio`, formerly Kadex — named after Clio, Muse of chronicles & writing, **K** in the **K·A·R·E·L·I** suite)* is a single-binary, zero-bloat, native Rust Notepad & Sticky Notes application with a shared platform-agnostic core and thin native OS frontends:
- **Windows:** Pure Win32 + `MSFTEDIT_CLASS` (RichEdit) + GDI + DWM — no WebView2, no XAML, no GPU context.
- **Linux (Wayland / Niri):** Pure native Wayland (`wl_shm` software rendering + Pango/Cairo + `xkbcommon`, zero XWayland, zero GPU context) designed as a first-class citizen in scrollable-tiling compositors via distinct `app_id`s (`klio.sticky` / `klio.editor`), instant CLI-over-Unix-socket IPC, and optional `zwlr_layer_shell_v1` overlay scratchpad mode.

## 2. Hard Performance & Footprint Budgets

| Metric | Windows Target (MVP / Stretch) | Linux / Wayland Target (MVP / Stretch) |
| :--- | :--- | :--- |
| **Private RAM (1 note)** | ≤ 6 MB / ≤ 3 MB | ≤ 10 MB / ≤ 5 MB |
| **Private RAM (5 sticky notes)** | ≤ 12 MB / ≤ 6 MB | ≤ 16 MB / ≤ 8 MB |
| **Binary Size** | ≤ 250 KB / ≤ 128 KB | ≤ 350 KB / ≤ 200 KB *(dynamically linked to OS libs)* |
| **Cold Start to Caret** | < 30 ms / < 15 ms | < 25 ms / < 15 ms |
| **Idle CPU Usage** | 0.0% | 0.0% |
| **Display Protocol** | Native Win32 + DWM | Native Wayland (zero XWayland) |

## 3. Workspace Architecture

```text
klio/
├── crates/
│   ├── core/          # 100% OS-agnostic, zero external deps (klio-core)
│   │   ├── buffer.rs  # UTF-8 gap buffer + multi-level undo/redo + checkbox toggle
│   │   ├── storage.rs # UTF-8/UTF-16/EOL detection, atomic save, notes/archive, portable.ini
│   │   ├── config.rs  # Hand-rolled INI parser/writer + 6 dark/light palettes (K·A·R·E·L·I suite design tokens)
│   │   ├── icons.rs   # Lucide-style stroked icon paths (24 grid), shared by both frontends
│   │   ├── search.rs  # Plain-text case-sensitive/insensitive Find & Replace
│   │   └── ipc.rs     # Cross-platform line-based IPC protocol
│   ├── platform-wl/   # Pure Wayland (wl_shm + xdg-shell + xdg-decoration + fractional-scale + viewporter + primary-selection + text-input-v3 + wlr-layer-shell + Pango/Cairo)
│   └── platform-win/  # Pure Win32 (windows-sys + Msftedit.dll + GDI + DWM + Named Mutex + WM_COPYDATA + Tray + Global Hotkey)
├── packaging/
│   ├── arch/PKGBUILD
│   ├── niri/klio.kdl
│   ├── windows/klio.iss
│   └── klio.desktop
└── src/main.rs        # Thin CLI dispatcher + single-instance entrypoint
```

## 4. CLI & IPC Interface

- `klio` — show existing sticky notes (or create one)
- `klio <file>` — open a plain-text file in File Mode (`klio.editor`)
- `klio new` — spawn a new sticky note (`klio.sticky`)
- `klio toggle` — show/hide all sticky notes
- `klio hide` — hide all sticky notes
- `klio list` — print `id\tfirst line` to stdout (for `fuzzel --dmenu` / `rofi` / `walker`)
- `klio open <id>` — open/focus a specific sticky note
- `klio overlay` — toggle centered `zwlr_layer_shell_v1` overlay scratchpad
- `klio quit` — flush dirty notes atomically and exit daemon

## 5. Visual Design (K·A·R·E·L·I suite)

Klio Pad belongs to the **K·A·R·E·L·I** suite (alongside **Argus Snap**, **Rhea Reel**, **Enki Darkroom**, **Lyra Audio**, and **Iris Loupe**) and shares its design system:

- **Palettes:** 6 palettes x dark/light, indexed `0..5` (stored as `palette = N`, indices never change meaning): **Graphite** (suite neutral tokens verbatim), **Amber**, **Sage**, **Cobalt**, **Rose**, **Iris** (same lightness steps with a faint hue wash; body text >= 7:1, secondary text >= 4.5:1 in every palette). Note body = suite `panel`, header/status bar = `surface`, hover = `surface_2`, hairlines = `line`.
- **Caret and selection:** caret is suite red `#E8262D` in every palette; selection is `lit` at alpha 56 (dark) / 40 (light).
- **Chrome typography:** Archivo Medium (SIL OFL 1.1, Latin subset, ~23 KB) is embedded and used for header title, find bar and status bar only. Note text keeps the user's `font_family` / `font_size` (default `monospace`, `Consolas` on Windows). Linux registers the font with fontconfig for this process only (written once to `$XDG_RUNTIME_DIR/klio/`); Windows uses `AddFontMemResourceEx`. If loading fails, the UI falls back to the system sans-serif (Segoe UI on Windows).
- **Chrome:** 28 px header (`surface`, 1 px `line` bottom border), 24 px icon buttons (radius 7, hover `surface_2`, danger hover = red tint + `red_text`, active/pinned = `lit` fill), stroked lucide icons (stroke 2/24, round caps), palette dot = accent fill with a `line_strong` ring. The Wayland overlay is a `panel` card, radius 20, with a soft shadow.
- **Binary size:** the design system costs about +31 KB on Linux (embedded font, icon paths, shadow/clip helpers): ~517 KB for the stable release build (was ~486 KB). The stable build was already above the 350 KB MVP budget in section 2; the nightly `build-std` build remains the route to it.
