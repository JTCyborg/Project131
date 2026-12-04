#include "std.h"

#include "emul.h"
#include "fdd.h"
#include "vars.h"
#include "debug.h"
#include "dbgcmd.h"
#include "dbgtrace.h"
#include "dbgbpx.h"
#include "emulkeys.h"
#include "funcs.h"
#include "z80.h"
#include "z80asm.h"
#include "divmmc.h"
#include <commdlg.h>
#ifdef MOD_GSZ80
#include "gsz80.h"
#endif

#ifdef MOD_MONITOR

namespace
{
    enum { ID_DEBUG_TIMER = 1 };
    enum { TAB_IMMEDIATE, TAB_BREAKPOINTS, TAB_LOGGING, TAB_BANKMAP };

    static const char DebuggerClass[] = "PROJECT131_NATIVE_DEBUGGER";
    static HWND g_window;
    static HFONT g_font;
    static HFONT g_boldFont;
    static HFONT g_smallFont;
    static Z80 *g_cpu;
    static int g_activeTab = TAB_IMMEDIATE;
    static RECT g_resetRect, g_hardResetRect, g_nmiRect, g_videoRect, g_saveRect;
    static HWND g_saveWindow;
    static HWND g_saveSourceCombo, g_saveStartEdit, g_saveEndEdit, g_savePathEdit;
    static HBRUSH g_saveBackgroundBrush;
    static HBRUSH g_saveEditBrush;
    enum { ID_SAVE_SOURCE = 4101, ID_SAVE_START, ID_SAVE_END, ID_SAVE_PATH, ID_SAVE_BROWSE, ID_SAVE_OK, ID_SAVE_CANCEL };
    static bool g_videoAlwaysOnTop = false;
    static RECT g_cpuSelectRect;
    static RECT g_pauseRect, g_overRect, g_stepRect, g_outRect;
    static RECT g_bpxAddRect, g_bpxDeleteRect;
    static RECT g_logMainToggleRect, g_logGsToggleRect;
    static RECT g_logMainBrowseRect, g_logGsBrowseRect;
    static RECT g_instructionToggleRect,g_instructionBrowseRect,g_instructionTicksRect,g_instructionClearRect;
    static int g_selectedBreakpointStart = -1;
    static int g_selectedBreakpointEnd = -1;
    static RECT g_tabRects[4];
    static RECT g_codeRect, g_memoryRect;
    static RECT g_codeScrollRect, g_memoryScrollRect, g_bankMapScrollRect;
    static unsigned g_bankMapScroll = 0;
    static unsigned g_bankMapRowCount = 0;
    static const unsigned char *g_memoryPhysicalBase = nullptr;
    static char g_memoryPhysicalLabel[48] = "";
    static unsigned g_memoryPhysicalCursor = 0;
    static int g_selectedBankMapRow = -1;
    static unsigned g_memoryCursorAddress = 0;
    static bool g_memoryCursorActive = false;
    static bool g_memoryFollowPc = true;
    static bool g_memoryEditHighNibble = false;
    static unsigned char g_memoryEditPending = 0;
    static int g_scrollDrag = 0;
    static int g_scrollDragOffset = 0;
    static unsigned g_codeTopAddress;
    static unsigned g_memoryTopAddress;
    static unsigned g_lastPc;
    static bool g_scrollInitialized;
    static int g_selectedCodeAddress = -1;

    // Use the CPU's mapped debug bus, not DirectMem, which bypasses overlays.
    static unsigned char debugger_cpu_read(unsigned address)
    {
        address &= 0xffff;
#ifdef MOD_GSZ80
        if (g_cpu && g_cpu->GetIdx() == 1)
            return z80gs::DbgXm(address);
#endif
        if (g_cpu && g_cpu->GetIdx() == 0)
            return DbgXm(address);
        return g_cpu ? (unsigned char)g_cpu->DirectRm(address) : 0xff;
    }

    // Disassemble bytes from the same selected-CPU debug bus used by MEMORY.
    // The legacy disasm_line() reads CpuMgr.Cpu().DirectRm(), which bypasses
    // overlays and may target a different CPU than the debugger selection.
    static int debugger_disasm_line(unsigned address, char *line)
    {
        unsigned char dbuf[16];
        for (unsigned i = 0; i < sizeof(dbuf); ++i)
            dbuf[i] = debugger_cpu_read((address + i) & 0xffff);

        sprintf(line, "%04X ", address & 0xffff);
        int ptr = 5;
        const unsigned char *end = disasm(dbuf, address & 0xffff, 0);
        int length = (int)(end - dbuf);
        if (length <= 0 || length > (int)sizeof(dbuf))
            return 0;

        int shown = length > 4 ? 4 : length;
        if (length > 4) {
            line[ptr++] = '.';
            line[ptr++] = '.';
        }
        for (int i = length - shown; i < length; ++i) {
            sprintf(line + ptr, "%02X", dbuf[i]);
            ptr += 2;
        }
        while (ptr < 16) line[ptr++] = ' ';
        strcpy(line + ptr, asmbuf);
        return length;
    }

    static void debugger_cpu_write(unsigned address, unsigned char value)
    {
        address &= 0xffff;
#ifdef MOD_GSZ80
        if (g_cpu && g_cpu->GetIdx() == 1) {
            z80gs::DbgWm(address, value);
            return;
        }
#endif
        if (g_cpu && g_cpu->GetIdx() == 0) {
            // Debugger edits are patches, not emulated CPU writes. Preserve the
            // currently visible DivMMC overlay source, even when hardware write
            // protection would reject a normal Z80 write.
            if (divmmc_debug_mem_write(address, value))
                return;

            // The lower 16-KB window commonly contains ROM. Write to its mapped
            // backing page directly so the debugger can patch ROM bytes without
            // changing the emulated CPU's normal write-protection behavior.
            if (address < 0x4000) {
                unsigned char *mapped = g_cpu->DirectMem(address);
                if (mapped) {
                    mapped[0] = value;
                    return;
                }
            }
            DbgWm(address, value);
            return;
        }
        if (g_cpu)
            g_cpu->DirectWm(address, value);
    }

    static COLORREF C_BG       = RGB(25, 29, 35);
    static COLORREF C_PANEL    = RGB(34, 40, 48);
    static COLORREF C_PANEL2   = RGB(29, 34, 41);
    static COLORREF C_BORDER   = RGB(65, 76, 89);
    static COLORREF C_TEXT     = RGB(218, 225, 233);
    static COLORREF C_MUTED    = RGB(139, 153, 169);
    static COLORREF C_BLUE     = RGB(65, 145, 210);
    static COLORREF C_BLUEHI   = RGB(92, 174, 235);
    static COLORREF C_GREEN    = RGB(105, 190, 125);
    static COLORREF C_YELLOW   = RGB(225, 190, 90);

    static void fill_rect(HDC dc, const RECT &r, COLORREF color)
    {
        HBRUSH b = CreateSolidBrush(color);
        FillRect(dc, &r, b);
        DeleteObject(b);
    }

    static void frame_rect(HDC dc, const RECT &r, COLORREF color)
    {
        HBRUSH b = CreateSolidBrush(color);
        FrameRect(dc, &r, b);
        DeleteObject(b);
    }

    static void draw_text(HDC dc, const char *s, RECT r, COLORREF color,
        HFONT font, UINT flags = DT_LEFT | DT_VCENTER | DT_SINGLELINE)
    {
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, color);
        HFONT old = (HFONT)SelectObject(dc, font ? font : g_font);
        DrawTextA(dc, s, -1, &r, flags | DT_NOPREFIX);
        SelectObject(dc, old);
    }

    static void panel(HDC dc, RECT r, const char *caption)
    {
        fill_rect(dc, r, C_PANEL);
        frame_rect(dc, r, C_BORDER);
        RECT h = r;
        h.bottom = h.top + 27;
        fill_rect(dc, h, C_PANEL2);
        RECT t = { r.left + 10, r.top + 1, r.right - 8, r.top + 26 };
        draw_text(dc, caption, t, C_BLUEHI, g_boldFont);
    }

    static void button(HDC dc, RECT r, const char *caption, bool primary)
    {
        fill_rect(dc, r, primary ? RGB(40, 105, 160) : RGB(48, 57, 68));
        frame_rect(dc, r, primary ? C_BLUEHI : C_BORDER);
        RECT t = { r.left + 3, r.top, r.right - 3, r.bottom };
        draw_text(dc, caption, t, RGB(245,248,251), g_smallFont,
            DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    }

    static void layout_rects(HWND hwnd, RECT &cpu, RECT &stack, RECT &code,
        RECT &memory, RECT &bottom)
    {
        RECT rc;
        GetClientRect(hwnd, &rc);
        const int w = rc.right, h = rc.bottom;
        const int m = 9, gap = 7, toolbar = 43, bottomH = g_activeTab == TAB_LOGGING ? max(220,min(270,h/3)) : max(125,min(190,h/4));
        int top = toolbar + m;
        int mainBottom = h - bottomH - gap - m;
        int mainH = max(180, mainBottom - top);
        int cpuW = 218, stackW = 168, memW = 520;
        int codeW = max(190, w - 2*m - 3*gap - cpuW - stackW - memW);
        int x = m;
        cpu = { x, top, x + cpuW, mainBottom }; x += cpuW + gap;
        stack = { x, top, x + stackW, mainBottom }; x += stackW + gap;
        code = { x, top, x + codeW, mainBottom }; x += codeW + gap;
        memory = { x, top, w - m, mainBottom };
        g_codeRect = code;
        g_memoryRect = memory;
        g_codeScrollRect = { code.right - 15, code.top + 29, code.right - 3, code.bottom - 4 };
        g_memoryScrollRect = { memory.right - 15, memory.top + 29, memory.right - 3, memory.bottom - 4 };
        bottom = { m, mainBottom + gap, w - m, h - m };
        g_resetRect = { m, 7, m + 78, 35 };
        g_hardResetRect = { m + 85, 7, m + 190, 35 };
        g_nmiRect = { m + 197, 7, m + 267, 35 };
        g_videoRect = { m + 274, 7, m + 354, 35 };
        g_saveRect = { m + 361, 7, m + 427, 35 };
        const int right = w - m;
        g_outRect = { right - 105, 7, right, 35 };
        g_stepRect = { right - 214, 7, right - 109, 35 };
        g_overRect = { right - 323, 7, right - 218, 35 };
        g_pauseRect = { right - 432, 7, right - 327, 35 };
    }

    static const char *cpu_display_name(unsigned index, char *buffer, size_t bufferSize)
    {
        if (index == 0) return "MAIN Z80";
        if (index == 1) return "NeoGS Z80";
        _snprintf(buffer, bufferSize, "Z80 #%u", index);
        buffer[bufferSize - 1] = 0;
        return buffer;
    }

    static void draw_cpu(HDC dc, RECT r)
    {
        panel(dc, r, "CPU");
        if (CpuMgr.GetCount() > 1) {
            char cpuName[32];
            g_cpuSelectRect = { r.right - 108, r.top + 3, r.right - 7, r.top + 24 };
            button(dc, g_cpuSelectRect,
                cpu_display_name(CpuMgr.GetCurrentCpu(), cpuName, sizeof(cpuName)), true);
        } else {
            g_cpuSelectRect = {};
        }
        if (!g_cpu) return;
        Z80 &c = *g_cpu;
        char s[128];
        int y = r.top + 37;
        const int lh = 22;
        const int left = r.left + 10;
        const int mid = r.left + 112;
        const int right = r.right - 9;
        struct Pair { const char *name; unsigned value; const char *name2; unsigned value2; };
        Pair rows[] = {
            { "AF", c.af, "AF'", c.alt.af }, { "BC", c.bc, "BC'", c.alt.bc },
            { "DE", c.de, "DE'", c.alt.de }, { "HL", c.hl, "HL'", c.alt.hl },
            { "IX", c.ix, "IY", c.iy }, { "SP", c.sp, "PC", c.pc }
        };
        for (unsigned i=0; i<_countof(rows); ++i) {
            RECT a = {left,y,left+27,y+lh}, b = {left+28,y,mid-5,y+lh};
            RECT d = {mid,y,mid+28,y+lh}, e = {mid+29,y,right,y+lh};
            draw_text(dc, rows[i].name, a, C_MUTED, g_font);
            draw_text(dc, (sprintf(s,"%04X",rows[i].value),s), b, C_TEXT, g_font);
            draw_text(dc, rows[i].name2, d, C_MUTED, g_font);
            draw_text(dc, (sprintf(s,"%04X",rows[i].value2),s), e, C_TEXT, g_font);
            y += lh;
        }
        y += 3;
        sprintf(s, "I  %02X       R  %02X", c.i, c.r_low);
        draw_text(dc, s, {left,y,right,y+lh}, C_TEXT, g_font); y += lh;
        sprintf(s, "IM %u      T  %08X", c.im, c.t);
        draw_text(dc, s, {left,y,right,y+lh}, C_TEXT, g_font); y += lh;
        sprintf(s, "IFF1 %u    IFF2 %u", c.iff1, c.iff2);
        draw_text(dc, s, {left,y,right,y+lh}, C_TEXT, g_font); y += lh;
        sprintf(s, "HALT %u", c.halted);
        draw_text(dc, s, {left,y,right,y+lh}, C_TEXT, g_font); y += lh + 5;
        draw_text(dc, "FLAGS  (F register)", {left,y,right,y+18}, C_MUTED, g_boldFont); y += 19;
        struct FlagInfo { const char *name; const char *meaning; unsigned char mask; };
        const FlagInfo flags[] = {
            {"S", "Sign",             0x80}, {"Z", "Zero",             0x40},
            {"Y", "Undocumented bit 5",0x20}, {"H", "Half-carry",      0x10},
            {"X", "Undocumented bit 3",0x08}, {"P/V","Parity / overflow",0x04},
            {"N", "Add / subtract",   0x02}, {"C", "Carry",            0x01}
        };
        const int colW = (right-left)/2;
        for (int i=0;i<8;++i) {
            int col = i/4, row = i%4;
            int fx = left + col*colW;
            int fy = y + row*20;
            bool set = (c.f & flags[i].mask) != 0;
            RECT state = {fx,fy,fx+27,fy+18};
            fill_rect(dc,state,set?RGB(46,105,78):C_PANEL2);
            frame_rect(dc,state,C_BORDER);
            draw_text(dc,flags[i].name,state,set?RGB(175,235,190):C_MUTED,g_boldFont);
            RECT meaning = {fx+32,fy,fx+colW-3,fy+18};
            draw_text(dc,flags[i].meaning,meaning,C_TEXT,g_smallFont);
        }
        sprintf(s,"F = %02X",c.f);
        draw_text(dc,s,{left,y+83,right,y+103},C_MUTED,g_font);

        // Hardware port latches (same model-specific selection as the legacy monitor).
        y += 108;
        draw_text(dc,"PORTS", {left,y,right,y+18}, C_BLUEHI, g_boldFont); y += 18;
        sprintf(s,"FE:%02X       7FFD:%02X",comp.pFE,comp.p7FFD);
        draw_text(dc,s,{left,y,right,y+17},C_TEXT,g_smallFont); y += 18;
        unsigned extPort = 0xffffffffu;
        unsigned extValue = 0;
        switch (conf.mem_model) {
            case MM_KAY: case MM_SCORP: case MM_PROFSCORP: case MM_PLUS3:
                extPort=0x1FFD; extValue=comp.p1FFD; break;
            case MM_PROFI:
                extPort=0xDFFD; extValue=comp.pDFFD; break;
            case MM_ATM450:
                extPort=0xFDFD; extValue=comp.pFDFD; break;
            case MM_ATM710: case MM_ATM3:
                extPort=comp.aFF77 & 0xffff; extValue=comp.pFF77; break;
            case MM_QUORUM:
                extPort=0x0000; extValue=comp.p00; break;
            default: break;
        }
        if (extPort != 0xffffffffu)
            sprintf(s,"%04X:%02X     EFF7:%02X",extPort,extValue,comp.pEFF7);
        else
            sprintf(s,"CMOS:%02X     EFF7:%02X",comp.cmos_addr,comp.pEFF7);
        draw_text(dc,s,{left,y,right,y+17},C_TEXT,g_smallFont); y += 21;

        // Beta128 / WD1793 controller state.
        draw_text(dc,"BETA128 / FDC", {left,y,right,y+18}, C_BLUEHI, g_boldFont); y += 18;
        COLORREF fdcColor = conf.trdos_present ? C_TEXT : C_MUTED;
        sprintf(s,"CMD/DATA: %02X%02X",comp.wd.cmd,comp.wd.data);
        draw_text(dc,s,{left,y,right,y+17},fdcColor,g_smallFont); y += 18;
        sprintf(s,"STATUS: %02X   SECTOR: %02X",comp.wd.RdStatus(),comp.wd.sector);
        draw_text(dc,s,{left,y,right,y+17},fdcColor,g_smallFont); y += 18;
        sprintf(s,"TRACK: %02X/%02X",
            comp.wd.seldrive ? comp.wd.seldrive->track : 0xff,comp.wd.track);
        draw_text(dc,s,{left,y,right,y+17},fdcColor,g_smallFont); y += 18;
        sprintf(s,"SYSTEM: %02X  REQUEST: %02X",comp.wd.system,comp.wd.rqs);
        draw_text(dc,s,{left,y,right,y+17},fdcColor,g_smallFont);
    }

    static bool stack_word_looks_like_return(unsigned address)
    {
        if (!g_cpu) return false;
        address &= 0xffff;
        // A CALL return address normally follows a 3-byte CALL; an RST
        // return address follows a one-byte RST. Confirm using the disassembler.
        for (unsigned distance=1; distance<=4; ++distance) {
            unsigned candidate=(address-distance)&0xffff;
            char decoded[256];
            int length=debugger_disasm_line(candidate,decoded);
            if (length==(int)distance &&
                (strstr(decoded,"CALL") || strstr(decoded,"RST")))
                return true;
        }
        return false;
    }

    static void draw_stack(HDC dc, RECT r)
    {
        panel(dc,r,"STACK");
        if (!g_cpu) return;
        char s[96];
        unsigned sp = g_cpu->sp & 0xffff;
        int y = r.top + 37;
        sprintf(s,"SP = %04X",sp);
        draw_text(dc,s,{r.left+8,y,r.right-7,y+19},C_BLUEHI,g_boldFont);
        y += 24;
        for (unsigned i=0;i<18 && y+19<r.bottom-5;++i) {
            unsigned address=(sp+i*2)&0xffff;
            unsigned lo=g_cpu->DirectRm(address);
            unsigned hi=g_cpu->DirectRm((address+1)&0xffff);
            unsigned value=lo|(hi<<8);
            bool returnLike=stack_word_looks_like_return(value);
            sprintf(s,"%04X %02X %02X %04X%s",address,lo,hi,value,returnLike?" R?":"");
            RECT row={r.left+3,y-1,r.right-3,y+19};
            RECT t={r.left+7,y,r.right-7,y+18};
            if (!i) fill_rect(dc,row,RGB(43,75,91));
            draw_text(dc,s,t,i?C_TEXT:C_BLUEHI,g_smallFont);
            y+=20;
        }
    }

    static unsigned code_previous_address(unsigned address);

    static unsigned visible_rows(const RECT &r)
    {
        unsigned rows = 0;
        int y = r.top + 36;
        while (y + 19 < r.bottom - 4) {
            ++rows;
            y += 19;
        }
        return rows ? rows : 1;
    }

    // Highest legal starting address that still fills the pane through FFFF.
    static unsigned memory_max_top()
    {
        unsigned rows = visible_rows(g_memoryRect);
        unsigned addressSpace = g_memoryPhysicalBase ? PAGE : 0x10000u;
        if (rows * 16u >= addressSpace) return 0;
        return (addressSpace - rows * 16u) & 0xfff0u;
    }

    static unsigned code_max_top()
    {
        unsigned rows = visible_rows(g_codeRect);
        unsigned address = 0xffff;
        for (unsigned i = 1; i < rows && address; ++i)
            address = code_previous_address(address);
        return address;
    }

    static unsigned scroll_percent(unsigned position, unsigned maximum)
    {
        if (!maximum) return 0;
        if (position >= maximum) return 65535;
        return (unsigned)(((unsigned long long)position * 65535) / maximum);
    }

    static unsigned scroll_address(unsigned percent, unsigned maximum)
    {
        return (unsigned)(((unsigned long long)(percent & 0xffff) * maximum) / 65535);
    }

    static RECT scrollbar_thumb(const RECT &track, unsigned position)
    {
        RECT thumb = track;
        int trackHeight = track.bottom - track.top;
        int thumbHeight = max(20, trackHeight / 8);
        if (thumbHeight > trackHeight) thumbHeight = trackHeight;
        int travel = trackHeight - thumbHeight;
        thumb.top = track.top + (int)(((unsigned long long)(position & 0xffff) * travel) / 65535);
        thumb.bottom = thumb.top + thumbHeight;
        return thumb;
    }

    static void draw_scrollbar(HDC dc, const RECT &track, unsigned position)
    {
        fill_rect(dc, track, C_PANEL2);
        frame_rect(dc, track, C_BORDER);
        RECT thumb = scrollbar_thumb(track, position);
        fill_rect(dc, thumb, RGB(76, 91, 108));
        frame_rect(dc, thumb, C_BLUE);
    }

    static unsigned scrollbar_position_from_y(const RECT &track, int y, int dragOffset)
    {
        int trackHeight = track.bottom - track.top;
        int thumbHeight = max(20, trackHeight / 8);
        if (thumbHeight > trackHeight) thumbHeight = trackHeight;
        int travel = max(1, trackHeight - thumbHeight);
        int top = y - dragOffset - track.top;
        top = max(0, min(travel, top));
        return (unsigned)(((unsigned long long)top * 65535) / travel);
    }

    static void draw_code(HDC dc, RECT r)
    {
        panel(dc,r,"CODE / DISASSEMBLY");
        if (!g_cpu) return;
        char line[256];
        unsigned address=g_codeTopAddress;
        int y=r.top+36;
        for (unsigned i=0;i<40 && y+19<r.bottom-4 && address<=0xffff;++i) {
            int n=debugger_disasm_line(address,line);
            if (n<=0) break;
            line[sizeof(line)-1]=0;
            RECT row={r.left+3,y-1,r.right-3,y+19};
            const bool isPc = (address & 0xffff) == (g_cpu->pc & 0xffff);
            const bool isBreakpoint = (g_cpu->membits[address & 0xffff] & MEMBITS_BPX) != 0;
            if (g_selectedCodeAddress == (int)(address & 0xffff))
                fill_rect(dc,row,RGB(75,88,105));
            else if (isPc)
                fill_rect(dc,row,RGB(48,83,111));
            if (isBreakpoint) {
                RECT mark={r.left+4,y,r.left+16,y+18};
                draw_text(dc,"*",mark,RGB(235,112,145),g_boldFont);
            }
            if (isPc) {
                RECT arrow={r.left+17,y,r.left+29,y+18};
                draw_text(dc,">",arrow,C_GREEN,g_boldFont);
            }
            RECT addr={r.left+32,y,r.left+79,y+18};
            RECT code={r.left+83,y,g_codeScrollRect.left-4,y+18};
            char a[16]; sprintf(a,"%04X",address);
            draw_text(dc,a,addr,isPc?C_BLUEHI:C_MUTED,g_font);
            draw_text(dc,line,code,isPc?RGB(255,255,255):C_TEXT,g_font);
            if ((unsigned)n > 0xffff-address) break;
            address+=(unsigned)n;
            y+=19;
        }
        draw_scrollbar(dc, g_codeScrollRect, scroll_percent(g_codeTopAddress, code_max_top()));
    }

    static void draw_memory(HDC dc, RECT r)
    {
        char caption[128];
        if (g_memoryPhysicalBase)
            sprintf(caption,"MEMORY - %s  [click byte, type 2 hex digits]",g_memoryPhysicalLabel);
        else
            strcpy(caption,"MEMORY - CPU ADDRESS SPACE  [click byte, type 2 hex digits]");        panel(dc,r,caption);
        if (!g_cpu) return;
        unsigned address=g_memoryTopAddress;
        unsigned addressLimit=g_memoryPhysicalBase ? PAGE : 0x10000u;
        if (address>memory_max_top()) address=memory_max_top();
        char line[224], ascii[17];
        TEXTMETRICA metrics = {};
        HDC measureDc = GetDC(g_window);
        HFONT oldFont = (HFONT)SelectObject(measureDc, g_smallFont ? g_smallFont : g_font);
        GetTextMetricsA(measureDc, &metrics);
        SelectObject(measureDc, oldFont);
        ReleaseDC(g_window, measureDc);
        const int charWidth = metrics.tmAveCharWidth ? metrics.tmAveCharWidth : 7;
        int y=r.top+36;
        for (unsigned row=0;row<40 && y+19<r.bottom-4 && address<addressLimit;++row) {
            char *p=line;
            p+=sprintf(p,"%04X  ",address);
            memset(ascii,' ',16);
            for (unsigned col=0;col<16 && address+col<addressLimit;++col) {
                unsigned char v=g_memoryPhysicalBase
                    ? g_memoryPhysicalBase[address+col]
                    : debugger_cpu_read(address+col);
                p+=sprintf(p,"%02X ",v);
                ascii[col]=(v>=32 && v<127)?char(v):'.';
            }
            ascii[16]=0;
            sprintf(p," %s",ascii);
            const bool cursorOnRow = g_memoryCursorActive &&
                g_memoryCursorAddress >= address && g_memoryCursorAddress < address + 16;
            if (cursorOnRow) {
                unsigned col = g_memoryCursorAddress - address;
                int cellLeft = r.left + 7 + (6 + (int)col * 3) * charWidth;
                RECT cell = {cellLeft, y, cellLeft + charWidth * 2, y + 18};
                fill_rect(dc, cell, RGB(55, 105, 145));
                RECT marker={r.left+7,y,r.left+19,y+18};
                draw_text(dc,">",marker,C_GREEN,g_boldFont);
            }
            draw_text(dc,line,{r.left+7,y,g_memoryScrollRect.left-5,y+18},C_TEXT,g_smallFont);
            if (address>addressLimit-16) break;
            address+=16;
            y+=19;
        }
        draw_scrollbar(dc, g_memoryScrollRect, scroll_percent(g_memoryTopAddress, memory_max_top()));
    }

    // Translate the emulator's actual memory pointer into a physical region/page.
    // This deliberately uses the common memory layout, not a machine-model switch.
    static void describe_memory_pointer(const unsigned char *p, char *out, size_t outSize)
    {
        if (!p) {
            _snprintf(out, outSize, "UNMAPPED");
            out[outSize-1] = 0;
            return;
        }

        if (p >= RAM_BASE_M && p < RAM_BASE_M + PAGE * MAX_RAM_PAGES) {
            unsigned page = (unsigned)(p - RAM_BASE_M) / PAGE;
            _snprintf(out, outSize, "RAM  #%03X  +%04X", page, (unsigned)(p - RAM_BASE_M) & (PAGE-1));
        } else if (p >= ROM_BASE_M && p < ROM_BASE_M + PAGE * MAX_ROM_PAGES) {
            unsigned page = (unsigned)(p - ROM_BASE_M) / PAGE;
            _snprintf(out, outSize, "ROM  #%02X  +%04X", page, (unsigned)(p - ROM_BASE_M) & (PAGE-1));
        } else if (p >= CACHE_M && p < CACHE_M + PAGE * MAX_CACHE_PAGES) {
            unsigned page = (unsigned)(p - CACHE_M) / PAGE;
            _snprintf(out, outSize, "CACHE #%u  +%04X", page, (unsigned)(p - CACHE_M) & (PAGE-1));
        } else if (p >= MISC_BASE_M && p < MISC_BASE_M + PAGE * MAX_MISC_PAGES) {
            _snprintf(out, outSize, "MISC / TRASH");
#ifdef MOD_GSZ80
        } else if (p >= ROM_GS_M && p < ROM_GS_M + PAGE * MAX_GSROM_PAGES) {
            unsigned page = (unsigned)(p - ROM_GS_M) / PAGE;
            _snprintf(out, outSize, "GS ROM #%02X", page);
        } else if (p >= GSRAM_M && p < GSRAM_M + PAGE * MAX_GSRAM_PAGES) {
            unsigned page = (unsigned)(p - GSRAM_M) / PAGE;
            _snprintf(out, outSize, "GS RAM #%02X", page);
#endif
        } else {
            _snprintf(out, outSize, "EXTERNAL / UNKNOWN");
        }
        out[outSize-1] = 0;
    }

    static bool pointer_in_page(const unsigned char *p, const unsigned char *base,
        unsigned pages, unsigned page)
    {
        const unsigned char *first = base + page * PAGE;
        return p >= first && p < first + PAGE && pages > page;
    }

    static bool select_bank_map_row(unsigned rowIndex)
    {
        g_selectedBankMapRow = (int)rowIndex;
        g_memoryFollowPc = false;
        if (rowIndex < 4) {
            // Selecting a CPU window must show that window's own address range.
            // Do not follow PC here: PC may belong to a different 16-KB window.
            g_memoryPhysicalBase = nullptr;
            g_memoryPhysicalLabel[0] = 0;
            g_memoryTopAddress = rowIndex * PAGE;
            return true;
        }
        unsigned pageIndex = rowIndex - 4;
        unsigned ramPages = (unsigned)temp.ram_mask + 1;
        unsigned romPages = (unsigned)temp.rom_mask + 1;
        const unsigned char *base = nullptr;
        unsigned page = 0;
        const char *kind = nullptr;
        if (pageIndex < ramPages) {
            kind="RAM"; page=pageIndex; base=RAM_BASE_M;
        } else if ((pageIndex -= ramPages) < romPages) {
            kind="ROM"; page=pageIndex; base=ROM_BASE_M;
        } else if ((pageIndex -= romPages) < MAX_CACHE_PAGES) {
            kind="CACHE"; page=pageIndex; base=CACHE_M;
        } else if ((pageIndex -= MAX_CACHE_PAGES) < MAX_MISC_PAGES) {
            kind="MISC"; page=pageIndex; base=MISC_BASE_M;
#ifdef MOD_GSZ80
        } else if ((pageIndex -= MAX_MISC_PAGES) < ((conf.gs_type == 1) ? MAX_GSROM_PAGES : 0)) {
            kind="GS ROM"; page=pageIndex; base=ROM_GS_M;
        } else if ((pageIndex -= ((conf.gs_type == 1) ? MAX_GSROM_PAGES : 0)) <
            ((conf.gs_type == 1) ? (unsigned)temp.gs_ram_mask + 1 : 0)) {
            kind="GS RAM"; page=pageIndex; base=GSRAM_M;
#endif
        } else {
            return false;
        }
        g_memoryPhysicalBase = base + page * PAGE;
        sprintf(g_memoryPhysicalLabel,"%s #%03X",kind,page);
        g_memoryPhysicalCursor = 0;
        g_memoryTopAddress=0;
        return true;
    }

    static void draw_bank_map(HDC dc, RECT body)
    {
        char line[192], readName[64], writeName[64];
        const char *model = mem_model[conf.mem_model].fullname;
        unsigned char *readBanks[4];
        unsigned char *writeBanks[4];
        for (unsigned slot = 0; slot < 4; ++slot) {
            readBanks[slot] = bankr[slot];
            writeBanks[slot] = bankw[slot];
        }
#ifdef MOD_GSZ80
        if (g_cpu && g_cpu->GetIdx() == 1) {
            for (unsigned slot = 0; slot < 4; ++slot) {
                readBanks[slot] = z80gs::GetBankRead(slot);
                writeBanks[slot] = z80gs::GetBankWrite(slot);
            }
        }
#endif
        if (!model || !*model) model = "Unknown machine";

        sprintf(line, "Machine: %s", model);
        draw_text(dc, line, {body.left+8,body.top+2,body.right-24,body.top+20}, C_BLUEHI, g_boldFont);

        unsigned ramPages = (unsigned)temp.ram_mask + 1;
        unsigned romPages = (unsigned)temp.rom_mask + 1;
        sprintf(line, "Installed: RAM %u KB (%u pages)   ROM %u KB (%u pages)",
            conf.ramsize, ramPages, romPages*16, romPages);
        draw_text(dc, line, {body.left+8,body.top+21,body.right-24,body.top+38}, C_TEXT, g_smallFont);

        int listTop = body.top + 41;
        g_bankMapScrollRect = {body.right-15,listTop,body.right-3,body.bottom-3};
        RECT header = {body.left+7,listTop,body.right-20,listTop+18};
        fill_rect(dc,header,C_PANEL);
        draw_text(dc,"ADDRESS / PHYSICAL BANK       READ / WRITE CPU WINDOWS",
            {header.left+3,header.top,header.right-2,header.bottom},C_MUTED,g_boldFont);

        // The list contains the four active CPU windows followed by every
        // installed physical page. It is intentionally model-independent.
        unsigned total = 4 + ramPages + romPages + MAX_CACHE_PAGES + MAX_MISC_PAGES;
#ifdef MOD_GSZ80
        unsigned gsRomPages = (conf.gs_type == 1) ? MAX_GSROM_PAGES : 0;
        unsigned gsRamPages = (conf.gs_type == 1) ? (unsigned)temp.gs_ram_mask + 1 : 0;
        total += gsRomPages + gsRamPages;
#endif
        g_bankMapRowCount = total;
        unsigned visible = (unsigned)max(1,(g_bankMapScrollRect.bottom-g_bankMapScrollRect.top-2)/18);
        unsigned maxScroll = total > visible ? total-visible : 0;
        if (g_bankMapScroll > maxScroll) g_bankMapScroll = maxScroll;

        int y = listTop + 19;
        unsigned first = g_bankMapScroll;
        unsigned last = min(total, first + visible);
        for (unsigned index=first; index<last; ++index) {
            line[0] = 0;
            if (index < 4) {
                unsigned slot = index;
                describe_memory_pointer(readBanks[slot], readName, sizeof(readName));
                describe_memory_pointer(writeBanks[slot], writeName, sizeof(writeName));
                sprintf(line,"CPU %04X-%04X     R: %-25s W: %s",
                    slot*PAGE,(slot+1)*PAGE-1,readName,writeName);
                if ((int)index == g_selectedBankMapRow)
                    fill_rect(dc,{body.left+4,y,body.right-19,y+17},RGB(43,78,105));
                if (readBanks[slot] != writeBanks[slot])
                    fill_rect(dc,{body.left+4,y,body.left+7,y+17},RGB(205,145,55));
                draw_text(dc,line,{body.left+9,y,body.right-21,y+17},
                    readBanks[slot] != writeBanks[slot] ? C_YELLOW : C_TEXT,g_smallFont);
            } else {
                unsigned pageIndex = index - 4;
                const char *kind = nullptr;
                unsigned page = 0;
                const unsigned char *base = nullptr;
                unsigned pages = 0;
                bool isGs = false;
                if (pageIndex < ramPages) {
                    kind="RAM"; page=pageIndex; base=RAM_BASE_M; pages=ramPages;
                } else if ((pageIndex -= ramPages) < romPages) {
                    kind="ROM"; page=pageIndex; base=ROM_BASE_M; pages=romPages;
                } else if ((pageIndex -= romPages) < MAX_CACHE_PAGES) {
                    kind="CACHE"; page=pageIndex; base=CACHE_M; pages=MAX_CACHE_PAGES;
                } else if ((pageIndex -= MAX_CACHE_PAGES) < MAX_MISC_PAGES) {
                    kind="MISC"; page=pageIndex; base=MISC_BASE_M; pages=MAX_MISC_PAGES;
#ifdef MOD_GSZ80
                } else if ((pageIndex -= MAX_MISC_PAGES) < gsRomPages) {
                    kind="GS ROM"; page=pageIndex; base=ROM_GS_M; pages=gsRomPages; isGs=true;
                } else if ((pageIndex -= gsRomPages) < gsRamPages) {
                    kind="GS RAM"; page=pageIndex; base=GSRAM_M; pages=gsRamPages; isGs=true;
#endif
                }
                unsigned readSlots=0, writeSlots=0;
                if (base) {
                    for (unsigned slot=0;slot<4;++slot) {
                        if (pointer_in_page(readBanks[slot],base,pages,page)) readSlots |= 1u<<slot;
                        if (pointer_in_page(writeBanks[slot],base,pages,page)) writeSlots |= 1u<<slot;
                    }
                }
                char mapping[64];
                if (readSlots || writeSlots) {
                    sprintf(mapping,"R:%c%c%c%c W:%c%c%c%c",
                        (readSlots&1)?'0':'-',(readSlots&2)?'1':'-',
                        (readSlots&4)?'2':'-',(readSlots&8)?'3':'-',
                        (writeSlots&1)?'0':'-',(writeSlots&2)?'1':'-',
                        (writeSlots&4)?'2':'-',(writeSlots&8)?'3':'-');
                } else strcpy(mapping,isGs?"not CPU-mapped":"not mapped");
                sprintf(line,"%-6s #%03X  %s",kind?kind:"UNKNOWN",page,mapping);
                if ((int)index == g_selectedBankMapRow)
                    fill_rect(dc,{body.left+4,y,body.right-19,y+17},RGB(43,78,105));
                COLORREF color = (readSlots || writeSlots) ? C_GREEN : C_TEXT;
                draw_text(dc,line,{body.left+13,y,body.right-21,y+17},color,g_smallFont);
            }
            y += 18;
        }
        draw_scrollbar(dc,g_bankMapScrollRect,
            scroll_percent(g_bankMapScroll,maxScroll));
    }
    static void browse_log_path(HWND hwnd, unsigned cpu)
    {
        char path[MAX_PATH];
        port_ef_log_get_path(cpu, path, sizeof(path));

        OPENFILENAMEA dialog = {};
        dialog.lStructSize = sizeof(dialog);
        dialog.hwndOwner = hwnd;
        dialog.lpstrFilter = "Text log (*.txt)\0*.txt\0All files (*.*)\0*.*\0\0";
        dialog.lpstrFile = path;
        dialog.nMaxFile = sizeof(path);
        dialog.lpstrTitle = cpu == 0 ? "Select MAIN Z80 log file" : "Select NeoGS Z80 log file";
        dialog.lpstrDefExt = "txt";
        dialog.Flags = OFN_EXPLORER | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
        if (GetSaveFileNameA(&dialog))
            port_ef_log_set_path(cpu, path);
    }

    static void draw_logging(HDC dc, RECT body)
    {
        port_ef_log_initialize();
        const int rowHeight = 32;
        const int labelWidth = 145;
        const int toggleWidth = 76;
        const int browseWidth = 82;
        int y = body.top + 8;
        int left = body.left + 8;
        int right = body.right - 8;

        draw_text(dc, "MAIN Z80 / PORT EF",
            {left,y,right,y+24}, C_BLUEHI, g_boldFont);
        g_logMainToggleRect = {left+labelWidth,y,left+labelWidth+toggleWidth,y+24};
        button(dc,g_logMainToggleRect,
            port_ef_log_is_enabled(0) ? "ON" : "OFF",
            port_ef_log_is_enabled(0));
        RECT mainPath = {left+labelWidth+toggleWidth+8,y,
            right-browseWidth-7,y+24};
        fill_rect(dc,mainPath,C_BG);
        frame_rect(dc,mainPath,C_BORDER);
        char path[MAX_PATH];
        port_ef_log_get_path(0,path,sizeof(path));
        draw_text(dc,path,{mainPath.left+6,y,mainPath.right-5,y+24},
            C_TEXT,g_smallFont,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
        g_logMainBrowseRect = {right-browseWidth,y,right,y+24};
        button(dc,g_logMainBrowseRect,"Browse...",false);

        y += rowHeight;
        draw_text(dc, "NeoGS Z80 / PORT EF",
            {left,y,right,y+24}, C_BLUEHI, g_boldFont);
        g_logGsToggleRect = {left+labelWidth,y,left+labelWidth+toggleWidth,y+24};
        button(dc,g_logGsToggleRect,
            port_ef_log_is_enabled(1) ? "ON" : "OFF",
            port_ef_log_is_enabled(1));
        RECT gsPath = {left+labelWidth+toggleWidth+8,y,
            right-browseWidth-7,y+24};
        fill_rect(dc,gsPath,C_BG);
        frame_rect(dc,gsPath,C_BORDER);
        port_ef_log_get_path(1,path,sizeof(path));
        draw_text(dc,path,{gsPath.left+6,y,gsPath.right-5,y+24},
            C_TEXT,g_smallFont,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
        g_logGsBrowseRect = {right-browseWidth,y,right,y+24};
        button(dc,g_logGsBrowseRect,"Browse...",false);

        draw_text(dc,"Each CPU writes to its own file. Both paths default to the directory of the loaded image/file.",
            {left,y+29,right,y+47},C_MUTED,g_smallFont);
        y += 54;
        draw_text(dc,"INSTRUCTION LOGGING",{left,y,right,y+20},C_BLUEHI,g_boldFont);
        unsigned selectedCpu=g_cpu?g_cpu->GetIdx():CpuMgr.GetCurrentCpu(); if(selectedCpu>1)selectedCpu=0;
        char tracePath[MAX_PATH]; instruction_log_get_path(selectedCpu,tracePath,sizeof(tracePath)); y+=22;
        draw_text(dc,selectedCpu==0?"MAIN Z80":"NeoGS Z80",{left,y,left+labelWidth,y+22},C_TEXT,g_smallFont);
        g_instructionToggleRect={left+labelWidth,y,left+labelWidth+toggleWidth,y+22}; button(dc,g_instructionToggleRect,instruction_log_is_enabled(selectedCpu)?"STOP":"START",instruction_log_is_enabled(selectedCpu));
        RECT traceFile={left+labelWidth+toggleWidth+8,y,right-browseWidth-7,y+22}; fill_rect(dc,traceFile,C_BG); frame_rect(dc,traceFile,C_BORDER);
        draw_text(dc,tracePath,{traceFile.left+5,y,traceFile.right-4,y+22},C_TEXT,g_smallFont,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
        g_instructionBrowseRect={right-browseWidth,y,right,y+22}; button(dc,g_instructionBrowseRect,"Browse...",false); y+=27;
        g_instructionTicksRect={left,y,left+125,y+22}; button(dc,g_instructionTicksRect,instruction_log_get_ticks()?"T-states ON":"T-states OFF",instruction_log_get_ticks());
        g_instructionClearRect={left+134,y,left+220,y+22}; button(dc,g_instructionClearRect,"Clear log",false);
        draw_text(dc,"Trace records T-states, PC and the disassembled instruction.",{left+230,y,right,y+22},C_MUTED,g_smallFont);
    }

    static void draw_bottom(HDC dc, RECT r)
    {
        fill_rect(dc,r,C_PANEL);
        frame_rect(dc,r,C_BORDER);
        const char *labels[]={"Immediate","Breakpoints","Logging","Bank Map"};
        int x=r.left+7;
        for (int i=0;i<4;++i) {
            SIZE z={0,0};
            HGDIOBJ old=SelectObject(dc,g_boldFont);
            GetTextExtentPoint32A(dc,labels[i],(int)strlen(labels[i]),&z);
            SelectObject(dc,old);
            RECT tab={x,r.top+5,x+max(94,(int)z.cx+25),r.top+31};
            g_tabRects[i]=tab;
            fill_rect(dc,tab,i==g_activeTab?C_BG:C_PANEL2);
            frame_rect(dc,tab,i==g_activeTab?C_BLUE:C_BORDER);
            draw_text(dc,labels[i],tab,i==g_activeTab?C_BLUEHI:C_MUTED,g_boldFont);
            x=tab.right+5;
        }
        RECT body={r.left+10,r.top+37,r.right-10,r.bottom-8};
        fill_rect(dc,body,C_PANEL2);
        if (g_activeTab==TAB_IMMEDIATE) {
            draw_text(dc,"Debugger console",{body.left+8,body.top+5,body.right-8,body.top+24},C_GREEN,g_font);
            draw_text(dc,"> _",{body.left+8,body.top+28,body.right-8,body.bottom-2},C_TEXT,g_font);
        } else if (g_activeTab==TAB_BREAKPOINTS) {
            g_bpxAddRect={body.left+8,body.top+4,body.left+92,body.top+29};
            g_bpxDeleteRect={body.left+100,body.top+4,body.left+190,body.top+29};
            button(dc,g_bpxAddRect,"+ Create",true);
            button(dc,g_bpxDeleteRect,"- Delete",false);
            if (!g_cpu) {
                draw_text(dc,"CPU is not connected.",{body.left+8,body.top+36,body.right-8,body.bottom-2},C_MUTED,g_font);
            } else {
                char item[96];
                int y=body.top+36;
                unsigned shown=0;
                for (unsigned address=0; address<0x10000 && y+19<body.bottom-2; ) {
                    if (!(g_cpu->membits[address] & MEMBITS_BPX)) { ++address; continue; }
                    unsigned start=address, end=address;
                    while (end<0xffff && (g_cpu->membits[end+1] & MEMBITS_BPX)) ++end;
                    sprintf(item,end==start ? "*  %04X" : "*  %04X-%04X",start,end);
                    RECT row={body.left+5,y,body.left+220,y+19};
                    if ((int)start==g_selectedBreakpointStart)
                        fill_rect(dc,row,RGB(43,78,105));
                    draw_text(dc,item,{body.left+10,y,body.left+215,y+19},
                        RGB(235,145,165),g_font);
                    y+=20;
                    ++shown;
                    address=end+1;
                }
                if (!shown)
                    draw_text(dc,"No execution breakpoints are currently registered.",
                        {body.left+8,body.top+38,body.right-8,body.bottom-2},C_MUTED,g_font);
                else {
                    sprintf(item,"%u range(s)",shown);
                    draw_text(dc,item,{body.right-180,body.top+7,body.right-8,body.top+25},C_MUTED,g_font);
                }
            }
        } else if (g_activeTab==TAB_LOGGING) {
            draw_logging(dc,body);
        } else {
            draw_bank_map(dc, body);
        }
    }

    static void paint_debugger(HWND hwnd)
    {
        PAINTSTRUCT ps;
        HDC target=BeginPaint(hwnd,&ps);
        RECT client;
        GetClientRect(hwnd,&client);
        const int width=client.right-client.left;
        const int height=client.bottom-client.top;

        // Render the complete frame off-screen, then present it in one BitBlt.
        // This prevents the dark panels/text from being visibly cleared and redrawn
        // separately on every 150 ms refresh.
        HDC dc=CreateCompatibleDC(target);
        HBITMAP bitmap=CreateCompatibleBitmap(target,width,height);
        HBITMAP previous=(HBITMAP)SelectObject(dc,bitmap);

        fill_rect(dc,client,C_BG);
        RECT cpu,stack,code,memory,bottom;
        layout_rects(hwnd,cpu,stack,code,memory,bottom);
        button(dc,g_resetRect,"Reset",false);
        button(dc,g_hardResetRect,"Hard Reset",false);
        button(dc,g_nmiRect,"NMI",false);
        button(dc,g_videoRect,g_videoAlwaysOnTop ? "Video: ON" : "Video",g_videoAlwaysOnTop);
        button(dc,g_saveRect,"Save",false);
        button(dc,g_pauseRect,"Pause / Run",true);
        button(dc,g_overRect,"Over  F10",false);
        button(dc,g_stepRect,"Into  F11",false);
        button(dc,g_outRect,"Out  Shift+F11",false);
        draw_cpu(dc,cpu);
        draw_stack(dc,stack);
        draw_code(dc,code);
        draw_memory(dc,memory);
        draw_bottom(dc,bottom);

        BitBlt(target,0,0,width,height,dc,0,0,SRCCOPY);
        SelectObject(dc,previous);
        DeleteObject(bitmap);
        DeleteDC(dc);
        EndPaint(hwnd,&ps);
    }

    static unsigned code_previous_address(unsigned address)
    {
        address &= 0xffff;
        // Z80 instructions are at most four bytes. Find an instruction
        // immediately preceding the current top address.
        for (unsigned distance=1; distance<=4; ++distance) {
            unsigned candidate=(address-distance)&0xffff;
            char text[256];
            int length=debugger_disasm_line(candidate,text);
            if (length==(int)distance)
                return candidate;
        }
        // If the byte stream is ambiguous, move back one byte rather than
        // making the pane impossible to scroll upward.
        return (address-1)&0xffff;
    }

    static void scroll_code(int rows)
    {
        if (!g_cpu || !rows) return;
        while (rows>0) {
            char text[256];
            int length=debugger_disasm_line(g_codeTopAddress&0xffff,text);
            if (length<=0 || length>4) length=1;
            g_codeTopAddress=min(code_max_top(),g_codeTopAddress+(unsigned)length);
            --rows;
        }
        while (rows<0) {
            g_codeTopAddress=(g_codeTopAddress==0)?0:code_previous_address(g_codeTopAddress);
            ++rows;
        }
    }

    static void scroll_memory(int rows)
    {
        long next=(long)g_memoryTopAddress+(long)rows*16;
        if (next<0) next=0;
        if (next>(long)memory_max_top()) next=(long)memory_max_top();
        g_memoryTopAddress=(unsigned)next;
    }

    static void resume_emulation()
    {
        if (g_cpu) g_cpu->dbgbreak=0;
        dbgbreak=0;
    }

    static bool toggle_selected_code_breakpoint()
    {
        if (!g_cpu || g_selectedCodeAddress < 0 || g_selectedCodeAddress > 0xffff)
            return false;
        const unsigned address = (unsigned)g_selectedCodeAddress;
        if (g_cpu->membits[address] & MEMBITS_BPX)
            g_cpu->membits[address] &= (unsigned char)~MEMBITS_BPX;
        else
            g_cpu->membits[address] |= MEMBITS_BPX;
        g_cpu->dbgchk = isbrk(*g_cpu);
        if (g_window) InvalidateRect(g_window, nullptr, FALSE);
        return true;
    }


    static void save_dialog_set_font(HWND control)
    {
        SendMessage(control, WM_SETFONT, (WPARAM)g_font, TRUE);
    }

    static void save_dialog_default_path(char *path, size_t capacity, bool disassembly)
    {
        if (!path || !capacity) return;
        path[0] = 0;
        char logPath[MAX_PATH] = {};
        unsigned cpuIndex = g_cpu ? g_cpu->GetIdx() : 0;
        port_ef_log_get_path(cpuIndex, logPath, sizeof(logPath));
        if (logPath[0]) {
            char *slash1 = strrchr(logPath, '\\');
            char *slash2 = strrchr(logPath, '/');
            char *slash = slash1;
            if (!slash || (slash2 && slash2 > slash)) slash = slash2;
            if (slash) {
                size_t directoryLength = (size_t)(slash - logPath + 1);
                if (directoryLength + 16 < capacity) {
                    memcpy(path, logPath, directoryLength);
                    path[directoryLength] = 0;
                }
            }
        }
        const char *name = disassembly ? "code.asm" : "memory.bin";
        if (strlen(path) + strlen(name) < capacity)
            strcat(path, name);
    }

    // Forward declaration: the path-update handler uses this helper before its definition.
    static void save_dialog_set_extension(char *path, size_t capacity, const char *extension);

    static void save_dialog_update_path_extension()
    {
        if (!g_savePathEdit || !g_saveSourceCombo) return;
        char path[MAX_PATH] = {};
        GetWindowTextA(g_savePathEdit, path, sizeof(path));
        save_dialog_set_extension(path, sizeof(path),
            SendMessage(g_saveSourceCombo, CB_GETCURSEL, 0, 0) == 0 ? ".asm" : ".bin");
        SetWindowTextA(g_savePathEdit, path);
    }

    static void save_dialog_set_extension(char *path, size_t capacity, const char *extension)
    {
        char *slash1 = strrchr(path, '\\');
        char *slash2 = strrchr(path, '/');
        char *slash = slash1;
        if (!slash || (slash2 && slash2 > slash))
            slash = slash2;
        char *dot = strrchr(path, '.');
        if (dot && (!slash || dot > slash))
            *dot = 0;
        size_t used = strlen(path);
        if (used + strlen(extension) + 1 < capacity)
            strcat(path, extension);
    }

    static bool save_debugger_range(HWND dialog)
    {
        if (!g_cpu) {
            MessageBoxA(dialog, "No CPU is connected.", "Save", MB_OK | MB_ICONWARNING);
            return false;
        }
        char startText[16] = {}, endText[16] = {}, path[MAX_PATH] = {};
        GetWindowTextA(g_saveStartEdit, startText, sizeof(startText));
        GetWindowTextA(g_saveEndEdit, endText, sizeof(endText));
        GetWindowTextA(g_savePathEdit, path, sizeof(path));
        char *endStart = nullptr, *endEnd = nullptr;
        unsigned long start = strtoul(startText, &endStart, 16);
        unsigned long end = strtoul(endText, &endEnd, 16);
        if (!startText[0] || !endText[0] || !endStart || *endStart ||
            !endEnd || *endEnd || start > 0xffff || end > 0xffff || start > end) {
            MessageBoxA(dialog, "Enter a valid address range from 0000 to FFFF.", "Save", MB_OK | MB_ICONWARNING);
            return false;
        }
        if (!path[0]) {
            MessageBoxA(dialog, "Select an output file.", "Save", MB_OK | MB_ICONWARNING);
            return false;
        }

        const bool disassembly = SendMessage(g_saveSourceCombo, CB_GETCURSEL, 0, 0) == 0;
        save_dialog_set_extension(path, sizeof(path), disassembly ? ".asm" : ".bin");
        FILE *file = fopen(path, disassembly ? "w" : "wb");
        if (!file) {
            MessageBoxA(dialog, "The output file could not be opened.", "Save", MB_OK | MB_ICONERROR);
            return false;
        }

        bool ok = true;
        if (disassembly) {
            unsigned address = (unsigned)start;
            while (address <= (unsigned)end) {
                char decoded[256] = {};
                int length = debugger_disasm_line(address, decoded);
                if (length <= 0 || length > 4)
                    length = 1;
                if (address + (unsigned)length - 1 > (unsigned)end)
                    break;
                if (fprintf(file, "%04X  %s\n", address, decoded) < 0) {
                    ok = false;
                    break;
                }
                address += (unsigned)length;
            }
        } else {
            for (unsigned address = (unsigned)start; address <= (unsigned)end; ++address) {
                if (fputc((int)(g_cpu->DirectRm(address) & 0xff), file) == EOF) {
                    ok = false;
                    break;
                }
            }
        }
        if (fclose(file) != 0)
            ok = false;
        if (!ok) {
            MessageBoxA(dialog, "An error occurred while writing the file.", "Save", MB_OK | MB_ICONERROR);
            return false;
        }
        MessageBoxA(dialog, "File saved successfully.", "Save", MB_OK | MB_ICONINFORMATION);
        return true;
    }

    static LRESULT CALLBACK SaveDialogWndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
    {
        switch (message) {
        case WM_CREATE: {
            HWND owner = GetWindow(hwnd, GW_OWNER);
            if (owner) EnableWindow(owner, FALSE);
            HWND sourceLabel = CreateWindowExA(0, "STATIC", "SOURCE",
                WS_CHILD | WS_VISIBLE | SS_OWNERDRAW,
                18, 16, 78, 24, hwnd, nullptr, hIn, nullptr);
            g_saveSourceCombo = CreateWindowExA(WS_EX_CLIENTEDGE, "COMBOBOX", "",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
                105, 16, 390, 180, hwnd, (HMENU)ID_SAVE_SOURCE, hIn, nullptr);
            SendMessageA(g_saveSourceCombo, CB_ADDSTRING, 0, (LPARAM)"Code / Disassembly");
            SendMessageA(g_saveSourceCombo, CB_ADDSTRING, 0, (LPARAM)"Memory");
            SendMessageA(g_saveSourceCombo, CB_SETCURSEL, 0, 0);
            HWND startLabel = CreateWindowExA(0, "STATIC", "Start address:",
                WS_CHILD | WS_VISIBLE | SS_OWNERDRAW,
                18, 55, 105, 24, hwnd, nullptr, hIn, nullptr);
            g_saveStartEdit = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "0000",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                130, 55, 95, 24, hwnd, (HMENU)ID_SAVE_START, hIn, nullptr);
            HWND endLabel = CreateWindowExA(0, "STATIC", "End address:",
                WS_CHILD | WS_VISIBLE | SS_OWNERDRAW,
                245, 55, 95, 24, hwnd, nullptr, hIn, nullptr);
            g_saveEndEdit = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "FFFF",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                345, 55, 95, 24, hwnd, (HMENU)ID_SAVE_END, hIn, nullptr);
            HWND fileLabel = CreateWindowExA(0, "STATIC", "File:",
                WS_CHILD | WS_VISIBLE | SS_OWNERDRAW,
                18, 94, 78, 24, hwnd, nullptr, hIn, nullptr);
            char defaultPath[MAX_PATH] = {};
            save_dialog_default_path(defaultPath, sizeof(defaultPath), true);
            g_savePathEdit = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", defaultPath,
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                105, 94, 325, 24, hwnd, (HMENU)ID_SAVE_PATH, hIn, nullptr);
            HWND browse = CreateWindowExA(0, "BUTTON", "Browse...",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                438, 93, 88, 26, hwnd, (HMENU)ID_SAVE_BROWSE, hIn, nullptr);
            HWND save = CreateWindowExA(0, "BUTTON", "Save",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                350, 143, 82, 28, hwnd, (HMENU)ID_SAVE_OK, hIn, nullptr);
            HWND cancel = CreateWindowExA(0, "BUTTON", "Cancel",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                444, 143, 82, 28, hwnd, (HMENU)ID_SAVE_CANCEL, hIn, nullptr);
            // Labels are owner-drawn to match the custom dialog background.
            (void)sourceLabel; (void)startLabel; (void)endLabel; (void)fileLabel;
            HWND controls[] = {g_saveSourceCombo,g_saveStartEdit,g_saveEndEdit,g_savePathEdit,browse,save,cancel};
            for (unsigned i=0;i<_countof(controls);++i) save_dialog_set_font(controls[i]);
            return 0;
        }
        case WM_CTLCOLORDLG:
            return (LRESULT)g_saveBackgroundBrush;
        case WM_CTLCOLOREDIT:
        case WM_CTLCOLORLISTBOX: {
            HDC dc = (HDC)wParam;
            SetTextColor(dc, C_TEXT);
            SetBkColor(dc, C_PANEL2);
            return (LRESULT)g_saveEditBrush;
        }
        case WM_CTLCOLORSTATIC: {
            HDC dc = (HDC)wParam;
            SetTextColor(dc, C_MUTED);
            // Static labels must paint an opaque background. Transparent text
            // leaves stale pixels visible when the dialog is repainted.
            SetBkColor(dc, C_BG);
            SetBkMode(dc, OPAQUE);
            return (LRESULT)g_saveBackgroundBrush;
        }
        case WM_DRAWITEM: {
            DRAWITEMSTRUCT *item = (DRAWITEMSTRUCT *)lParam;
            if (item && item->CtlType == ODT_STATIC) {
                char caption[64] = {};
                GetWindowTextA(item->hwndItem, caption, sizeof(caption));
                FillRect(item->hDC, &item->rcItem, g_saveBackgroundBrush);
                SetBkMode(item->hDC, TRANSPARENT);
                SetTextColor(item->hDC, C_MUTED);
                HFONT oldFont = (HFONT)SelectObject(item->hDC, g_smallFont);
                RECT textRect = item->rcItem;
                textRect.left += 1;
                DrawTextA(item->hDC, caption, -1, &textRect,
                    DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
                SelectObject(item->hDC, oldFont);
                return TRUE;
            }
            if (item && item->CtlType == ODT_BUTTON) {
                bool primary = item->CtlID == ID_SAVE_OK;
                HBRUSH face = CreateSolidBrush(primary ? RGB(40,105,160) : RGB(48,57,68));
                FillRect(item->hDC, &item->rcItem, face);
                DeleteObject(face);
                HBRUSH border = CreateSolidBrush(C_BORDER);
                FrameRect(item->hDC, &item->rcItem, border);
                DeleteObject(border);
                SetBkMode(item->hDC, TRANSPARENT);
                SetTextColor(item->hDC, RGB(245,248,251));
                HFONT oldFont = (HFONT)SelectObject(item->hDC, g_smallFont);
                char caption[64] = {};
                GetWindowTextA(item->hwndItem, caption, sizeof(caption));
                DrawTextA(item->hDC, caption, -1, (RECT *)&item->rcItem, DT_CENTER|DT_VCENTER|DT_SINGLELINE);
                SelectObject(item->hDC, oldFont);
                if (item->itemState & ODS_FOCUS) DrawFocusRect(item->hDC, &item->rcItem);
                return TRUE;
            }
            break;
        }
        case WM_COMMAND:
            if (LOWORD(wParam) == ID_SAVE_SOURCE && HIWORD(wParam) == CBN_SELCHANGE) {
                save_dialog_update_path_extension();
                return 0;
            }
            switch (LOWORD(wParam)) {
            case ID_SAVE_BROWSE: {
                char path[MAX_PATH] = {};
                GetWindowTextA(g_savePathEdit, path, sizeof(path));
                const bool disassembly = SendMessage(g_saveSourceCombo, CB_GETCURSEL, 0, 0) == 0;
                OPENFILENAMEA pick = {};
                pick.lStructSize = sizeof(pick);
                pick.hwndOwner = hwnd;
                pick.lpstrFilter = disassembly
                    ? "Assembly source (*.asm)\0*.asm\0All files (*.*)\0*.*\0\0"
                    : "Binary memory image (*.bin)\0*.bin\0All files (*.*)\0*.*\0\0";
                pick.lpstrFile = path;
                pick.nMaxFile = sizeof(path);
                pick.lpstrTitle = "Select output file";
                pick.lpstrDefExt = disassembly ? "asm" : "bin";
                pick.Flags = OFN_EXPLORER | OFN_PATHMUSTEXIST | OFN_OVERWRITEPROMPT | OFN_NOCHANGEDIR;
                if (GetSaveFileNameA(&pick))
                    SetWindowTextA(g_savePathEdit, path);
                return 0;
            }
            case ID_SAVE_OK:
                if (save_debugger_range(hwnd)) DestroyWindow(hwnd);
                return 0;
            case ID_SAVE_CANCEL:
                DestroyWindow(hwnd);
                return 0;
            }
            break;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC dc = BeginPaint(hwnd, &ps);
            RECT client; GetClientRect(hwnd, &client);
            fill_rect(dc, client, C_BG);
            panel(dc, {8,8,client.right-8,client.bottom-8}, "SAVE MEMORY / DISASSEMBLY");
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_CLOSE:
            DestroyWindow(hwnd);
            return 0;
        case WM_DESTROY: {
            if (g_saveBackgroundBrush) { DeleteObject(g_saveBackgroundBrush); g_saveBackgroundBrush = nullptr; }
            if (g_saveEditBrush) { DeleteObject(g_saveEditBrush); g_saveEditBrush = nullptr; }
            HWND owner = GetWindow(hwnd, GW_OWNER);
            if (owner) {
                EnableWindow(owner, TRUE);
                SetForegroundWindow(owner);
            }
            g_saveWindow = nullptr;
            g_saveSourceCombo = g_saveStartEdit = g_saveEndEdit = g_savePathEdit = nullptr;
            return 0;
        }
        }
        return DefWindowProc(hwnd, message, wParam, lParam);
    }

    static void open_save_dialog()
    {
        if (g_saveWindow) {
            SetForegroundWindow(g_saveWindow);
            return;
        }
        WNDCLASSEXA wc = {};
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = SaveDialogWndProc;
        wc.hInstance = hIn ? hIn : GetModuleHandle(nullptr);
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.hbrBackground = g_saveBackgroundBrush = CreateSolidBrush(C_BG);
        g_saveEditBrush = CreateSolidBrush(C_PANEL2);
        wc.lpszClassName = "PROJECT131_DEBUGGER_SAVE";
        if (!RegisterClassExA(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
            return;
        g_saveWindow = CreateWindowExA(WS_EX_DLGMODALFRAME, wc.lpszClassName,
            "Save debugger data", WS_POPUP | WS_CAPTION | WS_SYSMENU,
            CW_USEDEFAULT, CW_USEDEFAULT, 550, 225, g_window, nullptr,
            wc.hInstance, nullptr);
        if (g_saveWindow) {
            ShowWindow(g_saveWindow, SW_SHOW);
            UpdateWindow(g_saveWindow);
            SetForegroundWindow(g_saveWindow);
        }
    }

    static LRESULT CALLBACK DebuggerWndProc(HWND hwnd,UINT message,WPARAM wParam,LPARAM lParam)
    {
        switch(message) {
        case WM_CREATE:
            g_window=hwnd;
            g_font=CreateFontA(-14,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,ANSI_CHARSET,
                OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,DEFAULT_QUALITY,FIXED_PITCH|FF_MODERN,"Consolas");
            g_boldFont=CreateFontA(-14,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,ANSI_CHARSET,
                OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,DEFAULT_QUALITY,FIXED_PITCH|FF_MODERN,"Consolas");
            g_smallFont=CreateFontA(-12,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,ANSI_CHARSET,
                OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,DEFAULT_QUALITY,FIXED_PITCH|FF_MODERN,"Consolas");
            SetTimer(hwnd,ID_DEBUG_TIMER,150,nullptr);
            return 0;
        case WM_ERASEBKGND: return 1;
        case WM_PAINT: paint_debugger(hwnd); return 0;
        case WM_SIZE: InvalidateRect(hwnd,nullptr,FALSE); return 0;
        case WM_TIMER:            if (wParam==ID_DEBUG_TIMER) {
                if (g_cpu && (!g_scrollInitialized || g_cpu->pc!=g_lastPc)) {
                    g_codeTopAddress=g_cpu->pc&0xffff;
                    if (!g_memoryPhysicalBase && g_memoryFollowPc)
                        g_memoryTopAddress=(g_cpu->pc/16)*16;
                    g_lastPc=g_cpu->pc;
                    g_scrollInitialized=true;
                }
                InvalidateRect(hwnd,nullptr,FALSE);
            }
            return 0;
        case WM_MOUSEWHEEL: {
            POINT pt={(short)LOWORD(lParam),(short)HIWORD(lParam)};
            ScreenToClient(hwnd,&pt);
            int notches=(short)HIWORD(wParam)/WHEEL_DELTA;
            if (!notches) return 0;
            if (PtInRect(&g_codeRect,pt)) {
                scroll_code(-notches*3);
                InvalidateRect(hwnd,&g_codeRect,FALSE);
                return 0;
            }
            if (PtInRect(&g_memoryRect,pt)) {
                scroll_memory(-notches*3);
                InvalidateRect(hwnd,&g_memoryRect,FALSE);
                return 0;
            }
            if (g_activeTab==TAB_BANKMAP) {
                RECT client; GetClientRect(hwnd,&client);
                RECT cpu,stack,code,memory,bottom;
                layout_rects(hwnd,cpu,stack,code,memory,bottom);
                RECT body={bottom.left+10,bottom.top+37,bottom.right-10,bottom.bottom-8};
                if (PtInRect(&body,pt)) {
                    int delta = -notches*3;
                    long next = (long)g_bankMapScroll + delta;
                    unsigned visible = (unsigned)max(1,(g_bankMapScrollRect.bottom-g_bankMapScrollRect.top-2)/18);
                    unsigned maximum = g_bankMapRowCount>visible ? g_bankMapRowCount-visible : 0;
                    if (next<0) next=0;
                    if ((unsigned)next>maximum) next=maximum;
                    g_bankMapScroll=(unsigned)next;
                    InvalidateRect(hwnd,&bottom,FALSE);
                    return 0;
                }
            }
            break;
        }
        case WM_LBUTTONDOWN: {
            int x=LOWORD(lParam),y=HIWORD(lParam);
            POINT mouse={x,y};
            if (CpuMgr.GetCount() > 1 && PtInRect(&g_cpuSelectRect, mouse)) {
                CpuMgr.SwitchCpu();
                g_cpu = &CpuMgr.Cpu();
                g_codeTopAddress = g_cpu->pc & 0xffff;
                g_selectedCodeAddress = (int)(g_cpu->pc & 0xffff);
                g_memoryTopAddress = (g_cpu->pc / 16) * 16;
                g_memoryPhysicalBase = nullptr;
                g_memoryPhysicalLabel[0] = 0;
                g_memoryCursorActive = false;
                g_memoryEditHighNibble = false;
                g_memoryFollowPc = true;
                g_lastPc = g_cpu->pc;
                g_scrollInitialized = true;
                g_selectedBreakpointStart = g_selectedBreakpointEnd = -1;
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            }
            if (PtInRect(&g_codeScrollRect,mouse)) {
                RECT thumb=scrollbar_thumb(g_codeScrollRect,scroll_percent(g_codeTopAddress,code_max_top()));
                g_scrollDrag=1;
                g_scrollDragOffset=PtInRect(&thumb,mouse)?(y-thumb.top):(thumb.bottom-thumb.top)/2;
                if (!PtInRect(&thumb,mouse)) g_codeTopAddress=scroll_address(scrollbar_position_from_y(g_codeScrollRect,y,g_scrollDragOffset),code_max_top());
                SetCapture(hwnd); InvalidateRect(hwnd,&g_codeRect,FALSE); return 0;
            }
            if (PtInRect(&g_memoryScrollRect,mouse)) {
                RECT thumb=scrollbar_thumb(g_memoryScrollRect,scroll_percent(g_memoryTopAddress,memory_max_top()));
                g_scrollDrag=2;
                g_scrollDragOffset=PtInRect(&thumb,mouse)?(y-thumb.top):(thumb.bottom-thumb.top)/2;
                if (!PtInRect(&thumb,mouse)) g_memoryTopAddress=min(memory_max_top(),(scroll_address(scrollbar_position_from_y(g_memoryScrollRect,y,g_scrollDragOffset),memory_max_top())/16)*16);
                SetCapture(hwnd); InvalidateRect(hwnd,&g_memoryRect,FALSE); return 0;
            }
            if (PtInRect(&g_codeRect, mouse) && y >= g_codeRect.top + 36 &&
                y < g_codeRect.bottom - 4 && x < g_codeScrollRect.left - 4 && g_cpu) {
                int row = (y - (g_codeRect.top + 36)) / 19;
                unsigned address = g_codeTopAddress & 0xffff;
                for (int i = 0; i < row; ++i) {
                    char decoded[256];
                    int length = debugger_disasm_line(address, decoded);
                    if (length <= 0 || length > 4 || (unsigned)length > 0xffff - address) {
                        address = 0x10000;
                        break;
                    }
                    address += (unsigned)length;
                }
                if (address <= 0xffff) {
                    char decoded[256];
                    if (debugger_disasm_line(address, decoded) > 0) {
                        g_selectedCodeAddress = (int)address;
                        SetForegroundWindow(hwnd);
                        SetActiveWindow(hwnd);
                        SetFocus(hwnd);
                        InvalidateRect(hwnd, &g_codeRect, FALSE);
                    }
                }
                return 0;
            }
            if (PtInRect(&g_memoryRect, mouse) && y >= g_memoryRect.top + 36 &&
                y < g_memoryRect.bottom - 4 && x < g_memoryScrollRect.left - 4) {
                TEXTMETRICA metrics = {};
                HDC measureDc = GetDC(hwnd);
                HFONT oldFont = (HFONT)SelectObject(measureDc, g_smallFont ? g_smallFont : g_font);
                GetTextMetricsA(measureDc, &metrics);
                SelectObject(measureDc, oldFont);
                ReleaseDC(hwnd, measureDc);
                int charWidth = metrics.tmAveCharWidth ? metrics.tmAveCharWidth : 7;
                int row = (y - (g_memoryRect.top + 36)) / 19;
                int relativeX = x - (g_memoryRect.left + 7 + 6 * charWidth);
                if (relativeX >= 0 && relativeX < 16 * 3 * charWidth) {
                    unsigned col = (unsigned)(relativeX / (3 * charWidth));
                    unsigned address = g_memoryTopAddress + (unsigned)row * 16 + col;
                    unsigned limit = g_memoryPhysicalBase ? PAGE : 0x10000u;
                    if (address < limit) {
                        g_memoryCursorAddress = address;
                        g_memoryCursorActive = true;
                        g_memoryFollowPc = false;
                        g_memoryEditHighNibble = false;
                        SetFocus(hwnd);
                        InvalidateRect(hwnd, &g_memoryRect, FALSE);
                        return 0;
                    }
                }
            }
            if (g_activeTab==TAB_BANKMAP) {
                int rowTop=g_bankMapScrollRect.top+19;
                if (y>=rowTop && y<g_bankMapScrollRect.bottom-3 &&
                    x<g_bankMapScrollRect.right-15) {
                    unsigned visibleRow=(unsigned)(y-rowTop)/18;
                    if (select_bank_map_row(g_bankMapScroll+visibleRow)) {
                        g_memoryCursorActive = false;
                        g_memoryEditHighNibble = false;
                        InvalidateRect(hwnd,nullptr,FALSE);
                        InvalidateRect(hwnd,&g_memoryRect,FALSE);
                        InvalidateRect(hwnd,&g_bankMapScrollRect,FALSE);
                        return 0;
                    }
                }
            }
            if (g_activeTab==TAB_BANKMAP && PtInRect(&g_bankMapScrollRect,mouse)) {
                RECT thumb=scrollbar_thumb(g_bankMapScrollRect,scroll_percent(g_bankMapScroll,
                    g_bankMapRowCount>(unsigned)max(1,(g_bankMapScrollRect.bottom-g_bankMapScrollRect.top-2)/18)
                    ? g_bankMapRowCount-(unsigned)max(1,(g_bankMapScrollRect.bottom-g_bankMapScrollRect.top-2)/18) : 0));
                g_scrollDrag=3;
                g_scrollDragOffset=PtInRect(&thumb,mouse)?(y-thumb.top):(thumb.bottom-thumb.top)/2;
                unsigned visible=(unsigned)max(1,(g_bankMapScrollRect.bottom-g_bankMapScrollRect.top-2)/18);
                unsigned maximum=g_bankMapRowCount>visible?g_bankMapRowCount-visible:0;
                g_bankMapScroll=scroll_address(scrollbar_position_from_y(g_bankMapScrollRect,y,g_scrollDragOffset),maximum);
                SetCapture(hwnd); InvalidateRect(hwnd,nullptr,FALSE); return 0;
            }
            if (g_activeTab==TAB_LOGGING) {
                unsigned selectedCpu=g_cpu?g_cpu->GetIdx():CpuMgr.GetCurrentCpu(); if(selectedCpu>1)selectedCpu=0;
                if(PtInRect(&g_instructionToggleRect,mouse)){instruction_log_set_enabled(selectedCpu,!instruction_log_is_enabled(selectedCpu));InvalidateRect(hwnd,nullptr,FALSE);return 0;}
                if(PtInRect(&g_instructionTicksRect,mouse)){instruction_log_set_ticks(!instruction_log_get_ticks());InvalidateRect(hwnd,nullptr,FALSE);return 0;}
                if(PtInRect(&g_instructionClearRect,mouse)){instruction_log_clear(selectedCpu);InvalidateRect(hwnd,nullptr,FALSE);return 0;}
                if(PtInRect(&g_instructionBrowseRect,mouse)){char path[MAX_PATH];instruction_log_get_path(selectedCpu,path,sizeof(path));OPENFILENAMEA dlg={};dlg.lStructSize=sizeof(dlg);dlg.hwndOwner=hwnd;dlg.lpstrFilter="Log files (*.log)\0*.log\0All files (*.*)\0*.*\0\0";dlg.lpstrFile=path;dlg.nMaxFile=sizeof(path);dlg.lpstrTitle="Select instruction log";dlg.lpstrDefExt="log";dlg.Flags=OFN_EXPLORER|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;if(GetSaveFileNameA(&dlg))instruction_log_set_path(selectedCpu,path);InvalidateRect(hwnd,nullptr,FALSE);return 0;}
                if (PtInRect(&g_logMainToggleRect,mouse)) {
                    port_ef_log_set_enabled(0,!port_ef_log_is_enabled(0));
                    InvalidateRect(hwnd,nullptr,FALSE);
                    return 0;
                }
                if (PtInRect(&g_logGsToggleRect,mouse)) {
                    port_ef_log_set_enabled(1,!port_ef_log_is_enabled(1));
                    InvalidateRect(hwnd,nullptr,FALSE);
                    return 0;
                }
                if (PtInRect(&g_logMainBrowseRect,mouse)) {
                    browse_log_path(hwnd,0);
                    InvalidateRect(hwnd,nullptr,FALSE);
                    return 0;
                }
                if (PtInRect(&g_logGsBrowseRect,mouse)) {
                    browse_log_path(hwnd,1);
                    InvalidateRect(hwnd,nullptr,FALSE);
                    return 0;
                }
            }
            if (g_activeTab==TAB_BREAKPOINTS && g_cpu) {
                if (PtInRect(&g_bpxAddRect,mouse)) {
                    mon_bpx_edit(g_window);
                    InvalidateRect(hwnd,nullptr,FALSE);
                    return 0;
                }
                if (PtInRect(&g_bpxDeleteRect,mouse)) {
                    if (g_selectedBreakpointStart>=0 && g_selectedBreakpointEnd>=g_selectedBreakpointStart) {
                        for (unsigned a=(unsigned)g_selectedBreakpointStart; a<=(unsigned)g_selectedBreakpointEnd; ++a)
                            g_cpu->membits[a] &= (unsigned char)~MEMBITS_BPX;
                        g_cpu->dbgchk=isbrk(*g_cpu);
                        g_selectedBreakpointStart=g_selectedBreakpointEnd=-1;
                        InvalidateRect(hwnd,nullptr,FALSE);
                    }
                    return 0;
                }
                RECT cRect,sRect,codeRect,memoryRect,bottomRect;
                layout_rects(hwnd,cRect,sRect,codeRect,memoryRect,bottomRect);
                int listY=bottomRect.top+37+36;
                if (y>=listY && y<bottomRect.bottom-8) {
                    unsigned row=(unsigned)(y-listY)/20;
                    unsigned index=0;
                    for (unsigned address=0; address<0x10000; ) {
                        if (!(g_cpu->membits[address]&MEMBITS_BPX)) { ++address; continue; }
                        unsigned start=address,end=address;
                        while (end<0xffff && (g_cpu->membits[end+1]&MEMBITS_BPX)) ++end;
                        if (index++==row) {
                            // A single click only selects the breakpoint row.
                            // Editing is reserved for WM_LBUTTONDBLCLK below.
                            g_selectedBreakpointStart=(int)start;
                            g_selectedBreakpointEnd=(int)end;
                            InvalidateRect(hwnd,nullptr,FALSE);
                            return 0;
                        }
                        address=end+1;
                    }
                }
            }
            if (PtInRect(&g_resetRect,POINT{x,y})) { main_reset(); InvalidateRect(hwnd,nullptr,FALSE); return 0; }
            if (PtInRect(&g_hardResetRect,POINT{x,y})) { main_hard_reset(); InvalidateRect(hwnd,nullptr,FALSE); return 0; }
            if (PtInRect(&g_nmiRect,POINT{x,y})) { main_nmi(); InvalidateRect(hwnd,nullptr,FALSE); return 0; }
            if (PtInRect(&g_saveRect,POINT{x,y})) {
                open_save_dialog();
                return 0;
            }
            if (PtInRect(&g_videoRect,POINT{x,y})) {
                g_videoAlwaysOnTop = !g_videoAlwaysOnTop;
                if (IsWindow(wnd))
                    SetWindowPos(wnd, g_videoAlwaysOnTop ? HWND_TOPMOST : HWND_NOTOPMOST,
                        0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
                InvalidateRect(hwnd,nullptr,FALSE);
                return 0;
            }
            if (PtInRect(&g_pauseRect,POINT{x,y})) {
                if (dbgbreak) resume_emulation(); else main_pause_toggle();
                InvalidateRect(hwnd,nullptr,FALSE); return 0;
            }
            if (PtInRect(&g_overRect,POINT{x,y})) { mon_stepover(); InvalidateRect(hwnd,nullptr,FALSE); return 0; }
            if (PtInRect(&g_stepRect,POINT{x,y})) { mon_step(); InvalidateRect(hwnd,nullptr,FALSE); return 0; }
            if (PtInRect(&g_outRect,POINT{x,y})) { mon_exitsub(); InvalidateRect(hwnd,nullptr,FALSE); return 0; }
            for (int i=0;i<4;++i) if (PtInRect(&g_tabRects[i],POINT{x,y})) {
                g_activeTab=i; InvalidateRect(hwnd,nullptr,FALSE); return 0;
            }
            return 0;
        }
        case WM_LBUTTONDBLCLK: {
            POINT mouse={LOWORD(lParam),HIWORD(lParam)};
            RECT cpu,stack,code,memory,bottom;
            layout_rects(hwnd,cpu,stack,code,memory,bottom);
            int firstRowY=stack.top+37+24;
            if (g_activeTab==TAB_BREAKPOINTS && g_cpu) {
                RECT cRect,sRect,codeRect,memoryRect,bottomRect;
                layout_rects(hwnd,cRect,sRect,codeRect,memoryRect,bottomRect);
                int listY=bottomRect.top+37+36;
                if (mouse.y>=listY && mouse.y<bottomRect.bottom-8) {
                    unsigned row=(unsigned)(mouse.y-listY)/20;
                    unsigned index=0;
                    for (unsigned address=0; address<0x10000; ) {
                        if (!(g_cpu->membits[address]&MEMBITS_BPX)) { ++address; continue; }
                        unsigned start=address,end=address;
                        while (end<0xffff && (g_cpu->membits[end+1]&MEMBITS_BPX)) ++end;
                        if (index++==row) {
                            g_selectedBreakpointStart=(int)start;
                            g_selectedBreakpointEnd=(int)end;
                            if (mon_bpx_edit(g_window,start,end))
                                g_selectedBreakpointStart=g_selectedBreakpointEnd=-1;
                            InvalidateRect(hwnd,nullptr,FALSE);
                            return 0;
                        }
                        address=end+1;
                    }
                }
            }
            if (g_cpu && PtInRect(&stack,mouse) && mouse.y>=firstRowY) {
                unsigned row=(unsigned)(mouse.y-firstRowY)/20;
                if (row<18 && firstRowY+(int)row*20+19<stack.bottom-5) {
                    unsigned address=(g_cpu->sp+row*2)&0xffff;
                    unsigned lo=g_cpu->DirectRm(address);
                    unsigned hi=g_cpu->DirectRm((address+1)&0xffff);
                    g_codeTopAddress=(lo|(hi<<8))&0xffff;
                    InvalidateRect(hwnd,&g_codeRect,FALSE);
                    return 0;
                }
            }
            break;
        }
        case WM_MOUSEMOVE:
            if (g_scrollDrag==1) {
                POINT pt={LOWORD(lParam),HIWORD(lParam)};
                g_codeTopAddress=scroll_address(scrollbar_position_from_y(g_codeScrollRect,pt.y,g_scrollDragOffset),code_max_top());
                InvalidateRect(hwnd,&g_codeRect,FALSE); return 0;
            }
            if (g_scrollDrag==2) {
                POINT pt={LOWORD(lParam),HIWORD(lParam)};
                g_memoryTopAddress=min(memory_max_top(),(scroll_address(scrollbar_position_from_y(g_memoryScrollRect,pt.y,g_scrollDragOffset),memory_max_top())/16)*16);
                InvalidateRect(hwnd,&g_memoryRect,FALSE); return 0;
            }
            if (g_scrollDrag==3) {
                POINT pt={LOWORD(lParam),HIWORD(lParam)};
                unsigned visible=(unsigned)max(1,(g_bankMapScrollRect.bottom-g_bankMapScrollRect.top-2)/18);
                unsigned maximum=g_bankMapRowCount>visible?g_bankMapRowCount-visible:0;
                g_bankMapScroll=scroll_address(scrollbar_position_from_y(g_bankMapScrollRect,pt.y,g_scrollDragOffset),maximum);
                if (g_bankMapScroll>maximum) g_bankMapScroll=maximum;
                InvalidateRect(hwnd,nullptr,FALSE); return 0;
            }
            break;
        case WM_LBUTTONUP:
            if (g_scrollDrag) { g_scrollDrag=0; ReleaseCapture(); return 0; }
            break;
        case WM_CHAR: {
            // Space is handled once by main_pause() after process_msgs().
            // Do not toggle here: TranslateMessage() also emits WM_CHAR for it.
            if (!g_memoryCursorActive || !g_cpu) break;
            unsigned char ch = (unsigned char)wParam;
            unsigned nibble;
            if (ch >= '0' && ch <= '9') nibble = ch - '0';
            else if (ch >= 'a' && ch <= 'f') nibble = ch - 'a' + 10;
            else if (ch >= 'A' && ch <= 'F') nibble = ch - 'A' + 10;
            else break;
            if (!g_memoryEditHighNibble) {
                g_memoryEditPending = (unsigned char)(nibble << 4);
                g_memoryEditHighNibble = true;
            } else {
                unsigned char value = (unsigned char)(g_memoryEditPending | nibble);
                if (g_memoryPhysicalBase)
                    const_cast<unsigned char *>(g_memoryPhysicalBase)[g_memoryCursorAddress] = value;
                else
                    debugger_cpu_write(g_memoryCursorAddress, value);
                g_memoryEditHighNibble = false;
                g_memoryCursorAddress = min(g_memoryCursorAddress + 1,
                    (g_memoryPhysicalBase ? PAGE : 0x10000u) - 1);
                // The edited byte may be an opcode or operand.
                InvalidateRect(hwnd, &g_codeRect, FALSE);
            }
            InvalidateRect(hwnd,&g_memoryRect,FALSE);
            return 0;
        }
        case WM_KEYDOWN:
            // VK_SPACE is consumed by process_msgs()/main_pause(); handling it
            // here as well would toggle the same breakpoint twice.
            if (wParam==VK_F5) { resume_emulation(); return 0; }
            if (wParam==VK_F11 && (GetKeyState(VK_SHIFT)&0x8000)) {
                mon_exitsub(); InvalidateRect(hwnd,nullptr,FALSE); return 0;
            }
            if (wParam==VK_F11) { mon_step(); InvalidateRect(hwnd,nullptr,FALSE); return 0; }
            if (wParam==VK_F10) { mon_stepover(); InvalidateRect(hwnd,nullptr,FALSE); return 0; }
            if (wParam==VK_ESCAPE) { resume_emulation(); return 0; }
            break;
        case WM_GETMINMAXINFO:
            ((MINMAXINFO*)lParam)->ptMinTrackSize.x=1200;
            ((MINMAXINFO*)lParam)->ptMinTrackSize.y=650;
            return 0;
        case WM_CLOSE:
            resume_emulation();
            DestroyWindow(hwnd);
            return 0;
        case WM_DESTROY:
            if (g_videoAlwaysOnTop) {
                g_videoAlwaysOnTop = false;
                if (IsWindow(wnd))
                    SetWindowPos(wnd, HWND_NOTOPMOST, 0, 0, 0, 0,
                        SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
            }
            KillTimer(hwnd,ID_DEBUG_TIMER);
            if (g_font) { DeleteObject(g_font); g_font=nullptr; }
            if (g_boldFont) { DeleteObject(g_boldFont); g_boldFont=nullptr; }
            if (g_smallFont) { DeleteObject(g_smallFont); g_smallFont=nullptr; }
            g_window=nullptr;
            return 0;
        }
        return DefWindowProc(hwnd,message,wParam,lParam);
    }
}

void debugger_window_toggle_selected_breakpoint()
{
    toggle_selected_code_breakpoint();
}

bool debugger_window_open(Z80 *cpu)
{
    g_cpu=cpu;
    g_codeTopAddress=cpu ? (cpu->pc&0xffff) : 0;
    g_selectedCodeAddress=cpu ? (int)(cpu->pc&0xffff) : -1;
    g_memoryTopAddress=cpu ? ((cpu->pc/16)*16) : 0;
    g_memoryFollowPc=true;
    g_memoryCursorActive=false;
    g_selectedBankMapRow=-1;
    g_lastPc=cpu ? cpu->pc : 0;
    g_scrollInitialized=true;
    if (g_window) {
        ShowWindow(g_window,SW_SHOW);
        SetForegroundWindow(g_window);
        InvalidateRect(g_window,nullptr,FALSE);
        return true;
    }
    WNDCLASSEX wc={};
    wc.cbSize=sizeof(wc);
    wc.style=CS_DBLCLKS;
    wc.lpfnWndProc=DebuggerWndProc;
    wc.hInstance=hIn?hIn:GetModuleHandle(nullptr);
    wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
    wc.hIcon=LoadIcon(nullptr,IDI_APPLICATION);
    wc.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);
    wc.lpszClassName=DebuggerClass;
    if (!RegisterClassEx(&wc) && GetLastError()!=ERROR_CLASS_ALREADY_EXISTS) return false;
    g_window=CreateWindowEx(WS_EX_APPWINDOW,DebuggerClass,"Project131 - Debugger",
        WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,CW_USEDEFAULT,CW_USEDEFAULT,1500,900,
        nullptr,nullptr,wc.hInstance,nullptr);
    if (!g_window) return false;
    ShowWindow(g_window,SW_SHOW);
    UpdateWindow(g_window);
    SetForegroundWindow(g_window);
    return true;
}

void debugger_window_refresh()
{
    if (g_window) InvalidateRect(g_window,nullptr,FALSE);
}

bool debugger_window_is_open() { return g_window!=nullptr; }

void debugger_window_close()
{
    if (g_window) DestroyWindow(g_window);
    g_window=nullptr;
    g_cpu=nullptr;
}

#else

bool debugger_window_open(Z80 *) { return false; }
void debugger_window_refresh() {}
bool debugger_window_is_open() { return false; }
void debugger_window_close() {}
void debugger_window_toggle_selected_breakpoint() {}

#endif