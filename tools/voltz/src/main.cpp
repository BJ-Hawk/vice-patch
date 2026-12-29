// Voltz: shapes vibration effects and plays them on the pad, without the game. It runs the mod's own effect and player code
// (src/shared/effect.cpp and rumble.cpp of the repository). This file is the window: its input and its start.
#include "ui/panels.h"
#include <windowsx.h>
#include <dwmapi.h>
#include <shellapi.h>
#include "input/pads.h"

using namespace Gdiplus;
using namespace vp::voltz;

namespace {
ULONGLONG hovered;        // since when the mouse rests on g_hover
bool tipShown;
int pressed;              // the window button the mouse went down on

Hit* hitAt(PointF p) {
    for (size_t i = g_hits.size(); i-- > 0;)   // the last drawn is on top
        if (g_hits[i].r.Contains(p)) return &g_hits[i];
    return nullptr;
}
Hit* hitOf(int id) {
    for (Hit& h : g_hits)
        if (id && h.id == id) return &h;
    return nullptr;
}

void moveFocus(int by) {
    std::vector<int> ids;
    for (const Hit& h : g_hits)
        if (h.id && (g_menu < 0 || (h.id >= IdItem && h.id < IdMod))) ids.push_back(h.id);   // in a menu, its items only
    if (ids.empty()) return;
    auto at = std::find(ids.begin(), ids.end(), g_focus);
    int n = static_cast<int>(ids.size()), i = at == ids.end() ? (by > 0 ? -1 : 0) : static_cast<int>(at - ids.begin());
    g_focus = ids[((i + by) % n + n) % n];
}

void key(WPARAM k) {
    bool ctrl = GetKeyState(VK_CONTROL) < 0, shift = GetKeyState(VK_SHIFT) < 0;
    if (k == VK_ESCAPE && (g_menu >= 0 || g_over != Over::None)) {
        g_menu = -1;
        g_over = Over::None;
        repaint();
        return;
    }
    if (g_menu >= 0 && (k == VK_LEFT || k == VK_RIGHT)) {
        g_menu = (g_menu + (k == VK_RIGHT ? 1 : kMenus - 1)) % kMenus;
        g_focus = IdItem;
        g_keys = true;
        repaint();
        return;
    }
    if (g_menu < 0 && g_over == Over::None) {
        if (ctrl && shift && k == 'Z') { redo(); return; }
        if (shortcut(k, ctrl, shift)) { repaint(); return; }
    }
    Hit* focused = hitOf(g_focus);
    int step = k == VK_RIGHT || k == VK_UP ? 1 : k == VK_LEFT || k == VK_DOWN ? -1 : k == VK_PRIOR ? 10 : k == VK_NEXT ? -10 : 0;
    g_keys = true;
    if (k == VK_TAB) moveFocus(shift ? -1 : 1);
    else if (step && g_menu < 0 && focused && focused->nudge) focused->nudge(step);
    else if (k == VK_UP || k == VK_LEFT) moveFocus(-1);
    else if (k == VK_DOWN || k == VK_RIGHT) moveFocus(1);
    else if ((k == VK_RETURN || k == VK_SPACE) && focused && focused->press) {
        auto press = focused->press;
        press(PointF(focused->r.X + focused->r.Width / 2, focused->r.Y + focused->r.Height / 2));
    }
    repaint();
}

PointF place(LPARAM l) { return PointF(GET_X_LPARAM(l) / g_scale, GET_Y_LPARAM(l) / g_scale); }

// The window as a picture of that many pixels.
HBITMAP picture(HDC like, int w, int h) {
    HDC memory = CreateCompatibleDC(like);
    HBITMAP bitmap = CreateCompatibleBitmap(like, w, h);
    HGDIOBJ old = SelectObject(memory, bitmap);
    {
        Graphics g(memory);
        render(g, w, h);
        if (tipShown || g_keys) drawTip(g, w / g_scale, h / g_scale, hovered);
    }
    SelectObject(memory, old);
    DeleteDC(memory);
    return bitmap;
}

int frame(HWND h, int metric) { return GetSystemMetricsForDpi(metric, GetDpiForWindow(h)); }

// The size of the whole window that holds a client area of that many units. It has no caption of Windows's: the top is the client's.
SIZE outer(REAL w, REAL h, UINT dpi) {
    RECT r{0, 0, MulDiv(static_cast<int>(w), dpi, 96), MulDiv(static_cast<int>(h), dpi, 96)};
    AdjustWindowRectExForDpi(&r, WS_OVERLAPPEDWINDOW, FALSE, 0, dpi);
    return {r.right - r.left, r.bottom};
}

LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_NCCALCSIZE:
        if (w) {   // Windows keeps the sides and the bottom; the caption's room goes to the window's own title row
            RECT& r = reinterpret_cast<NCCALCSIZE_PARAMS*>(l)->rgrc[0];
            const LONG top = r.top;
            DefWindowProcW(h, m, w, l);
            // Maximized, the frame hangs off the screen, and the title row must not go with it.
            r.top = top + (IsZoomed(h) ? frame(h, SM_CYSIZEFRAME) + frame(h, SM_CXPADDEDBORDER) : 0);
            return 0;
        }
        break;
    case WM_NCHITTEST: {
        const LRESULT sides = DefWindowProcW(h, m, w, l);
        if (sides != HTCLIENT) return sides;
        POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
        ScreenToClient(h, &p);
        RECT client;
        GetClientRect(h, &client);
        const float scale = GetDpiForWindow(h) / 96.0f;
        const PointF at(p.x / scale, p.y / scale);
        const Hit* hit = hitAt(at);
        return titleHit(at.X, at.Y, client.right / scale, IsZoomed(h) != 0, hit && hit->id >= IdMenu && hit->id < IdMenu + kMenus);
    }
    case WM_NCMOUSEMOVE: {
        const int over = w == HTMINBUTTON || w == HTMAXBUTTON || w == HTCLOSE ? static_cast<int>(w) : 0;
        if (over != g_caption) { g_caption = over; repaint(); }
        TRACKMOUSEEVENT leave{sizeof leave, TME_LEAVE | TME_NONCLIENT, h, 0};
        TrackMouseEvent(&leave);
        break;
    }
    case WM_NCMOUSELEAVE:
        if (g_caption) { g_caption = 0; repaint(); }
        break;
    case WM_NCLBUTTONDOWN:
    case WM_NCLBUTTONDBLCLK:
        if (g_menu >= 0) { g_menu = -1; repaint(); }
        if (w == HTMINBUTTON || w == HTMAXBUTTON || w == HTCLOSE) {   // drawn here, so pressed here
            pressed = static_cast<int>(w);
            return 0;
        }
        break;
    case WM_NCLBUTTONUP:
        if (w == HTMINBUTTON || w == HTMAXBUTTON || w == HTCLOSE) {
            if (pressed == static_cast<int>(w))
                PostMessageW(h, WM_SYSCOMMAND, w == HTCLOSE ? SC_CLOSE : w == HTMINBUTTON ? SC_MINIMIZE : IsZoomed(h) ? SC_RESTORE : SC_MAXIMIZE, 0);
            pressed = 0;
            return 0;
        }
        break;
    case WM_ACTIVATE:
        g_active = LOWORD(w) != WA_INACTIVE;
        if (!g_active) g_menu = -1;
        repaint();
        break;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(h, &ps);
        RECT r;
        GetClientRect(h, &r);
        if (r.right > 0 && r.bottom > 0) {
            g_scale = GetDpiForWindow(h) / 96.0f;
            HBITMAP bitmap = picture(dc, r.right, r.bottom);
            HDC memory = CreateCompatibleDC(dc);
            HGDIOBJ old = SelectObject(memory, bitmap);
            BitBlt(dc, 0, 0, r.right, r.bottom, memory, 0, 0, SRCCOPY);
            SelectObject(memory, old);
            DeleteDC(memory);
            DeleteObject(bitmap);
            static std::wstring shown;
            if (title() != shown) SetWindowTextW(h, (shown = title()).c_str());
        }
        EndPaint(h, &ps);
        return 0;
    }
    case WM_ERASEBKGND: return 1;
    case WM_SIZE: repaint(); return 0;
    case WM_DPICHANGED: {
        const RECT* s = reinterpret_cast<const RECT*>(l);
        SetWindowPos(h, nullptr, s->left, s->top, s->right - s->left, s->bottom - s->top, SWP_NOZORDER | SWP_NOACTIVATE);
        repaint();
        return 0;
    }
    case WM_GETMINMAXINFO: {
        SIZE s = outer(kMinW, kMinH, GetDpiForWindow(h));
        reinterpret_cast<MINMAXINFO*>(l)->ptMinTrackSize = {s.cx, s.cy};
        return 0;
    }
    case WM_LBUTTONDOWN:
        tipShown = false;
        hovered = ~0ull;   // no tooltip until the mouse moves on
        if (Hit* hit = hitAt(place(l))) {
            g_keys = false;
            if (hit->id && (hit->id < IdMenu || hit->id >= IdMod)) g_focus = hit->id;
            auto press = hit->press;
            g_dragging = hit->drag;
            g_view = 0;
            SetCapture(h);
            if (press) press(place(l));
            repaint();
        }
        return 0;
    case WM_MOUSEMOVE:
        if (g_dragging) {
            auto drag = g_dragging;
            drag(place(l));
        } else {
            Hit* hit = hitAt(place(l));
            SetCursor(LoadCursorW(nullptr, !hit || !hit->drag ? IDC_ARROW : !hit->id && hit->r.Height <= 16 ? IDC_SIZENS : IDC_SIZEWE));
            int over = hit ? hit->id : 0;
            if (over != g_hover) {
                g_hover = over;
                hovered = GetTickCount64();
                tipShown = false;
                if (g_menu >= 0 && over >= IdMenu && over < IdMenu + kMenus) g_menu = over - IdMenu;   // sliding along the bar
                repaint();
            }
            TRACKMOUSEEVENT leave{sizeof leave, TME_LEAVE, h, 0};
            TrackMouseEvent(&leave);
        }
        return 0;
    case WM_MOUSELEAVE:
        g_hover = 0;
        tipShown = false;
        repaint();
        return 0;
    case WM_LBUTTONUP:
    case WM_CAPTURECHANGED:
        g_dragging = nullptr;
        if (m == WM_LBUTTONUP) ReleaseCapture();
        repaint();
        return 0;
    case WM_SETCURSOR:
        if (LOWORD(l) == HTCLIENT) return TRUE;   // set on each move
        break;
    case WM_MOUSEWHEEL: {
        POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
        ScreenToClient(h, &p);
        PointF at(p.x / g_scale, p.y / g_scale);
        RECT client;
        GetClientRect(h, &client);
        int turn = GET_WHEEL_DELTA_WPARAM(w) > 0 ? 1 : -1;
        Hit* hit = hitAt(at);
        // As in other editors, the wheel scrolls a panel; with Ctrl it changes the number under it.
        if (hit && hit->wheel) { auto nudge = hit->nudge; nudge(turn); }
        else if ((GET_KEYSTATE_WPARAM(w) & MK_CONTROL) && hit && hit->nudge) { auto nudge = hit->nudge; nudge(turn * 5); }
        else if (at.X > client.right / g_scale - kRightW) g_propScroll -= turn * 40;
        else if (at.X < kLeftW) g_fileScroll -= turn;
        repaint();
        return 0;
    }
    case WM_KEYDOWN:
        if ((w == VK_SPACE) && (l & (1 << 30))) return 0;   // held: once is enough
        key(w);
        return 0;
    case WM_SYSCOMMAND:
        if ((w & 0xFFF0) == SC_KEYMENU && !l && g_over == Over::None) {   // Alt or F10 alone: the menu bar
            g_menu = g_menu < 0 ? 0 : -1;
            g_focus = IdItem;
            g_keys = true;
            repaint();
            return 0;
        }
        break;
    case WM_TIMER: {
        pollPads();
        ULONGLONG now = GetTickCount64();
        static int shown;   // the second on the countdown
        tick(now);
        const int counting = secondsLeft(now) * 1000 + secondsToNext(now);
        if (counting != shown) { shown = counting; repaint(); }
        static bool playing;
        if (playing || now < g_playEnd) repaint();   // the playhead, and once more to take it away
        playing = now < g_playEnd;
        static bool held;   // Play and Stop change places
        if (held != inPlay(now)) { held = !held; repaint(); }
        if (!tipShown && g_hover && !g_dragging && hovered != ~0ull && now - hovered >= 500) { tipShown = true; repaint(); }
        if (g_message != Text::Count && now > g_messageUntil) { g_message = Text::Count; repaint(); }
        return 0;
    }
    case WM_INPUT: rawInput(reinterpret_cast<HRAWINPUT>(l)); break;
    case WM_DESTROY:
        stop();
        vp::rumble::finish();   // no motor is left running behind a closed window
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

// Draws the window into a file, for the documentation and for looking at each language.
bool shot(const wchar_t* path) {
    HDC screen = GetDC(nullptr);
    HBITMAP drawn = picture(screen, static_cast<int>(kStartW), static_cast<int>(kStartH));
    ReleaseDC(nullptr, screen);
    const CLSID png = {0x557cf406, 0x1a04, 0x11d3, {0x9a, 0x73, 0x00, 0x00, 0xf8, 0x1e, 0xf3, 0x2e}};
    bool ok = Bitmap(drawn, nullptr).Save(path, &png) == Ok;
    DeleteObject(drawn);
    return ok;
}
}  // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int shown) {
    GdiplusStartupInput startup;
    ULONG_PTR gdiplus;
    GdiplusStartup(&gdiplus, &startup, nullptr);

    findFolders();
    loadSettings();

    // --lang <code> picks the language for this run; --shot <file.png> draws the window into a picture and leaves.
    const wchar_t* file = nullptr;
    int argc = 0;
    wchar_t** argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    for (int i = 1; argv && i + 1 < argc; i++) {
        if (!wcscmp(argv[i], L"--lang")) g_lang = languageFor(argv[++i]);
        else if (!wcscmp(argv[i], L"--shot")) file = argv[++i];
    }

    loadTable();
    listFiles();
    g_doc.slot[0] = g_doc.slot[1] = {g_table[1], 1, L""};
    detect();
    if (file) return shot(file) ? 0 : 1;

    WNDCLASSEXW wc{sizeof wc};
    wc.lpfnWndProc = proc;
    wc.hInstance = instance;
    wc.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(1));
    wc.hIconSm = static_cast<HICON>(LoadImageW(instance, MAKEINTRESOURCEW(1), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), 0));
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = L"Voltz";
    RegisterClassExW(&wc);

    RECT work{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    SIZE want = outer(kStartW, kStartH, GetDpiForSystem());
    int w = min<int>(want.cx, work.right - work.left), hgt = min<int>(want.cy, work.bottom - work.top);
    g_window = CreateWindowExW(0, wc.lpszClassName, title().c_str(), WS_OVERLAPPEDWINDOW, work.left + (work.right - work.left - w) / 2,
                               work.top + (work.bottom - work.top - hgt) / 2, w, hgt, nullptr, nullptr, instance, nullptr);
    SetWindowPos(g_window, nullptr, 0, 0, 0, 0, SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER);   // takes the caption away
    BOOL dark = TRUE;
    DwmSetWindowAttribute(g_window, 20 /* DWMWA_USE_IMMERSIVE_DARK_MODE */, &dark, sizeof dark);

    RAWINPUTDEVICE pad{1, 5, 0, g_window};
    RegisterRawInputDevices(&pad, 1, sizeof pad);
    SetTimer(g_window, 1, 30, nullptr);
    ShowWindow(g_window, shown);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    GdiplusShutdown(gdiplus);
    return 0;
}
