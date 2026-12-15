#include "globals.h"

#if defined(ARDUINO_GIGA)
// Arduino Giga R1 options:
//  - The disk is a USB drive on the USB-A host port (see hardware/arduino/giga_usb.h).
//  - Define GIGA_DISPLAY to mirror the console on the Giga Display Shield.
//    Leave it undefined if there is no shield: no display code or library is used then.
#define GIGA_DISPLAY
// Display text color: GIGA_DISPLAY_WHITE, GIGA_DISPLAY_GREEN or GIGA_DISPLAY_AMBER
#define GIGA_DISPLAY_COLOR GIGA_DISPLAY_WHITE
// mbed headers must come before SdFat.h, as its F() macro breaks them
#include <Arduino_USBHostMbed5.h>
#if defined(GIGA_DISPLAY)
#include <Arduino_GigaDisplay_GFX.h>
#endif
#endif

#include <SPI.h>

#define SDFAT_FILE_TYPE 1 // Uncomment for Due, Teensy and Pico
#define DISABLE_FS_H_WARNING

#include <SdFat.h>  // One SD library to rule them all - Greinman SdFat from Library Manager

// Board definitions go into the "hardware" folder, if you use a board different than the
// Arduino DUE, choose/change a file from there and reference that file here
#if defined(ARDUINO_GIGA)
#include "hardware/arduino/giga_usb.h"
#else
#include "hardware/arduino/due_sd_tf.h"
#endif

// Delays for LED blinking
#define sDELAY 50
#define DELAY 100

#if defined(ARDUINO_GIGA) && defined(GIGA_DISPLAY)
#include "hardware/arduino/giga_display.h"
#endif

#include "abstraction_arduino.h"

// Serial port speed
#define SERIALSPD 9600

// PUN: device configuration
#ifdef USE_PUN
File pun_dev;
int pun_open = FALSE;
#endif

// LST: device configuration
#ifdef USE_LST
File lst_dev;
int lst_open = FALSE;
#endif

#include "ram.h"
#include "console.h"
#include CPU
#include "disk.h"
#include "host.h"
#include "cpm.h"
#ifdef CCP_INTERNAL
#include "ccp.h"
#endif

void setup(void) {
  pinMode(LED, OUTPUT);
  digitalWrite(LED, LOW);
  Serial.begin(SERIALSPD);
  while (!Serial) {	// Wait until serial is connected
    digitalWrite(LED, HIGH^LEDinv);
    delay(sDELAY);
    digitalWrite(LED, LOW^LEDinv);
    delay(sDELAY);
  }

#ifdef DEBUGLOG
  _sys_deletefile((uint8 *)LogName);
#endif

  _clrscr();
  _puts("CP/M Emulator v" VERSION " by Marcelo Dantas\r\n");
  _puts("Arduino read/write support by Krzysztof Klis\r\n");
  _puts("      Built " __DATE__ " - " __TIME__ "\r\n");
  _puts("--------------------------------------------\r\n");
  _puts("CPU is ");
  _puts(CPU_IS);
  _puts("\r\n");
#ifndef DEBUG
  Z80estimateClock();
#endif
	_puts("BIOS at 0x");
	_puthex16(BIOSjmppage);
	_puts(" - ");
	_puts("BDOS at 0x");
	_puthex16(BDOSjmppage);
	_puts("\r\n");
	_puts("CCP " CCPname " at 0x");
	_puthex16(CCPaddr);
	_puts("\r\n");

#if defined board_esp32
  _puts("Initializing SPI.\r\n");
  SPI.begin(SPIINIT);
#endif
  _puts("Initializing SD card.\r\n");
  if (SD.begin(SDINIT)) {
#ifdef CCP_DR3
    uint8 ccpPath[16] = {'A', FOLDERCHAR, '0', FOLDERCHAR, 0};
    strcat((char *)ccpPath, CCPfile);
    if (SD.exists((char *)ccpPath)) {
#else
    if (VersionCCP >= 0x10 || SD.exists(CCPname)) {
#endif
#ifdef ABDOS
      _PatchBIOS();
#endif
      while (true) {
#ifdef CCP_DR3
        if (Status != STATUS_RESTART) // Like CP/M 3, only show the header on a cold boot
#endif
          _puts(CCPHEAD);
        _PatchCPM();
	Status = STATUS_RUNNING;
#ifdef CCP_INTERNAL
        _ccp();
#elif defined(CCP_DR3)
        // As a CP/M 3 BIOS does on every boot: load CCP.COM from A: user 0 at 0100h
        if (!_RamLoad(ccpPath, CCPaddr, 0)) {
          _puts("Unable to load A:" CCPfile ".\r\nCPU halted.\r\n");
          break;
        }
        Z80reset();
        SET_LOW_REGISTER(BC, _RamRead(DSKByte));
        PC = CCPaddr;
        Z80run(cpuDelayInstructions);
#else
        if (!_RamLoad((uint8 *)CCPname, CCPaddr ,0)) {
          _puts("Unable to load the CCP.\r\nCPU halted.\r\n");
          break;
        }
     		// Loads an autoexec file if it exists and this is the first boot
		    // The file contents are loaded at ccpAddr+8 up to 126 bytes then the size loaded is stored at ccpAddr+7
		    if (firstBoot) {
			    if (_sys_exists((uint8*)AUTOEXEC)) {
				    uint16 cmd = CCPaddr + 8;
				    uint8 bytesread = (uint8)_RamLoad((uint8*)AUTOEXEC, cmd, 125);
				    uint8 blen = 0;
				    while (blen < bytesread && _RamRead(cmd + blen) > 31)
				    	blen++;
				    _RamWrite(cmd + blen, 0x00);
				    _RamWrite(--cmd, blen);
			    }
			    if (BOOTONLY)
				    firstBoot = FALSE;
		    }
        Z80reset();
        SET_LOW_REGISTER(BC, _RamRead(DSKByte));
        PC = CCPaddr;
        Z80run(cpuDelayInstructions);
#endif
        if (Status == STATUS_EXIT)
#ifdef DEBUG
	#ifdef DEBUGONHALT
    			Debug = 1;
		    	Z80debug();
	#endif
#endif
          break;
#ifdef USE_PUN
        if (pun_dev)
          _sys_fflush(pun_dev);
#endif
#ifdef USE_LST
        if (lst_dev)
          _sys_fflush(lst_dev);
#endif
      }
    } else {
      _puts("Unable to load CP/M CCP.\r\nCPU halted.\r\n");
    }
  } else {
    _puts("Unable to initialize SD card.\r\nCPU halted.\r\n");
  }
}

void loop(void) {
  digitalWrite(LED, HIGH^LEDinv);
  delay(DELAY);
  digitalWrite(LED, LOW^LEDinv);
  delay(DELAY);
  digitalWrite(LED, HIGH^LEDinv);
  delay(DELAY);
  digitalWrite(LED, LOW^LEDinv);
  delay(DELAY * 4);
}
