#ifndef GIGA_DISPLAY_H
#define GIGA_DISPLAY_H

// Mirrors the RunCPM console on the Arduino Giga Display Shield (800x480).
//
// The screen is an 80x24 text terminal using an 8x16 VGA font in 10x20 cells.
// It emulates the VT100/ANSI subset used by CP/M software (WordStar etc):
//  - control codes CR, LF, VT, FF, BS, TAB (BEL and others are ignored)
//  - ESC 7/8 (save/restore cursor), ESC D/M/E (index, reverse index, next line),
//    ESC c (reset); ESC ( ) # % with their argument byte are accepted and ignored
//  - ESC [ cursor movement H f A B C D E F G d, erase J K X, insert/delete
//    lines L M and characters @ P, scroll region r, save/restore s u,
//    ?25h/?25l cursor on/off, and m attributes: bold, underline, blink (shown
//    as bold), reverse and the 8 ANSI foreground/background colors.
// Input still comes from the serial console; status reports (ESC [ n) are
// not answered.
//
// Requires the Arduino_GigaDisplay_GFX library (Library Manager), whose header
// must be included before SdFat.h (see RunCPM.ino).

#include "giga_font8x16.h"

#ifndef GIGA_DISPLAY_ROTATION
#define GIGA_DISPLAY_ROTATION 1 // 1 or 3: landscape, set to 3 to turn the picture upside down
#endif
// Text color scheme, set GIGA_DISPLAY_COLOR to one of these (in RunCPM.ino)
#define GIGA_DISPLAY_WHITE 0
#define GIGA_DISPLAY_GREEN 1
#define GIGA_DISPLAY_AMBER 2
#ifndef GIGA_DISPLAY_COLOR
#define GIGA_DISPLAY_COLOR GIGA_DISPLAY_WHITE
#endif

// RGB565 normal and bold text colors; define these directly for a custom scheme
#if GIGA_DISPLAY_COLOR == GIGA_DISPLAY_GREEN
#define GD_SCHEME_FG 0x07E0   // green phosphor
#define GD_SCHEME_BOLD 0xAFF5 // brighter green
#elif GIGA_DISPLAY_COLOR == GIGA_DISPLAY_AMBER
#define GD_SCHEME_FG 0xFC00   // amber
#define GD_SCHEME_BOLD 0xFEA0 // light amber
#else
#define GD_SCHEME_FG 0xC618   // light gray
#define GD_SCHEME_BOLD 0xFFFF // white
#endif
#ifndef GIGA_DISPLAY_FG
#define GIGA_DISPLAY_FG GD_SCHEME_FG
#endif
#ifndef GIGA_DISPLAY_BOLD
#define GIGA_DISPLAY_BOLD GD_SCHEME_BOLD
#endif
#ifndef GIGA_DISPLAY_BG
#define GIGA_DISPLAY_BG 0x0000
#endif

#define GD_COLS 80
#define GD_ROWS 24
#define GD_CW 10 // cell width
#define GD_CH 20 // cell height
#define GD_PW 480 // physical (portrait) framebuffer width
#define GD_PH 800 // physical (portrait) framebuffer height

// Cell attributes: bits 0-3 foreground color, 4-7 background color (8 = default), flags above
#define GD_DEFCOL 8
#define GD_ATTR_DEFAULT ((GD_DEFCOL << 4) | GD_DEFCOL)
#define GD_ATTR_BOLD 0x100
#define GD_ATTR_REV 0x200
#define GD_ATTR_UNDER 0x400

class GigaDisplayConsole {
  public:
    void putch(uint8_t ch) {
        if (!_ready && !begin())
            return;
        drawCursor(false);
        process(ch);
        drawCursor(true);
        _gfx.endWrite(); // asks the library thread to push the buffer to the screen
    }

  private:
    GigaDisplay_GFX _gfx;
    uint16_t *_fb = nullptr;
    bool _ready = false;
    uint8_t _text[GD_ROWS][GD_COLS];
    uint16_t _attr[GD_ROWS][GD_COLS];
    int _row = 0, _col = 0;
    uint16_t _curAttr = GD_ATTR_DEFAULT;
    int _top = 0, _bot = GD_ROWS - 1; // scroll region
    bool _cursorOn = true;
    int _sRow = 0, _sCol = 0; // saved cursor
    uint16_t _sAttr = GD_ATTR_DEFAULT;
    // escape sequence parser
    enum { ST_NORMAL, ST_ESC, ST_CSI, ST_SKIP } _st = ST_NORMAL;
    int _par[8];
    uint8_t _npar = 0;
    bool _priv = false;

    // RGB565 ANSI palette: black, red, green, yellow, blue, magenta, cyan, white
    uint16_t color(int c, bool bold) {
        static const uint16_t pal[8] = {0x0000, 0xA800, 0x0540, 0xAD40, 0x0015, 0xA815, 0x0555, 0xAD55};
        static const uint16_t bright[8] = {0x52AA, 0xFAAA, 0x57EA, 0xFFEA, 0x52BF, 0xFABF, 0x57FF, 0xFFFF};
        return (bold ? bright[c & 7] : pal[c & 7]);
    }

    bool begin() {
        _gfx.begin();
        _fb = _gfx.getBuffer();
        if (!_fb)
            return (false);
        _ready = true;
        reset();
        return (true);
    }

    void reset() {
        _curAttr = GD_ATTR_DEFAULT;
        _top = 0;
        _bot = GD_ROWS - 1;
        _cursorOn = true;
        _row = _col = 0;
        _sRow = _sCol = 0;
        _sAttr = GD_ATTR_DEFAULT;
        clear(0, 0, GD_ROWS - 1, GD_COLS - 1);
    }

    // Logical (landscape) pixel to framebuffer index
    static inline uint32_t idx(int x, int y) {
#if GIGA_DISPLAY_ROTATION == 3
        return ((uint32_t)(GD_PH - 1 - x) * GD_PW + y);
#else
        return ((uint32_t)x * GD_PW + (GD_PW - 1 - y));
#endif
    }

    void drawCell(int r, int c, bool cursor) {
        uint16_t a = _attr[r][c];
        bool bold = a & GD_ATTR_BOLD;
        uint16_t fg, bg;
        if ((a & 0x0f) == GD_DEFCOL)
            fg = bold ? GIGA_DISPLAY_BOLD : GIGA_DISPLAY_FG;
        else
            fg = color(a & 0x0f, bold);
        bg = (((a >> 4) & 0x0f) == GD_DEFCOL) ? GIGA_DISPLAY_BG : color((a >> 4) & 0x0f, false);
        if (((a & GD_ATTR_REV) != 0) != cursor) {
            uint16_t t = fg;
            fg = bg;
            bg = t;
        }
        const uint8_t *g = giga_font8x16[_text[r][c]];
        bool under = a & GD_ATTR_UNDER;
        int x0 = c * GD_CW, y0 = r * GD_CH;
        for (int y = 0; y < GD_CH; y++) {
            int gy = y - 2; // glyph rows sit at cell rows 2..17
            uint8_t bits = (gy >= 0 && gy < 16) ? g[gy] : 0;
            if (under && gy == 15)
                bits = 0xff;
            for (int x = 0; x < GD_CW; x++) {
                int gx = x - 1; // glyph columns sit at cell columns 1..8
                bool on = (gx >= 0 && gx < 8) && (bits & (0x80 >> gx));
                _fb[idx(x0 + x, y0 + y)] = on ? fg : bg;
            }
        }
    }

    void drawCursor(bool on) {
        if (_cursorOn && _col < GD_COLS)
            drawCell(_row, _col, on);
    }

    void blank(int r, int c) {
        _text[r][c] = ' ';
        _attr[r][c] = _curAttr & 0xff; // erased cells keep the current colors only
        drawCell(r, c, false);
    }

    // Clears from (r0,c0) to (r1,c1) inclusive, in reading order
    void clear(int r0, int c0, int r1, int c1) {
        for (int r = r0; r <= r1; r++) {
            int cs = (r == r0) ? c0 : 0;
            int ce = (r == r1) ? c1 : GD_COLS - 1;
            for (int c = cs; c <= ce; c++)
                blank(r, c);
        }
    }

    // Moves rows top..bot up (up=true) or down by one, blanking the row that opens up
    void scrollRegion(int top, int bot, bool up) {
        if (top >= bot) {
            clear(top, 0, top, GD_COLS - 1);
            return;
        }
        int n = bot - top; // rows that move
        if (up) {
            memmove(&_text[top][0], &_text[top + 1][0], n * GD_COLS);
            memmove(&_attr[top][0], &_attr[top + 1][0], n * GD_COLS * sizeof(uint16_t));
        } else {
            memmove(&_text[top + 1][0], &_text[top][0], n * GD_COLS);
            memmove(&_attr[top + 1][0], &_attr[top][0], n * GD_COLS * sizeof(uint16_t));
        }
        // Logical rows run across each framebuffer line, so move pixels line by line
        int len = n * GD_CH;
#if GIGA_DISPLAY_ROTATION == 3
        int a = top * GD_CH;
        bool toHigher = !up;
#else
        int a = GD_PW - (bot + 1) * GD_CH;
        bool toHigher = up;
#endif
        for (int x = 0; x < GD_COLS * GD_CW; x++) {
#if GIGA_DISPLAY_ROTATION == 3
            uint16_t *line = &_fb[(uint32_t)(GD_PH - 1 - x) * GD_PW + a];
#else
            uint16_t *line = &_fb[(uint32_t)x * GD_PW + a];
#endif
            if (toHigher)
                memmove(line + GD_CH, line, len * 2);
            else
                memmove(line, line + GD_CH, len * 2);
        }
        int r = up ? bot : top;
        clear(r, 0, r, GD_COLS - 1);
    }

    void lineFeed() {
        if (_row == _bot)
            scrollRegion(_top, _bot, true);
        else if (_row < GD_ROWS - 1)
            _row++;
    }

    void reverseLineFeed() {
        if (_row == _top)
            scrollRegion(_top, _bot, false);
        else if (_row > 0)
            _row--;
    }

    // Redraws a row from column c to the end
    void redrawRow(int r, int c) {
        for (; c < GD_COLS; c++)
            drawCell(r, c, false);
    }

    void process(uint8_t ch) {
        switch (_st) {
            case ST_SKIP: // second byte of ESC ( ) # etc.
                _st = ST_NORMAL;
                return;
            case ST_ESC:
                escape(ch);
                return;
            case ST_CSI:
                if (ch >= '0' && ch <= '9') {
                    if (_npar == 0)
                        _npar = 1;
                    if (_npar <= 8)
                        _par[_npar - 1] = _par[_npar - 1] * 10 + (ch - '0');
                } else if (ch == ';') {
                    if (_npar == 0)
                        _npar = 1;
                    _npar++;
                    if (_npar <= 8)
                        _par[_npar - 1] = 0;
                } else if (ch == '?') {
                    _priv = true;
                } else if (ch >= 0x40 && ch <= 0x7e) {
                    _st = ST_NORMAL;
                    if (_npar > 8)
                        _npar = 8;
                    csi(ch);
                } else if (ch == 0x18 || ch == 0x1a) { // CAN/SUB abort the sequence
                    _st = ST_NORMAL;
                }
                return;
            default:
                break;
        }
        switch (ch) {
            case 0x1b:
                _st = ST_ESC;
                break;
            case '\r':
                _col = 0;
                break;
            case '\n':
            case 0x0b: // VT
            case 0x0c: // FF
                lineFeed();
                break;
            case '\b':
                if (_col >= GD_COLS)
                    _col = GD_COLS - 1;
                if (_col > 0)
                    _col--;
                break;
            case '\t':
                _col = (_col + 8) & ~7;
                if (_col >= GD_COLS)
                    _col = GD_COLS - 1;
                break;
            default:
                if (ch < 0x20 || ch == 0x7f)
                    break;
                if (_col >= GD_COLS) { // deferred wrap
                    _col = 0;
                    lineFeed();
                }
                _text[_row][_col] = ch;
                _attr[_row][_col] = _curAttr;
                drawCell(_row, _col, false);
                _col++;
                break;
        }
    }

    void escape(uint8_t ch) {
        _st = ST_NORMAL;
        switch (ch) {
            case '[':
                _st = ST_CSI;
                _npar = 0;
                _priv = false;
                memset(_par, 0, sizeof(_par));
                break;
            case '7': // save cursor
                _sRow = _row;
                _sCol = _col;
                _sAttr = _curAttr;
                break;
            case '8': // restore cursor
                _row = _sRow;
                _col = _sCol;
                _curAttr = _sAttr;
                break;
            case 'D': // index
                lineFeed();
                break;
            case 'M': // reverse index
                reverseLineFeed();
                break;
            case 'E': // next line
                _col = 0;
                lineFeed();
                break;
            case 'c': // full reset
                reset();
                break;
            case '(':
            case ')':
            case '#':
            case '%':
                _st = ST_SKIP;
                break;
            default: // ESC = , ESC > and others are ignored
                break;
        }
    }

    int par(int i, int def) {
        return ((i < _npar && _par[i]) ? _par[i] : def);
    }

    void csi(uint8_t cmd) {
        int n = par(0, 1);
        int col = min(_col, GD_COLS - 1);
        if (_priv) { // DEC private modes: only cursor visibility
            if ((cmd == 'h' || cmd == 'l') && _npar && _par[0] == 25)
                _cursorOn = (cmd == 'h');
            return;
        }
        switch (cmd) {
            case 'H':
            case 'f':
                _row = constrain(par(0, 1) - 1, 0, GD_ROWS - 1);
                _col = constrain(par(1, 1) - 1, 0, GD_COLS - 1);
                break;
            case 'A':
                _row = max(_row - n, _row >= _top ? _top : 0);
                break;
            case 'B':
                _row = min(_row + n, _row <= _bot ? _bot : GD_ROWS - 1);
                break;
            case 'C':
                _col = min(col + n, GD_COLS - 1);
                break;
            case 'D':
                _col = max(col - n, 0);
                break;
            case 'E':
                _row = min(_row + n, GD_ROWS - 1);
                _col = 0;
                break;
            case 'F':
                _row = max(_row - n, 0);
                _col = 0;
                break;
            case 'G':
            case '`':
                _col = constrain(n - 1, 0, GD_COLS - 1);
                break;
            case 'd':
                _row = constrain(n - 1, 0, GD_ROWS - 1);
                break;
            case 'J':
                if (par(0, 0) == 0)
                    clear(_row, col, GD_ROWS - 1, GD_COLS - 1);
                else if (par(0, 0) == 1)
                    clear(0, 0, _row, col);
                else
                    clear(0, 0, GD_ROWS - 1, GD_COLS - 1);
                break;
            case 'K':
                if (par(0, 0) == 0)
                    clear(_row, col, _row, GD_COLS - 1);
                else if (par(0, 0) == 1)
                    clear(_row, 0, _row, col);
                else
                    clear(_row, 0, _row, GD_COLS - 1);
                break;
            case 'L': // insert lines
                if (_row >= _top && _row <= _bot)
                    for (int i = 0; i < n && i <= _bot - _row; i++)
                        scrollRegion(_row, _bot, false);
                _col = 0;
                break;
            case 'M': // delete lines
                if (_row >= _top && _row <= _bot)
                    for (int i = 0; i < n && i <= _bot - _row; i++)
                        scrollRegion(_row, _bot, true);
                _col = 0;
                break;
            case '@': // insert characters
                n = min(n, GD_COLS - col);
                memmove(&_text[_row][col + n], &_text[_row][col], GD_COLS - col - n);
                memmove(&_attr[_row][col + n], &_attr[_row][col], (GD_COLS - col - n) * sizeof(uint16_t));
                for (int i = 0; i < n; i++) {
                    _text[_row][col + i] = ' ';
                    _attr[_row][col + i] = _curAttr & 0xff;
                }
                redrawRow(_row, col);
                break;
            case 'P': // delete characters
                n = min(n, GD_COLS - col);
                memmove(&_text[_row][col], &_text[_row][col + n], GD_COLS - col - n);
                memmove(&_attr[_row][col], &_attr[_row][col + n], (GD_COLS - col - n) * sizeof(uint16_t));
                for (int i = GD_COLS - n; i < GD_COLS; i++) {
                    _text[_row][i] = ' ';
                    _attr[_row][i] = _curAttr & 0xff;
                }
                redrawRow(_row, col);
                break;
            case 'X': // erase characters
                clear(_row, col, _row, min(col + n - 1, GD_COLS - 1));
                break;
            case 'r': { // set scroll region
                int t = par(0, 1) - 1, b = par(1, GD_ROWS) - 1;
                if (t < b && b < GD_ROWS) {
                    _top = t;
                    _bot = b;
                } else {
                    _top = 0;
                    _bot = GD_ROWS - 1;
                }
                _row = 0;
                _col = 0;
                break;
            }
            case 's':
                _sRow = _row;
                _sCol = _col;
                break;
            case 'u':
                _row = _sRow;
                _col = _sCol;
                break;
            case 'm':
                if (_npar == 0)
                    _npar = 1; // ESC[m means ESC[0m
                for (int i = 0; i < _npar; i++) {
                    int p = _par[i];
                    if (p == 0)
                        _curAttr = GD_ATTR_DEFAULT;
                    else if (p == 1 || p == 5) // blink shows as bold
                        _curAttr |= GD_ATTR_BOLD;
                    else if (p == 4)
                        _curAttr |= GD_ATTR_UNDER;
                    else if (p == 7)
                        _curAttr |= GD_ATTR_REV;
                    else if (p == 22 || p == 25)
                        _curAttr &= ~GD_ATTR_BOLD;
                    else if (p == 24)
                        _curAttr &= ~GD_ATTR_UNDER;
                    else if (p == 27)
                        _curAttr &= ~GD_ATTR_REV;
                    else if (p >= 30 && p <= 37)
                        _curAttr = (_curAttr & ~0x0f) | (p - 30);
                    else if (p == 39)
                        _curAttr = (_curAttr & ~0x0f) | GD_DEFCOL;
                    else if (p >= 40 && p <= 47)
                        _curAttr = (_curAttr & ~0xf0) | ((p - 40) << 4);
                    else if (p == 49)
                        _curAttr = (_curAttr & ~0xf0) | (GD_DEFCOL << 4);
                }
                break;
            default: // other sequences are ignored
                break;
        }
    }
};

GigaDisplayConsole gigaDisplay;
#define CONSOLE_EXTRA_PUTCH(ch) gigaDisplay.putch(ch)

#endif
