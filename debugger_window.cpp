#include "std.h"

#include "emul.h"
#include "vars.h"
#include "debug.h"
#include "dbgtrace.h"

#ifdef MOD_MONITOR

namespace
{
    enum
    {
        ID_DEBUG_RUN = 4101,
        ID_DEBUG_STEP,
        ID_DEBUG_OVER,
        ID_DEBUG_CPU,
        ID_DEBUG_CODE,
        ID_DEBUG_MEMORY,
        ID_DEBUG_STACK,
        ID_DEBUG_TIMER = 1
    };

    static const char DebuggerClass[] = "PROJECT131_NATIVE_DEBUGGER";

    static HWND g_window;
    static HWND g_cpuPanel;
    static HWND g_codePanel;
    static HWND g_memoryPanel;
    static HWND g_stackPanel;
    static HWND g_runButton;
    static HWND g_stepButton;
    static HWND g_overButton;
    static HWND g_cpuText;
    static HWND g_codeText;
    static HWND g_memoryText;
    static HWND g_stackText;
    static HFONT g_font;
    static Z80 *g_cpu;

    static HWND make_control(const char *className, const char *caption,
        DWORD style, int id)
    {
        return CreateWindowEx(0, className, caption,
            WS_CHILD | WS_VISIBLE | style,
            0, 0, 0, 0, g_window, (HMENU)(INT_PTR)id, hIn, nullptr);
    }

    static void layout_controls(HWND hwnd)
    {
        RECT rc;
        GetClientRect(hwnd, &rc);

        const int width = rc.right - rc.left;
        const int height = rc.bottom - rc.top;
        const int margin = 8;
        const int toolbarHeight = 38;
        const int gap = 8;
        const int panelTop = toolbarHeight + margin;
        const int panelHeight = max(120, height - panelTop - margin);
        const int leftWidth = max(280, (width - margin * 2 - gap) / 2);
        const int rightWidth = max(280, width - margin * 2 - gap - leftWidth);
        const int rightX = margin + leftWidth + gap;
        const int topHeight = max(180, (panelHeight - gap) / 2);
        const int bottomY = panelTop + topHeight + gap;
        const int bottomHeight = max(120, panelHeight - topHeight - gap);

        SetWindowPos(g_runButton, nullptr, margin, 6, 90, 28, SWP_NOZORDER);
        SetWindowPos(g_stepButton, nullptr, margin + 98, 6, 90, 28, SWP_NOZORDER);
        SetWindowPos(g_overButton, nullptr, margin + 196, 6, 100, 28, SWP_NOZORDER);

        SetWindowPos(g_cpuPanel, nullptr, margin, panelTop, leftWidth, topHeight, SWP_NOZORDER);
        SetWindowPos(g_codePanel, nullptr, rightX, panelTop, rightWidth, topHeight, SWP_NOZORDER);
        SetWindowPos(g_memoryPanel, nullptr, margin, bottomY, leftWidth, bottomHeight, SWP_NOZORDER);
        SetWindowPos(g_stackPanel, nullptr, rightX, bottomY, rightWidth, bottomHeight, SWP_NOZORDER);

        SetWindowPos(g_cpuText, nullptr, margin + 10, panelTop + 24,
            leftWidth - 20, topHeight - 32, SWP_NOZORDER);
        SetWindowPos(g_codeText, nullptr, rightX + 10, panelTop + 24,
            rightWidth - 20, topHeight - 32, SWP_NOZORDER);
        SetWindowPos(g_memoryText, nullptr, margin + 10, bottomY + 24,
            leftWidth - 20, bottomHeight - 32, SWP_NOZORDER);
        SetWindowPos(g_stackText, nullptr, rightX + 10, bottomY + 24,
            rightWidth - 20, bottomHeight - 32, SWP_NOZORDER);
    }

    static void refresh_text()
    {
        if (!g_window || !g_cpu)
            return;

        Z80 &cpu = *g_cpu;
        char text[4096];
        char line[256];

        sprintf(text,
            "Z80 #%u\r\n"
            "AF  %04X    AF' %04X\r\n"
            "BC  %04X    BC' %04X\r\n"
            "DE  %04X    DE' %04X\r\n"
            "HL  %04X    HL' %04X\r\n"
            "IX  %04X    IY  %04X\r\n"
            "SP  %04X    PC  %04X\r\n"
            "I   %02X      R   %02X\r\n"
            "IM  %u       IFF1 %u  IFF2 %u\r\n"
            "T   %08X   HALT %u\r\n"
            "F   %02X  [S:%u Z:%u H:%u P/V:%u N:%u C:%u]",
            cpu.GetIdx(),
            cpu.af, cpu.alt.af, cpu.bc, cpu.alt.bc,
            cpu.de, cpu.alt.de, cpu.hl, cpu.alt.hl,
            cpu.ix, cpu.iy, cpu.sp, cpu.pc,
            cpu.i, cpu.r_low, cpu.im, cpu.iff1, cpu.iff2,
            cpu.t, cpu.halted, cpu.f,
            !!(cpu.f & 0x80), !!(cpu.f & 0x40), !!(cpu.f & 0x10),
            !!(cpu.f & 0x04), !!(cpu.f & 0x02), !!(cpu.f & 0x01));
        SetWindowTextA(g_cpuText, text);

        unsigned address = cpu.pc & 0xFFFF;
        text[0] = 0;
        for (unsigned i = 0; i < 18; ++i)
        {
            int length = disasm_line(address, line);
            if (length <= 0)
                break;
            line[sizeof(line) - 1] = 0;
            strcat(text, line);
            strcat(text, "\r\n");
            address = (address + unsigned(length)) & 0xFFFF;
        }
        SetWindowTextA(g_codeText, text);

        address = cpu.pc & 0xFFF0;
        text[0] = 0;
        for (unsigned row = 0; row < 10; ++row)
        {
            char ascii[17];
            char *dst = line;
            dst += sprintf(dst, "%04X  ", address & 0xFFFF);
            for (unsigned col = 0; col < 16; ++col)
            {
                unsigned char value = cpu.DirectRm((address + col) & 0xFFFF);
                dst += sprintf(dst, "%02X ", value);
                ascii[col] = (value >= 32 && value < 127) ? char(value) : '.';
            }
            ascii[16] = 0;
            sprintf(dst, " %s\r\n", ascii);
            strcat(text, line);
            address = (address + 16) & 0xFFFF;
        }
        SetWindowTextA(g_memoryText, text);

        address = cpu.sp;
        text[0] = 0;
        for (unsigned row = 0; row < 12; ++row)
        {
            unsigned lo = cpu.DirectRm((address + row * 2) & 0xFFFF);
            unsigned hi = cpu.DirectRm((address + row * 2 + 1) & 0xFFFF);
            sprintf(line, "%04X: %02X %02X   -> %04X%s\r\n",
                (address + row * 2) & 0xFFFF, lo, hi,
                lo | (hi << 8), row == 0 ? "  <- SP" : "");
            strcat(text, line);
        }
        SetWindowTextA(g_stackText, text);
    }

    static void resume_emulation()
    {
        if (g_cpu)
            g_cpu->dbgbreak = 0;
        dbgbreak = 0;
    }

    static LRESULT CALLBACK DebuggerWndProc(HWND hwnd, UINT message,
        WPARAM wParam, LPARAM lParam)
    {
        switch (message)
        {
        case WM_CREATE:
            g_window = hwnd;
            g_runButton = make_control("BUTTON", "Run (F5)", BS_PUSHBUTTON, ID_DEBUG_RUN);
            g_stepButton = make_control("BUTTON", "Step (F11)", BS_PUSHBUTTON, ID_DEBUG_STEP);
            g_overButton = make_control("BUTTON", "Step over (F10)", BS_PUSHBUTTON, ID_DEBUG_OVER);

            g_cpuPanel = make_control("BUTTON", "CPU", BS_GROUPBOX, 0);
            g_codePanel = make_control("BUTTON", "Code", BS_GROUPBOX, 0);
            g_memoryPanel = make_control("BUTTON", "Memory", BS_GROUPBOX, 0);
            g_stackPanel = make_control("BUTTON", "Stack", BS_GROUPBOX, 0);

            g_cpuText = make_control("STATIC", "", SS_LEFT | SS_NOPREFIX, ID_DEBUG_CPU);
            g_codeText = make_control("STATIC", "", SS_LEFT | SS_NOPREFIX, ID_DEBUG_CODE);
            g_memoryText = make_control("STATIC", "", SS_LEFT | SS_NOPREFIX, ID_DEBUG_MEMORY);
            g_stackText = make_control("STATIC", "", SS_LEFT | SS_NOPREFIX, ID_DEBUG_STACK);

            g_font = CreateFontA(-14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                CLEARTYPE_QUALITY, FIXED_PITCH | FF_MODERN, "Consolas");
            {
                HWND controls[] = {
                    g_runButton, g_stepButton, g_overButton,
                    g_cpuPanel, g_codePanel, g_memoryPanel, g_stackPanel,
                    g_cpuText, g_codeText, g_memoryText, g_stackText
                };
                for (unsigned i = 0; i < _countof(controls); ++i)
                    if (controls[i])
                        SendMessage(controls[i], WM_SETFONT, (WPARAM)g_font, TRUE);
            }
            SetTimer(hwnd, ID_DEBUG_TIMER, 150, nullptr);
            layout_controls(hwnd);
            refresh_text();
            return 0;

        case WM_SIZE:
            layout_controls(hwnd);
            return 0;

        case WM_GETMINMAXINFO:
            ((MINMAXINFO*)lParam)->ptMinTrackSize.x = 900;
            ((MINMAXINFO*)lParam)->ptMinTrackSize.y = 620;
            return 0;

        case WM_TIMER:
            if (wParam == ID_DEBUG_TIMER)
                refresh_text();
            return 0;

        case WM_COMMAND:
            if (HIWORD(wParam) == BN_CLICKED)
            {
                switch (LOWORD(wParam))
                {
                case ID_DEBUG_RUN:
                    resume_emulation();
                    return 0;
                case ID_DEBUG_STEP:
                    mon_step();
                    refresh_text();
                    return 0;
                case ID_DEBUG_OVER:
                    mon_stepover();
                    refresh_text();
                    return 0;
                }
            }
            break;

        case WM_CLOSE:
            resume_emulation();
            DestroyWindow(hwnd);
            return 0;

        case WM_DESTROY:
            KillTimer(hwnd, ID_DEBUG_TIMER);
            if (g_font)
            {
                DeleteObject(g_font);
                g_font = nullptr;
            }
            g_window = nullptr;
            g_cpuPanel = g_codePanel = g_memoryPanel = g_stackPanel = nullptr;
            g_runButton = g_stepButton = g_overButton = nullptr;
            g_cpuText = g_codeText = g_memoryText = g_stackText = nullptr;
            return 0;
        }
        return DefWindowProc(hwnd, message, wParam, lParam);
    }
}

bool debugger_window_open(Z80 *cpu)
{
    g_cpu = cpu;
    if (g_window)
    {
        ShowWindow(g_window, SW_SHOW);
        SetForegroundWindow(g_window);
        refresh_text();
        return true;
    }

    WNDCLASSEX wc = {};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = DebuggerWndProc;
    wc.hInstance = hIn ? hIn : GetModuleHandle(nullptr);
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = DebuggerClass;

    if (!RegisterClassEx(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        return false;

    g_window = CreateWindowEx(WS_EX_APPWINDOW, DebuggerClass,
        "Project131 - Z80 Debugger",
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        CW_USEDEFAULT, CW_USEDEFAULT, 1180, 820,
        nullptr, nullptr, wc.hInstance, nullptr);

    if (!g_window)
        return false;

    ShowWindow(g_window, SW_SHOW);
    UpdateWindow(g_window);
    SetForegroundWindow(g_window);
    refresh_text();
    return true;
}

void debugger_window_refresh()
{
    refresh_text();
}

bool debugger_window_is_open()
{
    return g_window != nullptr;
}

void debugger_window_close()
{
    if (g_window)
        DestroyWindow(g_window);
    g_window = nullptr;
    g_cpu = nullptr;
}

#else

bool debugger_window_open(Z80 *) { return false; }
void debugger_window_refresh() {}
bool debugger_window_is_open() { return false; }
void debugger_window_close() {}

#endif
