// x3QoL's menu: a small panel drawn over the game's window, opened with a key (End unless
// x3qol.ini says otherwise) and driven by the keyboard. One row per feature that is shown.
//
// shortcut: the panel is a borderless always-on-top window laid over the game's, not something drawn
// into the game's own frames, so a capture of the game alone does not show it. Draw it in the swap
// chain's Present if it has to be in recordings.
#include "x3qol.hpp"

#include <cwchar>
#include <iterator>

namespace {

constexpr COLORREF kBack = RGB(8, 10, 14), kAccent = RGB(0, 140, 255), kText = RGB(235, 240, 248), kDim = RGB(130, 142, 160);
constexpr int kWidth = 460, kHeader = 46, kRowHeight = 34, kFooter = 30; // at a 1080-line game window

HWND g_panel = nullptr;
bool g_open = false;
int g_row = 0;
UINT g_open_key = VK_END;

// The rows: the features that are shown, in their order.
int g_rows[64];
int g_row_count = 0;
void list_rows()
{
    g_row_count = 0;
    const bool all = GetPrivateProfileIntW(L"x3qol", L"show_unfinished", 0, x3qol_ini()) != 0;
    for (int i = 0; i < g_feature_count && g_row_count < 64; ++i)
        if (g_features[i].key && (g_features[i].shown || all))
            g_rows[g_row_count++] = i;
    if (g_row >= g_row_count)
        g_row = 0;
}

int get(const Feature& f)
{
    const int value = static_cast<int>(GetPrivateProfileIntW(L"x3qol", f.key, f.otherwise, x3qol_ini()));
    if (f.kind == Kind::Toggle)
        return value != 0;
    return value < f.least ? f.least : value > f.most ? f.most : value;
}
void set(const wchar_t* name, int value)
{
    wchar_t text[16];
    std::swprintf(text, std::size(text), L"%d", value);
    WritePrivateProfileStringW(L"x3qol", name, text, x3qol_ini());
}

// Left, right or Enter on the chosen row.
void change(int by, bool enter)
{
    if (!g_row_count)
        return;
    const Feature& f = g_features[g_rows[g_row]];
    if (f.kind == Kind::Action) {
        if (enter)
            x3qol_act(g_rows[g_row]);
    } else if (f.kind == Kind::Toggle) {
        set(f.key, !get(f));
    } else if (enter && f.act) { // a value with something to do: Enter does it
        x3qol_act(g_rows[g_row]);
    } else {
        const int next = get(f) + by * f.step;
        set(f.key, next < f.least ? f.least : next > f.most ? f.most : next);
    }
}

void value_text(const Feature& f, wchar_t* out, std::size_t size)
{
    if (f.dead) {
        std::swprintf(out, size, L"FAULT");
    } else if (f.kind == Kind::Action) {
        std::swprintf(out, size, L"›");
    } else if (f.kind == Kind::Toggle) {
        std::swprintf(out, size, L"%ls", get(f) ? L"ON" : L"OFF");
    } else {
        wchar_t value[32];
        if (f.text)
            f.text(get(f), value, std::size(value));
        else
            std::swprintf(value, std::size(value), L"%d", get(f));
        std::swprintf(out, size, L"‹ %ls ›", value);
    }
}

// The game's window: the largest visible top-level one of this process.
HWND game_window()
{
    struct Found {
        HWND window;
        long long area;
    } found{};
    EnumWindows(
        [](HWND window, LPARAM out) -> BOOL {
            DWORD process = 0;
            GetWindowThreadProcessId(window, &process);
            RECT r;
            if (process != GetCurrentProcessId() || window == g_panel || !IsWindowVisible(window) || !GetClientRect(window, &r))
                return TRUE;
            auto& best = *reinterpret_cast<Found*>(out);
            if (const long long area = static_cast<long long>(r.right) * r.bottom; area > best.area)
                best = {window, area};
            return TRUE;
        },
        reinterpret_cast<LPARAM>(&found));
    return found.window;
}

bool game_in_front()
{
    DWORD process = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &process);
    return process == GetCurrentProcessId();
}

// Sizes follow the game window's height. Returns the scale in 1/1000.
int place()
{
    RECT client{};
    POINT corner{};
    const HWND game = game_window();
    if (!game || !GetClientRect(game, &client) || !ClientToScreen(game, &corner))
        return 1000;
    const int scale = max(600, MulDiv(client.bottom, 1000, 1080));
    SetWindowPos(g_panel, HWND_TOPMOST, corner.x + MulDiv(48, scale, 1000), corner.y + MulDiv(180, scale, 1000), MulDiv(kWidth, scale, 1000),
                 MulDiv(kHeader + (g_row_count ? g_row_count : 1) * kRowHeight + kFooter, scale, 1000), SWP_NOACTIVATE | SWP_SHOWWINDOW);
    return scale;
}

void show(bool open)
{
    g_open = open;
    if (open) {
        list_rows();
        place();
        SetTimer(g_panel, 1, 250, nullptr);
        InvalidateRect(g_panel, nullptr, FALSE);
    } else {
        KillTimer(g_panel, 1);
        ShowWindow(g_panel, SW_HIDE);
    }
}

void key_name(UINT key, wchar_t* out, int size)
{
    LONG scan = static_cast<LONG>(MapVirtualKeyW(key, MAPVK_VK_TO_VSC)) << 16;
    if (key >= VK_PRIOR && key <= VK_DELETE)
        scan |= 1 << 24; // the navigation keys are "extended": without this Home reads as "Num 7"
    if (!GetKeyNameTextW(scan, out, size))
        std::swprintf(out, size, L"key %u", key);
}

void paint(HDC screen)
{
    RECT all;
    GetClientRect(g_panel, &all);
    const int scale = MulDiv(all.right, 1000, kWidth);
    auto px = [scale](int v) { return MulDiv(v, scale, 1000); };
    const HDC dc = CreateCompatibleDC(screen); // drawn off screen, then copied: no flicker
    const HBITMAP bitmap = CreateCompatibleBitmap(screen, all.right, all.bottom);
    const HGDIOBJ old_bitmap = SelectObject(dc, bitmap);
    const HFONT font = CreateFontW(-px(17), 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    const HFONT title = CreateFontW(-px(22), 0, 0, 0, FW_BOLD, TRUE, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    const HBRUSH back = CreateSolidBrush(kBack), accent = CreateSolidBrush(kAccent);
    SetBkMode(dc, TRANSPARENT);

    FillRect(dc, &all, back);
    RECT edge{0, 0, px(4), all.bottom}; // the x3 look: black, square, a blue edge
    FillRect(dc, &edge, accent);
    RECT line{px(4), px(kHeader) - px(2), all.right, px(kHeader)};
    FillRect(dc, &line, accent);

    RECT head{px(18), 0, all.right - px(14), px(kHeader) - px(2)};
    HGDIOBJ old_font = SelectObject(dc, title);
    SetTextColor(dc, kAccent);
    DrawTextW(dc, L"x3QoL", -1, &head, DT_SINGLELINE | DT_VCENTER | DT_LEFT);
    SelectObject(dc, font);
    SetTextColor(dc, kDim);
    DrawTextW(dc, TEXT(X3QOL_VERSION), -1, &head, DT_SINGLELINE | DT_VCENTER | DT_RIGHT);

    for (int row = 0; row < g_row_count; ++row) {
        const Feature& f = g_features[g_rows[row]];
        RECT r{px(4), px(kHeader + row * kRowHeight), all.right, px(kHeader + (row + 1) * kRowHeight)};
        const bool chosen = row == g_row;
        if (chosen)
            FillRect(dc, &r, accent);
        r.left = px(18);
        r.right -= px(14);
        wchar_t value[48];
        value_text(f, value, std::size(value));
        const bool off = f.dead || (f.kind == Kind::Toggle && !get(f));
        SetTextColor(dc, chosen ? RGB(0, 0, 0) : kText);
        DrawTextW(dc, f.label, -1, &r, DT_SINGLELINE | DT_VCENTER | DT_LEFT);
        SetTextColor(dc, chosen ? RGB(0, 0, 0) : off ? kDim : kAccent);
        DrawTextW(dc, value, -1, &r, DT_SINGLELINE | DT_VCENTER | DT_RIGHT);
    }
    if (!g_row_count) {
        RECT r{px(18), px(kHeader), all.right - px(14), px(kHeader + kRowHeight)};
        SetTextColor(dc, kDim);
        DrawTextW(dc, L"No features in this build", -1, &r, DT_SINGLELINE | DT_VCENTER | DT_LEFT);
    }

    wchar_t key[32], hint[96];
    key_name(g_open_key, key, static_cast<int>(std::size(key)));
    std::swprintf(hint, std::size(hint), L"↑↓ move    ←→ change    Enter do    %ls close", key);
    RECT foot{px(18), all.bottom - px(kFooter), all.right - px(14), all.bottom};
    SetTextColor(dc, kDim);
    DrawTextW(dc, hint, -1, &foot, DT_SINGLELINE | DT_VCENTER | DT_LEFT);

    BitBlt(screen, 0, 0, all.right, all.bottom, dc, 0, 0, SRCCOPY);
    SelectObject(dc, old_font);
    SelectObject(dc, old_bitmap);
    DeleteObject(font);
    DeleteObject(title);
    DeleteObject(back);
    DeleteObject(accent);
    DeleteObject(bitmap);
    DeleteDC(dc);
}

LRESULT CALLBACK panel_proc(HWND window, UINT message, WPARAM w, LPARAM l)
{
    if (message == WM_PAINT) {
        PAINTSTRUCT ps;
        paint(BeginPaint(window, &ps));
        EndPaint(window, &ps);
        return 0;
    }
    if (message == WM_TIMER) { // follow the game's window, and go when it is no longer in front
        if (!game_in_front())
            show(false);
        else
            place();
        return 0;
    }
    return DefWindowProcW(window, message, w, l);
}

// Every key press of the system passes here while the game runs; only the game's own are looked at.
// Keys the menu uses are kept from the game, so the arrows do not also steer.
LRESULT CALLBACK keys(int code, WPARAM w, LPARAM l)
{
    const auto& key = *reinterpret_cast<const KBDLLHOOKSTRUCT*>(l);
    if (code != HC_ACTION || (w != WM_KEYDOWN && w != WM_SYSKEYDOWN) || !game_in_front())
        return CallNextHookEx(nullptr, code, w, l);
    if (key.vkCode == g_open_key) {
        g_open_key = static_cast<UINT>(GetPrivateProfileIntW(L"x3qol", L"open_key", VK_END, x3qol_ini())); // a new key takes effect at the next press of the old one
        show(!g_open);
        return 1;
    }
    if (!g_open) // a feature's own key is kept from the game too
        return x3qol_key(key.vkCode) ? 1 : CallNextHookEx(nullptr, code, w, l);
    const int rows = g_row_count ? g_row_count : 1;
    switch (key.vkCode) {
    case VK_UP: g_row = (g_row + rows - 1) % rows; break;
    case VK_DOWN: g_row = (g_row + 1) % rows; break;
    case VK_LEFT: change(-1, false); break;
    case VK_RIGHT: change(1, false); break;
    case VK_RETURN: change(1, true); break;
    case VK_BACK:
    case VK_ESCAPE: show(false); return 1;
    default: return CallNextHookEx(nullptr, code, w, l);
    }
    InvalidateRect(g_panel, nullptr, FALSE);
    return 1;
}

DWORD WINAPI menu_thread(void* self)
{
    WNDCLASSW type{};
    type.lpfnWndProc = &panel_proc;
    type.hInstance = static_cast<HINSTANCE>(self);
    type.lpszClassName = L"x3QoL";
    RegisterClassW(&type);
    // Never takes the focus or the mouse: the game stays the window in front.
    g_panel = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, type.lpszClassName,
                              L"x3QoL", WS_POPUP, 0, 0, kWidth, kHeader, nullptr, nullptr, type.hInstance, nullptr);
    if (!g_panel)
        return 0;
    SetLayeredWindowAttributes(g_panel, 0, 238, LWA_ALPHA);
    g_open_key = static_cast<UINT>(GetPrivateProfileIntW(L"x3qol", L"open_key", VK_END, x3qol_ini()));
    const HHOOK hook = SetWindowsHookExW(WH_KEYBOARD_LL, &keys, static_cast<HINSTANCE>(self), 0);
    MSG message;
    while (GetMessageW(&message, nullptr, 0, 0) > 0)
        DispatchMessageW(&message);
    if (hook)
        UnhookWindowsHookEx(hook);
    return 0;
}

} // namespace

void x3qol_menu(HINSTANCE self)
{
    if (HANDLE thread = CreateThread(nullptr, 0, &menu_thread, self, 0, nullptr))
        CloseHandle(thread);
}
