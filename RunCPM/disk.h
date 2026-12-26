#ifndef DISK_H
#define DISK_H

/* see main.c for definition */

#ifdef __linux__
    #include <sys/stat.h>
#endif

#ifdef __DJGPP__
    #include <dirent.h>
#endif

/*
Disk errors (numbered as the CP/M 3 extended error codes returned in H)
*/
#define errDISKIO 1
#define errWRITEPROT 2
#define errROFILE 3
#define errSELECT 4

#define RW (roVector & (1 << cDrive))

#ifdef CPM3
// Reports a BDOS error the CP/M 3 way. The error code is returned in H (with
// A = 0FFh) unless the error mode (BDOS 45) is the default, in which case the
// message is printed and the program terminated. Error mode 0FEh prints the
// message and returns, 0FFh returns silently.
static void _error3(uint8 error, uint8 drive) {
    bdosHwErr = error;
    #ifndef ABDOS
    _RamWrite(SCBaddr + SCB_ERRDRV, drive);
    #endif
    if (errorMode != 0xFF) {
        _puts("\r\nCP/M Error On ");
        _putcon('A' + drive);
        _puts(": ");
        switch (error) {
            case errWRITEPROT:
                _puts("Read/Only Disk");
                break;
            case errROFILE:
                _puts("Read/Only File");
                break;
            case errSELECT:
                _puts("Invalid Drive");
                break;
            default:
                _puts("Disk I/O");
                break;
        }
    #ifndef ABDOS
        if (_RamRead(SCBaddr + SCB_BDOSFLGS) & 0x80) { // Long error message
            uint16 fcb = DE;
            uint8 i, c;
            _puts("\r\nBDOS Function = ");
            _putdec(bdosFunc);
            if ((bdosFunc >= 15 && bdosFunc <= 23) || bdosFunc == 30 ||    // FCB based functions
                (bdosFunc >= 33 && bdosFunc <= 36) || bdosFunc == 40 ||
                bdosFunc == 99 || bdosFunc == 100 || bdosFunc == 102 || bdosFunc == 103) {
                _puts(" File = ");
                for (i = 1; i < 12; ++i) {
                    if (i == 9)
                        _putcon('.');
                    c = _RamRead(fcb + i) & 0x7F;
                    _putcon(c);
                }
            }
        }
    #endif
        _puts("\r\n");
    }
    if (errorMode < 0xFE) {
        // Default error mode: terminate the program, as the BDOS does via a warm boot
    #ifndef ABDOS
        _RamWrite16(SCBaddr + SCB_CLPERR, 0xFFFD);
    #endif
        programRetCode = 0xFFFD;
        Status = STATUS_RESTART;
    }
}
#endif // ifdef CPM3

// Prints out a BDOS error
static void _error(uint8 error) {
#ifdef CPM3
    _error3(error, cDrive);
#else
    _puts("\r\nBdos Err on ");
    _putcon('A' + cDrive);
    _puts(": ");
    switch (error) {
        case errWRITEPROT:
            _puts("R/O");
            break;
        case errSELECT:
            _puts("Select");
            break;
        default:
            _puts("\r\nCP/M ERR");
            break;
    }
    Status = _getcon();
    _puts("\r\n");
    cDrive = oDrive = _RamRead(DSKByte) & 0x0f;
    Status = STATUS_RESTART;
#endif
}

// Selects the disk to be used by the next disk function
static int _SelectDisk(uint8 dr) {
    uint8 result = 0xff;
    uint8 disk[2] = {'A', 0};

    if (!dr || dr == '?') {
        dr = cDrive; // This will set dr to defDisk in case no disk is passed
    } else {
        --dr; // Called from BDOS, set dr back to 0=A: format
    }

    disk[0] += dr;
    if (_sys_select(&disk[0])) {
        loginVector = loginVector | (1 << (disk[0] - 'A'));
        result = 0x00;
    } else {
#ifdef CPM3
        _error3(errSELECT, dr);
#else
        cDrive = oDrive = dr;
        _error(errSELECT);
#endif
    }

    return (result);
}

// Checks if a FCB names the submit job file, $$$.SUB. Some CCPs use a lower case type, so case is ignored
static uint8 _isBatch(CPM_FCB *F) {
    static const char name[] = "$$$     SUB";
    uint8 i;

    for (i = 0; i < 11; ++i) {
        if (toupper((i < 8 ? F->fn[i] : F->tp[i - 8]) & 0x7F) != name[i])
            return (FALSE);
    }
    return (TRUE);
}

#ifdef CPM3
// The CP/M 3 BDOS flags in the SCB that a file starting with $ got a directory entry
// The CP/M 3 CCP only looks for $$$.SUB when this flag is set
static void _FlagSUB(CPM_FCB *F) {
    if ((F->fn[0] & 0x7F) == '$')
        _RamWrite(SCBaddr + SCB_CCPFLG1, _RamRead(SCBaddr + SCB_CCPFLG1) | 0x01);
}
#endif

// Converts a FCB entry onto a host OS filename string
// $$$.SUB is always kept on drive A: user 0, whatever the drive and user asked for. SUBMIT and the
// CCPs do not agree on where it lives, so this makes any SUBMIT work with any CCP from anywhere
static uint8 _FCBtoHostname(uint16 fcbaddr, uint8 *fullname) {
    uint8 addDot = TRUE;
    CPM_FCB *F = (CPM_FCB *)_RamSysAddr(fcbaddr);
    uint8 batch = _isBatch(F);
    uint8 i = 0;
    uint8 unique = TRUE;
    uint8 c;

    if (F->dr && F->dr != '?') {
        *(fullname++) = (F->dr - 1) + 'A';
    } else {
        *(fullname++) = cDrive + 'A';
    }
    if (batch)
        fullname[-1] = 'A';
    *(fullname++) = FOLDERCHAR;

    *(fullname++) = batch ? '0' : toupper(tohex(userCode));
    *(fullname++) = FOLDERCHAR;

    if (F->dr != '?') {
        // Blanks are FCB padding, so they are normally dropped. With SPACEINNAME
        // only the trailing ones are padding - a blank followed by a non-blank is
        // part of the name and is kept. lastFN/lastTP are one past the last
        // non-blank, and stay at 0 when the option is off, which drops every blank.
        uint8 lastFN = 0, lastTP = 0;
#ifdef SPACEINNAME
        for (i = 0; i < 8; ++i) {
            if ((F->fn[i] & 0x7F) > 32)
                lastFN = i + 1;
        }
        for (i = 0; i < 3; ++i) {
            if ((F->tp[i] & 0x7F) > 32)
                lastTP = i + 1;
        }
#endif
        i = 0;
        while (i < 8) {
            c = F->fn[i] & 0x7F;
#ifdef NOSLASH
            if (c == '/')
                c = '_';
#endif
            if (c > 32 || i < lastFN)
                *(fullname++) = toupper(c);
            if (c == '?')
                unique = FALSE;
            ++i;
        }
        i = 0;
        while (i < 3) {
            c = F->tp[i] & 0x7F;
            if (c > 32 || i < lastTP) {
                if (addDot) {
                    addDot = FALSE;
                    *(fullname++) = '.'; // Only add the dot if there's an extension
                }
#ifdef NOSLASH
                if (c == '/')
                    c = '_';
#endif
                *(fullname++) = toupper(c);
            }
            if (c == '?')
                unique = FALSE;
            ++i;
        }
    } else {
        for (i = 0; i < 8; ++i)
            *(fullname++) = '?';
        *(fullname++) = '.';
        for (i = 0; i < 3; ++i)
            *(fullname++) = '?';
        unique = FALSE;
    }
    *fullname = 0x00;

    return (unique);
}

// Converts a host OS filename string onto a FCB entry
void _HostnameToFCB(uint16 fcbaddr, uint8 *filepath) {
    CPM_FCB *F = (CPM_FCB *)_RamSysAddr(fcbaddr);
    uint8 i = 0;

    ++filepath;
    if (*filepath == FOLDERCHAR) { // Skips the drive and / if needed
        filepath += 3;
    } else {
        --filepath;
    }

    while (*filepath != 0 && *filepath != '.') {
        F->fn[i] = toupper(*filepath);
        ++filepath;
        ++i;
    }
    while (i < 8) {
        F->fn[i] = ' ';
        ++i;
    }
    if (*filepath == '.')
        ++filepath;
    i = 0;
    while (*filepath != 0) {
        F->tp[i] = toupper(*filepath);
        ++filepath;
        ++i;
    }
    while (i < 3) {
        F->tp[i] = ' ';
        ++i;
    }
}

// Converts a string name (AB.TXT) onto FCB name (AB      TXT)
void _HostnameToFCBname(uint8 *from, uint8 *to) {
    int i = 0;

    ++from;
    if (*from == FOLDERCHAR) { // Skips the drive and / if needed
        from += 3;
    } else {
        --from;
    }

    while (*from != 0 && *from != '.') {
        *to = toupper(*from);
        ++to;
        ++from;
        ++i;
    }
    while (i < 8) {
        *to = ' ';
        ++to;
        ++i;
    }
    if (*from == '.')
        ++from;
    i = 0;
    while (*from != 0) {
        *to = toupper(*from);
        ++to;
        ++from;
        ++i;
    }
    while (i < 3) {
        *to = ' ';
        ++to;
        ++i;
    }
    *to = 0;
}

// Creates a fake directory entry for the current dmaAddr FCB
void _mockupDirEntry(uint8 mode) {
    CPM_DIRENTRY *DirEntry = (CPM_DIRENTRY *)_RamSysAddr(dmaAddr);
    uint8 blocks, i;

    for (i = 0; i < sizeof(CPM_DIRENTRY); ++i)
        _RamWrite(dmaAddr + i, 0x00); // zero out directory entry
    unsigned char *shortName;
    if (mode) {
        shortName = (unsigned char *)&findNextDirName[strlen(FILEBASE)];
    } else {
        shortName = (unsigned char *)&findNextDirName[0];
    }
    _HostnameToFCB(dmaAddr, (uint8 *)shortName);

    if (allUsers) {
        DirEntry->dr = currFindUser; // set user code for return
    } else {
        DirEntry->dr = userCode;
    }

    /* Ensure S1 is deterministic (zero) — we already zeroed the entry above,
       but make the intent explicit so callers/readers aren't surprised. */
    DirEntry->s1 = 0;

    // does file fit in a single directory entry?
    if (fileExtents <= extentsPerDirEntry) {
        if (fileExtents) {
            DirEntry->ex = (fileExtents - 1 + fileExtentsUsed) % (MaxEX + 1);
            DirEntry->s2 = (fileExtents - 1 + fileExtentsUsed) / (MaxEX + 1);
            DirEntry->rc = fileRecords - (BlkEX * (fileExtents - 1));
        }
        blocks = (fileRecords >> blockShift) + ((fileRecords & blockMask) ? 1 : 0);
        fileRecords = 0;
        fileExtents = 0;
        fileExtentsUsed = 0;
    } else { // no, max out the directory entry
        DirEntry->ex = (extentsPerDirEntry - 1 + fileExtentsUsed) % (MaxEX + 1);
        DirEntry->s2 = (extentsPerDirEntry - 1 + fileExtentsUsed) / (MaxEX + 1);
        DirEntry->rc = BlkEX;
        blocks = numAllocBlocks < 256 ? 16 : 8;
        // update remaining records and extents for next call
        fileRecords -= BlkEX * extentsPerDirEntry;
        fileExtents -= extentsPerDirEntry;
        fileExtentsUsed += extentsPerDirEntry;
    }

    /* SAFETY: clamp blocks so we never overflow DirEntry->al[].
       On small disks AL is 16 bytes (one byte per block),
       on large disks AL is 16 bytes but stored as 8 16-bit values (pairs). */
    uint8 maxBlocks = (numAllocBlocks < 256) ? 16 : 8;
    if (blocks > maxBlocks)
        blocks = maxBlocks;

    // phoney up an appropriate number of allocation blocks
    if (numAllocBlocks < 256) {
        for (i = 0; i < blocks; ++i)
            DirEntry->al[i] = (uint8)firstFreeAllocBlock++;
    } else {
        for (i = 0; i < 2 * blocks; i += 2) {
            DirEntry->al[i] = firstFreeAllocBlock & 0xFF;
            DirEntry->al[i + 1] = firstFreeAllocBlock >> 8;
            ++firstFreeAllocBlock;
        }
    }
}

// Matches a FCB name to a search pattern
uint8 match(uint8 *fname, uint8 *fpat) {
    uint8 result = 1;
    uint8 i;

    for (i = 0; i < 12; ++i) {
        if (*fpat == '?' || *fpat == *fname) {
            ++fpat;
            ++fname;
            continue;
        } else {
            result = 0;
            break;
        }
    }
    return (result);
}

// Returns the size of a file
static long _FileSize(uint16 fcbaddr) {
    CPM_FCB *F = (CPM_FCB *)_RamSysAddr(fcbaddr);
    long r, l = -1;

    if (!_SelectDisk(F->dr)) {
        _FCBtoHostname(fcbaddr, &filename[0]);
        l = _sys_filesize(filename);
        if (l != -1) {
            r = l % BlkSZ;
            if (r)
                l = l + BlkSZ - r;
        }
    }
    return (l);
}

// Opens a file
// Returns a 16-bit packed value: (hardware_error<<8) | result
// result (A) = 0-3 for success or 0xFF for error (CP/M3 semantics)
static uint16 _OpenFile(uint16 fcbaddr) {
    CPM_FCB *F = (CPM_FCB *)_RamSysAddr(fcbaddr);
    uint8 result = 0xff;   // low byte -> A
    uint8 hwerr = 0x00;    // high byte -> B/H (hardware error when result==0xFF)
    long records;
    int32 i;

    if (!_SelectDisk(F->dr)) {
        _FCBtoHostname(fcbaddr, &filename[0]);
        if (!filename[4])
            return (((uint16)hwerr << 8) | result); // Invalid filename

        if (_sys_openfile(&filename[0])) {
            /* Get raw file size and compute record counts (round up). */
            long rawsize = _sys_filesize(&filename[0]);
            if (rawsize < 0)
                return (((uint16)hwerr << 8) | result);

            records = (rawsize + (BlkSZ - 1)) / BlkSZ; // rounded-up records

            F->s1 = 0x00;
            F->s2 = 0x80; // set unmodified flag

            /* rc = number of 128-byte records in the current logical extent.
               Clamp to the extent size (BlkEX). */
            F->rc = (records > BlkEX) ? (uint8)BlkEX : (uint8)records;

            for (i = 0; i < 16; ++i) // Clean up AL
                F->al[i] = 0x00;

        #ifdef CPM3
            /* CP/M3 behaviour: if CR was set to 0xFF on entry, return the
               last-record byte count in CR. */
            if (F->cr == 0xFF) {
                if (rawsize <= 0) {
                    F->cr = 0x00;
                } else {
                    uint8 lrbc = rawsize % BlkSZ;
                    if (lrbc == 0)
                        lrbc = BlkSZ;
                    F->cr = lrbc;
                }
            }
        #endif // ifdef CPM3

            result = 0x00;
        }
    } else {
        /* Disk selection failed; _SelectDisk has already triggered an error.
           Report a hardware/select error in the high byte. */
        hwerr = errSELECT;
    }
    return (((uint16)hwerr << 8) | result);
}

// Closes a file
// Returns a 16-bit packed value: (hardware_error<<8) | result
// result (A) = 0-3 for success or 0xFF for error (CP/M3 semantics)
static uint16 _CloseFile(uint16 fcbaddr) {
    CPM_FCB *F = (CPM_FCB *)_RamSysAddr(fcbaddr);
    uint8 result = 0xff;
    uint8 hwerr = 0x00;

#ifdef CPM3
    _FlagSUB(F);
#endif
    if (!_SelectDisk(F->dr)) {
        if (!(F->s2 & 0x80)) { // if file is modified
            if (!RW) {
                _FCBtoHostname(fcbaddr, &filename[0]);
                if (!filename[4])
                    return (((uint16)hwerr << 8) | result); // Invalid filename
                if (fcbaddr == BatchFCB && _isBatch(F))
                    _Truncate((char *)filename, F->rc); // Truncate $$$.SUB to F->rc CP/M records so SUBMIT.COM can work

                /* Under CP/M3, if F5' (top bit of fn[4]) is set then the pending
                   data are written and the file is made consistent but remains open.
                   In both cases ensure the FCB is marked unmodified on success. */
#ifdef CPM3
                if (F->fn[4] & 0x80) {
                    F->s2 |= 0x80; // mark unmodified (file made consistent)
                    result = 0x00; // success, file remains open
                } else {
                    F->s2 |= 0x80; // mark unmodified (file made consistent)
                    result = 0x00; // success, file closed
                }
#else
                result = 0x00;
#endif // ifdef CPM3
            } else {
                _error(errWRITEPROT);
            }
        } else {
            result = 0x00;
        }
    } else {
        hwerr = errSELECT;
    }
    return (((uint16)hwerr << 8) | result);
}

// Creates a file
static uint8 _MakeFile(uint16 fcbaddr) {
    CPM_FCB *F = (CPM_FCB *)_RamSysAddr(fcbaddr);
    uint8 result = 0xff;
    uint8 i;

#ifdef CPM3
    _FlagSUB(F);
#endif
    if (!_SelectDisk(F->dr)) {
        if (!RW) {
            _FCBtoHostname(fcbaddr, &filename[0]);
            if (!filename[4])
                return (result); // Invalid filename
#ifdef NOHIGHUSER
            if (userCode < 16)
#endif
            { // The user area folder may not exist yet on the target drive
                uint8 oDrv = cDrive;
                cDrive = filename[0] - 'A';
                _MakeUserDir();
                cDrive = oDrv;
            }
            if (_sys_makefile(&filename[0])) {
                F->ex = 0x00; // Makefile also initializes the FCB (file becomes "open")
                F->s1 = 0x00;
                F->s2 = 0x00; // newly created files are already modified
                F->rc = 0x00;
                for (i = 0; i < 16; ++i) // Clean up AL
                    F->al[i] = 0x00;
                F->cr = 0x00;
                result = 0x00;
            }
        } else {
            _error(errWRITEPROT);
        }
    }
    return (result);
}

// Searches for the first directory file
static uint8 _SearchFirst(uint16 fcbaddr, uint8 isdir) {
    CPM_FCB *F = (CPM_FCB *)_RamSysAddr(fcbaddr);
    uint8 result = 0xff;

    if (!_SelectDisk(F->dr)) {
        _FCBtoHostname(fcbaddr, &filename[0]);
        if (!filename[4])
            return (result); // Invalid filename
        allUsers = F->dr == '?';
        allExtents = allUsers || F->ex == '?'; // a '?' drive returns every entry, as the BDOS does
        if (allUsers) {
            result = _findfirstallusers(isdir);
        } else {
            result = _findfirst(isdir);
        }
    }
    return (result);
}

// Searches for the next directory file
static uint8 _SearchNext(uint16 fcbaddr, uint8 isdir) {
    CPM_FCB *F = (CPM_FCB *)_RamSysAddr(tmpFCB);
    uint8 result = 0xff;

    (void)fcbaddr;
    if (!_SelectDisk(F->dr)) {
        if (allUsers) {
            result = _findnextallusers(isdir);
        } else {
            result = _findnext(isdir);
        }
    }
    return (result);
}

// Deletes a file
static uint8 _DeleteFile(uint16 fcbaddr) {
    CPM_FCB *F = (CPM_FCB *)_RamSysAddr(fcbaddr);
#if defined(USE_PUN) || defined(USE_LST)
    CPM_FCB *T = (CPM_FCB *)_RamSysAddr(tmpFCB);
#endif
    uint8 result = 0xff;
    uint8 deleted = 0xff;

    if (!_SelectDisk(F->dr)) {
        if (!RW) {
            result = _SearchFirst(fcbaddr, FALSE); // FALSE = Does not create a fake dir entry when finding the file
            while (result != 0xff) {
#ifdef USE_PUN
                if (!memcmp(T->fn, "PUN     ", 8) && !memcmp(T->tp, "TXT", 3) && pun_open) {
                    _sys_fclose(pun_dev);
                    pun_open = FALSE;
                }
#endif
#ifdef USE_LST
                if (!memcmp(T->fn, "LST     ", 8) && !memcmp(T->tp, "TXT", 3) && lst_open) {
                    _sys_fclose(lst_dev);
                    lst_open = FALSE;
                }
#endif
                _FCBtoHostname(tmpFCB, &filename[0]);
                if (_isBatch((CPM_FCB *)_RamSysAddr(tmpFCB)) && !_isBatch(F)) {
                    // A wildcard deletes a $$$.SUB from where it was found, not the one on A: user 0
                    filename[0] = (F->dr && F->dr != '?' ? F->dr - 1 : cDrive) + 'A';
                    filename[2] = toupper(tohex(userCode));
                }
                if (_sys_deletefile(&filename[0])) {
                    deleted = 0x00;
                } else {
                    _error(errWRITEPROT);
                    break;
                }
                result = _SearchFirst(fcbaddr, FALSE); // FALSE = Does not create a fake dir entry when finding the file
            }
        } else {
            _error(errWRITEPROT);
        }
    }
    return (deleted);
}

// Renames a file
static uint8 _RenameFile(uint16 fcbaddr) {
    CPM_FCB *F = (CPM_FCB *)_RamSysAddr(fcbaddr);
    uint8 result = 0xff;

    if (!_SelectDisk(F->dr)) {
        if (!RW) {
            _RamWrite(fcbaddr + 16, _RamRead(fcbaddr)); // Prevents rename from moving files between folders
            _FCBtoHostname(fcbaddr + 16, &newname[0]);
            _FCBtoHostname(fcbaddr, &filename[0]);
            if (!newname[4])
                return (result); // Invalid filename
            if (!filename[4])
                return (result); // Invalid filename
            if (_sys_renamefile(&filename[0], &newname[0]))
                result = 0x00;
        } else {
            _error(errWRITEPROT);
        }
    }
    return (result);
}

// Sequential read
// Returns a 16-bit value: (H = number of records processed, L = BDOS return code)
static uint16 _ReadSeq(uint16 fcbaddr) {
    CPM_FCB *F = (CPM_FCB *)_RamSysAddr(fcbaddr);
    uint8 result = 0xff;
    uint16 processed = 0;

    // multiRecordCount is always 1 under CP/M 2.2, so this loop runs once and
    // behaves exactly like a single-record read; CP/M 3 may transfer several.
    if (!_SelectDisk(F->dr)) {
        _FCBtoHostname(fcbaddr, &filename[0]);
        long saved_dma = dmaAddr;
        uint8 savedBank = curBank;
        uint32 savedBankBase = curBankBase;
        uint8 toRead = multiRecordCount ? multiRecordCount : 1;

        // Sector I/O targets the bank set via BIOS SETBNK, not the CPU's
        // current bank (they differ when BDOS transfers into another bank's TPA).
        curBank = ioBank;
        curBankBase = ioBankBase;

        for (uint8 i = 0; i < toRead; ++i) {
            long fpos = ((F->s2 & MaxS2) * BlkS2 * BlkSZ) +
                        (F->ex * BlkEX * BlkSZ) +
                        (F->cr * BlkSZ);

            dmaAddr = saved_dma + (processed * BlkSZ);
            result = _sys_readseq(&filename[0], fpos);

            if (result != 0x00) {
                // stop on first non-OK result
                break;
            }

            // Read succeeded, adjust FCB as for a single record
            ++F->cr;
            /* CR counts 0..(MaxCR-1) logically (0..127). When we reach MaxCR records
               we must roll CR to 0 and advance EX. Use >= to catch MaxCR itself. */
            if (F->cr >= MaxCR) {
                F->cr = 0;
                ++F->ex;
            }
            if (F->ex > MaxEX) {
                F->ex = 0;
                ++F->s2;
            }
            /* strip possible high-bit and compare S2 low bits against allowed MaxS2 */
            if ((F->s2 & 0x7F) > MaxS2) {
                result = 0xfe;
                break;
            }

            ++processed;
        }

        curBank = savedBank;
        curBankBase = savedBankBase;
        dmaAddr = saved_dma;
    }

    // 0xFF is a hardware error. On full success (result 0) H must be 0; only on a
    // mid-transfer error does H carry the count of records read before the error.
    // Under CP/M 2.2 (single record) H is always 0, so A alone is significant.
    if (result == 0xFF)
        return (uint16)0x00FF;
    if (result == 0x00)
        return (uint16)0x0000;
    return (uint16)((processed << 8) | (uint16)result);
}

// Sequential write
// Returns a 16-bit value: (H = number of records processed, L = BDOS return code)
static uint16 _WriteSeq(uint16 fcbaddr) {
    CPM_FCB *F = (CPM_FCB *)_RamSysAddr(fcbaddr);
    uint8 result = 0xff;
    uint16 processed = 0;

    // multiRecordCount is always 1 under CP/M 2.2, so this loop runs once and
    // behaves exactly like a single-record write; CP/M 3 may transfer several.
    if (!_SelectDisk(F->dr)) {
        if (!RW) {
            _FCBtoHostname(fcbaddr, &filename[0]);
            long saved_dma = dmaAddr;
            uint8 savedBank = curBank;
            uint32 savedBankBase = curBankBase;
            uint8 toWrite = multiRecordCount ? multiRecordCount : 1;

            // Sector I/O targets the bank set via BIOS SETBNK, not the CPU's
            // current bank (they differ when BDOS transfers into another bank's TPA).
            curBank = ioBank;
            curBankBase = ioBankBase;

            for (uint8 i = 0; i < toWrite; ++i) {
                long fpos = ((F->s2 & MaxS2) * BlkS2 * BlkSZ) +
                            (F->ex * BlkEX * BlkSZ) +
                            (F->cr * BlkSZ);

                dmaAddr = saved_dma + (processed * BlkSZ);
                result = _sys_writeseq(&filename[0], fpos);

                if (result != 0x00) {
                    break;
                }

                /* clear unmodified flag (bit 7) */
                F->s2 &= 0x7F;

                /* advance record index; records are 0..(MaxCR-1) */
                ++F->cr;

                /* if we've rolled past the last record in the extent,
                   start at record 0 of the next extent */
                if (F->cr >= MaxCR) {
                    F->cr = 0;
                    ++F->ex;
                    /* first record in the new extent */
                    F->rc = 1;
                } else {
                    /* still in same extent - increment rc */
                    ++F->rc;
                }

                /* handle extent overflow -> advance S2/module */
                if (F->ex > MaxEX) {
                    F->ex = 0;
                    ++F->s2;
                    /* first record in the new module/extents group */
                    F->rc = 1;
                }

                /* check S2 numeric overflow (ignore high-bit flag) */
                if ((F->s2 & 0x7F) > MaxS2) {
                    result = 0xfe;
                    break;
                }

                ++processed;
            }

            curBank = savedBank;
            curBankBase = savedBankBase;
            dmaAddr = saved_dma;
        } else {
            _error(errWRITEPROT);
        }
    }

    // Under CP/M 2.2 (single record) H is always 0, so A alone is significant.
    if (result == 0xFF)
        return (uint16)0x00FF;
    if (result == 0x00)
        return (uint16)0x0000; // full success: A = 0, H = 0 (no records "before the error")
    // partial transfer error: H = records written before the error, A = error code
    return (uint16)((processed << 8) | (uint16)result);
}

// Random read
// Returns a 16-bit value: (H = number of records processed, L = BDOS return code)
static uint16 _ReadRand(uint16 fcbaddr) {
    CPM_FCB *F = (CPM_FCB *)_RamSysAddr(fcbaddr);
    uint8 result = 0xff;
    uint16 processed = 0;

    int32 startRecord = (F->r2 << 16) | (F->r1 << 8) | F->r0;

    // multiRecordCount is always 1 under CP/M 2.2, so this loop runs once and
    // behaves exactly like a single-record read; CP/M 3 may transfer several.
    if (!_SelectDisk(F->dr)) {
        _FCBtoHostname(fcbaddr, &filename[0]);
        long saved_dma = dmaAddr;
        uint8 savedBank = curBank;
        uint32 savedBankBase = curBankBase;
        uint8 toRead = multiRecordCount ? multiRecordCount : 1;

        // Sector I/O targets the bank set via BIOS SETBNK, not the CPU's
        // current bank (they differ when BDOS transfers into another bank's TPA).
        curBank = ioBank;
        curBankBase = ioBankBase;

        for (uint8 i = 0; i < toRead; ++i) {
            int32 record = startRecord + processed;
            long fpos = record * BlkSZ;
            dmaAddr = saved_dma + (processed * BlkSZ);
            result = _sys_readrand(&filename[0], fpos);

            // adjust FCB unless error #6 (seek past 8MB - max CP/M file & disk size)
            if (!(result == 0 || result == 1 || result == 4)) {
                break;
            }

            // adjust FCB to the last record read
            F->cr = record & (MaxCR - 1);
            F->ex = (record >> 7) & MaxEX;
            /* preserve 0x80 (unmodified) bit in s2 if previously present */
            F->s2 = ((record >> 12) & MaxS2) | (F->s2 & 0x80);

            ++processed;
        }

        curBank = savedBank;
        curBankBase = savedBankBase;
        dmaAddr = saved_dma;
    }

    if (result == 0xFF)
        return (uint16)0x00FF;
    // 0/1/4 are normal outcomes (data read, or reading unwritten data/extent); these
    // return with H = 0, exactly as CP/M 2.2 does. Only a genuine mid-transfer error
    // leaves H carrying the count of records read before the error.
    if (result == 0x00 || result == 0x01 || result == 0x04)
        return (uint16)(uint8)result;
    return (uint16)((processed << 8) | (uint16)result);
}

// Random write
// Returns a 16-bit value: (H = number of records processed, L = BDOS return code)
static uint16 _WriteRand(uint16 fcbaddr) {
    CPM_FCB *F = (CPM_FCB *)_RamSysAddr(fcbaddr);
    uint8 result = 0xff;
    uint16 processed = 0;

    int32 startRecord = (F->r2 << 16) | (F->r1 << 8) | F->r0;

    // multiRecordCount is always 1 under CP/M 2.2, so this loop runs once and
    // behaves exactly like a single-record write; CP/M 3 may transfer several.
    if (!_SelectDisk(F->dr)) {
        if (!RW) {
            _FCBtoHostname(fcbaddr, &filename[0]);
            long saved_dma = dmaAddr;
            uint8 savedBank = curBank;
            uint32 savedBankBase = curBankBase;
            uint8 toWrite = multiRecordCount ? multiRecordCount : 1;

            // Sector I/O targets the bank set via BIOS SETBNK, not the CPU's
            // current bank (they differ when BDOS transfers into another bank's TPA).
            curBank = ioBank;
            curBankBase = ioBankBase;

            for (uint8 i = 0; i < toWrite; ++i) {
                int32 record = startRecord + processed;
                long fpos = record * BlkSZ;
                dmaAddr = saved_dma + (processed * BlkSZ);
                result = _sys_writerand(&filename[0], fpos);

                if (result != 0x00) {
                    break;
                }

                F->cr = record & (MaxCR - 1);
                F->ex = (record >> 7) & MaxEX;
                F->s2 = (record >> 12) & MaxS2; // resets unmodified flag

                ++processed;
            }

            curBank = savedBank;
            curBankBase = savedBankBase;
            dmaAddr = saved_dma;
        } else {
            _error(errWRITEPROT);
        }
    }

    // Under CP/M 2.2 (single record) H is always 0, so A alone is significant.
    if (result == 0xFF)
        return (uint16)0x00FF;
    if (result == 0x00)
        return (uint16)0x0000; // full success: A = 0, H = 0
    // partial transfer error: H = records written before the error, A = error code
    return (uint16)((processed << 8) | (uint16)result);
}

// Returns the size of a CP/M file
static uint8 _GetFileSize(uint16 fcbaddr) {
    CPM_FCB *F = (CPM_FCB *)_RamSysAddr(fcbaddr);
    uint8 result = 0xff;
    int32 count = _FileSize(DE) >> 7;

    if (count != -1) {
        F->r0 = count & 0xff;
        F->r1 = (count >> 8) & 0xff;
        F->r2 = (count >> 16) & 0xff;
        result = 0x00;
    }
    return (result);
}

#ifdef CPM3
// Truncates a file so that the random record held in the FCB is its last one.
// Returns 0 on success, 0xFF on error or if the file does not have that record.
static uint8 _TruncateFile(uint16 fcbaddr) {
    CPM_FCB *F = (CPM_FCB *)_RamSysAddr(fcbaddr);
    uint8 result = 0xff;

    if (!_SelectDisk(F->dr)) {
        if (!RW) {
            _FCBtoHostname(fcbaddr, &filename[0]);
            long records = F->r0 | (F->r1 << 8) | ((long)F->r2 << 16);
            if (records * BlkSZ < _sys_filesize(&filename[0]) && !_sys_truncate(&filename[0], (records + 1) * BlkSZ))
                result = 0x00;
        }
    }
    return (result);
}
#endif

// Set the next random record
static uint8 _SetRandom(uint16 fcbaddr) {
    CPM_FCB *F = (CPM_FCB *)_RamSysAddr(fcbaddr);
    uint8 result = 0x00;

    int32 count = F->cr & (MaxCR - 1);
    count += (F->ex & MaxEX) << 7;
    count += (F->s2 & MaxS2) << 12;

    F->r0 = count & 0xff;
    F->r1 = (count >> 8) & 0xff;
    F->r2 = (count >> 16) & 0xff;

    return (result);
}

// Sets the current user area
static void _SetUser(uint8 user) {
    userCode = user & 0x1f; // BDOS unoficially allows user areas 0-31
                            // this may create folders from G-V if this function is called from an user program
                            // It is an unwanted behavior, but kept as BDOS does it
#ifdef NOHIGHUSER
    if (userCode < 16)
#endif
        _MakeUserDir(); // Creates the user dir (0-F[G-V]) if needed
}

// Creates a disk directory folder
static uint8 _MakeDisk(uint16 fcbaddr) {
    CPM_FCB *F = (CPM_FCB *)_RamSysAddr(fcbaddr);
    return (_sys_makedisk(F->dr));
}

// Returns the number of allocation blocks the files on the current drive (all
// users) would take up on a CP/M disk. RunCPM keeps files on the host, so this
// is worked out from the host file sizes.
static uint16 _UsedBlocks(void) {
    uint8 oCode = userCode;
    uint32 used = 0;
    uint8 i;
    long size;

    _RamWrite(tmpFCB, '?'); // all user areas
    for (i = 1; i < 12; ++i)
        _RamWrite(tmpFCB + i, '?');
    for (i = 12; i < 36; ++i)
        _RamWrite(tmpFCB + i, 0);
    if (_SearchFirst(tmpFCB, FALSE) == 0x00) {
        do {
            userCode = currFindUser;
            _FCBtoHostname(tmpFCB, &newname[0]);
            userCode = oCode;
            size = _sys_filesize(&newname[0]);
            if (size > 0) {
                uint32 recs = (size + BlkSZ - 1) / BlkSZ;
                used += (recs + blockMask) >> blockShift;
            }
        } while (_SearchNext(tmpFCB, FALSE) == 0x00);
    }
    userCode = oCode;
    // A host folder can hold more than the drive size the DPB describes. Never
    // report such a drive as more than 3/4 full, so programs that check the
    // free space before writing keep working.
    if (used > (uint32)(numAllocBlocks - firstBlockAfterDir) * 3 / 4)
        used = (uint32)(numAllocBlocks - firstBlockAfterDir) * 3 / 4;
    return (uint16)used;
}

// Returns the number of free 128-byte records on the current drive
static uint32 _FreeRecords(void) {
    return ((uint32)(numAllocBlocks - firstBlockAfterDir - _UsedBlocks())) << blockShift;
}

// Builds the allocation vector of the current drive at ALVaddr: the directory
// blocks and as many blocks as the host files would use are marked in use.
static void _BuildALV(void) {
#if ALVaddr
    uint16 used = firstBlockAfterDir + _UsedBlocks();
    uint16 i;
    for (i = 0; i < 256; ++i)
        _RamWrite(ALVaddr + i, 0x00);
    for (i = 0; i < used; ++i)
        _RamWrite(ALVaddr + (i >> 3), _RamRead(ALVaddr + (i >> 3)) | (0x80 >> (i & 7)));
#endif
}

#ifdef CPM3
// Loads a file at the address in the FCB random record field (BDOS 59 without
// the LOADER RSX). Returns 0 if loaded, 0FFh if not found, 0FEh if it does not fit.
static uint8 _LoadOverlay(uint16 fcbaddr) {
    uint16 addr = _RamRead16(fcbaddr + 33);
    long size;

    if (_SelectDisk(_RamRead(fcbaddr)))
        return (0xFF);
    _FCBtoHostname(fcbaddr, &filename[0]);
    if (!filename[4])
        return (0xFF);
    size = _sys_filesize(&filename[0]);
    if (size < 0)
        return (0xFF);
    if ((uint32)addr + size > (uint32)(_RamRead16(0x0006) & 0xFF00))
        return (0xFE);
    _RamLoad(&filename[0], addr, 0);
    return (0x00);
}
#endif

// Checks if there's a temp submit file present
static uint8 _CheckSUB(void) {
    uint8 result;
    uint8 oCode = userCode;                      // Saves the current user code (original BDOS does not do this)
    _HostnameToFCB(tmpFCB, (uint8 *)"$$$.SUB"); // The original BDOS looks for any file which starts with $
    _RamWrite(tmpFCB, 1);                        // $$$.SUB is always on drive A: user 0, see _FCBtoHostname
    userCode = 0;
    result = (_SearchFirst(tmpFCB, FALSE) == 0x00) ? 0xff : 0x00;
    userCode = oCode; // Restores the current user code
    return (result);
}

#ifndef ABDOS
/* XSUB: feeds the lines of a submit job to the programs that read them with BDOS 10.
   DRI's XSUB.COM stays resident to do it, but it only works below a 2K CCP and it loops
   on CP/M 3. So when it runs, RunCPM turns this on instead, and it works with any CCP */
static uint8 xsubActive = FALSE;

// Checks if a BDOS call comes from DRI's XSUB.COM asking for the CP/M version. The return address
// is checked too, as the program is still in memory after it ends
static uint8 _isXSUB(void) {
    static const char id[] = "Extended Submit Vers";
    uint8 i;

    #ifdef INT_HANDOFF
    if (_RamRead16(SP + 2) != 0x0188) // above the return address pushed by RST 10h
    #else
    if (_RamRead16(SP) != 0x0188)
    #endif
        return (FALSE);
    for (i = 0; id[i]; ++i) {
        if (_RamRead(0x0107 + i) != id[i])
            return (FALSE);
    }
    return (TRUE);
}

// Moves the next line of $$$.SUB (its last record) to the console buffer at addr: size, count, characters
// Returns FALSE, and turns XSUB off, when there are no more lines
static uint8 _XSUBline(uint16 addr) {
    uint8 name[] = {'A', FOLDERCHAR, '0', FOLDERCHAR, '$', '$', '$', '.', 'S', 'U', 'B', 0};
    uint8 saved[BlkSZ];
    uint16 oDMA = dmaAddr;
    uint8 i, count, result;
    long records = _sys_filesize(&name[0]) / BlkSZ;

    if (records < 1 || records > BlkEX) { // The CCPs do not go past the first extent either
        xsubActive = FALSE;
        return (FALSE);
    }
    // The record goes through the default DMA buffer, which is then put back as it was
    dmaAddr = 0x0080;
    for (i = 0; i < BlkSZ; ++i)
        saved[i] = _RamRead(dmaAddr + i);
    result = _sys_readseq(&name[0], (records - 1) * BlkSZ);
    for (i = 0; i < BlkSZ; ++i) {
        count = _RamRead(dmaAddr + i);
        _RamWrite(dmaAddr + i, saved[i]);
        saved[i] = count;
    }
    dmaAddr = oDMA;
    if (result) {
        xsubActive = FALSE;
        return (FALSE);
    }
    if (records > 1)
        _Truncate((char *)name, (uint8)(records - 1));
    else
        _sys_deletefile(&name[0]);

    count = saved[0];
    if (count > BlkSZ - 1)
        count = BlkSZ - 1;
    if (count > _RamRead(addr))
        count = _RamRead(addr);
    _RamWrite((addr + 1) & 0xFFFF, count);
    for (i = 0; i < count; ++i) {
        _RamWrite((addr + 2 + i) & 0xFFFF, saved[i + 1]);
        _putcon(saved[i + 1]);
    }
    return (TRUE);
}
#endif

#endif
