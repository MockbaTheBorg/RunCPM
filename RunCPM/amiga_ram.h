#ifndef AMIGA_RAM_H
#define AMIGA_RAM_H

/* Makefile.amiga includes this file before everything else.

   With -fbaserel the variables are addressed relative to a register, which makes the
   program smaller and faster, but only reaches 64 KB. The emulated RAM doesn't fit in
   there. This declaration places it elsewhere, the definition in globals.h or ram.h
   adopts that. It has to have the same size as there. */
#ifndef BANKS
static unsigned char __far RAM[64 * 1024];
#else
static unsigned char __far RAM[64 * 1024 * BANKS];
#endif

/* For the main function of another process: sets up the register */
#define PROCESS_ENTRY __saveds

#endif
