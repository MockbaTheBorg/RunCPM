#ifndef CCP_H
#define CCP_H

// CP/M BDOS calls
#include "cpm.h"

// Memory Layout Definitions
#define CmdFCB      (BatchFCB + 36)     // FCB for use by internal commands
#define ParFCB      0x005C              // FCB for use by line parameters
#define SecFCB      0x006C              // Secondary part of FCB for renaming files
#define Trampoline  (CmdFCB + 36)       // Trampoline for running external commands

#ifdef CPM3
// The input buffer and the top of the TPA sit below the lowest RSX, if any
    #define tpaTop  ((uint16)_RamRead(0x0007) << 8) // Page of the BDOS entry at 0006h
#else
    #define tpaTop  BDOSjmppage
#endif
uint16 inBufAddr = BDOSjmppage - 256;   // Input buffer location, set below the TPA top
#define inBuf       inBufAddr           // before each command (RSXs may move the top)
#define RSXstub     (tpaTop - 0x10)     // Calls the BDOS through the RSX chain: RSXs
                                        // only act on calls from below them
#define cmdLen      125                 // Maximum size of a command line (sz+rd+cmd+\0)

#define defDMA      0x0080              // Default DMA address
#define defLoad     0x0100              // Default load address

#define Internals                       // Define to have internal commands

// CCP Configuration and State
#define DEFAULT_PAGE_SIZE 22
#define PROMPT_SIZE       8
#define FCB_SIZE          36
#define SEC_SIZE          128
#define MAX_USER          15

// CCP global variables
uint8 pageSize = DEFAULT_PAGE_SIZE;     // for TYPE
uint8 currentDrive = 0;                 // 0 -> 15 = A -> P (Current drive for the CCP)
uint8 paramDrive = 0;                   // 0 -> 15 = A -> P (Drive for the first file parameter)
uint8 currentUser = 0;                  // 0 -> 15 (Current user area to access)
bool submitFlag = FALSE;                // Submit Flag
uint8 submitRecords = 0;                // Number of records on the Submit file
uint8 prompt[PROMPT_SIZE] = "\r\n  >";  // Command prompt
uint16 cmdBufferPtr, errorPtr;          // Pointer to the command buffer, and error position
uint8 bufferLen = 0;                    // Actual size of the typed command line
#ifdef CPM3
uint8 multiCmd[128];                    // Commands left after a ! on the command line
uint8 multiLen = 0;
#endif

typedef struct {
    const char *name;
    uint8 (*handler)(void);
} Command;

// Used to call BIOS from inside the CCP
void _ccp_bios(uint8 function) {
    SET_LOW_REGISTER(PCX, function);
    _Bios();
} // _ccp_bios

// Used to call BDOS from inside the CCP
uint16 _ccp_bdos(uint8 function, uint16 de) {
#ifdef CPM3
    // With RSXs loaded (GET, SUBMIT, PUT...) the CCP calls go through them too,
    // as the CCP's own calls to 0005h do on a real CP/M 3 system
    if (_RamRead16(0x0006) != BDOSjmppage + 6 && Status == STATUS_RUNNING) {
        _RamWrite(RSXstub, CALL); // CALL 0005h
        _RamWrite16(RSXstub + 1, 0x0005);
        _RamWrite(RSXstub + 3, JP); // JP USERF (back to the CCP)
        _RamWrite16(RSXstub + 4, BIOSjmppage + B_USERF);
        SET_LOW_REGISTER(BC, function);
        DE = de;
        PC = RSXstub;
        SP = RSXstub;
        Z80run(cpuDelayInstructions);
        if (Status == STATUS_RETURN)
            Status = STATUS_RUNNING;
        return (HL & 0xffff);
    }
#endif
    SET_LOW_REGISTER(BC, function);
    DE = de;
    _Bdos();

    return (HL & 0xffff);
} // _ccp_bdos

// Prints a string. With RSXs loaded it goes through the BDOS, so PUT sees it
void _ccp_puts(const char *str) {
#ifdef CPM3
    if (_RamRead16(0x0006) != BDOSjmppage + 6) {
        while (*str)
            _ccp_bdos(C_WRITE, (uint8)*str++);
        return;
    }
#endif
    _puts(str);
} // _ccp_puts

// --- New Helper Functions for Printing ---

// Helper to print a byte in Hex
void _ccp_printHex8(uint8 v) {
    uint8 nibble = v >> 4;
    _ccp_bdos(C_WRITE, nibble > 9 ? nibble + 55 : nibble + 48);
    nibble = v & 0x0F;
    _ccp_bdos(C_WRITE, nibble > 9 ? nibble + 55 : nibble + 48);
}

// Helper to print a word in Hex
void _ccp_printHex16(uint16 v) {
    _ccp_printHex8(v >> 8);
    _ccp_printHex8(v & 0xFF);
}

// Helper to print a number in Decimal
void _ccp_printDec(uint32 v) {
    char buf[10];
    uint8 i = 0;
    if (v == 0) {
        _ccp_bdos(C_WRITE, '0');
        return;
    }
    while (v) {
        buf[i++] = (v % 10) + '0';
        v /= 10;
    }
    while (i) {
        _ccp_bdos(C_WRITE, buf[--i]);
    }
}

#ifdef CPM3
// Helper to print a 2-digit zero-padded decimal value
void _ccp_print2(uint8 v) {
    _ccp_bdos(C_WRITE, '0' + (v / 10) % 10);
    _ccp_bdos(C_WRITE, '0' + v % 10);
}

// Prints a CP/M 3 date stamp (4 bytes at 'stamp': day word, hour BCD,
// minute BCD) as MM/DD/YYYY HH:MM. Day 1 = 1978-01-01.
void _ccp_printFileDate(uint16 stamp) {
    uint16 days = _RamRead(stamp) | (_RamRead(stamp + 1) << 8);
    uint8 bh = _RamRead(stamp + 2);
    uint8 bm = _RamRead(stamp + 3);
    uint16 year = 1978;
    uint8 month;
    static const uint8 mlen[12] = {31, 28, 31, 30, 31, 30,
                                   31, 31, 30, 31, 30, 31};

    if (days == 0) { // no stamp recorded
        _ccp_puts("       --       ");
        return;
    }
    days -= 1; // days since 1978-01-01
    for (;;) {
        uint16 ylen =
            (year % 4 == 0 && (year % 100 != 0 || year % 400 == 0)) ? 366 : 365;
        if (days < ylen)
            break;
        days -= ylen;
        ++year;
    }
    for (month = 0; month < 12; ++month) {
        uint8 dm = mlen[month];
        if (month == 1 &&
            (year % 4 == 0 && (year % 100 != 0 || year % 400 == 0)))
            dm = 29;
        if (days < dm)
            break;
        days -= dm;
    }
    _ccp_print2(month + 1);
    _ccp_bdos(C_WRITE, '/');
    _ccp_print2((uint8)days + 1);
    _ccp_bdos(C_WRITE, '/');
    _ccp_printDec(year);
    _ccp_bdos(C_WRITE, ' ');
    _ccp_print2(((bh >> 4) & 0x0F) * 10 + (bh & 0x0F));
    _ccp_bdos(C_WRITE, ':');
    _ccp_print2(((bm >> 4) & 0x0F) * 10 + (bm & 0x0F));
}
#endif

// Compares two strings (Atmel doesn't like strcmp)
uint8 _ccp_strEqual(const char *stra, const char *strb) {
    while (*stra && *strb && (*stra == *strb)) {
        ++stra;
        ++strb;
    }
    return (*stra == *strb);
} // _ccp_strEqual

// Returns true if character is a delimiter
uint8 _ccp_delim(uint8 ch) {
    return (ch == 0 || ch == ' ' || ch == '=' || ch == '.' || ch == ':' ||
            ch == ';' || ch == '<' || ch == '>');
}

// Prints the FCB filename
void _ccp_printfcb(uint16 fcb, uint8 compact) {
    uint8 i, ch;

    ch = _RamRead(fcb);
    if (ch && compact) {
        _ccp_bdos(C_WRITE, ch + '@');
        _ccp_bdos(C_WRITE, ':');
    }

    for (i = 1; i < 12; ++i) {
        ch = _RamRead(fcb + i);
        if ((ch == ' ') && compact)
            continue;
        if (i == 9)
            _ccp_bdos(C_WRITE, compact ? '.' : ' ');
        _ccp_bdos(C_WRITE, ch);
    }
} // _ccp_printfcb

// Initializes the FCB
void _ccp_initFCB(uint16 address, uint8 size) {
    uint8 i;

    for (i = 0; i < size; ++i)
        _RamWrite(address + i, 0x00);

    for (i = 0; i < 11; ++i)
        _RamWrite(address + 1 + i, 0x20);
} // _ccp_initFCB

// Name to FCB
// Parses a filename from the command buffer into an FCB
// Handles drive specifiers (A:), wildcards (*, ?), and extensions
uint8 _ccp_nameToFCB(uint16 fcb) {
    uint8 pad, plen, ch, n = 0;

    // Checks for a drive and places it on the Command FCB
    if (_RamRead(cmdBufferPtr + 1) == ':') {
        ch = toupper(_RamRead(cmdBufferPtr++));
        _RamWrite(fcb, ch - '@'); // Makes the drive 0x1-0xF for A-P
        ++cmdBufferPtr;           // Points cmdBufferPtr past the :
        bufferLen -= 2;
    }
    if (bufferLen) {
        ++fcb;

        // Parse filename (up to 8 chars)
        plen = 8;
        pad = ' ';
        ch = toupper(_RamRead(cmdBufferPtr));

        while (bufferLen && plen) {
            if (_ccp_delim(ch))
                break;
            ++cmdBufferPtr;
            --bufferLen;
            if (ch == '*')
                pad = '?';
            if (pad == '?') {
                ch = pad;
                n = n | 0x80; // Name is not unique
            }
            --plen;
            ++n;
            _RamWrite(fcb++, ch);
            ch = toupper(_RamRead(cmdBufferPtr));
        }

        // Pad remaining filename with spaces
        while (plen--)
            _RamWrite(fcb++, pad);
        
        // Parse extension (up to 3 chars)
        plen = 3;
        pad = ' ';
        if (ch == '.') {
            ++cmdBufferPtr;
            --bufferLen;
        }

        while (bufferLen && plen) {
            ch = toupper(_RamRead(cmdBufferPtr));
            if (_ccp_delim(ch))
                break;
            ++cmdBufferPtr;
            --bufferLen;
            if (ch == '*')
                pad = '?';
            if (pad == '?') {
                ch = pad;
                n = n | 0x80; // Name is not unique
            }
            --plen;
            ++n;
            _RamWrite(fcb++, ch);
        }

        // Pad remaining extension with spaces
        while (plen--)
            _RamWrite(fcb++, pad);
    }
    return (n);
} // _ccp_nameToFCB

// Converts the ParFCB name to a number
uint16 _ccp_fcbtonum() {
    uint8 ch;
    uint16 n = 0;
    uint8 pos = ParFCB + 1;

    while (TRUE) {
        ch = _RamRead(pos++);
        if ((ch < '0') || (ch > '9')) {
            break;
        }
        n = (n * 10) + (ch - '0');
    }
    return (n);
} // _ccp_fcbtonum

// Asks for a key to continue, used by TYPE and LDIR
void _ccp_askForKey(void) {
    _ccp_puts("-- Press any key, ^C to quit --");
    _ccp_bios(B_CONIN);
    _ccp_puts("\r");
    _ccp_puts("                               \r");
}

#ifdef Internals
// DIR command - standard directory listing
uint8 _ccp_dir(void) {
    uint8 i;
    uint8 dirHead[6] = "A: ";
    uint8 dirSep[6] = "  |  ";
    uint32 ccount = 0; // Number of columns printed

    if (_RamRead(ParFCB + 1) == ' ')
        for (i = 1; i < 12; ++i)
            _RamWrite(ParFCB + i, '?');
    dirHead[0] = _RamRead(ParFCB) ? _RamRead(ParFCB) + '@' : prompt[2];

    _ccp_puts("\r\n");
    if (!_SearchFirst(ParFCB, TRUE)) {
        _ccp_puts((char *)dirHead);
        _ccp_printfcb(tmpFCB, FALSE);
        ++ccount;

        while (!_SearchNext(ParFCB, TRUE)) {
            if (!ccount) {
                _ccp_puts("\r\n");
                _ccp_puts((char *)dirHead);
            } else {
                _ccp_puts((char *)dirSep);
            }
            _ccp_printfcb(tmpFCB, FALSE);
            ++ccount;
            if (ccount > 3)
                ccount = 0;
        }
    } else {
        _ccp_puts("No file");
    }
    return 0;
} // _ccp_dir

// LDIR command (Long DIR) - directory listing with file sizes and optional
// checksum
uint8 _ccp_ldir(void) {
    uint8 checksumOption = 0;
    uint8 l = 0;

    // Check for /C option in ParFCB or SecFCB
    if ((_RamRead(ParFCB + 1) == '/' && _RamRead(ParFCB + 2) == 'C') ||
        (_RamRead(SecFCB + 1) == '/' && _RamRead(SecFCB + 2) == 'C')) {
        checksumOption = 1;
    }

    // If ParFCB has /C, set it to list all files
    if (_RamRead(ParFCB + 1) == '/' && _RamRead(ParFCB + 2) == 'C') {
        for (uint8 i = 1; i < 12; ++i)
            _RamWrite(ParFCB + i, '?');
    } else if (_RamRead(ParFCB + 1) == ' ') {
        // If no pattern specified, list all files
        for (uint8 i = 1; i < 12; ++i)
            _RamWrite(ParFCB + i, '?');
    }

    _ccp_puts("\r\n");
    if (!_SearchFirst(ParFCB, TRUE)) {
        do {
            _ccp_printfcb(tmpFCB, TRUE);
            // Calculate length of printed filename for alignment
            uint8 len = 2; // drive:
            for (uint8 i = 1; i <= 8; ++i) {
                uint8 ch = _RamRead(tmpFCB + i);
                if (ch != ' ')
                    len++;
                else
                    break;
            }
            len++; // .
            for (uint8 i = 9; i <= 11; ++i) {
                uint8 ch = _RamRead(tmpFCB + i);
                if (ch != ' ')
                    len++;
                else
                    break;
            }
            // Align to column 20
            uint8 target = 20;
            while (len < target) {
                _ccp_bdos(C_WRITE, ' ');
                len++;
            }
            // Get file size
#ifdef CPM3
            // CP/M 3: obtain the size strictly through BDOS. F_SIZE (function
            // 35) sets the random-record field to the number of 128-byte
            // records, which is the file size CP/M actually tracks.
            _ccp_bdos(F_SIZE, tmpFCB);
            uint32 size = ((uint32)_RamRead(tmpFCB + 33) |
                           ((uint32)_RamRead(tmpFCB + 34) << 8) |
                           ((uint32)_RamRead(tmpFCB + 35) << 16)) * 128;
#else
            long fsize = _FileSize(tmpFCB);
            uint32 size = (fsize == -1) ? 0 : (uint32)fsize;
#endif

            // Print size in bytes, padded to 7 digits
            // Optimized to remove sprintf
            uint32 temp = size;
            uint8 digits = 0;
            if (temp == 0) digits = 1;
            else {
                while (temp > 0) { temp /= 10; digits++; }
            }
            
            uint8 padding = 7 - digits;
            while (padding > 0) {
                _ccp_bdos(C_WRITE, ' ');
                padding--;
            }
            _ccp_printDec(size);
            _ccp_puts(" bytes");

#ifdef CPM3
            // CP/M 3: append the read/write status and date stamp, obtained
            // strictly through BDOS function 102 (Read File Date Stamps).
            if (!_ccp_bdos(F_TIMEDATE, tmpFCB)) {
                _ccp_puts((_RamRead(tmpFCB + 9) & 0x80) ? "  R/O  " : "  R/W  ");
                _ccp_printFileDate(tmpFCB + 28); // update stamp at FCB+28
            } else {
                _ccp_puts("  R/W  ");
                _ccp_puts("       --       ");
            }
#endif

            if (checksumOption) {
                // Compute checksum
                uint16 checksum = 0;
                CPM_FCB *F = (CPM_FCB *)_RamSysAddr(tmpFCB);
                F->ex = 0;
                F->cr = 0;
                if (!_ccp_bdos(F_OPEN, tmpFCB)) {
                    // Optimization: Use direct pointer if available for checksum
                    uint8* dmaPtr = (uint8*)_RamSysAddr(dmaAddr);
                    while (!_ccp_bdos(F_READ, tmpFCB)) {
                        for (uint8 i = 0; i < 128; ++i) {
                            checksum += dmaPtr[i];
                        }
                    }
                    _ccp_bdos(F_CLOSE, tmpFCB);
                }
                // Print checksum
                _ccp_puts("  ");
                _ccp_printHex16(checksum);
                _ccp_puts("h");
            }

            _ccp_puts("\r\n");
            l++;
            if (pageSize && (l == pageSize)) {
                l = 0;
                _ccp_askForKey();
                if (HIGH_REGISTER(AF) == 3)
                    break;
            }
        } while (!_SearchNext(ParFCB, TRUE));
    } else {
        _ccp_puts("No file");
    }
    return 0;
} // _ccp_ldir

// ERA command - erases files
uint8 _ccp_era(void) {
    if (_ccp_bdos(F_DELETE, ParFCB))
        _ccp_puts("\r\nNo file");
    return 0;
} // _ccp_era

// TYPE command - types a file to the console
uint8 _ccp_type(void) {
    uint8 i, c, l = 0, p = 0;
    uint16 a = 0;

    _ccp_puts("\r\n");
    if (!_ccp_bdos(F_OPEN, ParFCB)) {

        while (!_ccp_bdos(F_READ, ParFCB)) {
            i = 128;
            a = dmaAddr;

            while (i) {
                c = _RamRead(a);
                if (c == 0x1a)
                    break;
                _ccp_bdos(C_WRITE, c);
                if (c == 0x0a) {
                    ++l;
                    if (pageSize && (l == pageSize)) {
                        l = 0;
                        _ccp_askForKey();
                        p = HIGH_REGISTER(AF);
                        if (p == 3)
                            break;
                    }
                }
                --i;
                ++a;
            }
            if (p == 3)
                break;
        }
    } else {
        _ccp_puts("No file");
    }
    return 0;
} // _ccp_type

// SAVE command - saves memory pages to a file
uint8 _ccp_save(void) {
    uint8 error = TRUE;
    uint16 pages = _ccp_fcbtonum();
    uint16 i, dma;

    if (pages > 0 && pages < 256) {
        error = FALSE;

        while (_RamRead(cmdBufferPtr) == ' ' && bufferLen) { // Skips any leading spaces
            ++cmdBufferPtr;
            --bufferLen;
        }
        _ccp_nameToFCB(SecFCB); // Loads file name onto the ParFCB
        _ccp_puts("\r\n");
        if (_ccp_bdos(F_MAKE, SecFCB)) {
            _ccp_puts("Err: create");
        } else {
            if (_ccp_bdos(F_OPEN, SecFCB)) {
                _ccp_puts("Err: open");
            } else {
                pages *= 2; // Calculates the number of CP/M blocks to write
                dma = defLoad;

                for (i = 0; i < pages; i++) {
                    _ccp_bdos(F_DMAOFF, dma);
                    _ccp_bdos(F_WRITE, SecFCB);
                    dma += 128;
                    if (i % 2)
                        _ccp_bdos(C_WRITE, '.');
                }
                _ccp_bdos(F_CLOSE, SecFCB);
            }
        }
    }
    return (error);
} // _ccp_save

// REN command - renames a file
uint8 _ccp_ren(void) {
    uint8 ch, i;

    ++cmdBufferPtr;
    --bufferLen;

    _ccp_nameToFCB(SecFCB);

    for (i = 0; i < 12; ++i) { // Swap the filenames on the fcb
        ch = _RamRead(ParFCB + i);
        _RamWrite(ParFCB + i, _RamRead(SecFCB + i));
        _RamWrite(SecFCB + i, ch);
    }
    if (_ccp_bdos(F_RENAME, ParFCB))
        _ccp_puts("\r\nNo file");
    return 0;
} // _ccp_ren

// USER command - changes user area
uint8 _ccp_user(void) {
    uint8 error = TRUE;

    currentUser = (uint8)_ccp_fcbtonum();
    if (currentUser < 16) {
        _ccp_bdos(F_USERNUM, currentUser);
        error = FALSE;
    }
    return (error);
} // _ccp_user

// CLS command - clears the screen
uint8 _ccp_cls(void) {
    _clrscr();
    return (FALSE);
} // _ccp_cls

// EXIT command - terminates RunCPM
uint8 _ccp_exit(void) {
    _ccp_puts("\r\nTerminating RunCPM.");
    _ccp_puts("\r\nCPU Halted.");
    Status = STATUS_EXIT;
    return (FALSE);
} // _ccp_exit

// PAGE command - sets the paging size for TYPE and LDIR
uint8 _ccp_page(void) {
    uint8 error = TRUE;
    uint16 r = _ccp_fcbtonum();

    if (r < 256) {
        pageSize = (uint8)r;
        _ccp_puts("\r\nPage size set to ");
        _ccp_printDec(pageSize);
        _ccp_puts(" lines");
        _ccp_puts("\r\n");
        error = FALSE;
    }
    return (error);
} // _ccp_page

// VER command - displays the CCP version
uint8 _ccp_ver(void) {
    _ccp_puts(CCPHEAD);
    return (FALSE);
}

// DUMP command - dump memory or file in hex+ASCII, 128 bytes per screen, stop
// on ESC
uint8 _ccp_dump(void) {
    uint8 param[17];
    uint8 i = 0, c;
    uint16 addr = 0;
    uint8 isHex = 1;
    uint8 done = 0;

    // Extract parameter from ParFCB (filename or address)
    for (i = 1; i < 13; ++i) {
        c = _RamRead(ParFCB + i);
        if (c == ' ' || c == 0)
            break;
        param[i - 1] = c;
    }
    param[i - 1] = 0;

    // Check if parameter is exactly 4 hex digits
    if (i == 5) {
        for (uint8 j = 0; j < 4; ++j) {
            c = param[j];
            if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'F') ||
                  (c >= 'a' && c <= 'f'))) {
                isHex = 0;
                break;
            }
        }
    } else {
        isHex = 0;
    }

    if (isHex) {
        // Parse hex address
        addr = 0;
        for (uint8 j = 0; j < 4; ++j) {
            c = param[j];
            addr <<= 4;
            if (c >= '0' && c <= '9')
                addr += c - '0';
            else if (c >= 'A' && c <= 'F')
                addr += c - 'A' + 10;
            else if (c >= 'a' && c <= 'f')
                addr += c - 'a' + 10;
        }
        // Dump memory
        _ccp_puts("\r\n");
        while (!done) {
            // Print address
            _ccp_printHex16(addr);
            _ccp_puts(": ");

            // Print hex bytes
            // Optimization: Use direct pointer if available
            uint8* ptr = (uint8*)_RamSysAddr(addr);
            for (i = 0; i < 16; ++i) {
                _ccp_printHex8(ptr[i]);
                _ccp_bdos(C_WRITE, ' ');
            }
            _ccp_puts(" ");
            // Print ASCII
            for (i = 0; i < 16; ++i) {
                uint8 b = ptr[i];
                _ccp_bdos(C_WRITE, (b >= 32 && b < 127) ? b : '.');
            }
            _ccp_puts("\r\n");
            addr += 16;
            if ((addr & 0x7F) == 0) { // Every 128 bytes, pause
                _ccp_askForKey();
                if (HIGH_REGISTER(AF) == 3) // ^C
                    done = 1;
            }
        }
        return 0;
    } else {
        // Assume file, try to open
        if (_ccp_bdos(F_OPEN, ParFCB)) {
            _ccp_puts("\r\nNo file");
            return 0;
        }
        _ccp_puts("\r\n");
        uint32 faddr = 0;
        done = 0;
        while (!done) {
            // Read 128 bytes
            if (_ccp_bdos(F_READ, ParFCB))
                break;
            // Print 8 lines of 16 bytes
            // Optimization: Use direct pointer to DMA buffer
            uint8* dmaPtr = (uint8*)_RamSysAddr(dmaAddr);
            for (uint8 l = 0; l < 8; ++l) {
                // Print file offset (24-bit)
                _ccp_printHex8((faddr >> 16) & 0xFF);
                _ccp_printHex16(faddr & 0xFFFF);
                _ccp_puts(": ");
                
                // Print hex
                for (i = 0; i < 16; ++i) {
                    _ccp_printHex8(dmaPtr[l * 16 + i]);
                    _ccp_bdos(C_WRITE, ' ');
                }
                _ccp_puts(" ");
                // Print ASCII
                for (i = 0; i < 16; ++i) {
                    uint8 b = dmaPtr[l * 16 + i];
                    _ccp_bdos(C_WRITE, (b >= 32 && b < 127) ? b : '.');
                }
                _ccp_puts("\r\n");
                faddr += 16;
            }
            // Pause every 128 bytes
            _ccp_askForKey();
            if (HIGH_REGISTER(AF) == 3) // ^C
                done = 1;
        }
        return 0;
    }
} // _ccp_dump

// VOL command - shows the volume INFO.TXT information
uint8 _ccp_vol(void) {
    uint8 error = FALSE;
    uint8 letter = _RamRead(ParFCB) ? '@' + _RamRead(ParFCB) : 'A' + currentDrive;
    uint8 folder[5] = {letter, FOLDERCHAR, '0', FOLDERCHAR, 0};
    uint8 filename[13] = {letter, FOLDERCHAR, '0', FOLDERCHAR, 'I', 'N', 'F',
                          'O', '.', 'T', 'X', 'T', 0};
    uint8 bytesread;
    uint8 i, j;

    _ccp_puts("\r\nVolumes on ");
    _putcon(folder[0]);
    _ccp_puts(":\r\n");

    for (i = 0; i < 16; ++i) {
        folder[2] = i < 10 ? i + 48 : i + 55;
        if (_sys_exists(folder)) {
            _putcon(i < 10 ? ' ' : '1');
            _putcon(i < 10 ? folder[2] : 38 + i);
            _ccp_puts(": ");
            filename[2] = i < 10 ? i + 48 : i + 55;
            bytesread = (uint8)_sys_readseq(filename, 0);
            if (!bytesread) {
                for (j = 0; j < 128; ++j) {
                    if ((_RamRead(dmaAddr + j) < 32) ||
                        (_RamRead(dmaAddr + j) > 126))
                        break;
                    _putcon(_RamRead(dmaAddr + j));
                }
            }
            _ccp_puts("\r\n");
        }
    }
    return (error);
} // _ccp_vol

// COPY command - copies a file
// Usage: COPY <src> <dest>
uint8 _ccp_copy(void) {
    if (_RamRead(ParFCB + 1) == ' ') {
        _ccp_puts("\r\nNo source");
        return 0;
    }
    if (_RamRead(SecFCB + 1) == ' ') {
        _ccp_puts("\r\nNo dest");
        return 0;
    }

    // Move SecFCB to CmdFCB to avoid corruption when opening ParFCB
    // ParFCB (0x5C) overlaps SecFCB (0x6C) when used as a full FCB
    for (uint8 i = 0; i < 16; ++i) {
        _RamWrite(CmdFCB + i, _RamRead(SecFCB + i));
    }
    // Initialize the rest of CmdFCB
    for (uint8 i = 16; i < 36; ++i) {
        _RamWrite(CmdFCB + i, 0);
    }

    if (_ccp_bdos(F_OPEN, ParFCB) == 255) {
        _ccp_puts("\r\nSource not found");
        return 0;
    }
    
    _ccp_bdos(F_DELETE, CmdFCB); // Delete dest if exists
    
    if (_ccp_bdos(F_MAKE, CmdFCB) == 255) {
        _ccp_puts("\r\nDir full");
        return 0;
    }
    
    if (_ccp_bdos(F_OPEN, CmdFCB) == 255) {
        _ccp_puts("\r\nErr open dest");
        return 0;
    }
    
    _ccp_puts("\r\nCopying...");
    
    // Use 128 byte buffer at defDMA
    while(TRUE) {
        _ccp_bdos(F_DMAOFF, defDMA);
        if (_ccp_bdos(F_READ, ParFCB) != 0) break; // EOF (or error, assumed EOF for now)
        if (_ccp_bdos(F_WRITE, CmdFCB) != 0) {
            _ccp_puts("\r\nDisk full");
            break;
        }
    }
    
    _ccp_bdos(F_CLOSE, CmdFCB);
    _ccp_puts(" Done.");
    return 0;
} // _ccp_copy

// ECHO command - prints text to console
// Usage: ECHO <text>
uint8 _ccp_echo(void) {
    // Find the start of the arguments in the input buffer
    // inBuf + 2 is the start of the command line
    uint16 ptr = inBuf + 2;
    
    // Skip leading spaces
    while (_RamRead(ptr) == ' ') ptr++;
    
    // Skip the command itself (ECHO)
    while (_RamRead(ptr) != ' ' && _RamRead(ptr) != 0) ptr++;
    
    // Skip spaces after command
    while (_RamRead(ptr) == ' ') ptr++;
    
    _ccp_puts("\r\n");
    
    // Print the rest
    while (_RamRead(ptr) != 0) {
        _ccp_bdos(C_WRITE, _RamRead(ptr++));
    }
    
    return 0;
} // _ccp_echo

// POKE command - writes a byte to memory
// Usage: POKE <addr> <val> (hex)
uint8 _ccp_poke(void) {
    uint16 addr = 0;
    uint16 val = 0;
    uint8 c, i;
    
    // Parse Address from ParFCB (first argument)
    for (i = 1; i <= 4; ++i) {
        c = _RamRead(ParFCB + i);
        if (c == ' ') break;
        addr <<= 4;
        if (c >= '0' && c <= '9') addr += (c - '0');
        else if (c >= 'A' && c <= 'F') addr += (c - 'A' + 10);
        else if (c >= 'a' && c <= 'f') addr += (c - 'a' + 10);
    }
    
    // Parse Value from SecFCB (second argument)
    for (i = 1; i <= 2; ++i) {
        c = _RamRead(SecFCB + i);
        if (c == ' ') break;
        val <<= 4;
        if (c >= '0' && c <= '9') val += (c - '0');
        else if (c >= 'A' && c <= 'F') val += (c - 'A' + 10);
        else if (c >= 'a' && c <= 'f') val += (c - 'a' + 10);
    }
    
    _RamWrite(addr, (uint8)val);
    _ccp_puts("\r\nOK");
    return 0;
} // _ccp_poke

#ifdef CPM3
// --- DATE command (CP/M 3 only) ------------------------------------------
// Displays and sets the system date and time. All date/time access goes
// strictly through BDOS T_GET (105) and T_SET (104).

static const char *_ccp_wday[7] = {"Sun", "Mon", "Tue", "Wed",
                                   "Thu", "Fri", "Sat"};
static const uint8 _ccp_dmlen[12] = {31, 28, 31, 30, 31, 30,
                                     31, 31, 30, 31, 30, 31};

static uint8 _ccp_isleap(uint16 y) {
    return (y % 4 == 0 && (y % 100 != 0 || y % 400 == 0));
}

// Converts a day count (1 = 1978-01-01) into year/month/day
static void _ccp_dayToYMD(uint16 days, uint16 *year, uint8 *month, uint8 *day) {
    uint16 y = 1978;
    uint8 m;
    days -= 1;
    for (;;) {
        uint16 yl = _ccp_isleap(y) ? 366 : 365;
        if (days < yl)
            break;
        days -= yl;
        ++y;
    }
    for (m = 0; m < 12; ++m) {
        uint8 dm = _ccp_dmlen[m];
        if (m == 1 && _ccp_isleap(y))
            dm = 29;
        if (days < dm)
            break;
        days -= dm;
    }
    *year = y;
    *month = m + 1;
    *day = (uint8)days + 1;
}

// Converts year/month/day into a day count (1 = 1978-01-01)
static uint16 _ccp_ymdToDay(uint16 year, uint8 month, uint8 day) {
    uint32 days = 0;
    uint16 yy;
    uint8 mm;
    for (yy = 1978; yy < year; ++yy)
        days += _ccp_isleap(yy) ? 366 : 365;
    for (mm = 1; mm < month; ++mm) {
        days += _ccp_dmlen[mm - 1];
        if (mm == 2 && _ccp_isleap(year))
            days += 1;
    }
    days += day - 1;
    return ((uint16)(days + 1));
}

// Prints a packed-BCD byte as two decimal digits
static void _ccp_printBCD(uint8 b) {
    _ccp_bdos(C_WRITE, '0' + ((b >> 4) & 0x0F));
    _ccp_bdos(C_WRITE, '0' + (b & 0x0F));
}

// Reads the current date/time via BDOS and prints "Ddd MM/DD/YY HH:MM:SS"
static void _ccp_dateShow(void) {
    uint16 dat = defDMA; // scratch DAT buffer in the DMA page
    uint16 days, year;
    uint8 month, day;

    _ccp_bdos(T_GET, dat);
    days = _RamRead(dat) | (_RamRead(dat + 1) << 8);
    _ccp_dayToYMD(days, &year, &month, &day);
    _ccp_puts((char *)_ccp_wday[(days - 1) % 7]); // 1978-01-01 was a Sunday
    _ccp_bdos(C_WRITE, ' ');
    _ccp_print2(month);
    _ccp_bdos(C_WRITE, '/');
    _ccp_print2(day);
    _ccp_bdos(C_WRITE, '/');
    _ccp_print2(year % 100);
    _ccp_bdos(C_WRITE, ' ');
    _ccp_printBCD(_RamRead(dat + 2)); // hour
    _ccp_bdos(C_WRITE, ':');
    _ccp_printBCD(_RamRead(dat + 3)); // minute
    _ccp_bdos(C_WRITE, ':');
    _ccp_printBCD(_RamRead(dat + 4)); // second
}

// Extracts up to 'max' decimal numbers from string s into out[]
static uint8 _ccp_parseNums(const char *s, uint8 *out, uint8 max) {
    uint8 n = 0;
    while (*s && n < max) {
        if (*s >= '0' && *s <= '9') {
            uint16 v = 0;
            while (*s >= '0' && *s <= '9') {
                v = v * 10 + (*s - '0');
                ++s;
            }
            out[n++] = (uint8)v;
        } else {
            ++s;
        }
    }
    return (n);
}

// Validates and sets the date/time via BDOS T_SET. Returns 0 on success.
static uint8 _ccp_dateSet(uint8 mo, uint8 dy, uint8 yr, uint8 hh, uint8 mi,
                          uint8 ss) {
    uint16 dat = defDMA;
    uint16 year, days;

    if (mo < 1 || mo > 12 || dy < 1 || dy > 31 || hh > 23 || mi > 59 ||
        ss > 59)
        return (1);
    year = (yr >= 78) ? (1900 + yr) : (2000 + yr);
    days = _ccp_ymdToDay(year, mo, dy);
    _RamWrite(dat, days & 0xFF);
    _RamWrite(dat + 1, (days >> 8) & 0xFF);
    _RamWrite(dat + 2, ((hh / 10) << 4) | (hh % 10));
    _RamWrite(dat + 3, ((mi / 10) << 4) | (mi % 10));
    _RamWrite(dat + 4, ((ss / 10) << 4) | (ss % 10));
    // Per the manual, wait for a keystroke so the time can be set precisely
    _ccp_puts("\r\nPress any key to set time");
    _ccp_bios(B_CONIN);
    _ccp_bdos(T_SET, dat);
    return (0);
}

// Reads a line from the console into buf (NUL-terminated)
static void _ccp_readLine(char *buf, uint8 maxlen) {
    uint8 n, k;
    _RamWrite(inBuf, maxlen);
    _ccp_bdos(C_READSTR, inBuf);
    n = _RamRead(inBuf + 1);
    for (k = 0; k < n && k < maxlen; ++k)
        buf[k] = _RamRead(inBuf + 2 + k);
    buf[k] = 0;
}

// DATE command
uint8 _ccp_date(void) {
    char arg[64];
    uint8 len = _RamRead(defDMA);
    uint8 i = 0, j = 0;
    uint8 nums[6];

    // defDMA holds the command tail (the command word is already stripped),
    // uppercased. Skip the leading spaces and copy the remaining argument.
    while (i < len && _RamRead(defDMA + 1 + i) == ' ')
        ++i;
    while (i < len && j < (uint8)(sizeof(arg) - 1))
        arg[j++] = _RamRead(defDMA + 1 + i++);
    arg[j] = 0;

    _ccp_puts("\r\n");

    if (j == 0) { // DATE -> display once
        _ccp_dateShow();
        return (0);
    }

    if (arg[0] == 'C') { // DATE C / CONTINUOUS -> display until a key is pressed
        uint8 lastSec = 0xFF;
        while (!_ccp_bdos(C_STAT, 0)) {
            _ccp_bdos(T_GET, defDMA);
            uint8 sec = _RamRead(defDMA + 4);
            if (sec != lastSec) {
                lastSec = sec;
                _ccp_bdos(C_WRITE, '\r');
                _ccp_dateShow();
            }
        }
        _ccp_bios(B_CONIN); // consume the key
        return (0);
    }

    if (arg[0] == 'S' && arg[1] == 'E' && arg[2] == 'T') { // DATE SET
        uint16 year;
        uint8 mo, dy;
        uint8 cd[3], ct[3];
        // Preload the current values so empty entries keep them
        _ccp_bdos(T_GET, defDMA);
        _ccp_dayToYMD(_RamRead(defDMA) | (_RamRead(defDMA + 1) << 8), &year,
                      &mo, &dy);
        cd[0] = mo;
        cd[1] = dy;
        cd[2] = (uint8)(year % 100);
        ct[0] = ((_RamRead(defDMA + 2) >> 4) & 0x0F) * 10 +
                (_RamRead(defDMA + 2) & 0x0F);
        ct[1] = ((_RamRead(defDMA + 3) >> 4) & 0x0F) * 10 +
                (_RamRead(defDMA + 3) & 0x0F);
        ct[2] = ((_RamRead(defDMA + 4) >> 4) & 0x0F) * 10 +
                (_RamRead(defDMA + 4) & 0x0F);
        _ccp_puts("Enter today's date (MM/DD/YY): ");
        _ccp_readLine(arg, 20);
        if (_ccp_parseNums(arg, nums, 3) >= 3) {
            cd[0] = nums[0];
            cd[1] = nums[1];
            cd[2] = nums[2];
        }
        _ccp_puts("\r\nEnter the time (HH:MM:SS): ");
        _ccp_readLine(arg, 20);
        if (_ccp_parseNums(arg, nums, 3) >= 3) {
            ct[0] = nums[0];
            ct[1] = nums[1];
            ct[2] = nums[2];
        }
        if (_ccp_dateSet(cd[0], cd[1], cd[2], ct[0], ct[1], ct[2])) {
            _ccp_puts("\r\nInvalid date or time");
            return (0);
        }
        _ccp_puts("\r\n");
        _ccp_dateShow();
        return (0);
    }

    // Otherwise treat the tail as a time-specification MM/DD/YY HH:MM:SS
    if (_ccp_parseNums(arg, nums, 6) < 6) {
        _ccp_puts("Invalid date or time");
        return (0);
    }
    if (_ccp_dateSet(nums[0], nums[1], nums[2], nums[3], nums[4], nums[5])) {
        _ccp_puts("\r\nInvalid date or time");
        return (0);
    }
    _ccp_puts("\r\n");
    _ccp_dateShow();
    return (0);
} // _ccp_date
#endif // CPM3

#endif // Internals

// ?/Help command
uint8 _ccp_hlp(void) {
    _ccp_puts("\r\nCCP Commands:\r\n");
    _ccp_puts(" ?                  - Shows this list of commands\r\n");
    _ccp_puts(" CLS                - Clears the screen\r\n");
    _ccp_puts(" COPY <src> <dst>   - Copies a file\r\n");
#ifdef CPM3
    _ccp_puts(" DATE [spec|C|SET]  - Shows or sets date/time (MM/DD/YY HH:MM:SS)\r\n");
#endif
    _ccp_puts(" DEL [<patt>]       - Alias to ERA\r\n");
    _ccp_puts(" DIR [<patt>]       - Lists file directory\r\n");
    _ccp_puts(" DUMP <addr|file>   - Hex+ASCII dump of memory or file\r\n");
    _ccp_puts("                      addr = 4 hex digits\r\n");
    _ccp_puts(" ECHO <text>        - Prints text to console\r\n");
    _ccp_puts(" ERA [<patt>]       - Erases files\r\n");
    _ccp_puts(" EXIT               - Terminates RunCPM\r\n");
    _ccp_puts(" LDIR [<patt>] [/C] - Lists file directory with sizes\r\n");
    _ccp_puts("                      /C option includes 16 bit checksum\r\n");
    _ccp_puts(" PAGE [<n>]         - Sets the paging size for TYPE and LDIR\r\n");
    _ccp_puts("                      n = 0 to 255, 0 disables paging\r\n");
    _ccp_puts(" POKE <addr> <val>  - Writes a byte to memory (hex)\r\n");
    _ccp_puts(" REN <new>=<old>    - Renames files\r\n");
    _ccp_puts(" SAVE <n> <file>    - Saves memory pages (256 bytes) to file\r\n");
    _ccp_puts(" TYPE <file>        - Displays file contents\r\n");
    _ccp_puts(" USER <n>           - Changes user area\r\n");
    _ccp_puts(" VER                - Displays the current CCP version\r\n");
    _ccp_puts(" VOL [<drv>]        - Shows the volume INFO.TXT information\r\n");
    return (FALSE);
}

// List of CCP commands
static const Command Commands[] = {
#ifdef Internals
    // Standard CP/M commands
    {"DIR", _ccp_dir},
    {"ERA", _ccp_era},
    {"TYPE", _ccp_type},
    {"SAVE", _ccp_save},
    {"REN", _ccp_ren},
    {"USER", _ccp_user},

    // Extra CCP commands
    {"CLS", _ccp_cls},
    {"COPY", _ccp_copy},
    {"LDIR", _ccp_ldir},
    {"DEL", _ccp_era},
    {"ECHO", _ccp_echo},
    {"EXIT", _ccp_exit},
    {"PAGE", _ccp_page},
    {"POKE", _ccp_poke},
    {"VER", _ccp_ver},
    {"DUMP", _ccp_dump},
    {"VOL", _ccp_vol},
#ifdef CPM3
    {"DATE", _ccp_date},
#endif
#endif
    {"?", _ccp_hlp},
    {NULL, NULL} // Sentinel
};

// Gets the command pointer
const Command *_ccp_cnum(void) {
    uint8 command[9];
    uint8 i = 0;

    if (!_RamRead(CmdFCB)) { // If a drive was set, then the command is external
        while (i < 8 && _RamRead(CmdFCB + i + 1) != ' ') {
            command[i] = _RamRead(CmdFCB + i + 1);
            ++i;
        }
        command[i] = 0;
        i = 0;
        while (Commands[i].name) {
            if (_ccp_strEqual((char *)command, Commands[i].name)) {
                errorPtr = defDMA + 2;
                return &Commands[i];
            }
            ++i;
        }
    }
    return NULL; // External command
} // _ccp_cnum

// External (.COM) command
// Opens the command FCB as the CCP looks for programs: on the drive given, or
// (CP/M 3) along the SCB drive search chain, then on A: user 0 and on the
// current drive user 0. Returns TRUE if found; *user is set when the user
// area was switched to 0 for it, and the FCB drive is left as found.
static bool _ccp_search(uint8 *user) {
    uint8 drive = _RamRead(CmdFCB); // Get the drive from the command FCB
    bool found = FALSE;

#ifdef CPM3
    if (!drive) { // Try the drives of the search chain (0 = default drive)
        uint8 i, d, def = currentDrive + 1;
        bool defTried = FALSE;
        for (i = 0; i < 4 && !found; ++i) {
            d = _RamRead(SCBaddr + SCB_DRVCHAIN + i);
            if (d > 16)
                break;
            if (!d || d == def) {
                if (defTried)
                    continue;
                defTried = TRUE;
                d = 0;
            }
            _RamWrite(CmdFCB, d);
            found = !_ccp_bdos(F_OPEN, CmdFCB);
        }
        if (!found)
            _RamWrite(CmdFCB, 0x00);
    } else
#endif
        found = !_ccp_bdos(F_OPEN, CmdFCB); // Look for the program on the FCB drive
    if (!found) {                    // If not found
        if (!drive) {                // and the search was on the default drive
            _RamWrite(CmdFCB, 0x01); // Then look on drive A: user 0
            if (currentUser) {
                *user = currentUser;          // Save the current user
                _ccp_bdos(F_USERNUM, 0x0000); // then set it to 0
            }
            found = !_ccp_bdos(F_OPEN, CmdFCB);
            if (!found) {                               // If still not found then
                if (currentUser) {                      // If current user not = 0
                    _RamWrite(CmdFCB, 0x00);            // look on current drive user 0
                    found = !_ccp_bdos(F_OPEN, CmdFCB); // and try again
                }
            }
        }
    }
    if (!found) {
        _RamWrite(CmdFCB, drive);          // restore previous drive
        _ccp_bdos(F_USERNUM, currentUser); // restore to previous user
    }
    return found;
}

// Sets the type of the command FCB
static void _ccp_setType(const char *type) {
    _RamWrite(CmdFCB + 9, type[0]);
    _RamWrite(CmdFCB + 10, type[1]);
    _RamWrite(CmdFCB + 11, type[2]);
}

// Looks for a .SUB file and, if found, changes the command into SUBMIT <file>
static bool _ccp_trySub(uint8 *user, uint8 *drive) {
    bool found;
    int i;

    _ccp_setType("SUB");
    *drive = _RamRead(CmdFCB);
    found = _ccp_search(user);
    if (!found)
        return FALSE;

    // move FCB's (CmdFCB --> ParFCB --> SecFCB)
    uint8 *secPtr = (uint8 *)_RamSysAddr(SecFCB);
    uint8 *parPtr = (uint8 *)_RamSysAddr(ParFCB);
    uint8 *cmdPtr = (uint8 *)_RamSysAddr(CmdFCB);
    for (i = 0; i < 16; i++) {
        secPtr[i] = parPtr[i]; // ParFCB to SecFCB
        parPtr[i] = cmdPtr[i]; // CmdFCB to ParFCB
    }
    // (Re)Initialize the CmdFCB
    _ccp_initFCB(CmdFCB, 36);

    // put 'SUBMIT.COM' in CmdFCB
    const char *str = "SUBMIT  COM";
    for (i = 0; i < 11; i++)
        _RamWrite(CmdFCB + i + 1, str[i]);

    // now try to find SUBMIT.COM: on the default drive and, if the .SUB file
    // was not given a drive, also where programs are looked for
    if (*drive)
        found = !_ccp_bdos(F_OPEN, CmdFCB);
    else
        found = _ccp_search(user);
    if (found) {
        // insert "@" into command buffer
        // note: this is so the rest will be parsed correctly
        bufferLen = _RamRead(defDMA);
        if (bufferLen < cmdLen) {
            bufferLen++;
            _RamWrite(defDMA, bufferLen);
        }
        uint8 lc = '@';
        for (i = 0; i < bufferLen; i++) {
            uint8 nc = _RamRead(defDMA + 1 + i);
            _RamWrite(defDMA + 1 + i, lc);
            lc = nc;
        }
    }
    return found;
}

#ifdef CPM3
static bool chainRun = FALSE; // The command comes from BDOS 47 (Chain To Program)
static bool ccpReset = TRUE;  // Reset the disks on the next CCP start
#endif

uint8 _ccp_ext(void) {
    bool error = TRUE, found = FALSE;
    uint8 drive = 0, user = 0;
    uint16 loadAddr = defLoad;

    bool wasBlank = (_RamRead(CmdFCB + 9) == ' ');
    bool wasSUB =
        ((_RamRead(CmdFCB + 9) == 'S') && (_RamRead(CmdFCB + 10) == 'U') &&
         (_RamRead(CmdFCB + 11) == 'B'));
    bool subFirst = FALSE, subAllowed = TRUE;

#ifdef CPM3
    if (wasBlank) { // CP/M 3 search order, set by SETDEF [ORDER=(...)]
        uint8 order = _RamRead(SCBaddr + SCB_CCPFLG2) & 0x18;
        subFirst = (order == 0x10);
        subAllowed = (order != 0x00);
    }
#endif
    if (submitFlag) // don't auto-submit while executing a submit file
        subAllowed = FALSE;

    if (wasBlank && subFirst && subAllowed)
        found = _ccp_trySub(&user, &drive);
    if (!found && !wasSUB) {
        if (wasBlank)
            _ccp_setType("COM"); // look for a .COM file
        drive = _RamRead(CmdFCB);
        found = _ccp_search(&user);
    }
    // if .COM not found then look for a .SUB file
    if (!found && (wasBlank || wasSUB) && subAllowed && !subFirst)
        found = _ccp_trySub(&user, &drive);

    if (found) { // Program was found somewhere
        _ccp_puts("\r\n");
#ifdef CPM3
        // Load it with BDOS 59, through the RSXs (SAVE acts on it), as the CP/M 3
        // CCP does: the load also takes care of a RSX header (GENCOM)
        _RamWrite16(CmdFCB + 33, defLoad);
        _RamWrite(CmdFCB + 35, 0);
        if (_ccp_bdos(P_LOAD, CmdFCB) & 0xFF) {
            if (user)
                _ccp_bdos(F_USERNUM, currentUser);
            _RamWrite(CmdFCB, drive);
            _ccp_puts("\r\nCannot load Program");
            return (FALSE);
        }
        _ccp_bdos(F_DMAOFF, defDMA);
        _RamWrite(0x0050, _RamRead(CmdFCB)); // The command drive, as the CP/M 3 CCP sets it
#else
        _ccp_bdos(F_DMAOFF, loadAddr);       // Sets the DMA address for the loading
        while (!_ccp_bdos(F_READ, CmdFCB)) { // Loads the program into memory
            loadAddr += 128;
            if (loadAddr == inBuf + 256) { // Breaks if it reaches the end of TPA
                _ccp_puts("\r\nNo Memory");
                break;
            }
            _ccp_bdos(F_DMAOFF,
                      loadAddr); // Points the DMA offset to the next loadAddr
        }
        _ccp_bdos(F_DMAOFF,
                  defDMA); // Points the DMA offset back to the default
#endif

        if (user) {                        // If a user was selected
            _ccp_bdos(F_USERNUM, currentUser); // Set it back
            user = 0;
        }
        _RamWrite(CmdFCB,
                  drive); // Set the command FCB drive back to what it was
        cDrive = oDrive;  // And restore cDrive

#ifdef CPM3
        // The program return code starts at 0, unless the program was chained
        if (!chainRun) {
            programRetCode = 0;
            _SCBexport();
        }
        chainRun = FALSE;
#endif

        // Place a trampoline to call the external command
        // as it may return using RET instead of JP 0000h
        loadAddr = Trampoline;
        _RamWrite(loadAddr, CALL); // CALL 0100h
        _RamWrite16(loadAddr + 1, defLoad);
#ifdef CPM3
        _RamWrite(loadAddr + 3, JP); // JP 0000h: on CP/M 3 a RET ends in a warm boot,
        _RamWrite16(loadAddr + 4, 0x0000); // which RSXs (SAVE) may intercept
#else
        _RamWrite(loadAddr + 3, JP); // JP USERF
        _RamWrite16(loadAddr + 4, BIOSjmppage + B_USERF);
#endif

        Z80reset(); // Resets the Z80 CPU
        SET_LOW_REGISTER(BC,
                         _RamRead(DSKByte)); // Sets C to the current drive/user
        PC = loadAddr;                       // Sets CP/M application jump point
        SP = tpaTop;                         // Sets the stack to the top of the TPA

        Z80run(cpuDelayInstructions); // Starts Z80 simulation
        PC = 0;   // Resets the PC/SP after command execution
        SP = 0;
        if (Status == STATUS_RETURN) // The program ended with a RET
            Status = STATUS_RUNNING;
#ifdef CPM3
        _RSXwarm(); // The program ended: a warm boot removes the temporary RSXs
#endif

        error = FALSE;
    }

    if (user)                          // If a user was selected
        _ccp_bdos(F_USERNUM, currentUser); // Set it back
    _RamWrite(CmdFCB, drive);          // Set the command FCB drive back to what it was

    return (error);
} // _ccp_ext

// Prints a command error
void _ccp_cmdError() {
    uint8 ch;

    _ccp_puts("\r\n");
    while ((ch = _RamRead(errorPtr++))) {
        if (ch == ' ')
            break;
        _ccp_bdos(C_WRITE, toupper(ch));
    }
    _ccp_puts("?\r\n");
} // _ccp_cmdError

// Reads input, either from the $$$.SUB or console
void _ccp_readInput(void) {
    uint8 i;
    uint8 chars;

    if (submitFlag) {                             // Are we running a submit?
        // The record count has to be re-read from the directory on every line and
        // the shortened file has to be closed back, exactly like DRI's CCP does it.
        // XSUB reads $$$.SUB on its own, so keeping the position in a variable here
        // would make both of them read the same record forever.
        _ccp_bdos(F_OPEN, BatchFCB);             // Open the batch file
        submitRecords = _RamRead(BatchFCB + 15); // Gets its record count
        --submitRecords;                         // Counts one less
        _RamWrite(BatchFCB + 32, submitRecords); // And sets to be the next read
        _ccp_bdos(F_DMAOFF, defDMA);     // Reset current DMA
        _ccp_bdos(F_READ, BatchFCB);     // And reads the last sector
        chars = _RamRead(defDMA);        // Then moves it to the input buffer

        for (i = 0; i <= chars; ++i)
            _RamWrite(inBuf + i + 1, _RamRead(defDMA + i));
        _RamWrite(inBuf + i + 1, 0);
        _ccp_puts((char *)_RamSysAddr(inBuf + 2));
        if (submitRecords) {
            _RamWrite(BatchFCB + 15, submitRecords); // Drops the record just consumed
            _RamWrite(BatchFCB + 14, 0x00);          // Clears the unmodified flag set by F_OPEN
            _ccp_bdos(F_CLOSE, BatchFCB);            // Closing truncates $$$.SUB to its new size
        } else {
            _ccp_bdos(F_DELETE, BatchFCB); // Deletes the submit file
            submitFlag = FALSE;                 // and clears the submit flag
        }
    } else {
        _ccp_bdos(C_READSTR, inBuf); // Reads the command line from console
        if (Debug)
            Z80run(cpuDelayInstructions);
    }
} // _ccp_readInput

// Parses the command line for drive/user changes (e.g., A:, 0:, A0:)
// Returns TRUE if a drive/user change was processed, FALSE otherwise
// Sets errorFlag if an invalid user was specified
bool _ccp_parseDriveUser(bool *errorFlag) {
    uint8 i;
    uint8 ch, tDrive = 0, tUser = currentUser, u = 0;

    *errorFlag = FALSE;

    for (i = 0; i < bufferLen; i++) {
        ch = toupper(_RamRead(cmdBufferPtr + i));
        if ((ch >= 'A') && (ch <= 'P')) {
            if (tDrive) { // if we've already specified a new drive
                return FALSE; // not a DU: command
            } else {
                tDrive = ch - '@';
            }
        } else if ((ch >= '0') && (ch <= '9')) {
            tUser = u = (u * 10) + (ch - '0');
        } else if (ch == ':') {
            if (i == bufferLen - 1) {   // if we at the end of the command line
                if (tUser >= 16) { // if invalid user
                    *errorFlag = TRUE;
                    return FALSE;
                }
                if (tDrive != 0) {
                    cDrive = oDrive = tDrive - 1;
                    _RamWrite(DSKByte,
                              (_RamRead(DSKByte) & 0xf0) | cDrive);
                    _ccp_bdos(DRV_SET, cDrive);
                    if (Status)
                        currentDrive = 0;
                }
                if (tUser != currentUser) {
                    currentUser = tUser;
                    _ccp_bdos(F_USERNUM, currentUser);
                }
                return TRUE;
            }
            return FALSE;
        } else {   // invalid character
            return FALSE; // don't error; may be valid (non-DU:) command
        }
    }
    return FALSE;
}

// Main CCP code
void _ccp(void) {
    uint8 i;

    inBufAddr = tpaTop - 256;
#ifdef CPM3
    // CP/M 3 resets the disks on a cold boot or after a ^C at the CCP prompt,
    // not on the warm boot that ends every program
    if (ccpReset) {
        submitFlag = (bool)_ccp_bdos(DRV_ALLRESET, 0x0000);
        ccpReset = FALSE;
    } else {
        submitFlag = (bool)_CheckSUB();
        multiRecordCount = 1;
        _ccp_bdos(F_DMAOFF, defDMA);
    }
#else
    submitFlag = (bool)_ccp_bdos(DRV_ALLRESET, 0x0000);
#endif
#ifdef CPM3
    if (chainLoad) { // BDOS 47: the chained program runs on the drive/user it was
        if (chainKeep) // given (E = 0FFh), or else on the CCP's
            currentDrive = chainDrive;
        else
            _ccp_bdos(F_USERNUM, currentUser);
    }
#endif
    _ccp_bdos(DRV_SET, currentDrive);

    for (i = 0; i < 36; ++i) {
        _RamWrite(BatchFCB + i, _RamRead(tmpFCB + i));
    }

    // Loads an autoexec file if it exists and this is the first boot
    // The file contents are loaded at ccpAddr+8 up to 126 bytes then the size
    // loaded is stored at ccpAddr+7
#ifdef CPM3
    if (chainLoad) {
        // A program chained to a command via BDOS 47 (Chain To Program).
        // Run that command before anything else.
        uint16 cmd = inBuf + 2;
        bufferLen = 0;
        while (chainCmd[bufferLen] && bufferLen < 125) {
            _RamWrite(cmd + bufferLen, chainCmd[bufferLen]);
            ++bufferLen;
        }
        _RamWrite(cmd + bufferLen, 0x00);
        _RamWrite(inBuf, cmdLen);
        _RamWrite(inBuf + 1, bufferLen);
        chainLoad = 0;
        chainRun = TRUE;
    } else if (!(_RamRead(SCBaddr + SCB_CCPFLG3) & 0x02) && !_sys_exists((uint8 *)AUTOEXEC)) {
        // Cold boot: run PROFILE.SUB if there is one, as the CP/M 3 CCP does
        static const char profile[] = "SUBMIT PROFILE";
        uint8 path[16] = {'A', FOLDERCHAR, '0', FOLDERCHAR, 0};
        _RamWrite(SCBaddr + SCB_CCPFLG3, _RamRead(SCBaddr + SCB_CCPFLG3) | 0x02);
        strcat((char *)path, "PROFILE.SUB");
        bufferLen = 0;
        if (_sys_exists(path) && !submitFlag) {
            while (profile[bufferLen]) {
                _RamWrite(inBuf + 2 + bufferLen, profile[bufferLen]);
                ++bufferLen;
            }
        }
        _RamWrite(inBuf + 2 + bufferLen, 0x00);
        _RamWrite(inBuf, cmdLen);
        _RamWrite(inBuf + 1, bufferLen);
    } else
#endif
    if (firstBoot && !submitFlag) {
        if (_sys_exists((uint8 *)AUTOEXEC)) {
            uint16 cmd = inBuf + 2;
            uint8 bytesread = (uint8)_RamLoad((uint8 *)AUTOEXEC, cmd, 125);
            bufferLen = 0;
            while (bufferLen < bytesread && _RamRead(cmd + bufferLen) > 31)
                bufferLen++;
            _RamWrite(cmd + bufferLen, 0x00);
            _RamWrite(--cmd, bufferLen);
        } else {
            bufferLen = 0;
        }
        if (BOOTONLY)
            firstBoot = FALSE;
    } else {
        _RamWrite(inBuf, 0);     // Clears the buffer
        _RamWrite(inBuf + 1, 0); // Clears the buffer
        bufferLen = 0;
    }

    while (TRUE) {
        if (!bufferLen)
            inBufAddr = tpaTop - 256;
        currentDrive = (uint8)_ccp_bdos(DRV_GET, 0x0000);  // Get current drive
        currentUser = (uint8)_ccp_bdos(F_USERNUM, 0x00FF); // Get current user
        _RamWrite(DSKByte,
                  (currentUser << 4) + currentDrive); // Set user/drive on addr DSKByte

        paramDrive = currentDrive; // Initially the parameter drive is the same as the
                             // current drive

        sprintf((char *)prompt, "\r\n%c%u%c", 'A' + currentDrive, currentUser,
                submitFlag ? '$' : '>');
        if (!bufferLen) {
            _ccp_puts((char *)prompt);

            _RamWrite(inBuf,
                      cmdLen); // Sets the buffer size to read the command line
#ifdef CPM3
            if (multiLen) { // The next of multiple commands typed on one line
                uint8 j = 0;
                for (i = 0; i < multiLen; ++i)
                    _RamWrite(inBuf + 2 + i, multiCmd[i]);
                while (j < multiLen && multiCmd[j] == ' ')
                    ++j;
                for (; j < multiLen; ++j) { // show only this command
                    if (multiCmd[j] == '!') {
                        if (j + 1 < multiLen && multiCmd[j + 1] == '!')
                            ++j;
                        else
                            break;
                    }
                    _ccp_bdos(C_WRITE, multiCmd[j]);
                }
                _RamWrite(inBuf + 1, multiLen);
                multiLen = 0;
            } else {
                // Tell RSXs (GET, SUBMIT, PUT) the CCP is reading its command
                _RamWrite(SCBaddr + SCB_CCPFLG2, _RamRead(SCBaddr + SCB_CCPFLG2) | 0xA0);
                _ccp_readInput();
                _RamWrite(SCBaddr + SCB_CCPFLG2, _RamRead(SCBaddr + SCB_CCPFLG2) & 0x5F);
                if (Status == STATUS_RESTART) // ^C at the prompt: reset the disks
                    ccpReset = TRUE;
            }
#else
                _ccp_readInput();
#endif
            if (Status == STATUS_RETURN)
                Status = STATUS_RUNNING;
            bufferLen = _RamRead(inBuf + 1); // Obtains the number of bytes read
        }

        _ccp_bdos(F_DMAOFF, defDMA); // Reset current DMA
        if (bufferLen) {
            _RamWrite(inBuf + 2 + bufferLen,
                      0);     // "Closes" the read buffer with a \0
            cmdBufferPtr = inBuf + 2; // Points cmdBufferPtr to the first command character

            while (_RamRead(cmdBufferPtr) == ' ' && bufferLen) { // Skips any leading spaces
                ++cmdBufferPtr;
                --bufferLen;
            }
            if (!bufferLen) // There were only spaces
                continue;
            if (_RamRead(cmdBufferPtr) == ';') { // Found a comment line
                bufferLen = 0;                // Ignore the rest of the line
                continue;
            }
#ifdef CPM3
            // ! separates multiple commands on a line (!! is a single !)
            for (i = 0; i < bufferLen; ++i) {
                if (_RamRead(cmdBufferPtr + i) != '!')
                    continue;
                if (_RamRead(cmdBufferPtr + i + 1) == '!') { // drop one of the two
                    uint8 k;
                    for (k = i + 1; k < bufferLen; ++k)
                        _RamWrite(cmdBufferPtr + k, _RamRead(cmdBufferPtr + k + 1));
                    --bufferLen;
                    continue;
                }
                for (multiLen = 0; i + 1 + multiLen < bufferLen; ++multiLen)
                    multiCmd[multiLen] = _RamRead(cmdBufferPtr + i + 1 + multiLen);
                bufferLen = i;
                _RamWrite(cmdBufferPtr + i, 0);
                break;
            }
            // : runs the command only if the previous one did not fail
            if (_RamRead(cmdBufferPtr) == ':') {
                _SCBimport();
                if ((programRetCode >> 8) == 0xFF && (programRetCode & 0xFF) != 0xFE) {
                    bufferLen = 0;
                    continue;
                }
                ++cmdBufferPtr;
                --bufferLen;
                while (_RamRead(cmdBufferPtr) == ' ' && bufferLen) {
                    ++cmdBufferPtr;
                    --bufferLen;
                }
                if (!bufferLen)
                    continue;
            }
#endif

            // parse for DU: command line shortcut
            bool errorFlag = FALSE;
            if (_ccp_parseDriveUser(&errorFlag)) {
                bufferLen = 0; // ignore the rest of the line
                continue;
            }
            if (errorFlag) {
                _ccp_cmdError(); // print command error
                bufferLen = 0;        // ignore the rest of the line
                continue;
            }

            _ccp_initFCB(CmdFCB, 36); // Initializes the command FCB

            errorPtr = cmdBufferPtr; // Saves the pointer in case there's an error
            if (_ccp_nameToFCB(CmdFCB) >
                8) {             // Extracts the command from the buffer
                _ccp_cmdError(); // Command name cannot be non-unique or have an
                                 // extension
                bufferLen = 0;        // ignore the rest of the line
                continue;
            }
            _RamWrite(defDMA,
                      bufferLen); // Move the command line at this point to 0x0080

            for (i = 0; i < bufferLen; ++i)
                _RamWrite(defDMA + i + 1, toupper(_RamRead(cmdBufferPtr + i)));
            while (i++ < 127) // "Zero" the rest of the DMA buffer
                _RamWrite(defDMA + i, 0);
            _ccp_initFCB(ParFCB, 18); // Initializes the parameter FCB
            _ccp_initFCB(SecFCB, 18); // Initializes the secondary FCB

            while (_RamRead(cmdBufferPtr) == ' ' && bufferLen) { // Skips any leading spaces
                ++cmdBufferPtr;
                --bufferLen;
            }
            _ccp_nameToFCB(
                ParFCB); // Loads the next file parameter onto the parameter FCB

            while (_RamRead(cmdBufferPtr) == ' ' && bufferLen) { // Skips any leading spaces
                ++cmdBufferPtr;
                --bufferLen;
            }
            _ccp_nameToFCB(
                SecFCB); // Loads the next file parameter onto the secondary FCB

            i = FALSE; // Checks if the command is valid and executes

            const Command *cmd = _ccp_cnum();
            if (cmd) {
                i = cmd->handler();
            } else {
                i = _ccp_ext();
            }

            cDrive = oDrive = currentDrive; // Restore cDrive and oDrive
            if (i)
                _ccp_cmdError();
        }
        bufferLen = 0;
        if ((Status == STATUS_EXIT) || (Status == STATUS_RESTART))
            break;
    }
    _ccp_puts("\r\n");
} // _ccp

#endif // ifndef CCP_H
