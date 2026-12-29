// Exercise the real event callback with isolated Win32 windows. No hooks or
// hotkeys are installed, so this can run alongside a user's Codex instance.
#include "../src/CodexPinNative.cpp"
#include <cstdio>

#define CHECK(expr) do { if (!(expr)) { \
    std::fprintf(stderr, "Line %d failed: %s\n", __LINE__, #expr); return 1; \
} } while (false)

int main() {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    GdiplusStartupInput startup;
    CHECK(GdiplusStartup(&g_gdiplusToken, &startup, nullptr) == Ok);
    const DWORD style = WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE;
    const int left = GetSystemMetrics(SM_XVIRTUALSCREEN) - 900;
    g_target = CreateWindowExW(style, L"STATIC", L"Test host", WS_POPUP | WS_VISIBLE,
                               left, 100, 600, 200, nullptr, nullptr, nullptr, nullptr);
    CHECK(g_target);
    g_button = CreateWindowExW(style | WS_EX_LAYERED, L"STATIC", L"Test pin", WS_POPUP,
                               0, 0, 1, 1, g_target, nullptr, nullptr, nullptr);
    CHECK(g_button);
    PositionButton(true);
    CHECK(IsWindowVisible(g_button));
    RECT initial{};
    CHECK(GetWindowRect(g_button, &initial));
    CHECK(initial.right - initial.left == MulDiv(34, g_dpi, 96));
    const HWND host = g_target;

    // A screen read on the move path would replace this sentinel.
    g_sampledBackground = CLR_INVALID;
    for (int i = 0; i < 120; ++i) {
        CHECK(SetWindowPos(g_target, nullptr, left + i % 43, 100 + i % 29,
                           600 + i % 37, 200, SWP_NOACTIVATE | SWP_NOZORDER));
        for (int repeat = 0; repeat < 2; ++repeat) {
            WinEventCallback(nullptr, EVENT_OBJECT_LOCATIONCHANGE, g_target,
                             OBJID_WINDOW, CHILDID_SELF, 0, 0);
        }
        RECT expected = initial;
        OffsetRect(&expected, i % 43 + i % 37, i % 29);
        RECT actual{};
        CHECK(GetWindowRect(g_button, &actual));
        CHECK(EqualRect(&expected, &actual));
        CHECK(g_sampledBackground == CLR_INVALID);
    }

    HWND child = CreateWindowExW(0, L"STATIC", nullptr, WS_CHILD, 0, 0, 1, 1,
                                 g_target, nullptr, nullptr, nullptr);
    CHECK(child);
    WinEventCallback(nullptr, EVENT_OBJECT_DESTROY, child, OBJID_WINDOW, CHILDID_SELF, 0, 0);
    CHECK(IsWindowVisible(g_button) && g_target);
    DestroyWindow(child);
    WinEventCallback(nullptr, EVENT_OBJECT_HIDE, g_target, OBJID_WINDOW, CHILDID_SELF, 0, 0);
    CHECK(!IsWindowVisible(g_button) && !g_target);
    DestroyWindow(g_button);
    DestroyWindow(host);
    GdiplusShutdown(g_gdiplusToken);
    std::puts("Window tracking passed (120 moves and resizes).");
    return 0;
}
