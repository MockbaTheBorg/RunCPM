#ifndef ABSTRACT_H
#define ABSTRACT_H

#include <ctype.h>
#include <errno.h>
#include <libgen.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

/* Only the prototypes of exec.library, where Debug() is renamed as it clashes
   with a variable of the CPU emulation */
#define Debug ExecDebug
#include <clib/exec_protos.h>
#undef Debug
#include <dos/dostags.h>
#include <exec/semaphores.h>
#include <proto/dos.h>

/* Shorter clock estimation at startup, about 80000 Z80 instructions */
#define CLOCKTEST_OUTER 20
#define CLOCKTEST_INNER 1000

#define millis() ((uint32)clock()) // CLOCKS_PER_SEC is 1000 in libnix

#define HostOS 0x08

#ifndef PROCESS_ENTRY
    #define PROCESS_ENTRY // see amiga_ram.h
#endif

/* Version string for the Version command, with the date as DD.MM.YYYY */
#ifndef BUILDDATE
    #define BUILDDATE "01.01.1978"
#endif
__attribute__((used)) static const char _versionString[] = "$VER: RunCPM " VERSION " (" BUILDDATE ")";

/* The shell gives programs 4 KB of stack by default, too little for RunCPM. libnix
   switches to a stack of this size at startup if __stkinit is linked in */
unsigned long __stack = 65536;
extern void __stkinit(void);
__attribute__((used)) static void (*const _stackSwap)(void) = __stkinit;

/* libnix calls this to end the program after ^C. Here ^C is for the CP/M program */
void __chkabort(void) {
}

/* Externals for abstracted functions need to go here */
static FILE *_sys_fopen_r(uint8 *fname);
int _sys_fseek(FILE *file, long delta, int origin);
long _sys_ftell(FILE *file);
long _sys_fread(void *buffer, long size, long count, FILE *file);
int _sys_fflush(FILE *file);
int _sys_fclose(FILE *file);

/* Memory abstraction functions */
/*===============================================================================*/
static uint16 _RamLoad(uint8 *fname, uint16 address, uint16 maxsize) {
    long l;
    FILE *file = _sys_fopen_r(fname);
    _sys_fseek(file, 0, SEEK_END);
    l = _sys_ftell(file);
    if (maxsize && l > maxsize)
        l = maxsize;
    _sys_fseek(file, 0, SEEK_SET);
    _sys_fread(_RamSysAddr(address), 1, l, file); // (todo) This can overwrite past RAM space

    _sys_fclose(file);
    return (uint16)l;
}

/* Filesystem (disk) abstraction functions */
/*===============================================================================*/
#define FOLDERCHAR '/'
#define FILEBASE "" // AmigaDOS has no name for the current directory

typedef struct {
    uint8 dr;
    uint8 fn[8];
    uint8 tp[3];
    uint8 ex, s1, s2, rc;
    uint8 al[16];
    uint8 cr, r0, r1, r2;
} CPM_FCB;

typedef struct {
    uint8 dr;
    uint8 fn[8];
    uint8 tp[3];
    uint8 ex, s1, s2, rc;
    uint8 al[16];
} CPM_DIRENTRY;

/* Filled by _sys_examine. DOS needs it longword aligned */
static struct FileInfoBlock _fib __attribute__((aligned(4)));

// Gets the directory entry of a file or folder into _fib. Returns FALSE if not found
static uint8 _sys_examine(uint8 *fname) {
    uint8 result = FALSE;
    BPTR lock = Lock((STRPTR)fname, ACCESS_READ);

    if (lock) {
        result = Examine(lock, &_fib) ? TRUE : FALSE;
        UnLock(lock);
    }
    return (result);
}

static uint8 _sys_exists(uint8 *fname) {
    return (_sys_examine(fname));
}

static FILE *_sys_fopen_r(uint8 *fname) {
    return (fopen((const char *)fname, "rb"));
}

static FILE *_sys_fopen_rw(uint8 *fname) {
    return (fopen((const char *)fname, "r+b"));
}

static FILE *_sys_fopen_w(uint8 *fname) {
    // A file opened with MODE_NEWFILE is locked exclusively. Only create it that
    // way and reopen it shared, so lst.txt and pun.txt can be read while in use
    BPTR file = Open((STRPTR)fname, MODE_NEWFILE);
    FILE *stream;

    if (!file)
        return (NULL);
    Close(file);
    stream = _sys_fopen_rw(fname);
    if (stream)
        setvbuf(stream, NULL, _IOFBF, 4096); // as on Posix, the default may be a lot more
    return (stream);
}

__attribute__((unused)) static FILE *_sys_fopen_a(uint8 *fname) {
    return (fopen((const char *)fname, "a"));
}

int _sys_fseek(FILE *file, long delta, int origin) {
    return (fseek(file, delta, origin));
}

long _sys_ftell(FILE *file) {
    return (ftell(file));
}

long _sys_fread(void *buffer, long size, long count, FILE *file) {
    return (fread(buffer, size, count, file));
}

__attribute__((unused)) static long _sys_fwrite(const void *buffer, long size, long count, FILE *file) {
    return (fwrite(buffer, size, count, file));
}

static int _sys_fputc(int ch, FILE *file) {
    return (fputc(ch, file));
}

__attribute__((unused)) static int _sys_feof(FILE *file) {
    return (feof(file));
}

int _sys_fflush(FILE *file) {
    return (fflush(file));
}

int _sys_fclose(FILE *file) {
    return (fclose(file));
}

static int _sys_remove(uint8 *fname) {
    return (DeleteFile((STRPTR)fname) ? 0 : -1);
}

static int _sys_rename(uint8 *name1, uint8 *name2) {
    if (!strcasecmp((char *)name1, (char *)name2))
        return (_sys_exists(name1) ? 0 : -1);
    if (Rename((STRPTR)name1, (STRPTR)name2))
        return (0);
    // Unlike rename(), DOS doesn't replace an existing file
    if (IoErr() != ERROR_OBJECT_EXISTS || !_sys_exists(name1) || !DeleteFile((STRPTR)name2))
        return (-1);
    return (Rename((STRPTR)name1, (STRPTR)name2) ? 0 : -1);
}

static int _sys_select(uint8 *disk) {
    return (_sys_examine(disk) && _fib.fib_DirEntryType > 0);
}

static long _sys_filesize(uint8 *fname) {
    if (!_sys_examine(fname) || _fib.fib_DirEntryType > 0)
        return (-1);
    return (_fib.fib_Size);
}

/* Moves to a position in an open file. DOS can't seek past the end of a file, so
   with extend set the gap is filled with zeros, else -1 is returned there */
static int _sys_seekto(BPTR file, long fpos, uint8 extend) {
    static const uint8 zeros[512] = {0};
    long size, len;

    // The second Seek returns the position before, which is the file size
    if (Seek(file, 0, OFFSET_END) == -1 || (size = Seek(file, 0, OFFSET_CURRENT)) == -1)
        return (-1);
    if (fpos <= size)
        return (Seek(file, fpos, OFFSET_BEGINNING) == -1 ? -1 : 0);
    if (!extend)
        return (-1);
    while (size < fpos) {
        len = fpos - size > (long)sizeof(zeros) ? (long)sizeof(zeros) : fpos - size;
        if (Write(file, (APTR)zeros, len) != len)
            return (-1);
        size += len;
    }
    return (0);
}

// Sets the size of a file. Returns 0 on success
static int _sys_setsize(uint8 *fname, long length) {
    int result = -1;
    BPTR file = Open((STRPTR)fname, MODE_OLDFILE);

    if (file) {
        if (!_sys_seekto(file, length, TRUE) && SetFileSize(file, length, OFFSET_BEGINNING) == length)
            result = 0;
        Close(file);
    }
    return (result);
}

static int _sys_openfile(uint8 *fname) {
    return (_sys_filesize(fname) >= 0);
}

#ifdef CPM3
// Returns the host file modification time (seconds since the Unix epoch), or 0 if not found
unsigned long _sys_filemtime(uint8 *filename) {
    struct tm stamp;

    if (!_sys_examine(filename))
        return (0);
    // DOS counts days since 1978-01-01, minutes and 1/50 seconds in local time
    memset(&stamp, 0, sizeof(stamp));
    stamp.tm_year = 78;
    stamp.tm_mday = 1 + _fib.fib_Date.ds_Days;
    stamp.tm_min = _fib.fib_Date.ds_Minute;
    stamp.tm_sec = _fib.fib_Date.ds_Tick / TICKS_PER_SECOND;
    stamp.tm_isdst = -1;
    return ((unsigned long)mktime(&stamp));
}

// Returns 1 if the host file is read-only (no write permission), 0 otherwise
uint8 _sys_isreadonly(uint8 *filename) {
    return (!_sys_examine(filename) || (_fib.fib_Protection & FIBF_WRITE) ? 1 : 0);
}

// Truncates the host file to 'length' bytes. Returns 0 on success.
int _sys_truncate(uint8 *filename, long length) {
    return (_sys_setsize(filename, length));
}
#endif

static int _sys_makefile(uint8 *fname) {
    BPTR file = Open((STRPTR)fname, MODE_READWRITE); // creates the file if needed

    if (file)
        Close(file);
    return (file != 0);
}

static void _foundDeleted(uint8 *fname);

static int _sys_deletefile(uint8 *fname) {
    if (_sys_remove(fname))
        return (FALSE);
    _foundDeleted(fname);
    return (TRUE);
}

static int _sys_renamefile(uint8 *fname, uint8 *nname) {
    return (!_sys_rename(&fname[0], &nname[0]));
}

#ifdef DEBUGLOG
void _sys_logbuffer(uint8 *buffer) {
    FILE *file;
    #ifdef CONSOLELOG
    puts((char *)buffer);
    #else
    uint8 s = 0;
    while (*(buffer + s)) // Computes buffer size
        ++s;
    file = _sys_fopen_a((uint8 *)LogName);
    _sys_fwrite(buffer, 1, s, file);
    _sys_fclose(file);
    #endif
}
#endif

// Reads a record to the current DMA address. Returns a BDOS return code
static uint8 _sys_readrecord(uint8 *fname, long fpos) {
    uint8 result = 0x01; // reading unwritten data
    uint8 dmabuf[BlkSZ];
    long bytesread;
    uint8 i;

    BPTR file = Open((STRPTR)fname, MODE_OLDFILE);
    if (!file)
        return (0x10);
    if (!_sys_seekto(file, fpos, FALSE)) {
        bytesread = Read(file, dmabuf, BlkSZ);
        if (bytesread > 0) {
            for (i = 0; i < BlkSZ; ++i)
                _RamWrite(dmaAddr + i, i < bytesread ? dmabuf[i] : 0x1a);
            result = 0x00;
        }
    }
    Close(file);
    return (result);
}

// Writes the record at the current DMA address. Returns a BDOS return code
static uint8 _sys_writerecord(uint8 *fname, long fpos) {
    uint8 result = 0xff;

    BPTR file = Open((STRPTR)fname, MODE_OLDFILE);
    if (!file)
        return (0x10);
    if (!_sys_seekto(file, fpos, TRUE) && Write(file, _RamSysAddr(dmaAddr), BlkSZ) == BlkSZ)
        result = 0x00;
    else if (IoErr() == ERROR_WRITE_PROTECTED || IoErr() == ERROR_DISK_WRITE_PROTECTED)
        result = 0x10; // Open doesn't check if the file can be written to
    Close(file);
    return (result);
}

static uint8 _sys_readseq(uint8 *fname, long fpos) {
    return (_sys_readrecord(fname, fpos));
}

static uint8 _sys_writeseq(uint8 *fname, long fpos) {
    return (_sys_writerecord(fname, fpos));
}

static uint8 _sys_readrand(uint8 *fname, long fpos) {
    return (_sys_readrecord(fname, fpos));
}

static uint8 _sys_writerand(uint8 *fname, long fpos) {
    return (_sys_writerecord(fname, fpos));
}

static uint8 _Truncate(char *fn, uint8 rc) {
    return (_sys_setsize((uint8 *)fn, rc * BlkSZ) ? 0xff : 0x00);
}

// Creates a folder. Returns FALSE if it can't be created or already exists
static uint8 _sys_makedir(uint8 *path) {
    BPTR lock = CreateDir((STRPTR)path);

    if (lock)
        UnLock(lock);
    return (lock ? TRUE : FALSE);
}

static void _MakeUserDir(void) {
    uint8 dFolder = cDrive + 'A';
    uint8 uFolder = toupper(tohex(userCode));
    uint8 path[4] = {dFolder, FOLDERCHAR, uFolder, 0};

    _sys_makedir(path);
}

static uint8 _sys_makedisk(uint8 drive) {
    if (drive < 1 || drive > 16)
        return (0xff);

    uint8 path[4] = {drive + '@', 0, '0', 0};
    if (!_sys_makedir(path))
        return (0xfe);
    path[1] = FOLDERCHAR;
    _sys_makedir(path);
    return (0);
}

static char findNextDirName[128];
static uint16 fileRecords = 0;
static uint16 fileExtents = 0;
static uint16 fileExtentsUsed = 0;
static uint16 firstFreeAllocBlock;

/* Files found by a search, in the order they are returned */
typedef struct {
    uint32 size;
    uint8 user;    // User area as folder name, '0'-'F'
    char name[13]; // NAME.EXT in upper case
} FOUND_FILE;

static FOUND_FILE *foundFiles = NULL;
static int foundMax = 0;   // Allocated entries
static int foundCount = 0; // Used entries
static int foundPos = 0;   // Next entry to return
static uint8 foundName[17]; // Name searched for
static uint8 foundResume = FALSE; // The file returned last was just deleted

// Adds a file to the search result if its name is valid in CP/M and matches
static void _foundAdd(const struct FileInfoBlock *fib, uint8 user) {
    const char *name = (const char *)fib->fib_FileName;
    const char *dot = strchr(name, '.');
    int base = dot ? (int)(dot - name) : (int)strlen(name);
    FOUND_FILE *f;
    uint8 cpmname[13];
    int i;

    if (fib->fib_DirEntryType >= 0)
        return; // not a file
    if (base < 1 || base > 8 || (dot && strlen(dot + 1) > 3))
        return; // does not fit 8.3
    _HostnameToFCBname((uint8 *)name, cpmname);
    if (!match(cpmname, pattern))
        return;
    if (foundCount == foundMax) {
        f = (FOUND_FILE *)realloc(foundFiles, (foundMax + 64) * sizeof(FOUND_FILE));
        if (!f)
            return;
        foundFiles = f;
        foundMax += 64;
    }
    f = &foundFiles[foundCount++];
    f->size = fib->fib_Size;
    f->user = user;
    for (i = 0; name[i]; ++i)
        f->name[i] = toupper((uint8)name[i]);
    f->name[i] = 0;
}

static int _foundCompare(const void *a, const void *b) {
    const FOUND_FILE *fa = (const FOUND_FILE *)a;
    const FOUND_FILE *fb = (const FOUND_FILE *)b;

    return (fa->user != fb->user ? fa->user - fb->user : strcmp(fa->name, fb->name));
}

// Reads the files matching the pattern from one user area folder of the drive
static void _foundScan(uint8 user, struct FileInfoBlock *fib) {
    char dir[4] = {filename[0], FOLDERCHAR, user, 0};
    BPTR lock = Lock((STRPTR)dir, ACCESS_READ);

    if (!lock)
        return;
    if (Examine(lock, fib) && fib->fib_DirEntryType > 0) {
        while (ExNext(lock, fib))
            _foundAdd(fib, user);
    }
    UnLock(lock);
}

// Called after a file was deleted. To delete all files matching a pattern, the
// BDOS repeats the search after every file. If it was the file returned last,
// the next search for the same name goes on with the remaining files.
static void _foundDeleted(uint8 *fname) {
    const FOUND_FILE *f = &foundFiles[foundPos - 1];

    foundResume = foundPos > 0 && fname[0] == foundName[0] && fname[2] == f->user &&
                  !strcmp((char *)&fname[4], f->name);
}

// Collects all the files for a search. The directory is read only once, so
// files may be created or deleted between the calls of _findnext.
static void _foundCollect(void) {
    static const char users[] = "0123456789ABCDEF";
    struct FileInfoBlock *fib = (struct FileInfoBlock *)AllocDosObject(DOS_FIB, NULL);
    const char *u;
    BPTR lock;

    foundCount = 0;
    foundPos = 0;
    strcpy((char *)foundName, (char *)filename);
    if (!fib)
        return;
    if (allUsers) {
        for (u = users; *u; ++u)
            _foundScan(*u, fib);
    } else if (strchr(users, filename[2])) {
        if (strchr((char *)pattern, '?')) {
            _foundScan(filename[2], fib);
        } else if (!strchr((char *)filename, ':')) { // a ':' would make it a volume name
            // A single file: no need to read the whole directory
            lock = Lock((STRPTR)filename, ACCESS_READ);
            if (lock) {
                if (Examine(lock, fib))
                    _foundAdd(fib, filename[2]);
                UnLock(lock);
            }
        }
    }
    FreeDosObject(DOS_FIB, fib);
    if (foundCount > 1)
        qsort(foundFiles, foundCount, sizeof(FOUND_FILE), _foundCompare);
}

static uint8 _findnext(uint8 isdir) {
    uint8 result = 0xff;
    uint32 bytes;

    if (allExtents && fileRecords) {
        // _SearchFirst was called with '?' in the FCB's EX field, so
        // we need to return all file extents.
        // The last found file was large enough that in CP/M it would
        // have another directory entry, so mock up the next entry
        // for the file.
        _mockupDirEntry(1);
        result = 0;
    } else {
        // Either we're only interested in the first directory entry
        // for each file, or the previously found file has had the
        // required number of dierctory entries returned already.
        if (foundPos < foundCount) {
            FOUND_FILE *f = &foundFiles[foundPos++];
            char *shortName = &findNextDirName[strlen(FILEBASE)];

            sprintf(findNextDirName, FILEBASE "%c%c%c%c%s", filename[0], FOLDERCHAR, f->user, FOLDERCHAR, f->name);
            _HostnameToFCBname((uint8 *)shortName, fcbname);
            if (allUsers)
                currFindUser = isdigit(f->user) ? f->user - '0' : f->user - 'A' + 10;
            if (isdir) {
                // account for host files that aren't multiples of the block size
                // by rounding their bytes up to the next multiple of blocks
                bytes = f->size;
                if (bytes & (BlkSZ - 1))
                    bytes = (bytes & ~(BlkSZ - 1)) + BlkSZ;
                // calculate the number of 128 byte records and 16K
                // extents for this file. _mockupDirEntry will use
                // these values to populate the returned directory
                // entry, and decrement the # of records and extents
                // left to process in the file.
                fileRecords = bytes / BlkSZ;
                fileExtents = fileRecords / BlkEX + ((fileRecords & (BlkEX - 1)) ? 1 : 0);
                fileExtentsUsed = 0;
                firstFreeAllocBlock = firstBlockAfterDir;
                _mockupDirEntry(1);
            } else {
                fileRecords = 0;
                fileExtents = 0;
                fileExtentsUsed = 0;
                firstFreeAllocBlock = firstBlockAfterDir;
            }
            _RamWrite(tmpFCB, filename[0] - '@');
            _HostnameToFCB(tmpFCB, (uint8 *)shortName);
            result = 0x00;
        }
    }
    return (result);
}

static uint8 _findfirst(uint8 isdir) {
    _HostnameToFCBname(filename, pattern);
    if (!foundResume || allUsers || strcmp((char *)foundName, (char *)filename))
        _foundCollect();
    foundResume = FALSE;
    fileRecords = 0;
    fileExtents = 0;
    fileExtentsUsed = 0;
    return (_findnext(isdir));
}

static uint8 _findnextallusers(uint8 isdir) {
    return _findnext(isdir);
}

static uint8 _findfirstallusers(uint8 isdir) {
    strcpy((char *)pattern, "???????????");
    _foundCollect();
    foundResume = FALSE;
    fileRecords = 0;
    fileExtents = 0;
    fileExtentsUsed = 0;
    return (_findnextallusers(isdir));
}

/* Hardware abstraction functions */
/*===============================================================================*/
static APTR _oldWindowPtr;

static void _HardwareExit(void) {
    ((struct Process *)FindTask(NULL))->pr_WindowPtr = _oldWindowPtr;
}

static void _HardwareInit(void) {
    struct Process *process = (struct Process *)FindTask(NULL);

    // Let DOS return errors instead of opening requesters such as "Please insert
    // volume", which a ':' in a CP/M file name would cause
    _oldWindowPtr = process->pr_WindowPtr;
    process->pr_WindowPtr = (APTR)-1;
    atexit(_HardwareExit); // the shell goes on with the same process
}

static void _HardwareOut(const uint32 Port, const uint32 Value) {
    (void)Port;
    (void)Value;
}

static uint32 _HardwareIn(const uint32 Port) {
    (void)Port;
    return 0;
}

/* Host initialization functions */
/*===============================================================================*/

#ifdef STREAMIO
static void _file_failure_exit(char *argv[], char *fmt, char *filename) {
    fprintf(stderr, "%s: ", argv[0]);
    fprintf(stderr, fmt, filename);
    if (errno) {
        fprintf(stderr, ": %s", strerror(errno));
    }
    fprintf(stderr, "\n");
    exit(EXIT_FAILURE);
}

static void _usage(char *argv[]) {
    fprintf(stderr,
            "RunCPM - an emulator to run CP/M programs on modern hosts\n"
            "usage: %s [-i input_file] [-o output_file] [-s]\n",
            argv[0]);
    fprintf(stderr,
            "  -i input_file: console input will be read from the file "
            "with the\ngiven name. "
            "After input file's EOF, further console input\nwill be read "
            "from the keyboard.\n");
    fprintf(stderr,
            "  -o output_file: console output will be written to the file "
            "with the\ngiven name, in addition to the screen.\n");
    fprintf(stderr,
            "  -s: console input and output is connected directly to "
            "stdin and stdout.\nSince on Posix keyboard input is read from "
            "stdin, switching from\nstdin to keyboard on stdin EOF is a "
            "no-op. Therefore stdin EOF is an\nerror condition on Posix in "
            "this case.\n");
}

static void _fail_if_stdin_from_tty(char *argv[]) {
    if (IsInteractive(Input())) {
        _file_failure_exit(argv,
                           "option -s is illegal when stdin comes from %s",
                           "tty");
    }
}

static void _parse_options(int argc, char *argv[]) {
    int c;
    int errflg = 0;
    while ((c = getopt(argc, argv, ":i:o:s")) != -1) {
        switch (c) {
        case 'i':
            streamInputFile = fopen(optarg, "r");
            if (NULL == streamInputFile) {
                _file_failure_exit(argv,
                                   "error opening console input file %s", optarg);
            }
            streamInputActive = TRUE;
            break;
        case 'o':
            streamOutputFile = fopen(optarg, "w");
            if (NULL == streamOutputFile) {
                _file_failure_exit(argv,
                                   "error opening console output file %s", optarg);
            }
            break;
        case 's':
            _fail_if_stdin_from_tty(argv);
            streamInputFile = stdin;
            streamOutputFile = stdout;
            streamInputActive = TRUE;
            consoleOutputActive = FALSE;
            break;
        case ':': /* -i or -o without operand */
            fprintf(stderr,
                    "Option -%c requires an operand\n", optopt);
            errflg++;
            break;
        case '?':
            fprintf(stderr,
                    "Unrecognized option: '-%c'\n", optopt);
            errflg++;
        }
    }
    if (errflg || optind != argc) {
        _usage(argv);
        exit(EXIT_FAILURE);
    }
}
#endif

#ifdef STREAMIO
void _host_init(int argc, char *argv[]) {
    _parse_options(argc, argv);
    if (chdir(dirname(argv[0]))) {
        _file_failure_exit(argv, "error performing chdir(%s)",
                           dirname(argv[0]));
    }
}
#endif

/* Console abstraction functions */
/*===============================================================================*/

/* The console is the shell window RunCPM was started from, switched to raw mode.
   Input and output may also be redirected to files. */
static BPTR _conIn, _conOut;
static uint8 _conInteractive; // Input comes from a console, not from a file
static uint8 _conRaw[64];     // Characters as read from the console
static int _conRawPos = 0, _conRawLen = 0;
static int _conKey = -1;      // Next key for the CP/M program, -1 = none yet

/* Each Write() takes long, no matter how little it prints. So the output is collected
   in a ring buffer, and a second process prints it 20 ms later at the latest. This also
   works if the CP/M program prints something and then computes for a long time. */
#define CON_BUFFER 512
static uint8 _conBuffer[CON_BUFFER];
static volatile uint16 _conHead = 0, _conTail = 0; // Next position to fill, to print
static struct SignalSemaphore _conLock;            // Held while printing
static struct Process *_conWriter = NULL;          // NULL = print without delay
static struct Task *_conOwner;
static volatile uint8 _conWake = FALSE; // The writer was told about new output
static volatile uint8 _conStop = FALSE, _conStopped = FALSE;

/* Prints what is in the buffer at the moment. Called by both processes */
static void _conFlush(void) {
    uint16 head, tail;

    ObtainSemaphore(&_conLock);
    head = _conHead;
    tail = _conTail;
    if (tail > head) {
        Write(_conOut, _conBuffer + tail, CON_BUFFER - tail);
        _conTail = tail = 0;
    }
    if (tail < head) {
        Write(_conOut, _conBuffer + tail, head - tail);
        _conTail = head;
    }
    ReleaseSemaphore(&_conLock);
}

/* Main function of the writer process. The signal may also come from the console, as
   it is the one for ^F: only the variables count */
static void PROCESS_ENTRY _conWriterMain(void) {
    while (!_conStop) {
        Wait(SIGBREAKF_CTRL_F);
        if (_conWake && !_conStop) {
            Delay(1);
            _conWake = FALSE;
            _conFlush();
        }
    }
    Forbid(); // until this process is gone, then RunCPM may be unloaded
    _conStopped = TRUE;
    Signal(_conOwner, SIGBREAKF_CTRL_F);
}

static void _console_reset(void);

static void _console_init(void) {
    _conIn = Input();
    _conOut = Output();
    _conInteractive = IsInteractive(_conIn) ? TRUE : FALSE;

    _conOwner = FindTask(NULL);
    InitSemaphore(&_conLock);
    _conWriter = CreateNewProcTags(NP_Entry, (ULONG)_conWriterMain, NP_Name, (ULONG) "RunCPM console",
                                   NP_Priority, _conOwner->tc_Node.ln_Pri + 1, NP_StackSize, 4096,
                                   NP_WindowPtr, -1, NP_CopyVars, FALSE, TAG_DONE);
    atexit(_console_reset); // the writer must not outlive RunCPM

    if (_conInteractive)
        SetMode(_conIn, 1);
}

/* Output is still possible afterwards, but without the buffer */
static void _console_reset(void) {
    if (_conWriter) {
        _conStop = TRUE;
        Signal(&_conWriter->pr_Task, SIGBREAKF_CTRL_F);
        while (!_conStopped)
            Wait(SIGBREAKF_CTRL_F);
        _conWriter = NULL;
    }
    _conFlush();
    if (_conInteractive)
        SetMode(_conIn, 0);
}

#ifdef STREAMIO
extern void _streamioReset(void);

static void _abort_if_kbd_eof() {
    // On Posix, if !streamInputActive && streamInputFile == stdin,
    // this means EOF on stdin. Assuming that stdin is connected to a
    // file or pipe, further reading from stdin won't read from the
    // keyboard but just continue to yield EOF.
    // On Windows, this problem doesn't exist because of the separate
    // conio.h.
    if (!streamInputActive && streamInputFile == stdin) {
        _puts("\nEOF on console input from stdin\n");
        _console_reset();
        _streamioReset();
        exit(EXIT_FAILURE);
    }
}
#endif

/* Returns the next raw character, or -1 if none arrives in time (in microseconds,
   negative = wait forever). Ends RunCPM if the window was closed, or if a program
   waits for input when a redirected file is used up. */
static int _conReadRaw(long timeout) {
    if (_conRawPos >= _conRawLen) {
        if (timeout >= 0 && _conInteractive && !WaitForChar(_conIn, timeout))
            return -1;
        if (_conInteractive)
            _conFlush();
        _conRawPos = 0;
        _conRawLen = Read(_conIn, _conRaw, sizeof(_conRaw));
        if (_conRawLen <= 0) {
            if (timeout >= 0 && !_conInteractive)
                return -1; // only checking for a key, the program may go on
            _console_reset();
            exit(EXIT_SUCCESS);
        }
    }
    return _conRaw[_conRawPos++];
}

/* Makes sure that _conKey holds a key, waiting for one if asked to. Special keys
   arrive as CSI sequences: the cursor keys are translated to the WordStar keys
   ^E ^X ^D ^S, all others are dropped. The close gadget of the window arrives as the
   sequence CSI 11;...| and ends RunCPM. */
static int _conFetchKey(uint8 wait) {
    static const uint8 cursorKeys[4] = {0x05, 0x18, 0x04, 0x13}; // up, down, right, left
    int ch, params, event;

    while (_conKey < 0) {
        ch = _conReadRaw(wait ? -1 : 0);
        if (ch < 0)
            return FALSE;
        if (ch != 0x9B || !_conInteractive) {
            _conKey = ch;
            break;
        }
        params = event = 0;
        while ((ch = _conReadRaw(100000)) >= 0 && (ch < 0x40 || ch > 0x7E))
            if (++params <= 2)
                event = event * 10 + ch - '0';
        if (ch == '|' && event == 11) {
            _console_reset();
            exit(EXIT_SUCCESS);
        }
        if (!params && ch >= 'A' && ch <= 'D')
            _conKey = cursorKeys[ch - 'A'];
    }
    return TRUE;
}

static int _kbhit(void) {
    return _conFetchKey(FALSE);
}

static uint8 _getch(void) {
    uint8 ch;

    _conFetchKey(TRUE);
    ch = (uint8)_conKey;
    _conKey = -1;
    return ch;
}

static void _putch(uint8 ch) {
    uint16 next = (_conHead + 1) % CON_BUFFER;

    if (next == _conTail)
        _conFlush();
    _conBuffer[_conHead] = ch;
    _conHead = next;
    if (!_conWriter) {
        _conFlush();
    } else if (!_conWake) {
        _conWake = TRUE;
        Signal(&_conWriter->pr_Task, SIGBREAKF_CTRL_F);
    }
}

static uint8 _getche(void) {
    uint8 ch = _getch();

    _putch(ch);

    return ch;
}

static void _clrscr(void) {
    const char *clear = "\x1b[H\x1b[J"; // Cursor home, clear to the end of the window

    if (IsInteractive(_conOut))
        while (*clear)
            _putch(*clear++);
}
#endif
