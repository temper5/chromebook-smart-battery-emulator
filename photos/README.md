# Project Photos

Photos of the completed Chromebook Smart Battery Emulator installation and its operation.

## Internal installation

The emulator and DC-DC converter are installed inside the original battery compartment.

![Completed installation](completed-installation.jpg)

## DC-DC converter

The modified LM2596 buck converter with relocated components to fit inside the Chromebook enclosure.

![DC-DC converter](dc-dc-converter.jpg)

## Arduino Nano

The Arduino Nano implements the SMBus Smart Battery emulation.

![Arduino Nano](arduino-nano.jpg)

## External power input

A DC barrel jack and a green LED power indicator installed directly into the Chromebook enclosure.

![External power input](external-power-input.jpg)

## Battery emulation in Linux

The emulated Smart Battery is successfully detected by the Linux power management system.

Reported battery parameters:

- Battery model: GB02047
- Technology: Lithium-ion
- State of charge: 80%
- Voltage: 8.1 V
- Design capacity: 47.4 Wh
- Battery health: 100%

These values are emulated by the Arduino firmware and do not represent an actual battery.

![Battery status in Linux](battery-status-linux.png)
