#ifndef GLOBALS_H
#define GLOBALS_H

/* Some definitions needed globally */
#ifdef __MINGW32__
    #include <ctype.h>
#endif

/* Visual C++ doesn't know the GCC attributes, there they expand to nothing */
#if defined(_MSC_VER) && !defined(__clang__)
    #define __attribute__(x)
#endif

/* Definition of which CPU to use: cpu.h, cpu2.h, cpu3.h, cpu4.h */
#ifndef CPU
    #define CPU "cpu1.h"
#endif

/* Definition of CP/M version */
// #define CPM3 // If defined, CP/M 3.0 will be emulated, otherwise CP/M 2.2 will be emulated

/* CPU speed for throttling (0 = disabled/fastest, 500 = slow, smaller number = slower) */
#define CPU_SPEED 0 // Defines the number of instructions to execute before checking the time
                    // and possibly delaying execution to throttle CPU speed

/* Definition for enabling incrementing the R register for each M1 cycle */
#define DO_INCR // Loses a bit of performance in favor or realistic R register emulation

/* Definitions for enabling PUN: and LST: devices */
#define USE_PUN // The pun.txt and lst.txt files will appear on drive A: user 0
#define USE_LST

/* Definitions for file/console based debugging */
// #define DEBUG			// Enables the internal debugger (enabled by default on visual studio debug builds)
// #define DEBUGONHALT		// Enables the internal debugger when the CPU halts
// #define iDEBUG			// Enables instruction logging onto iDebug.log (for development debug only)
// #define DEBUGLOG			// Writes extensive call trace information to RunCPM.log
#define DEBUGKEY 4 // Key to trigger the debugger. 4 = ^D

// #define CONSOLELOG		// Writes debug information to console instead of file
// #define LOGBIOS_NOT 01	// If defined will not log this BIOS function number
// #define LOGBIOS_ONLY 02	// If defined will log only this BIOS function number
// #define LOGBDOS_NOT 06	// If defined will not log this BDOS function number
// #define LOGBDOS_ONLY 22	// If defined will log only this BDOS function number
#define LogName "RunCPM.log"

/* RunCPM version for the greeting header */
#define VERSION "6.9"
#define VersionBCD 0x69

/* Definition of which BDOS to use (not for Internal CCP, set to 60K CCPs by default) */
// #define ABDOS				// Based on work by Pavel Zampach (https://www.chstercius.cz/runcpm/)
//  This requires ABDOS.SYS to be present on A: user 0 - see 'abdos' folder under 'tools'

#if (defined(_MSC_VER) || defined(ARDUINO)) && !defined(CCP_DR) && !defined(CCP_CCPZ) && !defined(CCP_ZCPR2) && \
    !defined(CCP_ZCPR3) && !defined(CCP_Z80) && !defined(CCP_DR3) // Visual Studio/Arduino IDE need a default CCP defined to compile as there's no Makefile
    #define CCP_INTERNAL
// #define CCP_DR3          // Digital Research CP/M 3 CCP.COM (requires CPM3)
// #define CCP_DR
// #define CCP_CCPZ
// #define CCP_ZCPR2
// #define CCP_ZCPR3
// #define CCP_Z80
#endif

/* Definition of the CCP memory information */
//
#ifdef CCP_INTERNAL
    #define CCPname "CCP-INTERNAL v3.3" // Will use the CCP from ccp.h
    #define VersionCCP 0x33             // 0x10 and above reserved for Internal CCP
    #define BatchFCB (tmpFCB + 36)
    #define CCPaddr BDOSjmppage // Internal CCP has size 0
#endif
//
#ifdef CCP_DR
    #define CCPname "CCP-DR." STR(TPASIZE) "K"
    #define VersionCCP 0x00                // Version to be used by INFO.COM
    #define BatchFCB (CCPaddr + 0x7AC)     // Position of the $$$.SUB fcb on this CCP
    #define CCPaddr (BDOSjmppage - 0x0800) // CCP memory address
#endif
//
#ifdef CCP_CCPZ
    #define CCPname "CCP-CCPZ." STR(TPASIZE) "K"
    #define VersionCCP 0x01
    #define BatchFCB (CCPaddr + 0x7A) // Position of the $$$.SUB fcb on this CCP
    #define CCPaddr (BDOSjmppage - 0x0800)
#endif
//
#ifdef CCP_ZCPR2
    #define CCPname "CCP-ZCP2." STR(TPASIZE) "K"
    #define VersionCCP 0x02
    #define BatchFCB (CCPaddr + 0x5E) // Position of the $$$.SUB fcb on this CCP
    #define CCPaddr (BDOSjmppage - 0x0800)
#endif
//
#ifdef CCP_ZCPR3
    #define CCPname "CCP-ZCP3." STR(TPASIZE) "K"
    #define VersionCCP 0x03
    #define BatchFCB (CCPaddr + 0x5E) // Position of the $$$.SUB fcb on this CCP
    #define CCPaddr (BDOSjmppage - 0x1000)
#endif
//
#ifdef CCP_Z80
    #define CCPname "CCP-Z80." STR(TPASIZE) "K"
    #define VersionCCP 0x04
    #define BatchFCB (CCPaddr + 0x79E) // Position of the $$$.SUB fcb on this CCP
    #define CCPaddr (BDOSjmppage - 0x0800)
#endif
//
#ifdef CCP_DR3
    // Digital Research CP/M 3 CCP. CCP.COM is loaded from A: user 0 at 0100h on
    // every cold and warm boot, as a real CP/M 3 BIOS does. It brings its own
    // LOADER RSX, which it places just below the BDOS.
    #define CCPname "CCP-DR3"
    #define CCPfile "CCP.COM"           // Looked for on A: user 0
    #define VersionCCP 0x05
    #define BatchFCB (tmpFCB + 36)      // Not used by the DR CP/M 3 CCP (it handles $$$.SUB itself)
    #define CCPaddr 0x0100              // CCP.COM runs in the TPA
    #define COMMONaddr 0xC000           // Common memory base for banked builds (RSXs must live above it)
#endif
//
#ifndef CCPname
    #error No CCP defined, use 'make <platform> CCP=<CCP_NAME> build' to define one of the available CCPs
#endif
//
#ifdef CCP_INTERNAL
    #ifdef ABDOS
        #error Internal CCP does not support ABDOS
    #endif
#endif
#ifdef CCP_DR3
    #ifndef CPM3
        #error CCP_DR3 requires CPM3
    #endif
    #ifdef ABDOS
        #error CCP_DR3 does not support ABDOS
    #endif
#endif
#ifndef COMMONaddr
    #define COMMONaddr CCPaddr // Addresses below this are banked, above are common
#endif

#define STR_HELPER(x) #x
#define STR(x) STR_HELPER(x)
#ifdef DEBUG
    #define DBG " - DEBUG"
#else
    #define DBG
#endif
#ifdef ABDOS
    #define ABD " (ABDOS)"
#else
    #define ABD
#endif
#ifdef CPM3
    #define CPM "CP/M 3"
#else
    #define CPM "CP/M 2.2"
#endif
#define CCPHEAD "\r\nRunCPM Version " VERSION " (" CCPname ") - " CPM DBG ABD "\r\n"

#define NOSLASH // Will translate '/' to '_' on filenames to prevent directory errors

#define SPACEINNAME // Will keep blanks which are embedded in a CP/M filename instead of
                    // dropping them, so SAVE "MY FILE" creates 'MY FILE.BAS' on the host.
                    // Trailing blanks are still treated as FCB padding and dropped.

// #define STREAMIO					// Will enable command line flags to read
//  console input from file and to log console output to file
//  Should be passed externally per-platform with -DSTREAMIO

// #define RUNVT_EMBED				// Uses RunVT (linked in directly, in-process) as the console
//  instead of the OS console - no PTY, pipe, or ConPTY of any kind sits in between.
//  See abstraction_runvt.h. Should be passed externally with -DRUNVT_EMBED.

// #define PROFILE					// For measuring time taken to run a CP/M command
//  This should be enabled only for debugging purposes when trying to improve emulation speed

#define NOHIGHUSER // Prevents the creation of user folders above 'F' (15) by programs
                   // Original CP/M BDOS allows it, but I prefer to keep the folders clean

/* Definition for CP/M 2.2 user number support */

#define BATCHA // If this is defined, the $$$.SUB file will be looked for on drive A:
// #define BATCH0					// If this is defined, the $$$.SUB file will be looked for on user area 0
//  The default behavior of DRI's CP/M 2.2 was to have $$$.SUB created on the current drive/user while looking for it
//  on drive A: current user, which made it complicated to run SUBMITs when not logged to drive A: user 0

/* Some environment and type definitions */

#ifndef TRUE
    #define FALSE 0
    #define TRUE 1
#endif

/* Define Status types */
#define STATUS_RUNNING 0
#define STATUS_EXIT 1
#define STATUS_RESTART 2
#define STATUS_RETURN 3

typedef signed char int8;
typedef signed short int16;
typedef signed int int32;
typedef signed long long int64;
typedef unsigned char uint8;
typedef unsigned short uint16;
typedef unsigned int uint32;
typedef unsigned long long uint64;

#define LOW_DIGIT(x) ((x) & 0xf)
#define HIGH_DIGIT(x) (((x) >> 4) & 0xf)
#define LOW_REGISTER(x) ((x) & 0xff)
#define HIGH_REGISTER(x) (((x) >> 8) & 0xff)

#define SET_LOW_REGISTER(x, v) x = (((x) & 0xff00) | ((v) & 0xff))
#define SET_HIGH_REGISTER(x, v) x = (((x) & 0xff) | (((v) & 0xff) << 8))

#define WORD16(x) ((x) & 0xffff)

/* CP/M Page 0 definitions */
#define IOByte 0x03
#define DSKByte 0x04

/* CP/M disk definitions */
#define BlkSZ 128 // CP/M block size
#define BlkEX 128 // Number of blocks on an extension
#define ExtSZ (BlkSZ * BlkEX)
#define BlkS2 4096 // Number of blocks on a S2 (module)
#define MaxEX 31   // Maximum value the EX field can take
#define MaxS2 15   // Maximum value the S2 (modules) field can take - Can be set to 63 to emulate CP/M Plus
#define MaxCR 128  // Maximum value the CR field can take
#define MaxRC 128  // Maximum value the RC field can take

/* CP/M memory definitions */
#define TPASIZE 60 // Can be 60 for batter CP/M 2.2 compatibility or 64 for extra memory
                   // Values other than 60 or 64 would require rebuilding the CCP
                   // For TPASIZE<60 CCP ORG = (SIZEK * 1024) - 0x0C00

#ifndef BANKS
    #define BANKS 1 // Number of memory banks available (defined in Makefile per platform)
#endif
static uint8 curBank = 0;     // Number of the current RAM bank in use (0-based, 0 to BANKS-1, as in CP/M 3)
static uint8 isXmove = FALSE; // Used by BIOS
static uint8 srcBank = 0;     // Source bank for memory MOVE
static uint8 dstBank = 0;     // Destination bank for memory MOVE
static uint8 ioBank = 0;      // Destination bank for sector IO
static uint32 curBankBase = 0;
static uint32 srcBankBase = 0;
static uint32 dstBankBase = 0;
static uint32 ioBankBase = 0;

#define PAGESIZE (64 * 1024)        // RAM(plus ROM) needs to be 64K to avoid compatibility issues
#define MEMSIZE (PAGESIZE * BANKS)  // Total RAM size

#if BANKS == 1
    #define RAM_FAST // If this is defined, all RAM function calls become direct access (see below)
                     // This saves about 2K on the Arduino code and should bring speed improvements
                     // This feature is only available if there is only one bank of RAM
#endif

#ifdef RAM_FAST // Makes all function calls to memory access into direct RAM access (less calls / less code)
static uint8 RAM[MEMSIZE];
    #define _RamSysAddr(a) &RAM[a]
    #define _RamRead(a) RAM[a]
    #define _RamRead16(a) ((RAM[((a) & 0xffff) + 1] << 8) | RAM[(a) & 0xffff])
    #define _RamWrite(a, v) RAM[a] = v
    #define _RamWrite16(a, v) \
        RAM[a] = (v) & 0xff;  \
        RAM[(a) + 1] = (v) >> 8
#endif

// If this is defined, the emulator will use interrupt-based BIOS/BDOS calls instead of
// the legacy IN/OUT method for handing control to the emulated BIOS/BDOS routines
#define INT_HANDOFF

// Size of the allocated pages (Minimum size = 1 page = 256 bytes)

// BIOS Pages (512 bytes from the top of memory)
#define BIOSjmppage (PAGESIZE - 512)
#define BIOSpage (BIOSjmppage + 256)

// BDOS Pages (depends on TPASIZE for external CCPs)
// ALVaddr is a 256 byte page holding the allocation vector returned by BDOS 27,
// built from the host files each time it is asked for. 0 = no room for it.
#if defined CCP_INTERNAL || defined CCP_DR3
    #define ALVaddr (BIOSjmppage - 256)
    #define BDOSjmppage (BIOSjmppage - 512)
    #define BDOSpage (BDOSjmppage + 16)
#else
    #define BDOSjmppage ((TPASIZE * 1024) - 1024)
    #define BDOSpage (BDOSjmppage + 256)
    #if TPASIZE < 64
        #define ALVaddr (BDOSjmppage + 512)
    #else
        #define ALVaddr 0
    #endif
#endif

#define DPBaddr (BIOSpage + 128) // Address of the Disk Parameter Block (Hardcoded in BIOS)
#define DPHaddr (DPBaddr + 15)   // Address of the Disk Parameter Header

#ifdef ABDOS
    #define SCBaddr (BDOSpage + 480) // Address of the System Control Block
    #define tmpFCB (BDOSpage + 444)  // Address of the temporary FCB
#else
    // The System Control Block occupies the last 100 bytes (offset 9Ch-FFh) of
    // the BDOS entry page, exactly as in a real CP/M 3 resident BDOS. The DR
    // CCP and LOADER rely on this: they take the SCB page from the SCB address
    // and address fields by their page offset. Offset 98h of the same page
    // holds the real BDOS entry point, which the CCP compares with the word at
    // 0006h to find out whether its LOADER RSX is already in memory.
    #define SCBpage BDOSjmppage
    #define SCBaddr (SCBpage + 0x9C) // Address of the System Control Block
    #if defined CCP_INTERNAL || defined CCP_DR3
        // BDOS page: 00h serial, 06h JP, 10h BDOS entry, 13h tmpFCB, 37h BatchFCB,
        // 5Bh CmdFCB and 7Fh trampoline (internal CCP), 90h-FFh SCB area
        #define tmpFCB (BDOSpage + 3) // Address of the temporary FCB
    #else
        #define tmpFCB (BDOSpage + 16) // Address of the temporary FCB
    #endif
#endif

/* Definition of global variables */
static uint8 filename[17];      // Current filename in host filesystem format
static uint8 newname[17];       // New filename in host filesystem format
static uint8 fcbname[13];       // Current filename in CP/M format
static uint8 pattern[13];       // File matching pattern in CP/M format
static uint16 dmaAddr = 0x0080; // Current dmaAddr
static uint8 oDrive = 0;        // Old selected drive
static uint8 cDrive = 0;        // Currently selected drive
static uint8 userCode = 0;      // Current user code
static uint16 roVector = 0;
static uint16 loginVector = 0;
static uint8 allUsers = FALSE;    // true when dr is '?' in BDOS search first
static uint8 allExtents = FALSE;  // true when ex is '?' in BDOS search first
static uint8 currFindUser = 0;    // user number of current directory in BDOS search first on all user numbers
static uint8 blockShift;          // disk allocation block shift
static uint8 blockMask;           // disk allocation block mask
static uint8 extentMask;          // disk extent mask
static uint16 firstBlockAfterDir; // first allocation block after directory
static uint16 numAllocBlocks;     // # of allocation blocks on disk
static uint8 extentsPerDirEntry;  // # of logical (16K) extents in a directory entry
#define logicalExtentBytes (16 * 1024UL)
static uint16 physicalExtentBytes; // # bytes described by 1 directory entry
static uint16 cpuDelayInstructions = CPU_SPEED;

/* Offsets of the System Control Block fields (see _SCBinit) */
enum eSCBOffset {
    SCB_VERSION = 0x05,  // BDOS version number
    SCB_CLPERR = 0x10,   // Program return code (word)
    SCB_CCPDRV = 0x13,   // CCP default drive
    SCB_CCPUSR = 0x14,   // CCP default user
    SCB_CCPFLG1 = 0x17,  // CCP flags 1 (80h = chain, 40h = chain keeps drive/user, 02h = RSX only load)
    SCB_CCPFLG2 = 0x18,  // CCP flags 2 (bits 18h: command search order 0 = COM, 08h = COM,SUB, 10h = SUB,COM)
    SCB_CCPFLG3 = 0x19,  // CCP flags 3 (02h = cold boot already done)
    SCB_CONWIDTH = 0x1A, // Console width (columns - 1)
    SCB_COLUMN = 0x1B,   // Console column
    SCB_CONPAGE = 0x1C,  // Console page length (lines)
    SCB_CIVEC = 0x22,    // CONIN redirection vector (word)
    SCB_COVEC = 0x24,    // CONOUT redirection vector (word)
    SCB_AIVEC = 0x26,    // AUXIN redirection vector (word)
    SCB_AOVEC = 0x28,    // AUXOUT redirection vector (word)
    SCB_LOVEC = 0x2A,    // LIST redirection vector (word)
    SCB_PGMODE = 0x2C,   // Page mode (0 = on, 0FFh = off)
    SCB_PGDEFAULT = 0x2D,// Page mode default
    SCB_CONMODE = 0x33,  // Console mode (word)
    SCB_OUTDELIM = 0x37, // Function 9 output delimiter
    SCB_SCBBASE = 0x3A,  // Address of the SCB (word)
    SCB_DMA = 0x3C,      // Current DMA address (word)
    SCB_DRIVE = 0x3E,    // Current disk
    SCB_INFO = 0x3F,     // BDOS "INFO" (DE of the current call) (word)
    SCB_RESEL = 0x41,    // FCB flag
    SCB_FX = 0x43,       // Current BDOS function number
    SCB_USER = 0x44,     // Current user number
    SCB_DCNT = 0x45,     // Directory entry of the last search (word)
    SCB_SEARCHA = 0x47,  // FCB address of the last search (word)
    SCB_SEARCHL = 0x49,  // Length of the last search
    SCB_MULTICNT = 0x4A, // Multi-sector count
    SCB_ERRMODE = 0x4B,  // BDOS error mode
    SCB_DRVCHAIN = 0x4C, // Drive search chain (4 bytes)
    SCB_TEMPDRV = 0x50,  // Temporary file drive (0 = default, 1 = A:)
    SCB_ERRDRV = 0x51,   // Drive of the last BDOS error
    SCB_BDOSFLGS = 0x57, // BDOS flags (80h = long error messages)
    SCB_DATE = 0x58,     // Date: days since 1978-01-01 (word)
    SCB_HOUR = 0x5A,     // Hour (BCD)
    SCB_MIN = 0x5B,      // Minute (BCD)
    SCB_SEC = 0x5C,      // Second (BCD)
    SCB_COMBASE = 0x5D,  // Common memory base (word, 0 = non banked)
    SCB_ERRJMP = 0x5F,   // JP to the BDOS error routine (3 bytes)
    SCB_MXTPA = 0x62     // Top of the TPA: the address placed at 0006h (word)
};
#define SCB_SIZE 100

/* Difference (in seconds) between the host clock and the clock set via
   BDOS 104 (T_SET). Lets a set time round-trip through BDOS 105 (T_GET). */
static long clockOffset = 0;

/* Program return code, get/set via BDOS 108 (P_CODE). */
static uint16 programRetCode = 0;

/* Console mode word, get/set via BDOS 109 (C_MODE). RunCPM's console layer is
   already raw (no ^S pause, no tab expansion, no ^C termination, no ^P echo),
   so most "disable" bits are effectively always on. Bits 8-9 are honored by
   function 11 (Get console status). */
static uint16 consoleMode = 0;

/* BDOS error mode, set via BDOS 45 (F_ERRMODE). 0FFh = return errors silently,
   0FEh = print and return, anything else = print and terminate (CP/M 3). */
static uint8 errorMode = 0;

/* CP/M 3 extended error code of the current BDOS call (returned in H with
   A = 0FFh), or 0 if none. Set by _error() under CP/M 3. */
static uint8 bdosHwErr = 0;

/* Current BDOS function number, for the CP/M 3 error message */
static uint8 bdosFunc = 0;

// Output delimiter used by BDOS C_WRITESTR (default '$')
static uint8 outputDelimiter = 0x24;
// Number of 128-byte records to transfer at once (set by BDOS F_MULTISEC).
// Only CP/M 3 ever changes this; under CP/M 2.2 it stays 1, so the shared
// read/write loops in disk.h behave exactly like single-record transfers.
static uint8 multiRecordCount = 1; /* default = 1 record */

#define tohex(x) ((x) < 10 ? (x) + 48 : (x) + 87)

/* definition of an autoexec functionality */
static uint8 firstBoot = TRUE;  // True if this is the first boot
#define AUTOEXEC "AUTOEXEC.TXT" // Name of the autoexec file
#define BOOTONLY FALSE          // If TRUE, the autoexec file will only be loaded on the first boot

#if defined(CPM3) && !defined(CCP_DR3)
/* BDOS function 47 (Chain To Program) state: the command line a program
   chained to, to be run by the CCP after the next warm boot */
static uint8 chainCmd[128];
static uint8 chainLoad = 0;
static uint8 chainKeep = 0;  // E = 0FFh: the chained program keeps the current drive/user
static uint8 chainDrive = 0; // Drive at the time of the chain
#endif

static uint32 timer;

#ifdef STREAMIO
    #include <stdio.h>
static FILE *streamInputFile = NULL;
static FILE *streamOutputFile = NULL;
static uint8 streamInputActive = FALSE;
static uint8 consoleOutputActive = TRUE;
#endif

/* Definition of externs to prevent precedence compilation errors */
#ifdef __cplusplus // If building on Arduino
extern "C" {
#endif

#ifndef RAM_FAST
extern uint8 *_RamSysAddr(uint16 address);
extern void _RamWrite(uint16 address, uint8 value);
#endif

extern void _Bdos(void);
extern void _Bios(void);

extern void _HostnameToFCB(uint16 fcbaddr, uint8 *filename);
extern void _HostnameToFCBname(uint8 *from, uint8 *to);
extern void _mockupDirEntry(uint8 mode);
extern uint8 match(uint8 *fcbname, uint8 *pattern);

extern void _puts(const char *str);

#ifdef __cplusplus // If building on Arduino
}
#endif

#endif
