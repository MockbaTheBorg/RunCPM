# RunCPM - Z80 CP/M emulator

(It is important to read this documentation fully before attempting to build/use RunCPM)

RunCPM is an application that can execute vintage CP/M 8-bit programs on many modern platforms, such as Windows, Mac OS X, Linux, FreeBSD, Arduino DUE, and variants like the Teensy or ESP32. It can be built both on 32 and 64 bits host environments and should be easily portable to other platforms.<br>
RunCPM is fully written in C in a modular way, so porting to other platforms should only require writing an abstraction layer file for it. No modification to the main code modules should be necessary.

If you miss using powerful programs like Wordstar, dBase II, mBasic and others, then RunCPM is for you. It is very stable and fun to use.<br>
RunCPM emulates CP/M from Digital Research as close as possible, the only difference being that it uses regular folders on the host instead of disk images.

RunCPM builds on Visual Studio 2013 or later. Posix builds use GCC/LLVM. It can also be built on the Arduino IDE. It can also be built on Cygwin (posix) and Mingw. Makefiles are provided with the distribution.

## Why RunCPM?

RunCPM was written to serve as a test environment when I was restoring the only copy of Z80 MicroMumps v4.06 which exists online (https://github.com/MockbaTheBorg/MicroMumps).<br>
Making changes, recompiling MicroMumps and loading it onto a regular CP/M emulator via a disk image every time I moved a bit forward on the restoration was becoming too time consuming. So I decided to write something that would allow me to run the executable right away after making any modifications.<br>
RunCPM then evolved as more and more CP/M applications were added to its compatibility list.

## Arduino / Teensy / ESP32 / STM32

RunCPM builds on Arduino IDE 1.8.7 or later.<br>
RunCPM currently runs on the Arduino DUE, the Arduino Giga R1, the Teensy 3.5 and up, the ESP32, and some STM32 boards, as it requires a fair amount of RAM to run (64K used to be a lot back in those days).<br>
If using the Arduino DUE, RunCPM also needs an SD (or microSD) card shield to store the CP/M files. The Teensy has an on-board microSD adapter. The Arduino Giga R1 uses a USB drive on its USB-A host port instead (see **Arduino Giga R1** below). Some ESP32 and STM32 boards may need external SD card adapters.

Arduino digital and analog read/write support was added by Krzysztof Kliś through extra non-standard BDOS calls (see the bottom of cpm.h file for details).

LED blink codes: Arduino/Teensy/ESP32/STM32 user LED will blink fast when RunCPM is waiting for a serial connection and will send two repeating short blinks when RunCPM has exited (CPU halted). Other than that the user LED will indicate disk activity.

RunCPM needs a lot of RAM and Flash memory by Arduino standards, so it will not run on other Arduinos besides the DUE (not the Duemilanove) as they will not have enough of those.
It is theoretically possible to run it on an Arduino which has enough Flash (at least 96K) by adding external RAM to it via some shield, but this is untested, probably slow and would require an entirely different port of RunCPM code.

When using Arduino boards, the serial speed and other parameters may be set by editing the RunCPM.ino sketch. The default serial speed is 9600 for compatibility with vintage terminals.<br>

If building for the Giga, Teensy, ESP32 and STM32, please read the entire document, as there is more information below.

You will also need to set the correct board definition. To do this, look for the following line in RunCPM.ino: `#include "hardware/due.h"`

In the Hardware folder, you will find additional board definitions. If your board is not listed, copy the board that's closest to yours and update the SDINIT macro with your SD card reader's CS pin. If your reader will not operate at 50MHz (many won't), you can change SDMHZ to the correct speed for your card. 25MHz has been known to work with SD card readers on the Due, and you may need to set this slower for certain cards or readers.
Also, read **SdFat library change** below.


## Experimental Platforms

Atmel SAM4S Xplained Pro.<br>
Altera/Intel DE1 Cyclone II FPGA (NiosII).<br>
Agon Light 2.

## Building

RunCPM builds natively on Visual Studio.

For building on other systems run `make yyy build`, where "yyy" is:

* **amiga** - cross-compiling for AmigaOS (68k) with the m68k-amigaos GCC, see below,
* **macosx** - Mac OS X,
* **mingw** - when building with MinGW under Windows,
* **posix** - when building under Linux, FreeBSD etc,
* **tdm** - when building with TDM-GCC under Windows,
* **win** - cross-compiling a plain Windows RunCPM.exe from Linux via MinGW-w64,
* **runvt** - links [RunVT](https://github.com/MockbaTheBorg/RunVT) in directly as the console, no OS console or pty involved (see RunVT's own readme for the setup this needs),
* **runvtwin** - same as runvt, but cross-compiled into a Windows RunCPM.exe from Linux.

All makefile options:
* `make yyy build`: Compiles RunCPM.  Only recompiles changed files.
* `make yyy clean`: Deletes all object files.  Doesn't recompile.
* `make yyy rebuild`: Performs clean, then build.  Required when alternating compiling for different platforms.

Anyone having issues building with homebrew 'binutils' on Mac should check this issue: https://github.com/MockbaTheBorg/RunCPM/issues/136<br>

## Getting Started

**Preparing the RunCPM folder :**<br>
Create a folder containing both the RunCPM executable and the CCP binaries for the system. CCP binaries for 64K and 60K are provided.<br>
If using an SD card, RunCPM and its CCPs need to be in the SD card's root folder.<br>
The 64K version CCPs will provide the maximum amount of memory possible to CP/M applications, but their addressing ranges are unrealistic in terms of emulating a real CP/M computer.<br>
The 60K version CCPs will provide a more realistic addressing space, by keeping the CCP entry point on the same loading address it would be on a physical CP/M computer.<br>
Other amounts of memory can be used, but this would require rebuilding the CCP binaries (sources available on disk A.ZIP).
The CCP binaries are named with file name extensions matching the amount of memory they run on. For example, DRI's CCP running on 60K memory would be named CCP-DR.60K. RunCPM looks for the file accordingly, depending on the amount of memory selected when it is built.<br>
**IMPORTANT NOTE** - Starting on version 3.4, regardless of the amount of memory allocated to the CP/M system, RunCPM will still allocate 64K of RAM on the host so the BIOS is always at the same starting position. This favors the porting of even more different CCP codes to RunCPM. This also requires that, starting on version 3.4, new copies of the master disk A.ZIP, ZCPR2 CCP and ZCPR3 CCP (all provided here) are used.

**Preparing the CP/M virtual drives :**<br>
**VERY IMPORTANT NOTE** - Starting on RunCPM version 3.7 user areas are now mandatory. The support of non-user-area disk folders has been dropped between versions 3.5 and 3.6, so if you are running on a version up to 3.5, please consider moving to 3.7 or higher but not before updating your disk folders structure to match the support of user areas.<br><br>

RunCPM emulates the CP/M disks and user areas by means of subfolders under the RunCPM executable location, to prepare a folder or SD card for running RunCPM use the following procedures:<br>
Create subfolders under where the RunCPM executable is located and name them "A", "B", "C" and so on, for each disk drive you intend to use, each one of these folders will be one disk drive, and under folder "A" create a subfolder named "0". This is the user area 0 of disk A:, extract the contents of A.ZIP package into this "0" subfolder. Switching to another user area inside CP/M will automatically create the respective user area subfolders, "1", "2", "3" ... as they are selected. Subfolders for the user areas 10 to 15 are created as letters "A" to "F".
CP/M only supported 16 disk drives: A: to P:, so creating other letters above P won't work, same goes for user areas above 15 (F).

**Available CCPs :**<br>
RunCPM can run on its internal CCP or using binary CCPs from real CP/M computers. A few CCPs are provided:

* **CCP-DR** - Is the original CCP from Digital Research.<br>
* **CCP-CCPZ** - Is the Z80 CCP from RLC and others.<br>
* **CCP-ZCP2** - Is the original ZCPR2 CCP modification.<br>
* **CCP-ZCP3** - Is the original ZCPR3 CCP modification.<br>
* **CCP-Z80** - Is the Z80CCP CCP modification, also from RLC and others.<br>

These CCPs are provided with their source code on the A.ZIP package, and can be natively rebuilt if needed.<br>
SUBMIT (.SUB) files are provided to allow for rebuilding the CCPs and some of the RunCPM utilities.<br>
Other CCPs may be adapted to work, and if succeeding, please share it so we can add it to here.

The default choice for CCP is the internal one in RunCPM. To use a different CCP, you must do two things:<br>
**1 -** Change the selected CCP in globals.h (in the RunCPM folder). Find the lines that show:
 
> /* Definition of which CCP to use (must define only one) */<br> 
> \#define CCP_INTERNAL	// If this is defined, an internal CCP will be emulated<br>
> //#define CCP\_DR<br>
> //#define CCP\_CCPZ<br> 
> //#define CCP\_ZCPR2<br> 
> //#define CCP\_ZCPR3<br> 
> //#define CCP\_Z80<br>
> //#define CCP\_DR3<br>

Comment out the CCP_INTERNAL line by inserting two slashes at the line's beginning. Then remove the two slashes at the start of the line containing the name of the CCP you intend to use. Save the file.<br>

**2 -** Copy a matching CCP from the CCP folder to the folder that holds your A folder. Each CCP selection will have two external CCP's, one for 60K and another for 64K. If you have already built the executable, you will need to do it again.

Anytime you wish to change the CCP, you must repeat these steps and rebuild.

**NOTE** - RunCPM always keeps the $$$.SUB file on drive A: user 0, whatever the drive/user a program asks for, so both SUBMIT.COM and SUBMITD.COM work with every CCP, from any drive and user area.

**Contents of the "master" disk (A.ZIP) :**<br>
The master disk A.ZIP contains a basic initial CP/M environment, with the source code for the CCPs and also the **EXIT** program, which ends RunCPM execution.<br>
There is also a **FORMAT** program which creates a drive folder as if it were formatting a disk. It does nothing to pre-existing drive folders, so it is very safe to use.<br>
Disks created by **FORMAT** cannot be removed from inside RunCPM itself, if needed, it must be done manually by accessing the RunCPM folder or SD Card on a host machine and removing the disk drive folder.<br>
The master disk also contains **Z80ASM**, which is a very powerful Z80 assembly that generates .COM files directly.<br>
Other CP/M applications which were not part of the official DRI's distribution are also provided to improve the RunCPM experience. These applications are listed on the 1STREAD.ME file.

## Automation

If a single line text file named AUTOEXEC.TXT containing a CP/M command up to 125 characters long is placed onto the same folder as the RunCPM executable, the command on this file will be loaded onto the CCP buffer, emulating the patch of the CCP sector on a real CP/M disk.<br>
This command will then be executed every time the CCP is restarted or once when RunCPM loads, which is configurable in the globals.h header file.

## Printing

Printing to the PUN: and LST: devices is allowed and will generate files called "PUN.TXT" and "LST.TXT" under user area 0 of disk A:. These files can then be transferred over to a host computer via XMODEM for real physical printing.
These files are created when the first printing occurs, and will be kept open throughout RunCPM usage. They can be erased inside CP/M to trigger the start of a new printing.
As of now RunCPM does not support printing to physical devices.

## Limitations / Misbehaviors

The objective of RunCPM is **not** to emulate a Z80 CP/M computer perfectly, but to allow CP/M to be emulated as close as possible while keeping its files on the native (host) filesystem.<br>
This will obviously prevent the accurate physical emulation of disk drives, so applications like **MOVCPM** and **STAT** will not be useful.<br>
They are still provided on the master disk A.ZIP just to maintain compatibility with DRI's official CP/M distribution.

CP/M 2.2 is fully supported. CP/M 3 is supported when RunCPM is built with CPM3 (see below).

## CP/M 3

Building with CPM3 (`make posix CPM3=1 build`, or `#define CPM3` in globals.h) makes the emulated BDOS report version 3.1 and enables the CP/M 3 BDOS calls. The BIOS and BDOS are still emulated, but they now keep a real System Control Block on the last 100 bytes of the BDOS page, a character device table (CRT, LPT and AUX) with I/O redirection, the CP/M 3 error modes and messages, multi-sector transfers of up to 128 records, date stamped directory records and a directory label, so DRI's own utilities (DIR, SHOW, SETDEF, DATE, DEVICE, PIP, SUBMIT, GET, PUT and others) work.

To boot DRI's own CCP, as a real CP/M 3 system does, also select it: `make posix CCP=DR3 CPM3=1 build`, or `#define CCP_DR3` together with `#define CPM3` in globals.h. RunCPM then loads **CCP.COM** from A: user 0 at 0100h on every boot, as a CP/M 3 BIOS does, so copy CCP.COM from a CP/M 3 distribution there. The header is shown only on a cold boot.<br>
The internal CCP also works the CP/M 3 way when built with CPM3: it loads programs with RSXs (GET, PUT, SAVE and the CP/M 3 SUBMIT work), follows the drive search chain and the COM/SUB search order set with SETDEF, accepts several commands on a line separated by `!`, skips a command that starts with `:` when the previous program failed, runs PROFILE.SUB on a cold boot (when there is no AUTOEXEC.TXT), and handles BDOS 47 (Chain To Program) as CP/M 3 does. Like a real CP/M 3 system, the disks are only reset on a cold boot or after a ^C at the prompt.<br>
The external CP/M 2.2 CCPs can also be used with CPM3. They run CP/M 3 programs, but they are not the CP/M 3 CCP. ABDOS cannot be used together with CPM3.

RunCPM does not keep the R/O and SYS file attributes: SET [RO] and SET [SYS] are accepted but have no effect.

CP/M 2.2 programs that patch the BDOS, like XSUB, do not work under CP/M 3, as on a real CP/M 3 system. Use the CP/M 3 versions instead.

With the internal CCP the BDOS now sits at 0xFC00 (it was 0xFD00), to make room for a real allocation vector, so STAT and other programs show the real free space of each drive.

The IN/OUT instructions are used to implement the communication between the soft CPU BIOS and BDOS and the equivalent RunCPM functions, therefore these instructions are unusable for any other purpose.

The "video monitor" is assumed to be ANSI/VT100 emulation, as this is the standard for DOS/Windows/Linux distributions. So CP/M applications which are hardcoded for other terminals won't build their screens correctly.<br>
When using a serial terminal emulator, make sure it sends either CR or LF when you press enter, not both (CR+LF), or else it will break the DIR listing on DR's CCP. This is standard CP/M 2.2 behavior.

All the letters for folders/subfolders and file names should be kept in uppercase, to avoid any issues of case-sensitive filesystems (Linux) compatibility.<br>
There's a workaround though which can be implemented on Linux if the kernel is new enough. Refer to [this solution](https://github.com/MockbaTheBorg/RunCPM/issues/204#issuecomment-2648539858) for steps to make a Linux folder case insensitive, if your Linux supports it.

RunCPM at the moment does not support making files read-only or any other CP/M attributes. All the files will be visible and R/W all the time, so be careful. It supports making "disks" read-only though, but only from RunCPM's perspective. The R/O attributes of the disk's containing folder are not modified.

Some applications, like hi-tech C for example, will try to access user areas higher than 15 to verify if they are running on a different CP/M flavor than 2.2. This causes the generation of user areas with letters higher than F. This is an expected behavior and won't be "fixed".

There is a hardware design error on some clones and some revisions of the original Arduino Due that prevents the correct use of the RX0 pin (serial TTL-Port receive pin) when not using the USB programming port for accessing RunCPM on the Arduino Due.
The solution is to use the serial port 1 = RX1 and TX1
For that, you have to replace all occurrences of "Serial." with "Serial1."
https://github.com/MockbaTheBorg/RunCPM/issues/117 - @Guidol70

## AmigaOS

RunCPM runs on AmigaOS 2.04 or later, on any 680x0 processor. It was tested on emulated Amigas (A500 Plus, A600, A1200) with Kickstart 2.04 to 3.2. A ready to use archive with icons and a drive A is on Aminet as misc/emu/RunCPM.lha.

RunCPM is cross-compiled with the m68k-amigaos GCC toolchain, which is available as a Docker image:

`docker run --rm -v "$PWD":/work -w /work amigadev/crosstools:m68k-amigaos make -C RunCPM amiga build`

This builds for the 68020 and later. Add `M68K=68000` for a version that runs on all processors. The other options, like CCP and CPM3, work as on the other platforms.

Start RunCPM from a shell in the folder that holds the A folder. It uses the shell window as its console:
* The Amiga console only knows a part of the ANSI/VT100 sequences, so some full screen applications may not build their screens correctly.
* The cursor keys send the WordStar keys ^E (up), ^X (down), ^S (left) and ^D (right). Other special keys are ignored. Note that ^X deletes to the left of the cursor on the command line of the internal CCP.
* The close gadget of the window ends RunCPM, like EXIT.

## CP/M Software

I have shared my entire CP/M software library [here!](https://drive.google.com/drive/folders/1FZAcIP9_Hf0lCL_FDs1qJCrk2GHdirv8?usp=sharing)<br>
If you have newer/cleaner (closer to the original distribution) versions of the software found here, please consider sending them over so I can update.<br>
Same goes for user guides and other useful documentation.<br>
My intent is to keep here clean copies of useful software which has been tested and proven to work fine with RunCPM.

## Online contact/support

https://discord.gg/WTTWVZ6 - I have created this discord channel to be able to (eventually) meet people in real time and talk about RunCPM. Feel free to join.

## References

https://weblambdazero.blogspot.com/2016/07/cpm-on-stick_16.html<br>
https://lehwalder.wordpress.com/2017/04/17/cpm-auf-dem-arduino-due-mit-runcpm-bzw-cpmdunino/ - in German<br>
https://hackaday.io/project/19560-z80-cpm-computer-using-an-arduino<br>
http://www.chstercius.cz/runcpm/<br>
https://hackaday.com/2014/12/30/z80-cpm-and-fat-file-formats/<br>
https://ubuntuforum-br.org/index.php?topic=120787.0 - in Portuguese<br>
http://mrwrightteacher.net/retrochallenge2018/<br>
https://learn.adafruit.com/z80-cpm-emulator-for-the-samd51-grand-central<br>
https://forum.armbian.com/topic/8569-runcpm-on-armbian-cpm-weekend-fun/<br>
https://blog.hackster.io/z80-cp-m-emulator-runs-on-adafruits-new-grand-central-dev-board-6a28ad73dfbc<br>
https://ht-deko.com/arduino/runcpm.html - in Japanese<br>
https://www.instructables.com/Retro-CPM-Stand-Alone-Emulator/<br>
https://www.hackster.io/news/kian-ryan-s-tiny-2040-build-could-be-the-smallest-cp-m-microcomputer-in-history-5d8eeab29d29<br>

## RunCPM compatible boards tested so far

https://store.arduino.cc/usa/arduino-due<br>
https://store.arduino.cc/products/giga-r1-wifi - CP/M disk on a USB drive, optional Giga Display Shield<br>
https://www.pjrc.com/store/teensy35.html<br>
https://www.pjrc.com/store/teensy36.html<br>
https://www.pjrc.com/store/teensy40.html - With TEENSY4_AUDIO board<br>
https://www.pjrc.com/store/teensy41.html<br>
https://github.com/LilyGO/ESP32-TTGO-T1 - LED on pin 22<br>
https://wiki.wemos.cc/products:lolin32:lolin32_pro - LED on pin 5 (inverted)<br>
https://docs.zerynth.com/latest/official/board.zerynth.doit_esp32/docs/index.html - LED on pin 2<br>
https://docs.espressif.com/projects/esp-idf/en/latest/get-started/get-started-pico-kit.html - No user LED on board<br>
https://www.st.com/en/evaluation-tools/stm32f4discovery.html - SD on Software SPI mode (mounted on EB-STM32F4DISCOVERY-LCD)<br>
https://www.adafruit.com/product/4064<br>
https://github.com/SmartArduino/SZDOITWiKi/wiki/ESP8266---ESPduino-32<br>
https://shop.pimoroni.com/products/tiny-2040?variant=39560012234835<br>

I have seen reports of people being able to run it on the Nucleo F401re, Nucleo F411 and a japanese board called GR-SAKURA.
It was also successfully built and ran on the Kindle Keyboard 3G.

## Building dependencies

For the Arduino DUE, support for it needs to be added through the board manager.<br>
For the Arduino Giga R1, install "Arduino Mbed OS Giga Boards" through the board manager, and the Arduino_USBHostMbed5 library (plus Arduino_GigaDisplay_GFX if using the Display Shield) through the library manager.<br>
For the Teensy, follow the instructions from here: https://www.pjrc.com/teensy/td_download.html<br>
For the ESP32, follow the instructions from here: https://randomnerdtutorials.com/installing-the-esp32-board-in-arduino-ide-windows-instructions/<br>
For the STM32, follow the instructions from here: https://github.com/stm32duino/Arduino_Core_STM32<br>
All boards now use the SdFat 2.x library, from here: https://github.com/greiman/SdFat/<br>
All Arduino libraries can be found here: https://www.arduinolibraries.info/

## SdFat library change

If you get a <b>'File' has no member named 'dirEntry'</b> error, then a modification is needed on the SdFat Library SdFatConfig.h file (line 120 as of version 2.2.3) changing:<br>
```#define SDFAT_FILE_TYPE 3```<br>
to<br>
```#define SDFAT_FILE_TYPE 1```<br>
As file type 1 is required for most of the RunCPM ports.

To find your libraries folder, open the Preferences in Arduino IDE and look at the Sketchbook location field. 

On Windows systems, SdFatConfig.h will be in Documents\Arduino\libraries\SdFat\src


## ESP32 Limitations

The ESP32 build doesn't yet support the analogWrite BDOS call.<br>
The ESP32 build may require additional changes to the code to support different ESP32 boards.<br>
The ESP32 build uses SPI mode for accessing the SD card.<br>

## STM32 Limitations

The STM32 build uses Soft SPI mode for accessing the SD card.<br>

## Arduino Giga R1

The Giga has no SD card slot, so the CP/M disk lives on a USB drive (a pen drive or a USB card reader) plugged into its USB-A host port. The drive is accessed through the same SdFat library as the other boards. The board files are hardware/arduino/giga_usb.h and hardware/arduino/giga_display.h, and RunCPM.ino selects them automatically when building for the Giga.

Building:
* Install the "Arduino Mbed OS Giga Boards" package (board manager), and the SdFat, Arduino_USBHostMbed5 and (if using the Display Shield) Arduino_GigaDisplay_GFX libraries (library manager).
* Set SDFAT_FILE_TYPE to 1 as described in **SdFat library change** above.
* SdFat must also be built with its block device interface enabled, so that it can use the USB drive. Either edit SdFatConfig.h (line 227 as of version 2.3.0) changing<br>
```#define USE_BLOCK_DEVICE_INTERFACE 0```<br>
to<br>
```#define USE_BLOCK_DEVICE_INTERFACE 1```<br>
or, when building with arduino-cli, pass it as a build flag:<br>
```arduino-cli compile -b arduino:mbed_giga:giga --build-property "build.extra_flags=-DUSE_BLOCK_DEVICE_INTERFACE=1" RunCPM```<br>
If this is missing, the build stops with an error saying so.
* The sketch folder must not contain main.c (it is only used for the non-Arduino builds), as the Arduino IDE compiles every source file it finds there.

The USB drive:
* Must be formatted FAT16 or FAT32 (exFAT is not supported), with the usual RunCPM folder structure (A/0, B/0 ...) on its root.
* Not every USB card reader works with the Giga USB host driver. If RunCPM stops at "Initializing SD card." or reports "USB drive did not initialize.", try a different reader or a pen drive.
* RunCPM waits up to 15 seconds for the drive at startup.

The console is the Giga's USB-C port, which shows up as a USB serial port on the computer (for example /dev/ttyACM0 on Linux or a COM port on Windows). The serial speed setting has no effect on it. RunCPM starts when a terminal program opens the port.

Giga Display Shield:
* If the Giga Display Shield is attached, RunCPM also shows the console on it as an 80x24 VT100/ANSI terminal, with cursor addressing, scroll regions, line and character insert/delete, bold/underline/reverse attributes, ANSI colors and the CP437 character set. This is enough for WordStar and other programs installed for a VT100 terminal. Keyboard input still comes from the serial console.
* This is controlled by `#define GIGA_DISPLAY` in RunCPM.ino. Remove or comment it out if there is no Display Shield: no display code is then built and the Arduino_GigaDisplay_GFX library is not needed.
* `#define GIGA_DISPLAY_COLOR` selects the text color: GIGA_DISPLAY_WHITE (default), GIGA_DISPLAY_GREEN or GIGA_DISPLAY_AMBER. GIGA_DISPLAY_FG, GIGA_DISPLAY_BOLD and GIGA_DISPLAY_BG can be defined as RGB565 values for custom colors.
* If the picture is upside down, define GIGA_DISPLAY_ROTATION as 3.

## Dedications

I dedicate this software to:<br>
* *Krzysztof Kliś* -  For writing the Arduino hardware interface and helping with debugging/testing.<br>
* *Yeti* - For being an awesome agitator since RunCPM went on GitHub.<br>
* *Wayne Hortensius* - For going deep into the code and bringing even more CP/M 2.2 compatibility to disk routines.<br>
* All the other folks who are actively helping with finding/fixing bugs and issues on Github - thanks guys.<br>

I dedicate it also to the memory of some awesome people who unfortunately are not among us anymore:<br>
* *Mr. Gary Kildall* - For devising an operating system which definitely played a role on changing the world.<br>
* *Mr. Jon Saxton* - For finding the very first RunCPM bug back in 2014.<br>
* *Dr. Richard Walters* - For writing the Z80 version of mumps, one of the most useful and fun languages I had the joy to use.<br>
* *Mr. Tom L. Burnett* - For helping me with testing/debugging many different CP/M 2.2 applications on RunCPM.<br>

May the computers in heaven be all 8-bit.<br>

## Donations

Last but not least, if you feel like making a donation to help the project move forward, feel free to do so by clicking [here!](http://paypal.me/MockbaTheBorg)<br>
These will help me source more hardware and other things that assist on the RunCPM development.
<hr>
###### The original copy of this readme file was written on WordStar 3.3 under RunCPM
