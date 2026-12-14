#ifndef GIGA_USB_H
#define GIGA_USB_H

// Arduino Giga R1 using a USB flash drive on the USB-A host port.
//
// The Giga has no on-board SD slot. The drive is accessed through the same
// Greiman SdFat library used by the other ports: a small adapter exposes the
// mbed USBHostMSD driver as an SdFat FsBlockDevice, and "SD" is a FatVolume
// mounted on it, so abstraction_arduino.h is used unchanged.
//
// Requirements:
//  - Board package: "Arduino Mbed OS Giga Boards" (arduino:mbed_giga)
//  - Libraries: SdFat 2.x (with SDFAT_FILE_TYPE 1) and Arduino_USBHostMbed5
//  - SdFat must be built with USE_BLOCK_DEVICE_INTERFACE set to 1, either by
//    editing SdFat/src/SdFatConfig.h or by passing the build flag
//    -DUSE_BLOCK_DEVICE_INTERFACE=1 (arduino-cli: --build-property
//    "build.extra_flags=-DUSE_BLOCK_DEVICE_INTERFACE=1")
//  - The USB drive must be formatted FAT16/FAT32.

#include <Arduino_USBHostMbed5.h>

#if !USE_BLOCK_DEVICE_INTERFACE
#error "Giga USB host support needs SdFat built with USE_BLOCK_DEVICE_INTERFACE=1 (see hardware/arduino/giga_usb.h)"
#endif

#define LED LED_BUILTIN
#define LEDinv 1
#define board_analog_io
#define board_digital_io
#define BOARD "Arduino Giga R1 (USB host)"
#define board_giga
#define USB_CONNECT_TIMEOUT 15000 // ms to wait for the USB drive to enumerate

// Presents the mbed USB mass storage driver as an SdFat block device
class GigaUsbBlockDevice : public FsBlockDeviceInterface {
  public:
    bool begin() {
        // The USB-A port VBUS is switched by PA_15 on the Giga.
        // Power-cycle it so a drive left powered by a previous run re-enumerates.
        pinMode(PA_15, OUTPUT);
        digitalWrite(PA_15, LOW);
        delay(500);
        digitalWrite(PA_15, HIGH);
        unsigned long start = millis();
        while (!_msd.connect()) {
            if (millis() - start > USB_CONNECT_TIMEOUT) {
                Serial.print("No USB drive found.\r\n");
                return (false);
            }
            delay(250);
        }
        // Card readers can take a few seconds to report media ready
        int tries = 0;
        while (_msd.init() != 0 && ++tries < 10)
            delay(500);
        if (tries == 10) {
            Serial.print("USB drive did not initialize.\r\n");
            return (false);
        }
        if (_msd.get_read_size() != 512) {
            Serial.print("USB drive sector size is not 512 bytes.\r\n");
            return (false);
        }
        return (true);
    }
    bool isBusy() { return (false); }
    bool readSector(uint32_t sector, uint8_t *dst) {
        return (readSectors(sector, dst, 1));
    }
    bool readSectors(uint32_t sector, uint8_t *dst, size_t ns) {
        return (_msd.read(dst, (mbed::bd_addr_t)sector * 512, (mbed::bd_size_t)ns * 512) == 0);
    }
    uint32_t sectorCount() { return ((uint32_t)(_msd.size() / 512)); }
    bool syncDevice() { return (true); }
    bool writeSector(uint32_t sector, const uint8_t *src) {
        return (writeSectors(sector, src, 1));
    }
    bool writeSectors(uint32_t sector, const uint8_t *src, size_t ns) {
        return (_msd.program(src, (mbed::bd_addr_t)sector * 512, (mbed::bd_size_t)ns * 512) == 0);
    }

  private:
    USBHostMSD _msd;
};

// FatVolume offers the same open/exists/mkdir/remove calls as SdFat,
// begin() is adapted to first bring up the USB drive.
class GigaUsbVolume : public FatVolume {
  public:
    bool begin(GigaUsbBlockDevice *dev) {
        if (!dev->begin())
            return (false);
        if (FatVolume::begin(dev) || FatVolume::begin(dev, true, 0))
            return (true);
        Serial.print("USB drive has no FAT16/FAT32 volume.\r\n");
        return (false);
    }
};

GigaUsbBlockDevice gigaUsbDev;
GigaUsbVolume SD;
#define SDINIT &gigaUsbDev

#endif
