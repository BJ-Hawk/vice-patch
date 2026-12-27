// The window's messages, on a window that is never shown: mouse, wheel, keys, the title row; and the program's start with --shot.
#define wWinMain voltz_main
#include "main.cpp"
#undef wWinMain
#include <cstring>
#include "check.h"

using vp::rumble::code;

static HWND window;

// The drawing that WM_PAINT would do: it is what notes where the controls are.
static void draw() {
    RECT r;
    GetClientRect(window, &r);
    HDC screen = GetDC(nullptr);
    g_scale = GetDpiForWindow(window) / 96.0f;
    DeleteObject(picture(screen, r.right, r.bottom));
    ReleaseDC(nullptr, screen);
}
static LRESULT send(UINT m, WPARAM w = 0, LPARAM l = 0) { return SendMessageW(window, m, w, l); }
static LPARAM client(PointF p) { return MAKELPARAM(static_cast<int>(p.X * g_scale), static_cast<int>(p.Y * g_scale)); }
static LPARAM screen(PointF p) {
    POINT at{static_cast<LONG>(p.X * g_scale), static_cast<LONG>(p.Y * g_scale)};
    ClientToScreen(window, &at);
    return MAKELPARAM(at.x, at.y);
}
static PointF middle(const RectF& r) { return PointF(r.X + r.Width / 2, r.Y + r.Height / 2); }
static void click(int id) {
    draw();
    const Hit* h = hitOf(id);
    CHECK(h && h->r.Height > 0);
    if (!h) return;
    const LPARAM at = client(middle(h->r));
    send(WM_LBUTTONDOWN, MK_LBUTTON, at);
    send(WM_LBUTTONUP, 0, at);
}
static void tap(WPARAM k, bool ctrl = false, bool shift = false) {
    draw();
    BYTE keys[256] = {};
    if (ctrl) keys[VK_CONTROL] = 0x80;
    if (shift) keys[VK_SHIFT] = 0x80;
    SetKeyboardState(keys);
    send(WM_KEYDOWN, k, 1);
    std::memset(keys, 0, sizeof keys);
    SetKeyboardState(keys);
}
static bool posted(UINT m, WPARAM w) {
    MSG msg;
    return PeekMessageW(&msg, window, m, m, PM_REMOVE) && msg.wParam == w;
}
static void reset() {
    g_history = History();
    g_doc = Doc();
    g_doc.slot[0] = g_doc.slot[1] = {g_table[1], 1, L""};
    g_over = Over::None;
    g_menu = -1;
    g_focus = g_hover = 0;
    g_keys = false;
    g_fileScroll = g_propScroll = 0;
    g_message = Text::Count;
}

static void frameAndTitle() {
    RECT outside;
    GetWindowRect(window, &outside);
    POINT top{};
    ClientToScreen(window, &top);
    CHECK(top.y == outside.top);   // no caption of Windows's: the title row is the window's own

    MINMAXINFO info{};
    send(WM_GETMINMAXINFO, 0, reinterpret_cast<LPARAM>(&info));
    const SIZE least = outer(kMinW, kMinH, GetDpiForWindow(window));
    CHECK(info.ptMinTrackSize.x == least.cx && info.ptMinTrackSize.y == least.cy);

    reset();
    draw();
    RECT r;
    GetClientRect(window, &r);
    const float w = r.right / g_scale;
    const PointF menuAt = middle(hitOf(IdMenu)->r);
    CHECK(send(WM_NCHITTEST, 0, screen(PointF(w / 2, 17))) == HTCAPTION);
    CHECK(send(WM_NCHITTEST, 0, screen(menuAt)) == HTCLIENT);
    CHECK(send(WM_NCHITTEST, 0, screen(PointF(w - 20, 17))) == HTCLOSE);
    CHECK(send(WM_NCHITTEST, 0, screen(PointF(w - 66, 17))) == HTMAXBUTTON);
    CHECK(send(WM_NCHITTEST, 0, screen(PointF(w - 112, 17))) == HTMINBUTTON);
    CHECK(send(WM_NCHITTEST, 0, screen(PointF(w / 2, 200))) == HTCLIENT);
    CHECK(send(WM_NCHITTEST, 0, screen(PointF(w / 2, 1))) == HTTOP);

    send(WM_NCMOUSEMOVE, HTCLOSE);
    CHECK(g_caption == HTCLOSE);
    send(WM_NCMOUSEMOVE, HTCAPTION);
    CHECK(g_caption == 0);
    send(WM_NCMOUSEMOVE, HTMINBUTTON);
    send(WM_NCMOUSELEAVE);
    CHECK(g_caption == 0);

    // Pressed and let go on the same button, as Windows's own.
    const struct { WPARAM button, command; } each[] = {{HTCLOSE, SC_CLOSE}, {HTMINBUTTON, SC_MINIMIZE}, {HTMAXBUTTON, SC_MAXIMIZE}};
    for (const auto& one : each) {
        send(WM_NCLBUTTONDOWN, one.button);
        send(WM_NCLBUTTONUP, one.button);
        CHECK(posted(WM_SYSCOMMAND, one.command));
    }
    send(WM_NCLBUTTONDOWN, HTMINBUTTON);
    send(WM_NCLBUTTONUP, HTCLOSE);
    MSG msg;
    CHECK(!PeekMessageW(&msg, window, WM_SYSCOMMAND, WM_SYSCOMMAND, PM_REMOVE));

    g_menu = 1;
    send(WM_NCLBUTTONDOWN, HTCAPTION + 100);   // outside the client area
    CHECK(g_menu == -1);
    g_menu = 1;
    send(WM_ACTIVATE, WA_INACTIVE);
    CHECK(!g_active && g_menu == -1);
    send(WM_ACTIVATE, WA_ACTIVE);
    CHECK(g_active);
}

static void mouse() {
    reset();
    click(IdMenu);
    CHECK(g_menu == 0);
    draw();
    send(WM_MOUSEMOVE, 0, client(middle(hitOf(IdMenu + 2)->r)));
    CHECK(g_menu == 2 && g_hover == IdMenu + 2);   // sliding along the bar
    send(WM_LBUTTONDOWN, MK_LBUTTON, client(PointF(600, 500)));
    send(WM_LBUTTONUP, 0, client(PointF(600, 500)));
    CHECK(g_menu == -1);
    send(WM_MOUSELEAVE);
    CHECK(g_hover == 0);

    click(IdA + 1);
    CHECK(g_doc.ab == 1);
    click(IdA);
    click(IdMod + 3);
    CHECK(slot().origin == 3);
    CHECK(send(WM_SETCURSOR, reinterpret_cast<WPARAM>(window), MAKELPARAM(HTCLIENT, WM_MOUSEMOVE)) == TRUE);

    // A point of the timeline, dragged by the messages: the drag outlives the drawing that made it.
    reset();
    current() = Effect().ms(200).both(50);
    draw();
    PointF point{};
    for (const Hit& h : g_hits)
        if (!h.id && h.drag && h.r.Width == 16 && h.r.Height == 16) { point = middle(h.r); break; }
    send(WM_LBUTTONDOWN, MK_LBUTTON, client(point));
    CHECK(g_dragging != nullptr);
    draw();
    send(WM_MOUSEMOVE, MK_LBUTTON, client(point));
    CHECK(part().left[0] >= 49 && part().left[0] <= 51);
    send(WM_MOUSEMOVE, MK_LBUTTON, client(PointF(point.X, point.Y - 20)));
    CHECK(part().left[0] > 51 && part().left[0] < 100 && part().right[0] == 50);
    send(WM_LBUTTONUP, 0, client(point));
    CHECK(g_dragging == nullptr);
    const int left = part().left[0];
    send(WM_MOUSEMOVE, 0, client(PointF(point.X, point.Y + 50)));
    CHECK(part().left[0] == left);   // let go

    draw();
    send(WM_LBUTTONDOWN, MK_LBUTTON, client(point));
    send(WM_CAPTURECHANGED);
    CHECK(g_dragging == nullptr);
    send(WM_LBUTTONUP);
}

static void wheel() {
    reset();
    draw();
    RECT r;
    GetClientRect(window, &r);
    const float w = r.right / g_scale;
    const WPARAM down = MAKEWPARAM(0, -WHEEL_DELTA), up = MAKEWPARAM(0, WHEEL_DELTA);
    send(WM_MOUSEWHEEL, down, screen(PointF(w - 100, 300)));
    CHECK(g_propScroll == 40);
    send(WM_MOUSEWHEEL, up, screen(PointF(w - 100, 300)));
    CHECK(g_propScroll == 0);
    send(WM_MOUSEWHEEL, down, screen(PointF(100, 300)));
    CHECK(g_fileScroll == 1);
    draw();
    CHECK(g_fileScroll == 0);   // nothing to scroll to
    const PointF field = middle(hitOf(IdField)->r);
    const int before = part().left[0];
    send(WM_MOUSEWHEEL, MAKEWPARAM(MK_CONTROL, WHEEL_DELTA), screen(field));
    CHECK(part().left[0] == before + 5);

    // Over a long line of code the wheel scrolls it, and so do the arrows when the keyboard is on it.
    reset();
    for (int i = 0; i < 11; i++) addPart();
    draw();
    const PointF box = middle(hitOf(IdLine)->r);
    send(WM_MOUSEWHEEL, down, screen(box));
    CHECK(g_lineScroll == 1 && g_propScroll == 0);
    send(WM_MOUSEWHEEL, up, screen(box));
    CHECK(g_lineScroll == 0);
    draw();
    send(WM_LBUTTONDOWN, MK_LBUTTON, client(box));
    send(WM_LBUTTONUP, 0, client(box));
    CHECK(g_focus == IdLine);
    tap(VK_DOWN);
    CHECK(g_lineScroll == 1 && g_focus == IdLine);
    tap(VK_UP);
    CHECK(g_lineScroll == 0);
}

static void keyboard() {
    reset();
    tap('X');
    CHECK(g_doc.ab == 1);
    tap('X');
    tap(VK_INSERT);
    CHECK(current().parts.size() == 2);
    tap('Z', true);
    CHECK(current().parts.size() == 1);
    tap('Y', true);
    CHECK(current().parts.size() == 2);
    tap('Z', true);
    tap('Z', true, true);
    CHECK(current().parts.size() == 2);
    tap(VK_DELETE);
    CHECK(current().parts.size() == 1);

    tap(VK_F1);
    CHECK(g_over == Over::Keys);
    tap(VK_INSERT);
    CHECK(current().parts.size() == 1);   // a dialog keeps the commands away
    tap(VK_ESCAPE);
    CHECK(g_over == Over::None);

    g_message = Text::Count;
    send(WM_KEYDOWN, VK_SPACE, 1 << 30);   // held down
    CHECK(g_message == Text::Count);
    tap(VK_SPACE);
    CHECK(g_message == Text::NoPad);

    // The menus, from the keyboard alone.
    reset();
    send(WM_SYSCOMMAND, SC_KEYMENU, 0);
    CHECK(g_menu == 0 && g_focus == IdItem && g_keys);
    tap(VK_RIGHT);
    CHECK(g_menu == 1);
    tap(VK_LEFT);
    tap(VK_LEFT);
    CHECK(g_menu == kMenus - 1);
    tap(VK_DOWN);
    CHECK(g_focus == IdItem + 1);
    tap(VK_DOWN);
    CHECK(g_focus == IdItem);   // around
    tap(VK_UP);
    CHECK(g_focus == IdItem + 1);
    tap(VK_UP);
    tap(VK_RETURN);
    CHECK(g_menu == -1 && g_over == Over::Keys);
    tap(VK_ESCAPE);
    send(WM_SYSCOMMAND, SC_KEYMENU, 0);
    send(WM_SYSCOMMAND, SC_KEYMENU, 0);
    CHECK(g_menu == -1);
    send(WM_SYSCOMMAND, SC_KEYMENU, 0);
    tap(VK_ESCAPE);
    CHECK(g_menu == -1);

    // Tab goes over every control and comes back; the arrows change a field; Enter presses.
    reset();
    draw();
    std::vector<int> ids;
    for (const Hit& h : g_hits)
        if (h.id) ids.push_back(h.id);
    for (size_t i = 0; i < ids.size(); i++) {
        tap(VK_TAB);
        CHECK(g_focus == ids[i]);
    }
    tap(VK_TAB);
    CHECK(g_focus == ids.front());
    tap(VK_TAB, false, true);
    CHECK(g_focus == ids.back());

    g_focus = IdField;
    g_keys = true;
    const int before = part().left[0];
    tap(VK_RIGHT);
    CHECK(part().left[0] == before + 1);
    tap(VK_DOWN);
    CHECK(part().left[0] == before);
    tap(VK_PRIOR);
    CHECK(part().left[0] == before + 10);
    tap(VK_NEXT);
    CHECK(part().left[0] == before);
    g_focus = IdA + 1;
    tap(VK_RETURN);
    CHECK(g_doc.ab == 1);
}

static void rest() {
    // The wait before Play ends on the timer. The effect has no strength: with a pad plugged in, no motor runs.
    reset();
    g_waits = true;
    g_wait = 3;
    current() = Effect().ms(20);
    tap(VK_SPACE);
    CHECK(g_countUntil);
    tap(VK_ESCAPE);
    CHECK(!g_countUntil);   // Esc calls it off
    tap(VK_SPACE);
    g_countUntil = GetTickCount64();
    send(WM_TIMER, 1);
    CHECK(!g_countUntil);
    g_waits = false;
    stop();
    vp::voltz::g_pad = Pad::None;

    reset();
    draw();
    RECT to{20, 30, 1220, 730};
    send(WM_DPICHANGED, MAKEWPARAM(96, 96), reinterpret_cast<LPARAM>(&to));
    RECT got;
    GetWindowRect(window, &got);
    CHECK(got.left == 20 && got.top == 30);
    CHECK(send(WM_ERASEBKGND) == 1);
    send(WM_PAINT);
    send(WM_SIZE);

    // The timer: the tooltip after a rest, and a message that goes. It also looks for a pad, so it comes after everything that plays.
    draw();
    g_hover = IdUndo;
    hovered = GetTickCount64() - 1000;
    tipShown = false;
    g_message = Text::Saved;
    g_messageUntil = GetTickCount64() - 1;
    send(WM_TIMER, 1);
    CHECK(tipShown && g_message == Text::Count);
    draw();
    send(WM_LBUTTONDOWN, MK_LBUTTON, client(PointF(600, 20)));
    send(WM_LBUTTONUP, 0, client(PointF(600, 20)));
    send(WM_TIMER, 1);
    CHECK(!tipShown);   // not until the mouse moves on
    vp::voltz::g_pad = Pad::None;
}

// The program started as from a command line, to draw itself into a file.
static int started(const std::wstring& arguments) {
    wchar_t exe[MAX_PATH];
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring line = L"\"" + std::wstring(exe) + L"\" " + arguments;
    STARTUPINFOW si{sizeof si};
    PROCESS_INFORMATION pi{};
    if (!CreateProcessW(exe, &line[0], nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) return -1;
    DWORD result = static_cast<DWORD>(-1);
    if (WaitForSingleObject(pi.hProcess, 30000) == WAIT_OBJECT_0) GetExitCodeProcess(pi.hProcess, &result);
    else TerminateProcess(pi.hProcess, 1);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return static_cast<int>(result);
}

static void shots() {
    const std::wstring dir = scratch(L"shots");
    for (const wchar_t* language : {L"en-US", L"pt-BR", L"ko-KR", L"xx"}) {
        const std::wstring file = dir + L"\\" + language + L".png";
        CHECK(started(L"--lang " + std::wstring(language) + L" --shot \"" + file + L"\"") == 0);
        const std::string png = get(file);
        CHECK(png.size() > 10000 && !png.compare(0, 8, "\x89PNG\r\n\x1a\n", 8));
        auto size = [&](size_t at) {
            int v = 0;
            for (size_t i = at; i < at + 4 && i < png.size(); i++) v = v << 8 | static_cast<unsigned char>(png[i]);
            return v;
        };
        CHECK(size(16) == static_cast<int>(kStartW) && size(20) == static_cast<int>(kStartH));
    }
    CHECK(started(L"--shot \"" + dir + L"\\no such folder\\x.png\"") == 1);
}

int wmain(int argc, wchar_t** argv) {
    for (int i = 1; i < argc; i++)
        if (!wcscmp(argv[i], L"--shot")) return voltz_main(GetModuleHandleW(nullptr), nullptr, nullptr, SW_HIDE);

    GdiplusStartupInput startup;
    ULONG_PTR token;
    GdiplusStartup(&token, &startup, nullptr);
    BYTE keys[256] = {};
    SetKeyboardState(keys);
    g_library = scratch(L"window-library");
    g_settings = scratch(L"window-settings") + L"\\settings.ini";
    g_lang = 0;
    loadTable();

    WNDCLASSEXW wc{sizeof wc};
    wc.lpfnWndProc = proc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = L"Voltz test";
    RegisterClassExW(&wc);
    window = CreateWindowExW(0, wc.lpszClassName, L"", WS_OVERLAPPEDWINDOW, 0, 0, static_cast<int>(kStartW), static_cast<int>(kStartH), nullptr, nullptr,
                             wc.hInstance, nullptr);
    CHECK(window != nullptr);
    g_window = window;
    SetWindowPos(window, nullptr, 0, 0, 0, 0, SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    reset();

    frameAndTitle();
    mouse();
    wheel();
    keyboard();
    rest();
    DestroyWindow(window);
    MSG msg;
    CHECK(PeekMessageW(&msg, nullptr, WM_QUIT, WM_QUIT, PM_REMOVE));
    g_window = nullptr;
    shots();
    return done("window_test");
}
