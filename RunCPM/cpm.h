 #ifndef CPM_H
#define CPM_H

enum eBIOSFunc {
    // CP/M 2.2 Stuff
    B_BOOT = 0,
    B_WBOOT = 3,
    B_CONST = 6,
    B_CONIN = 9,
    B_CONOUT = 12,
    B_LIST = 15,
    B_AUXOUT = 18,
    B_READER = 21,
    B_HOME = 24,
    B_SELDSK = 27,
    B_SETTRK = 30,
    B_SETSEC = 33,
    B_SETDMA = 36,
    B_READ = 39,
    B_WRITE = 42,
    B_LISTST = 45,
    B_SECTRAN = 48,
    // CP/M 3.0 Stuff
    B_CONOST = 51,
    B_AUXIST = 54,
    B_AUXOST = 57,
    B_DEVTBL = 60,
    B_DEVINI = 63,
    B_DRVTBL = 66,
    B_MULTIO = 69,
    B_FLUSH = 72,
    B_MOVE = 75,
    B_TIME = 78,
    B_SELMEM = 81,
    B_SETBNK = 84,
    B_XMOVE = 87,
    B_USERF = 90, // Used by internal CCP to return to prompt
    B_RESERV1 = 93,
    B_RESERV2 = 96
};

enum eBDOSFunc {
    // CP/M 2.2 Stuff
    P_TERMCPM = 0,
    C_READ = 1,
    C_WRITE = 2,
    A_READ = 3,
    A_WRITE = 4,
    L_WRITE = 5,
    C_RAWIO = 6,
    A_STATIN = 7,
    A_STATOUT = 8,
    C_WRITESTR = 9,
    C_READSTR = 10,
    C_STAT = 11,
    S_BDOSVER = 12,
    DRV_ALLRESET = 13,
    DRV_SET = 14,
    F_OPEN = 15,
    F_CLOSE = 16,
    F_SFIRST = 17,
    F_SNEXT = 18,
    F_DELETE = 19,
    F_READ = 20,
    F_WRITE = 21,
    F_MAKE = 22,
    F_RENAME = 23,
    DRV_LOGINVEC = 24,
    DRV_GET = 25,
    F_DMAOFF = 26,
    DRV_ALLOCVEC = 27,
    DRV_SETRO = 28,
    DRV_ROVEC = 29,
    F_ATTRIB = 30,
    DRV_PDB = 31,
    F_USERNUM = 32,
    F_READRAND = 33,
    F_WRITERAND = 34,
    F_SIZE = 35,
    F_RANDREC = 36,
    DRV_RESET = 37,
    DRV_ACCESS_MPM = 38, // This is an MP/M function that is not supported under CP/M 3.
    DRV_FREE_MPM = 39,   // This is an MP/M function that is not supported under CP/M 3.
    F_WRITEZF = 40,
    // CP/M 3.0 Stuff
    F_TESTWRITE = 41,
    F_LOCKFILE = 42,
    F_UNLOCKFILE = 43,
    F_MULTISEC = 44,
    F_ERRMODE = 45,
    DRV_SPACE = 46,
    P_CHAIN = 47,
    DRV_FLUSH = 48,
    S_SCB = 49,
    S_BIOS = 50,
    P_LOAD = 59,
    S_RSX = 60,
    F_CLEANUP = 98,
    F_TRUNCATE = 99,
    DRV_SETLABEL = 100,
    DRV_GETLABEL = 101,
    F_TIMEDATE = 102,
    F_WRITEXFCB = 103,
    T_SET = 104,
    T_GET = 105,
    F_PASSWD = 106,
    S_SERIAL = 107,
    P_CODE = 108,
    C_MODE = 109,
    C_DELIMIT = 110,
    C_WRITEBLK = 111,
    L_WRITEBLK = 112,
    F_PARSE = 152,
    // RunCPM Stuff
    F_PINMODE = 220,
    F_DREAD = 221,
    F_DWRITE = 222,
    F_AREAD = 223,
    F_AWRITE = 224,
    F_SETMASK = 230,
    F_BDOSCALL = 231,
    F_UPTIME = 248,
    F_MAKEDISK = 249,
    F_HOSTOS = 250,
    F_VERSION = 251,
    F_CCPVERSION = 252,
    F_CCPADDR = 253,
    F_SETCPUSPEED = 254
};

/* see main.c for definition */

#define JP 0xc3
#define CALL 0xcd
#define RET 0xc9
#define INa 0xdb  // Triggers a BIOS call
#define OUTa 0xd3 // Triggers a BDOS call
// Interruption handling
#define RST_08 0xcf  // RST 08h - BIOS calls
#define RST_10 0xd7  // RST 10h - BDOS calls  
#define RST_18 0xdf  // RST 18h - Hardware calls
#define NOP 0x00     // No operation

/* set up full PUN and LST filenames to be on drive A: user 0 */
#ifdef USE_PUN
char pun_file[17] = {'A', FOLDERCHAR, '0', FOLDERCHAR, 'P', 'U', 'N', '.', 'T', 'X', 'T', 0};
#endif // ifdef USE_PUN

#ifdef USE_LST
char lst_file[17] = {'A', FOLDERCHAR, '0', FOLDERCHAR, 'L', 'S', 'T', '.', 'T', 'X', 'T', 0};
#endif // ifdef USE_LST

#ifdef PROFILE
unsigned long time_start = 0;
unsigned long time_now = 0;
#endif // ifdef PROFILE

static void _PatchBIOS(void) {
    uint16 i;

    // Patches in the BIOS jump destinations
    for (i = 0; i < 99; i = i + 3) {
        _RamWrite(BIOSjmppage + i, JP);
        _RamWrite16(BIOSjmppage + i + 1, BIOSpage + i);
    }

    // Patches in the BIOS page content
    for (i = 0; i < 99; i = i + 3) {
#ifdef INT_HANDOFF
        _RamWrite(BIOSpage + i, RST_08);
        _RamWrite(BIOSpage + i + 1, RET);
        _RamWrite(BIOSpage + i + 2, NOP);
#else
        _RamWrite(BIOSpage + i, OUTa);
        _RamWrite(BIOSpage + i + 1, 0xFF);
        _RamWrite(BIOSpage + i + 2, RET);
#endif
    }
} //_PatchBIOS


#ifndef ABDOS
static void _SCBinit(void);
static void _SCBexport(void);
    #ifdef CPM3
static void _CHRTBLinit(void);
    #endif
#endif

static void _PatchCPM(void) {
    uint16 i;

    // **********  Patch CP/M page zero into the memory  **********

    /* BIOS entry point */
    _RamWrite(0x0000, JP); /* JP BIOS+3 (warm boot) */
    _RamWrite16(0x0001, BIOSjmppage + 3);
    if (Status != STATUS_RESTART) {
        /* IOBYTE - Points to Console */
        _RamWrite(IOByte, 0x3D);

        /* Current drive/user - A:/0 */
        _RamWrite(DSKByte, 0x00);
    }
    /* BDOS entry point (0x0005) */
    _RamWrite(0x0005, JP);
    _RamWrite16(0x0006, BDOSjmppage + 0x06);
#ifndef ABDOS
    if (Status != STATUS_RESTART)
        _SCBinit(); // Cold boot: build the System Control Block
    #ifdef CPM3
    _CHRTBLinit();
    #endif
    #ifdef CPM3
    // As the CP/M 3 BIOS does on every boot, take the BDOS entry from the SCB
    // top of TPA (@MXTPA), so resident system extensions (RSXs) stay chained in.
    _RamWrite16(0x0006, _RamRead16(SCBaddr + SCB_MXTPA));
    #endif
#endif

    // **********  Patch CP/M Version into the memory so the CCP can see it
#ifdef ABDOS
    // Loads the ABDOS.SYS file into memory or throws an error if it doesn't exist
    if (_sys_exists((uint8 *)"A/0/ABDOS.SYS")) {
        _RamLoad((uint8 *)"A/0/ABDOS.SYS", BDOSjmppage, 0);
    } else {
        _puts("\r\nABDOS.SYS not found");
        exit(1);
    }
#else
    _RamWrite16(BDOSjmppage, 0x1600);
    _RamWrite16(BDOSjmppage + 2, 0x0000);
    _RamWrite16(BDOSjmppage + 4, 0x0000);

    // Patches in the BDOS jump destination
    _RamWrite(BDOSjmppage + 6, JP);
    _RamWrite16(BDOSjmppage + 7, BDOSpage);

    // Patches in the BDOS page content
#ifdef INT_HANDOFF
    _RamWrite(BDOSpage, RST_10);
    _RamWrite(BDOSpage + 1, RET);
    _RamWrite(BDOSpage + 2, NOP);
#else
    _RamWrite(BDOSpage, INa);
    _RamWrite(BDOSpage + 1, 0xFF);
    _RamWrite(BDOSpage + 2, RET);
#endif

    _PatchBIOS();
#endif

    // **********  Patch CP/M (fake) Disk Parameter Block after the BDOS call entry  **********
    i = DPBaddr;
    _RamWrite(i++, 0x00); // DEFW spt - Sectors Per Track (256)
    _RamWrite(i++, 0x01);
    _RamWrite(i++, 0x05); // DEFB bsh - Data allocation "Block Shift Factor" (for 4096 block size)
    _RamWrite(i++, 0x1F); // DEFB blm - Data allocation Block Mask (31 for 4096 block size)
    _RamWrite(i++, 0x01); // DEFB exm - Data allocation Extent Mask (1 = total blocks > 256)
    _RamWrite(i++, 0xF7); // DEFW dsm - Logical disk size in blocks - 1 (2039)
    _RamWrite(i++, 0x07);
    _RamWrite(i++, 0xFF); // DEFW drm - Maximum directory entries - 1 (1023)
    _RamWrite(i++, 0x03);
    _RamWrite(i++, 0xFF); // DEFB al0 - Reserved directory blocks
    _RamWrite(i++, 0x00); // DEFB al1 - Reserved directory blocks
    _RamWrite(i++, 0x00); // DEFW cks - Check area Size (0 for fixed disks)
    _RamWrite(i++, 0x00);
    _RamWrite(i++, 0x01); // DEFW off - Number of system reserved tracks at the beginning of the ( logical ) disk
    _RamWrite(i++, 0x00);
    blockShift = _RamRead(DPBaddr + 2);
    blockMask = _RamRead(DPBaddr + 3);
    extentMask = _RamRead(DPBaddr + 4);
    numAllocBlocks = _RamRead16(DPBaddr + 5) + 1;
    extentsPerDirEntry = extentMask + 1;

    // **********  Patch CP/M (fake) Disk Parameter Header after the Disk Parameter Block  **********
    _RamWrite(i++, 0); // Addr of the sector translation table
    _RamWrite(i++, 0);
    _RamWrite(i++, 0); // Workspace
    _RamWrite(i++, 0);
    _RamWrite(i++, 0);
    _RamWrite(i++, 0);
    _RamWrite(i++, 0);
    _RamWrite(i++, 0);
    _RamWrite(i++, 0x80); // Addr of the Sector Buffer
    _RamWrite(i++, 0);
    _RamWrite(i++, LOW_REGISTER(DPBaddr)); // Addr of the DPB Disk Parameter Block
    _RamWrite(i++, HIGH_REGISTER(DPBaddr));
    _RamWrite(i++, 0); // Addr of the Directory Checksum Vector
    _RamWrite(i++, 0);
    _RamWrite(i++, 0); // Addr of the Allocation Vector
    _RamWrite(i++, 0);

    //

    // figure out the number of the first allocation block
    // after the directory for the phoney allocation block
    // list in _findnext()
    firstBlockAfterDir = 0;
    i = 0x80;

    while (_RamRead(DPBaddr + 9) & i) {
        firstBlockAfterDir++;
        i >>= 1;
    }
    if (_RamRead(DPBaddr + 9) == 0xFF) {
        i = 0x80;

        while (_RamRead(DPBaddr + 10) & i) {
            firstBlockAfterDir++;
            i >>= 1;
        }
    }
    physicalExtentBytes = logicalExtentBytes * (extentMask + 1);
} // _PatchCPM

#ifdef DEBUGLOG
uint8 LogBuffer[128];

void _logRegs(void) {
    uint8 J, I;
    uint8 Flags[9] = {'S', 'Z', '5', 'H', '3', 'P', 'N', 'C'};
    uint8 c = HIGH_REGISTER(AF);

    if ((c < 32) || (c > 126))
        c = 46;

    for (J = 0, I = LOW_REGISTER(AF); J < 8; ++J, I <<= 1)
        Flags[J] = I & 0x80 ? Flags[J] : '.';
    sprintf((char *)LogBuffer, "  BC:%04x DE:%04x HL:%04x AF:%02x(%c)|%s| IX:%04x IY:%04x SP:%04x PC:%04x\n",
            WORD16(BC), WORD16(DE), WORD16(HL), HIGH_REGISTER(AF), c, Flags, WORD16(IX), WORD16(IY), WORD16(SP), WORD16(PC));
    _sys_logbuffer(LogBuffer);
} // _logRegs

void _logMem(uint16 address, uint8 amount) { // Amount = number of 16 bytes lines, so 1 CP/M block = 8, not 128
    uint8 i, m, c, pos;
    uint8 head = 8;
    uint8 hexa[] = "0123456789ABCDEF";

    for (i = 0; i < amount; ++i) {
        pos = 0;

        for (m = 0; m < head; ++m)
            LogBuffer[pos++] = ' ';
        sprintf((char *)LogBuffer, "  %04x: ", address);

        for (m = 0; m < 16; ++m) {
            c = _RamRead(address++);
            LogBuffer[pos++] = hexa[c >> 4];
            LogBuffer[pos++] = hexa[c & 0x0f];
            LogBuffer[pos++] = ' ';
            LogBuffer[m + head + 48] = c > 31 && c < 127 ? c : '.';
        }
        pos += 16;
        LogBuffer[pos++] = 0x0a;
        LogBuffer[pos++] = 0x00;
        _sys_logbuffer(LogBuffer);
    }
} // _logMem

void _logChar(char *txt, uint8 c) {
    uint8 asc[2];

    asc[0] = c > 31 && c < 127 ? c : '.';
    asc[1] = 0;
    sprintf((char *)LogBuffer, "        %s = %02xh:%3d (%s)\n", txt, c, c, asc);
    _sys_logbuffer(LogBuffer);
} // _logChar

void _logBiosIn(uint8 ch) {
    #ifdef LOGBIOS_NOT
    if (ch == LOGBIOS_NOT)
        return;
    #endif // ifdef LOGBIOS_NOT
    #ifdef LOGBIOS_ONLY
    if (ch != LOGBIOS_ONLY)
        return;
    #endif // ifdef LOGBIOS_ONLY
    static const char *BIOSCalls[33] =
        {
            "boot", "wboot", "const", "conin", "conout", "list", "punch/aux", "reader", "home", "seldsk", "settrk", "setsec", "setdma",
            "read", "write", "listst", "sectran", "conost", "auxist", "auxost", "devtbl", "devini", "drvtbl", "multio", "flush", "move",
            "time", "selmem", "setbnk", "xmove", "userf", "reserv1", "reserv2"};
    int index = ch / 3;

    if (index < 18) {
        sprintf((char *)LogBuffer, "\nBios call: %3d/%02xh (%s) IN:\n", ch, ch, BIOSCalls[index]);
        _sys_logbuffer(LogBuffer);
    } else {
        sprintf((char *)LogBuffer, "\nBios call: %3d/%02xh IN:\n", ch, ch);
        _sys_logbuffer(LogBuffer);
    }
    _logRegs();
} // _logBiosIn

void _logBiosOut(uint8 ch) {
    #ifdef LOGBIOS_NOT
    if (ch == LOGBIOS_NOT)
        return;
    #endif // ifdef LOGBIOS_NOT
    #ifdef LOGBIOS_ONLY
    if (ch != LOGBIOS_ONLY)
        return;
    #endif // ifdef LOGBIOS_ONLY
    sprintf((char *)LogBuffer, "               OUT:\n");
    _sys_logbuffer(LogBuffer);
    _logRegs();
} // _logBiosOut

void _logBdosIn(uint8 ch) {
    #ifdef LOGBDOS_NOT
    if (ch == LOGBDOS_NOT)
        return;
    #endif // ifdef LOGBDOS_NOT
    #ifdef LOGBDOS_ONLY
    if (ch != LOGBDOS_ONLY)
        return;
    #endif // ifdef LOGBDOS_ONLY
    uint16 address = 0;
    uint8 size = 0;

    static const char *CPMCalls[41] =
        {
            "System Reset", "Console Input", "Console Output", "Reader Input", "Punch Output", "List Output", "Direct I/O",
            "Get IOByte", "Set IOByte", "Print String", "Read Buffered", "Console Status", "Get Version", "Reset Disk",
            "Select Disk", "Open File", "Close File", "Search First", "Search Next", "Delete File", "Read Sequential",
            "Write Sequential", "Make File", "Rename File", "Get Login Vector", "Get Current Disk", "Set DMA Address",
            "Get Alloc", "Write Protect Disk", "Get R/O Vector", "Set File Attr", "Get Disk Params", "Get/Set User",
            "Read Random", "Write Random", "Get File Size", "Set Random Record", "Reset Drive", "N/A", "N/A",
            "Write Random 0 fill"};

    if (ch < 41) {
        sprintf((char *)LogBuffer, "\nBdos call: %3d/%02xh (%s) IN from 0x%04x:\n", ch, ch, CPMCalls[ch], _RamRead16(SP) - 3);
        _sys_logbuffer(LogBuffer);
    } else {
        sprintf((char *)LogBuffer, "\nBdos call: %3d/%02xh IN from 0x%04x:\n", ch, ch, _RamRead16(SP) - 3);
        _sys_logbuffer(LogBuffer);
    }
    _logRegs();

    switch (ch) {
    case 2:
    case 4:
    case 5:
    case 6: {
        _logChar("E", LOW_REGISTER(DE));
        break;
    }

    case 9:
    case 10: {
        address = DE;
        size = 8;
        break;
    }

    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
    case 22:
    case 23:
    case 30:
    case 35:
    case 36: {
        address = DE;
        size = 3;
        break;
    }

    case 20:
    case 21:
    case 33:
    case 34:
    case 40: {
        address = DE;
        size = 3;
        _logMem(address, size);
        sprintf((char *)LogBuffer, "\n");
        _sys_logbuffer(LogBuffer);
        address = dmaAddr;
        size = 8;
        break;
    }

    default: {
        break;
    }
    } // switch
    if (size)
        _logMem(address, size);
} // _logBdosIn

void _logBdosOut(uint8 ch) {
    #ifdef LOGBDOS_NOT
    if (ch == LOGBDOS_NOT)
        return;
    #endif // ifdef LOGBDOS_NOT
    #ifdef LOGBDOS_ONLY
    if (ch != LOGBDOS_ONLY)
        return;
    #endif // ifdef LOGBDOS_ONLY
    uint16 address = 0;
    uint8 size = 0;

    sprintf((char *)LogBuffer, "              OUT:\n");
    _sys_logbuffer(LogBuffer);
    _logRegs();

    switch (ch) {
    case 1:
    case 3:
    case 6: {
        _logChar("A", HIGH_REGISTER(AF));
        break;
    }

    case 10: {
        address = DE;
        size = 8;
        break;
    }

    case 20:
    case 21:
    case 33:
    case 34:
    case 40: {
        address = DE;
        size = 3;
        _logMem(address, size);
        sprintf((char *)LogBuffer, "\n");
        _sys_logbuffer(LogBuffer);
        address = dmaAddr;
        size = 8;
        break;
    }

    case 26: {
        address = dmaAddr;
        size = 8;
        break;
    }

    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
    case 22:
    case 23:
    case 30:
    case 35:
    case 36: {
        address = DE;
        size = 3;
        break;
    }

    default: {
        break;
    }
    } // switch
    if (size)
        _logMem(address, size);
} // _logBdosOut
#endif // ifdef DEBUGLOG

/* Packed BCD helpers for the CP/M 3 clock (BDOS 104/105, BIOS TIME) */
#define BCD2DEC(b) ((((b) >> 4) & 0x0F) * 10 + ((b) & 0x0F))
#define DEC2BCD(d) ((uint8)((((d) / 10) << 4) | ((d) % 10)))

/* Whole days between 1978-01-01 and the given local date (day 1 = 1978-01-01) */
static uint16 _daysSince1978(struct tm *lt) {
    struct tm base, day;
    memset(&base, 0, sizeof(base));
    base.tm_year = 78;
    base.tm_mon = 0;
    base.tm_mday = 1;
    base.tm_hour = 12; // noon, to avoid DST midnight ambiguity
    base.tm_isdst = -1;
    day = *lt;
    day.tm_hour = 12;
    day.tm_min = 0;
    day.tm_sec = 0;
    day.tm_isdst = -1;
    long days = (long)((mktime(&day) - mktime(&base)) / 86400 + 1);
    // Boards without a real time clock start in 1970: report 1978-01-01 then
    return (uint16)(days < 1 ? 1 : (days > 65535 ? 65535 : days));
}

#ifdef CPM3
/* Writes a CP/M 3 date stamp (day count word, BCD hour, BCD minute) for the
   host time t at addr */
static void _putStamp(uint16 addr, time_t t) {
    struct tm lt = *localtime(&t);
    _RamWrite16(addr, _daysSince1978(&lt));
    _RamWrite(addr + 2, DEC2BCD(lt.tm_hour));
    _RamWrite(addr + 3, DEC2BCD(lt.tm_min));
}
#endif

/* Reads the emulated clock as a CP/M 3 date: day count and BCD hour/min/sec */
static void _clockGet(uint16 *days, uint8 *hour, uint8 *mins, uint8 *secs) {
    time_t now = time(NULL) + clockOffset;
    struct tm cur = *localtime(&now);
    *hour = DEC2BCD(cur.tm_hour);
    *mins = DEC2BCD(cur.tm_min);
    *secs = DEC2BCD(cur.tm_sec);
    *days = _daysSince1978(&cur);
}

/* Sets the emulated clock from a CP/M 3 date (day count, BCD hour/min/sec) */
static void _clockSet(uint16 days, uint8 hour, uint8 mins, uint8 secs) {
    struct tm base;
    time_t baseT, target;
    memset(&base, 0, sizeof(base));
    base.tm_year = 78;
    base.tm_mon = 0;
    base.tm_mday = 1;
    base.tm_hour = 12;
    base.tm_isdst = -1;
    baseT = mktime(&base);
    // baseT is noon on day 1; rewind to midnight, then add the date fields
    target = baseT - 12 * 3600 + (time_t)(days - 1) * 86400
             + (time_t)BCD2DEC(hour) * 3600 + (time_t)BCD2DEC(mins) * 60 + BCD2DEC(secs);
    clockOffset = (long)(target - time(NULL));
}

#ifndef ABDOS
/*
   System Control Block (SCB)

   100 bytes at the end of the BDOS entry page, laid out exactly as in the
   Digital Research CP/M 3 BDOS (BDOS30.ASM). Programs read and write it via
   BDOS 49, and the CCP, LOADER and utilities such as SHOW, SETDEF and DATE
   also address it directly through the SCB base address (SCB offset 3Ah).

   BDOS state that programs may change in the SCB behind the BDOS' back (DMA,
   current disk and user, multi-sector count, error mode, console mode, output
   delimiter, program return code) is read from the SCB when a BDOS call
   starts (_SCBimport) and written back when it ends (_SCBexport). The SCB is
   kept under CP/M 2.2 as well, where it lives in memory no 2.2 program uses.
 */

/* Copies the emulated clock into the SCB date/time fields */
static void _SCBputTime(void) {
    uint16 days;
    uint8 h, m, sec;
    _clockGet(&days, &h, &m, &sec);
    _RamWrite16(SCBaddr + SCB_DATE, days);
    _RamWrite(SCBaddr + SCB_HOUR, h);
    _RamWrite(SCBaddr + SCB_MIN, m);
    _RamWrite(SCBaddr + SCB_SEC, sec);
}

/* Builds the SCB on a cold boot */
static void _SCBinit(void) {
    uint16 i;
    for (i = 0x90; i < 0x100; ++i) // olog, rlog, patch flags and the SCB
        _RamWrite(SCBpage + i, 0x00);
    _RamWrite16(SCBpage + 0x98, BDOSjmppage + 6); // Real BDOS entry point
    _RamWrite(SCBpage + 0x9A, 0xAF);              // XRA A
    _RamWrite(SCBpage + 0x9B, RET);               // RET (target of the SCB error jump)
    #ifdef CPM3
    _RamWrite(SCBaddr + SCB_VERSION, 0x31);
    #else
    _RamWrite(SCBaddr + SCB_VERSION, 0x22);
    #endif
    _RamWrite(SCBaddr + SCB_CONWIDTH, 79);
    _RamWrite(SCBaddr + SCB_CONPAGE, 24);
    _RamWrite16(SCBaddr + SCB_CIVEC, 0x8000); // All devices redirected to device 0 (CRT)
    _RamWrite16(SCBaddr + SCB_COVEC, 0x8000);
    _RamWrite16(SCBaddr + SCB_AIVEC, 0x2000); // Device 2 (AUX)
    _RamWrite16(SCBaddr + SCB_AOVEC, 0x2000);
    _RamWrite16(SCBaddr + SCB_LOVEC, 0x4000); // Device 1 (LPT)
    _RamWrite(SCBaddr + SCB_PGMODE, 0xFF);    // Page mode off: RunCPM consoles scroll
    _RamWrite(SCBaddr + SCB_PGDEFAULT, 0xFF);
    _RamWrite(SCBaddr + SCB_OUTDELIM, '$');
    _RamWrite16(SCBaddr + SCB_SCBBASE, SCBaddr);
    _RamWrite16(SCBaddr + SCB_DMA, 0x0080);
    _RamWrite(SCBaddr + SCB_MULTICNT, 1);
    _RamWrite(SCBaddr + SCB_DRVCHAIN, 0x00);  // Search chain: default drive only
    _RamWrite(SCBaddr + SCB_DRVCHAIN + 1, 0xFF);
    _RamWrite(SCBaddr + SCB_DRVCHAIN + 2, 0xFF);
    _RamWrite(SCBaddr + SCB_DRVCHAIN + 3, 0xFF);
    _RamWrite(SCBaddr + SCB_TEMPDRV, 0x01);   // A:, where RunCPM looks for $$$.SUB
    _RamWrite(SCBaddr + SCB_CCPFLG2, 0x08);   // Search order COM, SUB: RunCPM runs .SUB files as commands
    _RamWrite(SCBaddr + SCB_BDOSFLGS, 0x80);  // Long error messages
    #if BANKS > 1
    _RamWrite16(SCBaddr + SCB_COMBASE, COMMONaddr);
    #endif
    _RamWrite(SCBaddr + SCB_ERRJMP, JP);
    _RamWrite16(SCBaddr + SCB_ERRJMP + 1, SCBpage + 0x9A);
    _RamWrite16(SCBaddr + SCB_MXTPA, BDOSjmppage + 6);
    _SCBputTime();

    dmaAddr = 0x0080;
    multiRecordCount = 1;
    errorMode = 0;
    consoleMode = 0;
    outputDelimiter = '$';
    programRetCode = 0;
    _SCBexport();
}

/* Values last written to the SCB by _SCBexport. A field is only taken from the
   SCB when it differs from these, i.e. when a program changed it, so changes
   RunCPM makes to its own state between BDOS calls (internal CCP, BIOS SETDMA)
   are not undone. */
static uint16 scbDma = 0x0080, scbConMode = 0, scbRetCode = 0;
static uint8 scbDrive = 0, scbUser = 0, scbMulti = 1, scbErrMode = 0, scbDelim = '$';

/* Loads the BDOS state a program may have changed directly in the SCB */
static void _SCBimport(void) {
    uint16 w;
    uint8 b;
    if ((w = _RamRead16(SCBaddr + SCB_DMA)) != scbDma)
        dmaAddr = w;
    if ((b = _RamRead(SCBaddr + SCB_DRIVE)) != scbDrive)
        cDrive = b & 0x0F;
    if ((b = _RamRead(SCBaddr + SCB_USER)) != scbUser)
        userCode = b & 0x1F;
    if ((b = _RamRead(SCBaddr + SCB_MULTICNT)) != scbMulti)
        multiRecordCount = (b >= 1 && b <= 128) ? b : 1;
    if ((b = _RamRead(SCBaddr + SCB_ERRMODE)) != scbErrMode)
        errorMode = b;
    if ((w = _RamRead16(SCBaddr + SCB_CONMODE)) != scbConMode)
        consoleMode = w;
    if ((b = _RamRead(SCBaddr + SCB_OUTDELIM)) != scbDelim)
        outputDelimiter = b;
    if ((w = _RamRead16(SCBaddr + SCB_CLPERR)) != scbRetCode)
        programRetCode = w;
}

/* Stores the BDOS state back into the SCB */
static void _SCBexport(void) {
    _RamWrite16(SCBaddr + SCB_DMA, scbDma = dmaAddr);
    _RamWrite(SCBaddr + SCB_DRIVE, scbDrive = cDrive);
    _RamWrite(SCBaddr + SCB_USER, scbUser = userCode);
    _RamWrite(SCBaddr + SCB_MULTICNT, scbMulti = multiRecordCount);
    _RamWrite(SCBaddr + SCB_ERRMODE, scbErrMode = errorMode);
    _RamWrite16(SCBaddr + SCB_CONMODE, scbConMode = consoleMode);
    _RamWrite(SCBaddr + SCB_OUTDELIM, scbDelim = outputDelimiter);
    _RamWrite16(SCBaddr + SCB_CLPERR, scbRetCode = programRetCode);
}
#else
    #define _SCBimport()
    #define _SCBexport()
#endif // ifndef ABDOS

/* LST: and PUN: (AUX:) output, to the lst.txt and pun.txt files */
static void _lstout(uint8 c) {
#ifdef USE_LST
    if (!lst_open) {
        lst_dev = _sys_fopen_w((uint8 *)lst_file);
        lst_open = TRUE;
    }
    if (lst_dev)
        _sys_fputc(c, lst_dev);
#endif
}

static void _punout(uint8 c) {
#ifdef USE_PUN
    if (!pun_open) {
        pun_dev = _sys_fopen_w((uint8 *)pun_file);
        pun_open = TRUE;
    }
    if (pun_dev)
        _sys_fputc(c, pun_dev);
#endif
}

#if defined(CPM3) && !defined(ABDOS)
/*
   CP/M 3 character devices. The BIOS character device table (BIOS 20) lists
   them, and the SCB redirection vectors (set by DEVICE.COM) say which devices
   the logical CONOUT:, AUXOUT: and LST: devices go to: bit 15 = device 0.
   Device 0 is the RunCPM console, 1 is LST: (lst.txt) and 2 is AUX: (pun.txt).
 */
    #define CHRTBLaddr (BIOSjmppage + 0x70) // free space after the BIOS jump table

static void _CHRTBLinit(void) {
    static const char names[] = "CRT   LPT   AUX   ";
    static const uint8 modes[] = {0x03, 0x02, 0x03}; // in/out, out, in/out
    uint8 i, j;
    for (i = 0; i < 3; ++i) {
        for (j = 0; j < 6; ++j)
            _RamWrite(CHRTBLaddr + i * 8 + j, names[i * 6 + j]);
        _RamWrite(CHRTBLaddr + i * 8 + 6, modes[i]);
        _RamWrite(CHRTBLaddr + i * 8 + 7, 0); // no baud rate
    }
    _RamWrite(CHRTBLaddr + 24, 0); // end of table
}

/* Sends a character to every device selected in a redirection vector */
static void _devout(uint16 scbVector, uint8 c) {
    uint16 v = _RamRead16(SCBaddr + scbVector);
    if (v & 0x8000)
        _putcon(c);
    if (v & 0x4000)
        _lstout(c);
    if (v & 0x2000)
        _punout(c);
}
    #define _conout(c) _devout(SCB_COVEC, (c))
    #define _listout(c) _devout(SCB_LOVEC, (c))
    #define _auxout(c) _devout(SCB_AOVEC, (c))
#else
    #define _conout(c) _putcon(c)
    #define _listout(c) _lstout(c)
    #define _auxout(c) _punout(c)
#endif

#if defined(CPM3) && !defined(ABDOS)
/*
   Resident System Extensions (RSXs), as the CP/M 3 LOADER RSX handles them.
   A COM file that starts with a RET (0C9h) carries a header page made by
   GENCOM: 0101h = size of the program, 0103h = SCB setting code (RET or JP),
   then from 0110h one 16 byte entry per RSX (offset in the file, length,
   non-banked only flag, name). Each RSX is relocated to the top of the TPA,
   chained in below the BDOS (or the RSXs already loaded), and the program is
   moved down from 0200h to 0100h.
   RSX header: 06h JP start, 09h JP next, 0Ch previous, 0Eh remove flag,
   0Fh non-banked flag, 10h name, 18h end of chain (LOADER) flag.
 */
#define RSX_NEXT  0x0B
#define RSX_PREV  0x0C
#define RSX_WARM  0x0E
#define RSX_END   0x18

/* Points the BDOS entry at 0006h and the SCB top of TPA at the RSX (or BDOS) page */
static void _RSXsetTop(uint8 page) {
    _RamWrite16(0x0006, ((uint16)page << 8) | 0x06);
    _RamWrite16(SCBaddr + SCB_MXTPA, ((uint16)page << 8) | 0x06);
}

/* Adds the RSX at page dest on top of the chain */
static void _RSXchain(uint8 dest) {
    uint16 cur = (uint16)dest << 8;
    uint16 nxt = _RamRead16(0x0006) & 0xFF00;
    uint8 i;
    for (i = 0; i < 6; ++i) // serial number
        _RamWrite(cur + i, _RamRead(nxt + i));
    _RamWrite(cur + RSX_END, 0x00);
    _RamWrite16(cur + RSX_PREV, 0x0007); // previous: the base page BDOS vector
    _RamWrite16(nxt + RSX_PREV, cur + RSX_NEXT);
    _RamWrite(cur + RSX_NEXT - 1, 0x06); // next: JP to the next RSX (or BDOS)
    _RamWrite(cur + RSX_NEXT, (uint8)(nxt >> 8));
    _RSXsetTop(dest);
}

/* Removes the RSXs with the remove flag on, as the LOADER does on a warm boot
   or on BDOS 59 with DE = 0 */
static void _RSXremove(void) {
    uint8 page = _RamRead(0x0007);
    uint8 n = 0;
    while (page != (uint8)(BDOSjmppage >> 8) && page > 0x01 && n++ < 64) {
        uint16 cur = (uint16)page << 8;
        uint8 next;
        if (_RamRead(cur + RSX_END)) // the LOADER (end of the chain)
            break;
        next = _RamRead(cur + RSX_NEXT);
        if (_RamRead(cur + RSX_WARM)) {
            uint16 prev = _RamRead16(cur + RSX_PREV);
            _RamWrite(prev, next); // previous now jumps to the next one
            _RamWrite(prev - 1, 0x06);
            _RamWrite16(((uint16)next << 8) + RSX_PREV, prev);
            if (!(prev >> 8)) // it was the lowest RSX
                _RSXsetTop(next);
        }
        page = next;
    }
}

/* Loads the RSXs of the COM file at 0100h. top is the address after the loaded
   file. Returns 0 if done (or no RSXs), 0FEh if they do not fit */
static uint8 _RSXload(uint16 top) {
    uint16 d, comsize;
    uint8 loadtop = (uint8)((top + 255) >> 8);
    if (_RamRead(0x0100) != RET)
        return 0x00;
    comsize = _RamRead16(0x0101);
    for (d = 0x0110; d < 0x0200; d += 16) {
        uint16 off = _RamRead16(d), len = _RamRead16(d + 2), i, src;
        uint8 dest, bias, map = 0;
        if (!off)
            break;
#if BANKS > 1
        if (_RamRead(d + 4) == 0xFF) // only for non-banked systems
            continue;
#endif
        if (!len)
            continue;
        dest = (uint8)(_RamRead(0x0007) - 1 - ((len - 1) >> 8));
        if (dest < 0x0F || dest < loadtop || dest >= _RamRead(0x0007))
            return 0xFE;
        src = 0x0100 + off;
        for (i = 0; i < len; ++i)
            _RamWrite(((uint16)dest << 8) + i, _RamRead(src + i));
        bias = dest - 1; // RSXs are linked at 0100h
        for (i = 0; i < len; ++i) { // relocate by the bit map that follows the code
            if (!(i & 7))
                map = _RamRead(src + len + (i >> 3));
            if (map & 0x80)
                _RamWrite(((uint16)dest << 8) + i, _RamRead(((uint16)dest << 8) + i) + bias);
            map <<= 1;
        }
        _RSXchain(dest);
    }
    if (_RamRead(0x0200) == RET) // RSX only: no program to run
        _RamWrite(SCBaddr + SCB_CCPFLG1, _RamRead(SCBaddr + SCB_CCPFLG1) | 0x02);
    for (d = 0; d < comsize; ++d) // move the program down to 0100h
        _RamWrite(0x0100 + d, _RamRead(0x0200 + d));
    return 0x00;
}

#ifdef CCP_INTERNAL
/* Warm boot RSX handling: keep them after a RSX only load, remove the
   temporary ones otherwise */
static void _RSXwarm(void) {
    uint8 f = _RamRead(SCBaddr + SCB_CCPFLG1);
    if (!(f & 0x02))
        _RSXremove();
    _RamWrite(SCBaddr + SCB_CCPFLG1, f & 0xFD);
}
#endif
#endif

void _Bios(void) {
    uint8 ch = LOW_REGISTER(PCX);
    uint8 disk[2] = {'A', 0};

#ifdef DEBUGLOG
    _logBiosIn(ch);
#endif

    switch (ch) {
    case B_BOOT: {
        Status = STATUS_EXIT; // 0 - Ends RunCPM
        break;
    }
    case B_WBOOT: {
        Status = STATUS_RESTART; // 1 - Back to CCP
        break;
    }
    case B_CONST: { // 2 - Console status
        SET_HIGH_REGISTER(AF, _chready());
        break;
    }
    case B_CONIN: { // 3 - Console input
        SET_HIGH_REGISTER(AF, _getcon());
#ifdef DEBUG
        if (HIGH_REGISTER(AF) == DEBUGKEY)
            Debug = 1;
#endif // ifdef DEBUG
        break;
    }
    case B_CONOUT: { // 4 - Console output
        _conout(LOW_REGISTER(BC));
        break;
    }
    case B_LIST: { // 5 - List output
        _listout(LOW_REGISTER(BC));
        break;
    }
    case B_AUXOUT: { // 6 - Aux/Punch output
        _auxout(LOW_REGISTER(BC));
        break;
    }
    case B_READER: { // 7 - Reader input (returns 0x1a = device not implemented)
        SET_HIGH_REGISTER(AF, 0x1a);
        break;
    }
    case B_HOME: { // 8 - Home disk head
        break;
    }
    case B_SELDSK: { // 9 - Select disk drive
        disk[0] += LOW_REGISTER(BC);
        HL = 0x0000;
        if (_sys_select(&disk[0]))
            HL = DPHaddr;
        break;
    }
    case B_SETTRK: { // 10 - Set track number
        break;
    }
    case B_SETSEC: { // 11 - Set sector number
        break;
    }
    case B_SETDMA: { // 12 - Set DMA address
        HL = BC;
        dmaAddr = BC;
        break;
    }
    case B_READ: { // 13 - Read selected sector
        SET_HIGH_REGISTER(AF, 0x00);
        break;
    }
    case B_WRITE: { // 14 - Write selected sector
        SET_HIGH_REGISTER(AF, 0x00);
        break;
    }
    case B_LISTST: { // 15 - Get list device status
        SET_HIGH_REGISTER(AF, 0x0ff);
        break;
    }
    case B_SECTRAN: { // 16 - Sector translate
        HL = BC;      // HL=BC=No translation (1:1)
        break;
    }
    case B_CONOST: { // 17 - Return status of current screen output device
        SET_HIGH_REGISTER(AF, 0x0ff);
        break;
    }
    case B_AUXIST: { // 18 - Return status of current auxiliary input device
        SET_HIGH_REGISTER(AF, 0x00);
        break;
    }
    case B_AUXOST: { // 19 - Return status of current auxiliary output device
        SET_HIGH_REGISTER(AF, 0x00);
        break;
    }
    case B_DEVTBL: { // 20 - Return the address of the devices table, or 0 if not implemented
#if defined(CPM3) && !defined(ABDOS)
        HL = CHRTBLaddr;
#else
        HL = 0x0000;
#endif
        break;
    }
    case B_DEVINI: { // 21 - Reinitialise character device number C
        break;
    }
    case B_DRVTBL: { // 22 - Return the address of the drive table
        HL = 0x0FFFF;
        break;
    }
    case B_MULTIO: { // 23 - Notify the BIOS of multi sector transfer
        break;
    }
    case B_FLUSH: { // 24 - Write any pending data to disc
        SET_HIGH_REGISTER(AF, 0x00);
        break;
    }
    case B_MOVE: { // 25 - Move a block of memory
        if (!isXmove) {
            srcBank = dstBank = curBank;
            srcBankBase = dstBankBase = curBankBase;
        }
        while (BC--)
            RAM[dstBankBase + HL++] = RAM[srcBankBase + DE++];
        isXmove = FALSE;
        break;
    }
    case B_TIME: { // 26 - Get/Set SCB time (C = 0: clock to SCB, C = 0FFh: SCB to clock)
#ifndef ABDOS
        if (LOW_REGISTER(BC) == 0xFF)
            _clockSet(_RamRead16(SCBaddr + SCB_DATE), _RamRead(SCBaddr + SCB_HOUR),
                      _RamRead(SCBaddr + SCB_MIN), _RamRead(SCBaddr + SCB_SEC));
        else
            _SCBputTime();
#endif
        break;
    }
    case B_SELMEM: { // 27 - Select memory bank
        curBank = HIGH_REGISTER(AF);
        if (curBank >= BANKS) // guard against RAM[] overrun on an out-of-range bank
            curBank = BANKS - 1;
        curBankBase = ((uint32)curBank) << 16; // banks are 0-based: bank N -> RAM offset N*64K
        break;
    }
    case B_SETBNK: { // 28 - Set the bank to be used for the next read/write sector operation
        ioBank = HIGH_REGISTER(AF);
        if (ioBank >= BANKS)
            ioBank = BANKS - 1;
        ioBankBase = ((uint32)ioBank) << 16;
        break; // without this, SETBNK fell through into XMOVE and corrupted srcBank/dstBank/isXmove
    }
    case B_XMOVE: { // 29 - Preload banks for MOVE
        srcBank = LOW_REGISTER(BC);
        dstBank = HIGH_REGISTER(BC);
        if (srcBank >= BANKS)
            srcBank = BANKS - 1;
        if (dstBank >= BANKS)
            dstBank = BANKS - 1;
        srcBankBase = ((uint32)srcBank) << 16;
        dstBankBase = ((uint32)dstBank) << 16;
        isXmove = TRUE;
        break;
    }
    case B_USERF: { // 30 - This allows programs ending in RET return to internal CCP
        Status = STATUS_RETURN;
        break;
    }
    case B_RESERV1:
    case B_RESERV2: {
        break;
    }
    default: {
#ifdef DEBUG // Show unimplemented BIOS calls only when debugging
        _puts("\r\nUnimplemented BIOS call.\r\n");
        _puts("C = 0x");
        _puthex8(ch);
        _puts("\r\n");
#endif // ifdef DEBUG
        break;
    }
    } // switch
#ifdef DEBUGLOG
    _logBiosOut(ch);
#endif
} // _Bios

#define DIRLABEL_DATA 0x31 // Directory label data: label exists, create and update stamps on

#ifdef CPM3
/*
   Directory records as a time stamped CP/M 3 disk returns them.

   Search first/next return a 128 byte directory record in the DMA buffer
   and A = the index (0-3) of the matching entry in it. On a disk with date
   stamps (initialized by INITDIR) the 4th entry of each record is a SFCB
   (type 21h) holding the stamps of the other three, and the disk has a
   directory label (type 20h) saying which stamps are kept. RunCPM returns
   the matching entry at index 0, empty entries at 1 and 2 and a SFCB with
   the host file time at 3. A search with '?' as drive (all entries, as DIR
   and SHOW do it) also returns the directory label first.
 */
static uint8 dirLabelState = 0; // 1 = a file entry is held back, 2 = no files after the label
static uint8 dirHeld[128];
static uint16 dirCount = 0; // Directory entry count of the search, for the SCB

/* Completes the directory record in the DMA buffer for the entry found at index 0 */
static void _dirRecord(uint8 user) {
    uint8 i, oCode = userCode;
    unsigned long mt;
    for (i = 32; i < 96; ++i)
        _RamWrite(dmaAddr + i, 0xE5); // entries 1 and 2: empty
    _RamWrite(dmaAddr + 96, 0x21);    // entry 3: SFCB
    for (i = 97; i < 128; ++i)
        _RamWrite(dmaAddr + i, 0x00);
    userCode = user;
    _FCBtoHostname(tmpFCB, &newname[0]);
    userCode = oCode;
    mt = _sys_filemtime(&newname[0]);
    if (mt) {
        _putStamp(dmaAddr + 97, (time_t)mt);  // create stamp
        _putStamp(dmaAddr + 101, (time_t)mt); // update stamp
    }
}

/* Writes the directory label record into the DMA buffer */
static void _dirLabelRecord(void) {
    static const char name[] = "RUNCPM     ";
    uint8 i;
    _RamWrite(dmaAddr, 0x20);
    for (i = 0; i < 11; ++i)
        _RamWrite(dmaAddr + 1 + i, name[i]);
    _RamWrite(dmaAddr + 12, DIRLABEL_DATA);
    for (i = 13; i < 32; ++i)
        _RamWrite(dmaAddr + i, 0x00);
    _putStamp(dmaAddr + 24, time(NULL) + clockOffset);
    _putStamp(dmaAddr + 28, time(NULL) + clockOffset);
    for (i = 32; i < 96; ++i)
        _RamWrite(dmaAddr + i, 0xE5);
    _RamWrite(dmaAddr + 96, 0x21);
    for (i = 97; i < 128; ++i)
        _RamWrite(dmaAddr + i, 0x00);
}

static uint8 _BdosSearchFirst(uint16 fcbaddr) {
    uint8 i, all = (_RamRead(fcbaddr) == '?'); // '?' drive: every directory entry, label included
    uint8 result;
    dirLabelState = 0;
    // The search state the BDOS keeps in the SCB: programs (ERASE) save and
    // restore it around other calls, and copy the search FCB back to searcha
    dirCount = 0;
    _RamWrite16(SCBaddr + SCB_DCNT, 0);
    _RamWrite16(SCBaddr + SCB_SEARCHA, fcbaddr);
    _RamWrite(SCBaddr + SCB_SEARCHL, all ? 0 : 15);
    result = _SearchFirst(fcbaddr, TRUE);
    if (Status == STATUS_RESTART || bdosHwErr)
        return result;
    if (result == 0x00)
        _dirRecord(allUsers ? currFindUser : userCode);
    if (all) { // hold the first file back, return the label first
        if (result == 0x00) {
            for (i = 0; i < 128; ++i)
                dirHeld[i] = _RamRead(dmaAddr + i);
            dirLabelState = 1;
        } else {
            dirLabelState = 2;
        }
        _dirLabelRecord();
        result = 0x00;
    }
    return result;
}

static uint8 _BdosSearchNext(uint16 fcbaddr) {
    uint8 i, result;
    _RamWrite16(SCBaddr + SCB_DCNT, ++dirCount);
    if (dirLabelState == 1) {
        for (i = 0; i < 128; ++i)
            _RamWrite(dmaAddr + i, dirHeld[i]);
        dirLabelState = 0;
        return 0x00;
    }
    if (dirLabelState == 2) {
        dirLabelState = 0;
        return 0xFF;
    }
    result = _SearchNext(fcbaddr, TRUE);
    if (result == 0x00)
        _dirRecord(allUsers ? currFindUser : userCode);
    return result;
}
#endif // ifdef CPM3

/*
   Filename parser of BDOS 152, a C rendering of PARSE 3.0b (CPMBDOS1.ASM).
   filename = [d:]file[.type][;password]
 */
static uint8 _parseDelim(uint8 c) {
    static const char delims[] = "\r\t .,:;[]=<>|";
    return (c == 0 || strchr(delims, c) != NULL);
}

static uint8 _parseUpper(uint8 c) {
    if (c >= 'a' && c <= 'z')
        c &= 0x5F;
    return c & 0x7F;
}

// Copies one field (name, type or password) into the FCB. Returns FALSE on a
// control character or a field overflow.
static uint8 _parseField(uint16 *src, uint16 dst, uint8 size, uint8 wild, uint8 *count) {
    uint8 c, n = 0;
    while (!_parseDelim(c = _RamRead(*src))) {
        if (c < ' ' || n >= size)
            return FALSE;
        ++*src;
        if (wild && c == '*') {
            while (n < size)
                _RamWrite(dst + n++, '?');
        } else {
            _RamWrite(dst + n++, _parseUpper(c));
        }
    }
    if (count)
        *count = n;
    return TRUE;
}

static uint16 _ParseFilename(uint16 src, uint16 fcb) {
    uint8 i, c, pwlen;

    _RamWrite(fcb, 0);
    for (i = 1; i < 12; ++i)
        _RamWrite(fcb + i, ' ');  // name and type
    for (i = 12; i < 16; ++i)
        _RamWrite(fcb + i, 0);    // EX, S1, S2, RC
    for (i = 16; i < 24; ++i)
        _RamWrite(fcb + i, ' ');  // password
    for (i = 24; i < 36; ++i)
        _RamWrite(fcb + i, 0);    // 2nd half of the map, CR, R0-R2

    while ((c = _RamRead(src)) == ' ' || c == '\t') // skip blanks and tabs
        ++src;

    if (_RamRead(src + 1) == ':') { // drive
        c = _RamRead(src);
        if (!_parseDelim(c)) {
            c = _parseUpper(c);
            if (c < 'A' || c > 'P')
                return 0xFFFF;
            _RamWrite(fcb, c - 'A' + 1);
            src += 2;
        }
    }
    if (!_parseDelim(_RamRead(src))) { // a name is only scanned if it does not start with a delimiter
        if (!_parseField(&src, fcb + 1, 8, TRUE, NULL))
            return 0xFFFF;
        if (_RamRead(src) == '.') {
            ++src;
            if (!_parseField(&src, fcb + 9, 3, TRUE, NULL))
                return 0xFFFF;
        }
        if (_RamRead(src) == ';') {
            ++src;
            if (!_parseField(&src, fcb + 16, 8, FALSE, &pwlen))
                return 0xFFFF;
            _RamWrite(fcb + 26, pwlen);
        }
    }

    // Skip trailing blanks. If the next character is not a delimiter, return
    // the address where the name ended; at the end of the line return 0000h;
    // otherwise return the address of the delimiter.
    {
        uint16 end = src;
        while ((c = _RamRead(src)) == ' ' || c == '\t')
            ++src;
        if (!_parseDelim(c))
            return end;
        if (c == 0 || c == '\r')
            return 0x0000;
        return src;
    }
}

void _Bdos(void) {
    uint8 ch = LOW_REGISTER(BC);

#ifdef DEBUGLOG
    _logBdosIn(ch);
#endif

    HL = 0x0000;                            // HL is reset by the BDOS
    SET_LOW_REGISTER(BC, LOW_REGISTER(DE)); // C ends up equal to E

    _SCBimport(); // Pick up anything a program changed directly in the SCB
    bdosHwErr = 0;
    bdosFunc = ch;
#ifndef ABDOS
    _RamWrite(SCBaddr + SCB_FX, ch);
    _RamWrite16(SCBaddr + SCB_INFO, DE);
#endif

    switch (ch) {
#ifndef ABDOS
    /*
       C = 0 : System reset
       Doesn't return. Reloads CP/M
     */
    case P_TERMCPM: {
#ifdef CPM3
        // As on CP/M 3, return to 0000h: the warm boot then goes through the
        // BIOS jump table, where a RSX (SAVE) may have hooked it
    #ifdef INT_HANDOFF
        _RamWrite16(SP + 2, 0x0000); // above the return address pushed by RST 10h
    #else
        _RamWrite16(SP, 0x0000);
    #endif
#else
        Status = STATUS_RESTART; // Same as call to "BOOT"
#endif
        break;
    }

    /*
       C = 1 : Console input
       Gets a char from the console
       Returns: A=Char
     */
    case C_READ: {
        HL = _getconE();
    #ifdef DEBUG
        if (HL == DEBUGKEY)
            Debug = 1;
    #endif // ifdef DEBUG
        break;
    }

    /*
       C = 2 : Console output
       E = Char
       Sends the char in E to the console
     */
    case C_WRITE: {
        _conout(LOW_REGISTER(DE));
        break;
    }

    /*
       C = 3 : Auxiliary (Reader) input
       Returns: A=Char
     */
    case A_READ: {
        HL = 0x1a;
        break;
    }

    /*
       C = 4 : Auxiliary (Punch) output
     */
    case A_WRITE: {
        _auxout(LOW_REGISTER(DE));
        break;
    }

    /*
       C = 5 : Printer output
     */
    case L_WRITE: {
        _listout(LOW_REGISTER(DE));
        break;
    }

    /*
       C = 6 : Direct console IO
       E = 0xFF : Checks for char available and returns it, or 0x00 if none (read)
       E = 0xFE : Return console input status. Zero if no character is waiting, nonzero otherwise. (CPM3)
       E = 0xFD : Wait until a character is ready, return it without echoing. (CPM3)
       E = char : Outputs char (write)
       Returns: A=Char or 0x00 (on read)
     */
    case C_RAWIO: {
        uint8 e = LOW_REGISTER(DE);
        if (e == 0xFF) {
            // Check for char available and return it, or 0x00 if none (non-blocking read)
            HL = _getconNB();
    #ifdef DEBUG
            if (HL == DEBUGKEY)
                Debug = 1;
    #endif // ifdef DEBUG
    #ifdef CPM3
        } else if (e == 0xFE) {
            // Return console input status. Zero if no character is waiting, nonzero otherwise. (CPM3)
            HL = _chready() ? 0x00FF : 0x0000;
        } else if (e == 0xFD) {
            // Wait until a character is ready, return it without echoing. (CPM3)
            HL = _getcon();
    #ifdef DEBUG
            if (HL == DEBUGKEY)
                Debug = 1;
    #endif // ifdef DEBUG
    #endif // ifdef CPM3
        } else {
            // E = char : Outputs char (write)
            _conout(e);
        }
        break;
    }

    /*
       C = 7 : Get IOBYTE (CPM2)
       Gets the system IOBYTE
       Returns: A = IOBYTE (CPM2)
       C = 7 : Auxiliary Input status (CPM3)
       0FFh is returned if the Auxiliary Input device has a character ready; otherwise 0 is returned.
       Returns: A=0 or 0FFh (CPM3)
     */
    case A_STATIN: {
        #ifdef CPM3
            HL = _chready() ? 0xFF : 0x00;
        #else
            HL = _RamRead(0x0003);
        #endif
        break;
    }

    /*
       C = 8 : Set IOBYTE (CPM2)
       E = IOBYTE
       Sets the system IOBYTE to E
       C = 8 : Auxiliary Output status (CPM3)
       0FFh is returned if the Auxiliary Output device is ready for characters; otherwise 0 is returned.
       Returns: A=0 or 0FFh (CPM3)
     */
    case A_STATOUT: {
        #ifdef CPM3
            HL = 0xFF; // Auxiliary Output device is always ready
        #else
            _RamWrite(0x0003, LOW_REGISTER(DE));
        #endif
        break;
    }

    /*
       C = 9 : Output string
       DE = Address of string
       Sends the $ terminated string pointed by (DE) to the screen
       Under CP/M 3 the termination character can be changed by the user via BDOS call 110 (C_DELIMIT).
     */
    case C_WRITESTR: {
        uint8 delim = outputDelimiter;
        while ((ch = _RamRead(DE++)) != delim)
            _conout(ch);
        break;
    }

    /*
       C = 10 (0Ah) : Buffered input
       CP/M 2: 
        DE = Address of buffer
       CP/M 3:
        DE = Address of buffer
        DE = 0 Use DMA address abd the buffer already contains data
            if DE=address:
                buffer: DEFB    size
                        DEFB    ?
                        DEFB    bytes
            if DE=0:
                buffer: DEFB    size
                        DEFB    len
                        DEFB    bytes

            Reads (DE) bytes from the console
       Returns: A = Number of chars read
       DE) = First char
     */
    case C_READSTR: {
        uint16 i;
        uint8 j, chr;
        // Under CP/M3 DE==0 means use the DMA buffer. Compute a common base address
        // so the rest of the code can operate on either DE-provided buffer or DMA.
        uint16 bufBase = (WORD16(DE) == 0) ? dmaAddr : WORD16(DE);
        uint16 chrsMaxIdx = bufBase;                // index to max number of characters
        uint16 chrsCntIdx = (chrsMaxIdx + 1) & 0xFFFF; // index to number of characters read
        uint16 chrsIdx = (chrsCntIdx + 1) & 0xFFFF;    // index to characters
        // printf("\n\r chrsMaxIdx: %0X, chrsCntIdx: %0X", chrsMaxIdx, chrsCntIdx);

        static uint8 *last = 0;
        if (!last)
            last = (uint8 *)calloc(1, 256); // allocate one (for now!)

    #ifdef PROFILE
        if (time_start != 0) {
            time_now = millis();
            printf(" (%ld)\n", time_now - time_start);
            time_start = 0;
        }
    #endif                                    // ifdef PROFILE
        uint8 chrsMax = _RamRead(chrsMaxIdx); // Gets the max number of characters that can be read
        uint8 chrsCnt = 0;                    // this is the number of characters read
    #ifdef CPM3
        // CP/M3 behaviour: if DE==0 the DMA buffer may already contain data
        // Layout when DE==0: [size][len][bytes...]
        if (WORD16(DE) == 0) {
            uint8 existingLen = _RamRead(chrsCntIdx);
            if (existingLen) { // buffer already contains data, return immediately
                HL = existingLen;
                break;
            }
            // otherwise fall through and fill the DMA buffer interactively
        }
    #endif // ifdef CPM3
        if (xsubActive && chrsMax && _XSUBline(chrsMaxIdx)) { // XSUB: the line comes from the submit job
            HL = _RamRead(chrsCntIdx);
            _putcon('\r'); // Gives a visual feedback that read ended
            break;
        }
        uint8 curCol = 0;                     // this is the cursor column (relative to where it started)

        while (chrsMax) {
            // pre-backspace, retype & post backspace counts
            uint8 preBS = 0, reType = 0, postBS = 0;

            chr = _getcon(); // input a character

            if (chr == 1) { // ^A - Move cursor one character to the left
                if (curCol > 0) {
                    preBS++; // backspace one
                } else {
                    _putcon('\007'); // ring the bell
                }
            }

            if (chr == 2) { // ^B - Toggle between beginning & end of line
                if (curCol) {
                    preBS = curCol; // move to beginning
                } else {
                    reType = chrsCnt - curCol; // move to EOL
                }
            }

            if ((chr == 3) && (chrsCnt == 0)) { // ^C - Abort string input
                _puts("^C");
                Status = STATUS_RESTART;
                break;
            }

    #ifdef DEBUG
            if (chr == DEBUGKEY) { // Enter debugger
                Debug = 1;
                break;
            }
    #endif // ifdef DEBUG

            if (chr == 5) { // ^E - goto beginning of next line
                _putcon('\n');
                preBS = curCol;
                reType = postBS = chrsCnt;
            }

            if (chr == 6) { // ^F - Move the cursor one character forward
                if (curCol < chrsCnt) {
                    reType++;
                } else {
                    _putcon('\007'); // ring the bell
                }
            }

            if (chr == 7) { // ^G - Delete character at cursor
                if (curCol < chrsCnt) {
                    // delete this character from buffer
                    for (i = curCol, j = i + 1; j < chrsCnt; i++, j++) {
                        ch = _RamRead(((chrsIdx + j) & 0xFFFF));
                        _RamWrite((chrsIdx + i) & 0xFFFF, ch);
                    }
                    reType = postBS = chrsCnt - curCol;
                    chrsCnt--;
                } else {
                    _putcon('\007'); // ring the bell
                }
            }

            if (((chr == 0x08) || (chr == 0x7F))) { // ^H and DEL - Delete one character to left of cursor
                if (curCol > 0) {                   // not at BOL
                    if (curCol < chrsCnt) {         // not at EOL
                        // delete previous character from buffer
                        for (i = curCol, j = i - 1; i < chrsCnt; i++, j++) {
                            ch = _RamRead(((chrsIdx + i) & 0xFFFF));
                            _RamWrite((chrsIdx + j) & 0xFFFF, ch);
                        }
                        preBS++; // pre-backspace one
                        // note: does one extra to erase EOL
                        reType = postBS = chrsCnt - curCol + 1;
                    } else {
                        preBS = reType = postBS = 1;
                    }
                    chrsCnt--;
                } else {
                    _putcon('\007'); // ring the bell
                }
            }

            if ((chr == 0x0A) || (chr == 0x0D)) { // ^J and ^M - Ends editing
    #ifdef PROFILE
                time_start = millis();
    #endif
                break;
            }

            if (chr == 0x0B) { // ^K - Delete to EOL from cursor
                if (curCol < chrsCnt) {
                    reType = postBS = chrsCnt - curCol;
                    chrsCnt = curCol; // truncate buffer to here
                } else {
                    _putcon('\007'); // ring the bell
                }
            }

            if (chr == 18) { // ^R - Retype the command line
                _puts("#\b\n");
                preBS = curCol;            // backspace to BOL
                reType = chrsCnt;          // retype everything
                postBS = chrsCnt - curCol; // backspace to cursor column
            }

            if (chr == 21) { // ^U - delete all characters
                _puts("#\b\n");
                preBS = curCol; // backspace to BOL
                chrsCnt = 0;
            }

            if (chr == 23) {   // ^W - recall last command
                if (!curCol) { // if at beginning of command line
                    uint8 lastCnt = last[0];
                    if (lastCnt) { // and there's a last command
                        // restore last command
                        for (j = 0; j <= lastCnt; j++) {
                            _RamWrite((chrsCntIdx + j) & 0xFFFF, last[j]);
                        }
                        // retype to greater of chrsCnt & lastCnt
                        reType = (chrsCnt > lastCnt) ? chrsCnt : lastCnt;
                        chrsCnt = lastCnt; // this is the restored length
                        // backspace to end of restored command
                        postBS = reType - chrsCnt;
                    } else {
                        _putcon('\007'); // ring the bell
                    }
                } else if (curCol < chrsCnt) { // if not at EOL
                    reType = chrsCnt - curCol; // move to EOL
                }
            }

            if (chr == 24) { // ^X - delete all character left of the cursor
                if (curCol > 0) {
                    // move rest of line to beginning of line
                    for (i = 0, j = curCol; j < chrsCnt; i++, j++) {
                        ch = _RamRead(((chrsIdx + j) & 0xFFFF));
                        _RamWrite((chrsIdx + i) & 0xFFFF, ch);
                    }
                    preBS = curCol;
                    reType = chrsCnt;
                    postBS = chrsCnt;
                    chrsCnt -= curCol;
                } else {
                    _putcon('\007'); // ring the bell
                }
            }

            if (chr == 31) { // ^? - help
                _puts("\n\r^A Left  ^B B/EOL ^C Abort ^E N/Lin ^F Right ^G Del@C ^H/Del BackSp\n\r");
                _puts("^K DelEOL ^R Retype ^U DelAll ^W Recall ^X DelBOL ^? Help\n\r");
                preBS = curCol;            // backspace to BOL
                reType = chrsCnt;          // retype everything
                postBS = chrsCnt - curCol; // backspace to cursor column
            }

            if (((chr >= 0x20) && (chr <= 0x7E)) || (chr == 0x1A)) { // valid character (allow ^Z)
                if (curCol < chrsCnt) {
                    // move rest of buffer one character right
                    for (i = chrsCnt, j = i - 1; i > curCol; i--, j--) {
                        ch = _RamRead(((chrsIdx + j) & 0xFFFF));
                        _RamWrite((chrsIdx + i) & 0xFFFF, ch);
                    }
                }
                // put the new character in the buffer
                _RamWrite((chrsIdx + curCol) & 0xffff, chr);

                chrsCnt++;
                reType = chrsCnt - curCol;
                postBS = reType - 1;
            }

            // pre-backspace
            for (i = 0; i < preBS; i++) {
                _putcon('\b');
                curCol--;
            }

            // retype
            for (i = 0; i < reType; i++) {
                if (curCol < chrsCnt) {
                    ch = _RamRead(((chrsIdx + curCol) & 0xFFFF));
                } else {
                    ch = ' ';
                }
                _putcon(ch);
                curCol++;
            }

            // post-backspace
            for (i = 0; i < postBS; i++) {
                _putcon('\b');
                curCol--;
            }

            if (chrsCnt == chrsMax) // Reached the maximum count
                break;
        } // while (chrsMax)

        // Save the number of characters read
        _RamWrite(chrsCntIdx, chrsCnt);

        // Return the number of characters read in A (low byte of HL)
        HL = chrsCnt;

        // if there are characters...
        if (chrsCnt) {
            //... then save this as last command
            for (j = 0; j <= chrsCnt; j++) {
                last[j] = _RamRead((chrsCntIdx + j) & 0xFFFF);
            }
        }
        _putcon('\r'); // Gives a visual feedback that read ended
        break;
    }

    /*
       C = 11 (0Bh) : Get console status
       Returns: A=0x00 or 0xFF
       Under CP/M3 the console mode (BDOS 109) bits 8-9 override the result:
       1 = always ready, 2 = never ready, 0/3 = normal hardware status.
     */
    case C_STAT: {
#ifdef CPM3
        uint8 sub = (consoleMode >> 8) & 0x03;
        if (sub == 1) {
            HL = 0xFF; // always returns true
            break;
        }
        if (sub == 2) {
            HL = 0x00; // always returns false
            break;
        }
#endif
        HL = _chready();
        break;
    }
#endif // ABDOS

    /*
       C = 12 (0Ch) : Get version number
       Returns: B=H=system type, A=L=version number
     */
    case S_BDOSVER: {
        #ifndef ABDOS
        if (_isXSUB()) { // XSUB.COM asks for the version before it installs itself. RunCPM does its job instead
            xsubActive = TRUE;
            _puts("\r\n(xsub active)");
            SET_LOW_REGISTER(BC, P_TERMCPM);
            _Bdos();
            break;
        }
        #endif
        #ifdef CPM3
            HL = 0x31;
        #else
            HL = 0x22;
        #endif
        break;
    }

    /*
       C = 13 (0Dh) : Reset disk system
     */
    case DRV_ALLRESET: {
        roVector = 0; // Make all drives R/W
        loginVector = 0;
        dmaAddr = 0x0080;
        multiRecordCount = 1; // CP/M 3 BDOS resets multi-sector count on system reset
        cDrive = 0;           // userCode remains unchanged
        HL = _CheckSUB();     // Checks if there's a $$$.SUB on the boot disk
        break;
    }

    /*
       C = 14 (0Eh) : Select Disk
       Returns: A=0x00 or 0xFF
     */
    case DRV_SET: {
        oDrive = cDrive;
        cDrive = LOW_REGISTER(DE);
        HL = _SelectDisk(LOW_REGISTER(DE) + 1); // +1 here is to allow SelectDisk to be used directly by disk.h as well
        if (!HL) {
            oDrive = cDrive;
        } else {
            if ((_RamRead(DSKByte) & 0x0f) == cDrive) {
                cDrive = oDrive = 0;
                _RamWrite(DSKByte, _RamRead(DSKByte) & 0xf0);
            } else {
                cDrive = oDrive;
            }
        }
        break;
    }

    /*
       C = 15 (0Fh) : Open file
       Entered with DE = address of FCB.
       Returns: A = 0xFF on error or 0-3 on success (CP/M3 semantics).
       On CP/M 3, a hardware error (when A=0xFF) may be returned in B/H.
       If FCB->cr is 0xFF on entry, on return FCB->cr will contain the
       last-record byte count (LRBC).
     */
    case F_OPEN: {
        HL = _OpenFile(DE);
        break;
    }

    /*
       C = 16 (10h) : Close file
       Entered with DE = address of FCB.
       Returns: A = 0xFF on error or 0-3 on success.
       On CP/M 3: If F5' (top bit of the 5th filename byte) is set then pending data
       are written and the file remains open.
       If A=0xFF, H/B contain hardware error.
     */
    case F_CLOSE: {
        HL = _CloseFile(DE);
        break;
    }

    /*
       C = 17 (11h) : Search for first
     */
    case F_SFIRST: {
#ifdef CPM3
        HL = _BdosSearchFirst(DE);
#else
        HL = _SearchFirst(DE, TRUE); // TRUE = Creates a fake dir entry when finding the file
#endif
        break;
    }

    /*
       C = 18 (12h) : Search for next
     */
    case F_SNEXT: {
#ifdef CPM3
        HL = _BdosSearchNext(DE);
#else
        HL = _SearchNext(DE, TRUE); // TRUE = Creates a fake dir entry when finding the file
#endif
        break;
    }

    /*
       C = 19 (13h) : Delete file
     */
    case F_DELETE: {
        HL = _DeleteFile(DE);
        break;
    }

    /*
       C = 20 (14h) : Read sequential
       DE = address of FCB
       ToDo under CP/M 3 this can be a multiple of 128 bytes
       Returns: A = return code
     */
    case F_READ: {
        HL = _ReadSeq(DE);
        break;
    }

    /*
       C = 21 (15h) : Write sequential
       DE = address of FCB
       ToDo under CP/M 3 this can be a multiple of 128 bytes
       Returns: A=return code
       */
    case F_WRITE: {
        HL = _WriteSeq(DE);
        break;
    }

    /*
       C = 22 (16h) : Make file
     */
    case F_MAKE: {
        HL = _MakeFile(DE);
        break;
    }

    /*
       C = 23 (17h) : Rename file
     */
    case F_RENAME: {
        HL = _RenameFile(DE);
        break;
    }

    /*
       C = 24 (18h) : Return log-in vector (active drive map)
     */
    case DRV_LOGINVEC: {
        HL = loginVector; // (todo) improve this
        break;
    }

    /*
       C = 25 (19h) : Return current disk
     */
    case DRV_GET: {
        HL = cDrive;
        break;
    }

    /*
       C = 26 (1Ah) : Set DMA address
     */
    case F_DMAOFF: {
        dmaAddr = DE;
        break;
    }

    /*
       C = 27 (1Bh) : Get ADDR(Alloc)
     */
    case DRV_ALLOCVEC: {
#if ALVaddr
        _BuildALV();
        HL = ALVaddr;
#else
        HL = BDOSpage + 3; // No room for an allocation vector in this memory layout
#endif
        break;
    }

    /*
       C = 28 (1Ch) : Write protect current disk
     */
    case DRV_SETRO: {
        roVector = roVector | (1 << cDrive);
        break;
    }

    /*
       C = 29 (1Dh) : Get R/O vector
     */
    case DRV_ROVEC: {
        HL = roVector;
        break;
    }

    /*
       C = 30 (1Eh) : Set file attributes (does nothing)
     */
    case F_ATTRIB: {
        HL = 0;
        break;
    }

    /*
       C = 31 (1Fh) : Get ADDR(Disk Parms)
     */
    case DRV_PDB: {
        HL = DPBaddr;
        break;
    }

    /*
       C = 32 (20h) : Get/Set user code
     */
    case F_USERNUM: {
        if (LOW_REGISTER(DE) == 0xFF) {
            HL = userCode;
        } else {
            _SetUser(DE);
        }
        break;
    }

    /*
       C = 33 (21h) : Read random
       ToDo under CPM3, if A returns 0xFF, H returns hardware error
     */
    case F_READRAND: {
        HL = _ReadRand(DE);
        break;
    }

    /*
       C = 34 (22h) : Write random
       ToDo under CPM3, if A returns 0xFF, H returns hardware error
       */
    case F_WRITERAND: {
        HL = _WriteRand(DE);
        break;
    }

    /*
       C = 35 (23h) : Compute file size
     */
    case F_SIZE: {
        HL = _GetFileSize(DE);
        break;
    }

    /*
       C = 36 (24h) : Set random record
     */
    case F_RANDREC: {
        HL = _SetRandom(DE);
        break;
    }

    /*
       C = 37 (25h) : Reset drive
     */
    case DRV_RESET: {
        roVector = roVector & ~DE;
        break;
    }

    /*
      ToDo C = 38 (26h) : Access drives (CPM3)
        This is an MP/M function that is not supported under CP/M 3. If called, the file
         system returns a zero In register A indicating that the access request is successful.
     */
    case DRV_ACCESS_MPM: {
        HL = 0x0000;
        break;
    }

    /*
      ToDo C = 39 (27h) : Free drives (CPM3)
        This is an MP/M function that is not supported under CP/M 3. If called, the file
         system returns a zero In register A indicating that the access request is successful.
     */
    case DRV_FREE_MPM: {
        HL = 0x0000;
        break;
    }

    /*
       C = 40 (28h) : Write random with zero fill (we have no disk blocks, so just write random)
       DE = address of FCB
       Returns: A = return code
                H = Physical Error
     */
    case F_WRITEZF: {
        HL = _WriteRand(DE);
        break;
    }

    /*
       ToDo: C = 41 (29h) : Test and Write Record (CPM3)
       DE = address of FCB
       Returns: A = return code
                H = Physical Error
     */
    case F_TESTWRITE: {
        HL = 0x00FF; // Not supported by the CP/M 3 BDOS (MP/M only)
        break;
    }

    /*
       ToDo: C = 42 (2Ah) : Lock Record (CPM3)
       DE = address of FCB
       Returns: A = return code
                H = Physical Error
       CP/M 3 is single user: the call is accepted and A = 0 returned.
     */
    case F_LOCKFILE: {
        break;
    }

    /*
       ToDo: C = 43 (2Bh) : Unlock Record (CPM3)
       DE = address of FCB
       Returns: A = return code
                H = Physical Error
     */
    case F_UNLOCKFILE: {
        break;
    }

    /*
       C = 44 (2Ch) : Set number of records to read/write at once (CPM3)
       E = Number of Sectors
       Returns: A = return code (Returns A=0 if E was valid, 0FFh otherwise)
     */
    case F_MULTISEC: {
#ifdef CPM3
        {
            uint8 e = LOW_REGISTER(DE);
            if ((e >= 1) && (e <= 128)) { // The CP/M 3 BDOS accepts 1 to 128
                multiRecordCount = e;
                HL = 0x0000; /* A = 0 => OK */
            } else {
                HL = 0x00FF; /* A = 0xFF => invalid */
            }
        }
#else
        /* Not supported under CP/M 2.2 */
        HL = 0x00FF;
#endif
        break;
    }

    /*
       ToDo: C = 45 (2Dh) : Set BDOS Error Mode (CPM3)
       E = BDOS Error Mode
       E < 254 Compatibility mode; program is terminated and an error message printed.
       E = 254 Error code is returned in H, error message is printed.
       E = 255 Error code is returned in H, no error message is printed.
       Returns: None
     */
    case F_ERRMODE: {
        errorMode = LOW_REGISTER(DE);
        break;
    }

    /*
       ToDo: C = 46 (2Eh) : Get Free Disk Space (CPM3)
       E = Drive
       Returns: A = return code
                H = Physical Error
                Binary result in the first 3 bytes of current DMA buffer
     */
    case DRV_SPACE: {
        uint8 oldDrive = cDrive;
        if (!_SelectDisk(LOW_REGISTER(DE) + 1)) {
            uint32 recs = _FreeRecords();
            _RamWrite(dmaAddr, recs & 0xFF);
            _RamWrite(dmaAddr + 1, (recs >> 8) & 0xFF);
            _RamWrite(dmaAddr + 2, (recs >> 16) & 0xFF);
        }
        cDrive = oldDrive;
        break;
    }

    /*
       C = 47 (2Fh) : Chain to program (CPM3)
       E = Chain flag (0xFF = pass current drive/user to the chained program,
           otherwise the chained program starts at drive A: user 0)
       The command line to run is stored null-terminated in the default DMA
       buffer (0x0080). The call does not return to the caller: it warm boots
       and the CCP runs the chained command.
     */
    case P_CHAIN: {
#if defined(CPM3) && defined(CCP_DR3)
        // As the CP/M 3 BDOS does: flag the chain in the SCB CCP flags and warm
        // boot. The CCP takes the command line from the default DMA buffer.
        {
            uint8 f = _RamRead(SCBaddr + SCB_CCPFLG1) | 0x80;
            if (LOW_REGISTER(DE) == 0xFF)
                f |= 0x40; // chained program inherits the current drive/user
            _RamWrite(SCBaddr + SCB_CCPFLG1, f);
            Status = STATUS_RESTART;
        }
#elif defined(CPM3)
        uint16 src = 0x0080;
        uint8 n = 0;
        uint8 c;
        while (n < (uint8)(sizeof(chainCmd) - 1) && (c = _RamRead(src + n)) != 0) {
            chainCmd[n] = c;
            ++n;
        }
        chainCmd[n] = 0;
        chainLoad = 1;
        // E = 0FFh: the chained program keeps the current drive/user,
        // otherwise it runs on the CCP's drive/user, as on CP/M 3
        chainKeep = (LOW_REGISTER(DE) == 0xFF);
        chainDrive = cDrive;
        Status = STATUS_RESTART; // warm boot into the CCP
#endif
        break;
    }

    /*
       C = 48 (30h) : Flush Buffers (CPM3)
       E = Purge flag
       Returns: A = return code (0 = OK)
                H = Physical Error
       RunCPM opens, writes and closes each file record individually, so regular
       file data is already on disk. The only host buffers held open across calls
       are the LST: and PUN: device streams - flush those.
     */
    case DRV_FLUSH: {
#ifdef USE_LST
        if (lst_open)
            _sys_fflush(lst_dev);
#endif
#ifdef USE_PUN
        if (pun_open)
            _sys_fflush(pun_dev);
#endif
        HL = 0x0000; // A = 0 (OK), H = 0 (no physical error)
        break;
    }

    /*
       C = 49 (31h) : Get/Set System Control (CPM3)
       DE = SCB PB Address. SCBPB layout (bytes):
         +0 offset (0-99 into the SCB)
         +1 set    (0xFF = set byte, 0xFE = set word, anything else = get)
         +2 value  (byte or word to store when setting)
       Returns: A = byte at offset, HL = word at offset (on get).
                The BDOS forces A = low byte of HL on return, so the byte
                value naturally falls out of HL's low half.
     */
    case S_SCB: {
#ifndef ABDOS
        uint16 pb = DE;
        uint8 offset = _RamRead(pb + 0);
        uint8 set = _RamRead(pb + 1);
        if (offset >= 99) // Out of range: the BDOS ignores the call
            break;
        if (set == 0xFF) {                  // set byte
            _RamWrite(SCBaddr + offset, _RamRead(pb + 2));
            _SCBimport();                   // the BDOS state may have changed
        } else if (set == 0xFE) {           // set word
            _RamWrite16(SCBaddr + offset, _RamRead16(pb + 2));
            _SCBimport();
        } else {                            // get byte/word
            if (offset >= SCB_DATE - 1 && offset <= SCB_SEC)
                _SCBputTime();              // keep the date/time current
            HL = _RamRead16(SCBaddr + offset);
        }
#endif
        break;
    }

    /*
       C = 50 (32h) : Direct BIOS Calls (CPM3)
       DE = BIOS PB Address. BIOSPB layout (bytes):
         +0 func (logical BIOS fn 0-32)  +1 A  +2 C  +3 B  +4 E  +5 D  +6 L  +7 H
       Returns: for SELDSK(9)/SECTRAN(16)/DEVTBL(20)/DRVTBL(22) the BIOS HL result
       in HL (and A=L, B=H); for every other function the BIOS A result in A and L.
     */
    case S_BIOS: {
#ifdef CPM3
        uint16 pb = DE;
        uint8 fn = _RamRead(pb + 0); // logical BIOS function number
        uint16 oldPC = PCX;

        // Load the Z80 registers the BIOS will see from the parameter block.
        // BC/DE/HL are stored low-byte-first, so _RamRead16 reads them directly.
        SET_HIGH_REGISTER(AF, _RamRead(pb + 1)); // A
        BC = _RamRead16(pb + 2);                 // C,B
        DE = _RamRead16(pb + 4);                 // E,D
        HL = _RamRead16(pb + 6);                 // L,H

        // _Bios() dispatches on the low byte of PC, which equals (function * 3),
        // i.e. the BIOS jump-table offset (B_WBOOT=3, B_SELMEM=81, ...).
        SET_LOW_REGISTER(PCX, (uint8)(fn * 3));
        _Bios();
        PCX = oldPC; // restore PC so the caller resumes correctly

        // Map the BIOS return onto the BDOS return convention (A=L(HL), B=H(HL)).
        // SELDSK/SECTRAN/DEVTBL/DRVTBL return in HL (leave HL as the BIOS set it);
        // all others return in A, so place A into HL so A and L both hold it.
        if (fn != 9 && fn != 16 && fn != 20 && fn != 22)
            HL = HIGH_REGISTER(AF);
#endif // ifdef CPM3
        break;
    }

    /*
       C = 59 (3Bh) : Load Overlay (CPM3)
       DE = address of FCB (load address in the random record field), or
            0000h to initialize RSXs
       Returns: A = 0 (loaded), 0FEh (does not fit), 0FFh (not found)
       Under the DR CCP this call is handled by the LOADER RSX and never gets
       here. Without it (internal CCP), RunCPM loads the file itself.
     */
    case P_LOAD: {
#ifdef CPM3
        if (WORD16(DE) != 0) {
            HL = _LoadOverlay(DE);
    #ifndef ABDOS
            // A program loaded at 0100h may carry RSXs, as the LOADER handles it
            if (!HL && _RamRead16(WORD16(DE) + 33) == 0x0100 && _RamRead(0x0100) == RET) {
                HL = _RSXload(0x0100 + (uint16)_sys_filesize(&filename[0]));
            }
        } else {
            _RSXremove();
    #endif
        }
#else
        HL = 0x00FF;
#endif
        break;
    }

    /*
       C = 60 (3Ch) : Call Resident System Extension (RSX) (CPM3)
       DE =  RSX PB Address
       Returns: A = return code
                H = Physical Error
     */
    case S_RSX: {
#ifdef CPM3
        // No RSX modules are loaded, so report the call as not handled
        // (A = 0FFh).
        HL = 0x00FF;
#endif // ifdef CPM3
        break;
    }

    /*
       C = 98 (62h) : Free Blocks (CPM3)
       Returns: A = 0
       There is no allocation vector to rebuild, RunCPM keeps files on the host.
     */
    case F_CLEANUP: {
        break;
    }

    /*
       C = 99 (63h) : Truncate File (CPM3)
       DE = address of FCB. The random record field (r0/r1/r2) holds the new
            size in 128-byte records; the file is truncated to record * 128.
       Returns: A = Directory code (0 = OK, 0xFF = error)
                H = Extended or Physical Error
     */
    case F_TRUNCATE: {
#ifdef CPM3
        HL = _TruncateFile(DE);
#endif
        break;
    }

    /*
       C = 100 (64h) : Set Directory Label (CPM3)
       DE = address of FCB
       Returns: A = 0FFh, as in a non banked CP/M 3 (no directory labels)
     */
    case DRV_SETLABEL: {
        HL = 0x00FF;
        break;
    }

    /*
       C = 101 (65h) : Return Directory Label Data (CPM3)
       E = Drive
       Returns: A = Directory Label Data Byte (0 = no label) or 0xFF
                H = Physical Error
     */
    case DRV_GETLABEL: {
        uint8 oldDrive = cDrive;
        if (!_SelectDisk(LOW_REGISTER(DE) + 1))
            HL = DIRLABEL_DATA; // RunCPM drives report a label with create/update stamps
        cDrive = oldDrive;
        break;
    }

    /*
       C = 102 (66h) : Read File Date Stamps and Password Mode (CPM3)
       DE = address of FCB
       Returns: A = Directory code (0xFF if the file was not found)
                H = Physical Error
       On success the FCB is filled in:
                FCB+9 bit7 (t1') = set if the file is read-only
                FCB+24..27      = create/access date stamp
                FCB+28..31      = update date stamp
                FCB+12 (ex)     = password mode (0, no password support here)
       Each date stamp is: day count (word, day 1 = 1978-01-01), hour (BCD),
       minute (BCD). The stamps are derived from the host file via BDOS only.
     */
    case F_TIMEDATE: {
#ifdef CPM3
        uint8 result = 0xff;
        _FCBtoHostname(DE, &filename[0]);
        unsigned long mt = _sys_filemtime(&filename[0]);
        if (mt) {
            // The host only keeps one time stamp: it is reported as both the
            // create/access stamp (FCB+24) and the update stamp (FCB+28)
            _putStamp(DE + 24, (time_t)mt);
            _putStamp(DE + 28, (time_t)mt);
            _RamWrite(DE + 12, 0x00); // Password mode (none supported)
            // Read-only attribute lives in t1' (high bit of the first type byte)
            if (_sys_isreadonly(&filename[0]))
                _RamWrite(DE + 9, _RamRead(DE + 9) | 0x80);
            else
                _RamWrite(DE + 9, _RamRead(DE + 9) & 0x7f);
            result = 0x00;
        }
        HL = result;
#endif
        break;
    }

    /*
       C = 103 (67h) : Write File XFCB (CPM3)
       DE = address of FCB
       Returns: A = 0FFh, as in a non banked CP/M 3 (no passwords)
     */
    case F_WRITEXFCB: {
        HL = 0x00FF;
        break;
    }

    /*
       C = 104 (68h) : Set Date and Time (CPM3)
       DE = Date and Time (DAT) Address
            DAT+0/1 = Day count (little-endian, day 1 = 1978-01-01)
            DAT+2   = Hour   (packed BCD)
            DAT+3   = Minute (packed BCD)
            DAT+4   = Second (packed BCD)
       Returns: None
     */
    case T_SET: {
        _clockSet(_RamRead16(DE), _RamRead(DE + 2), _RamRead(DE + 3), _RamRead(DE + 4));
#ifndef ABDOS
        _SCBputTime();
#endif
        break;
    }

    /*
       C = 105 (69h) : Get Date and Time (CPM3)
       DE = Date and Time (DAT) Address (filled in, same layout as T_SET)
       Returns: Date and Time (DAT) set
                A = Seconds (in packed BCD format)
     */
    case T_GET: {
        uint16 days;
        uint8 hour, mins, secs;
        _clockGet(&days, &hour, &mins, &secs);
        _RamWrite16(DE, days);
        _RamWrite(DE + 2, hour);
        _RamWrite(DE + 3, mins);
        _RamWrite(DE + 4, secs);
#ifndef ABDOS
        _SCBputTime();
#endif
        HL = secs; // A (low byte of HL) = seconds in packed BCD
        break;
    }

    /*
       C = 106 (6Ah) : Set Default Password (CPM3)
       DE = Password Address
       Returns: None (passwords are not supported, the call is ignored)
     */
    case F_PASSWD: {
        break;
    }

    /*
       C = 107 (6Bh) : Return Serial Number (CPM3)
       DE = Serial Number Field (6 bytes)
       Returns: Serial number field set (printable ASCII)
     */
    case S_SERIAL: {
        static const uint8 serial[6] = {'R', 'u', 'n', 'C', 'P', 'M'};
        uint8 i;
        for (i = 0; i < 6; ++i)
            _RamWrite(DE + i, serial[i]);
        break;
    }

    /*
       C = 108 (6Ch) : Get/Set Program Return Code (CPM3)
       DE =  0xFFFF (Get) or Program Return Code (Set)
       Returns: HL = Program Return Code (on Get)
     */
    case P_CODE: {
        if (WORD16(DE) == 0xFFFF) {
            HL = programRetCode;
        } else {
            programRetCode = WORD16(DE);
        }
        break;
    }

    /*
       C = 109 (6Dh) : Get/Set Console Mode (CPM3)
       DE =  0xFFFF (Get) or Console Mode (Set)
       Returns: HL = Console Mode (on Get)
       Console mode bits (CP/M3): 0 = fn 11 detects only ^C, 1 = ^S no pause,
       2 = no tab expand / no ^P echo, 3 = ^C does not terminate. RunCPM's
       console is already raw, so those behaviours are intrinsic; bits 8-9 are
       acted on by function 11 (Get console status).
     */
    case C_MODE: {
        if (WORD16(DE) == 0xFFFF) {
            HL = consoleMode;
        } else {
            consoleMode = WORD16(DE);
        }
        break;
    }

    /*
       C = 110 (6Eh) : Get/Set Output Delimiter (CPM3)
       DE =  0xFFFF (Get) or E = Delimiter (Set)
       Returns: A = Output Delimiter (on Get)
       The delimiter terminates strings printed by function 9 (default '$').
     */
    case C_DELIMIT: {
        if (DE == 0xFFFF) {
            HL = outputDelimiter; // A will receive low byte of HL
        } else {
            outputDelimiter = LOW_REGISTER(DE);
        }
        break;
    }

    /*
       C = 111 (6Fh) : Print Block (CPM3)
       DE =  address of a Character Control Block (CCB):
             CCB+0 = buffer address (word)
             CCB+2 = length in bytes (word)
       Sends the block to the console using an explicit length (no delimiter).
       Returns: None
     */
    case C_WRITEBLK: {
        uint16 addr = _RamRead16(DE);
        uint16 len = _RamRead16(DE + 2);
        while (len--)
            _conout(_RamRead(addr++));
        break;
    }

    /*
       C = 112 (70h) : List Block (CPM3)
       DE =  address of CCB (buffer address word, length word)
       Returns: None
     */
    case L_WRITEBLK: {
        uint16 addr = _RamRead16(DE);
        uint16 len = _RamRead16(DE + 2);
        while (len--)
            _listout(_RamRead(addr++));
        break;
    }

    /*
       C = 152 (98h) : Parse Filename (CPM3)
       DE =  address of PFCB (word: address of the ASCII file name,
                              word: address of the FCB to fill in)
       Returns: HL = 0FFFFh on error, 0000h if the name ends the line (00h
                or CR), otherwise the address of the delimiter after the name
     */
    case F_PARSE: {
        HL = _ParseFilename(_RamRead16(DE), _RamRead16(DE + 2));
        break;
    }

#if defined board_digital_io

    /*
       C = 220 (DCh) : PinMode
     */
    case F_PINMODE: {
        pinMode(HIGH_REGISTER(DE), LOW_REGISTER(DE));
        break;
    }

    /*
       C = 221 (DDh) : DigitalRead
     */
    case F_DREAD: {
        HL = digitalRead(HIGH_REGISTER(DE));
        break;
    }

    /*
       C = 222 (DEh) : DigitalWrite
     */
    case F_DWRITE: {
        digitalWrite(HIGH_REGISTER(DE), LOW_REGISTER(DE));
        break;
    }

    /*
       C = 223 (DFh) : AnalogRead
     */
    case F_AREAD: {
        HL = analogRead(HIGH_REGISTER(DE));
        break;
    }
#endif // if defined board_digital_io
#if defined board_analog_io

    /*
       C = 224 (E0h) : AnalogWrite
     */
    case F_AWRITE: {
        analogWrite(HIGH_REGISTER(DE), LOW_REGISTER(DE));
        break;
    }
#endif // if defined board_analog_io

    /*
       C = 230 (E6h) : Set 8 bit masking
     */
    case F_SETMASK: {
        mask8bit = LOW_REGISTER(DE);
        break;
    }

    /*
       C = 231 (E7h) : Host specific BDOS call
     */
    case F_BDOSCALL: {
        HL = hostbdos(DE);
        break;
    }

    /*
       C = 232 (E8h) : ESP32 specific BDOS call
     */
#if defined board_esp32
    case 232: {
        HL = esp32bdos(DE);
        break;
    }

#endif // if defined board_esp32
#if defined board_stm32
    case 232: {
        HL = stm32bdos(DE);
        break;
    }

#endif // if defined board_stm32

    /*
       C = 248 (F8h) : Milliseconds Uptime
       Returns the number of milliseconds (since the board started).
     */
    case F_UPTIME: {
        timer = millis();
        HL = timer & 0xFFFF;
        DE = (timer >> 16) & 0xFFFF;
        break;
    }

    /*
       C = 249 (F9h) : MakeDisk
       Makes a disk directory if not existent.
     */
    case F_MAKEDISK: {
        HL = _MakeDisk(DE);
        break;
    }

    /*
       C = 250 (FAh) : HostOS
       Returns: A = 0x00 - Windows / 0x01 - Arduino / 0x02 - Posix / 0x03 - Dos / 0x04 - Teensy / 0x05 - ESP32 / 0x06 - STM32 / 0x07 - Pico / 0x08 - AmigaOS
     */
    case F_HOSTOS: {
        HL = HostOS;
        break;
    }

    /*
       C = 251 (FBh) : Version
       Returns: A = 0xVv - Version in BCD representation: V.v
     */
    case F_VERSION: {
        HL = VersionBCD;
        break;
    }

    /*
       C = 252 (FCh) : CCP version
       Returns: A = 0x00-0x04 = DRI|CCPZ|ZCPR2|ZCPR3|Z80CCP / 0xVv = Internal version in BCD: V.v
     */
    case F_CCPVERSION: {
        HL = VersionCCP;
        break;
    }

    /*
       C = 253 (FDh) : CCP address
     */
    case F_CCPADDR: {
        HL = CCPaddr;
        break;
    }

    /*
       C = 254 (FEh) : Set CPU speed
       DE = Number of instructions to trigger the delay
    */
    case F_SETCPUSPEED: {
        cpuDelayInstructions = DE;
        break;
    }

    /*
       Unimplemented calls get listed
     */
    default: {
#ifdef DEBUG // Show unimplemented BDOS calls only when debugging
        _puts("\r\nUnimplemented BDOS call.\r\n");
        _puts("C = 0x");
        _puthex8(ch);
        _puts("\r\n");
#endif // ifdef DEBUG
#ifdef CPM3
        // The CP/M 3 BDOS returns A = 0FFh for undefined functions below 128
        if (ch < 128)
            HL = 0x00FF;
#endif
        break;
    }
    } // switch

    // A CP/M 3 BDOS error that returned to the program (error mode 0FEh/0FFh)
    // reports A = 0FFh and the extended error code in H
    if (bdosHwErr)
        HL = ((uint16)bdosHwErr << 8) | 0x00FF;

    _SCBexport(); // Keep the SCB in step with the BDOS state

    // CP/M BDOS does this before returning
    SET_HIGH_REGISTER(BC, HIGH_REGISTER(HL));
    SET_HIGH_REGISTER(AF, LOW_REGISTER(HL));

#ifdef DEBUGLOG
    _logBdosOut(ch);
#endif
} // _Bdos

#endif // ifndef CPM_H
