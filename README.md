# Chromebook Smart Battery Emulator

An Arduino-based SMBus Smart Battery emulator that allows a Chromebook to operate without its original lithium-ion battery using an external DC power supply.

Developed and tested on the HP Chromebook 11A G6 EE (AMD Careena), originally equipped with an HP GB02XL Smart Battery.

![Completed installation](photos/completed-installation.jpg)

## Motivation

The HP Chromebook 11A G6 EE does not power on without a connected battery, even when an external charger is connected.

This makes the Chromebook unusable when the original battery is missing or defective.

The purpose of this project is to restore the functionality of such devices without purchasing a replacement battery.

The solution consists of two main components:

- An Arduino Nano that emulates the original Smart Battery communication protocol.
- An LM2596 DC-DC buck converter that supplies power through the original battery connector.

No actual battery cells are required.

This solution is particularly useful for repurposing older Chromebooks as stationary computers, home servers, thin clients or experimental Linux machines.

## Features

- SMBus Smart Battery emulation at 7-bit address `0x0B`.
- Implementation of commonly used Smart Battery System (SBS) commands.
- SMBus Word Read and Block Read responses.
- Packet Error Code (PEC) calculation using CRC-8.
- TI-style ManufacturerAccess and OperationStatus emulation.
- Serial logging of SMBus transactions.
- Operation without physical battery cells.
- Compact installation inside the original battery compartment.
- Low-cost and readily available hardware components.
- No Chromebook motherboard firmware modifications required specifically for battery emulation.

## Tested hardware

| Component | Description |
| --- | --- |
| Chromebook | HP Chromebook 11A G6 EE |
| Board | Careena (AMD Grunt platform) |
| Processor | AMD A4-9120C |
| Original battery | HP GB02XL |
| Original battery voltage | 7.7 V |
| Original battery energy | 47.3 Wh |
| Original battery controller | Texas Instruments BQ40Z552 |
| Emulator | Arduino Nano |
| Microcontroller | ATmega168 |
| DC-DC converter | LM2596 |
| External power supply | 18 V DC |
| Emulated battery voltage | 8.1 V DC |

The emulator was tested with both the original ChromeOS firmware and MrChromebox Full ROM UEFI firmware running Linux.

Compatibility with other Chromebook models has not yet been verified.

## Safety warnings

> **WARNING**
>
> This project is intended for battery-free operation only.
>
> - Do not connect real battery cells.
> - Do not connect a charger to the Chromebook's USB-C charging port while using the emulator.
> - Adjust the DC-DC converter to 8.1 V before connecting the Chromebook.
> - Verify all connections and polarity using a multimeter.
> - Ensure proper electrical insulation and adequate cooling.
> - Use a suitable current-limited power supply and overcurrent protection.
>
> The emulator does not implement real battery monitoring, charging control, cell balancing or battery protection.
>
> Incorrect wiring or excessive voltage may permanently damage the Chromebook.
>
> Perform this modification at your own risk.

## Hardware requirements

- Arduino Nano with ATmega168.
- LM2596 adjustable DC-DC buck converter.
- Original HP GB02XL battery connector and cable.
- 10 kΩ resistor.
- External DC power supply.
- DC barrel jack.
- Connecting wires and electrical insulation.

Optional components:

- Power indicator LED.

## Wiring diagram

![Wiring diagram](hardware/wiring-diagram.png)

The LM2596 converter supplies 8.1 V to both the Chromebook battery power terminals and the Arduino Nano VIN pin.

The Arduino communicates with the Chromebook Embedded Controller (EC) through the original battery SMBus interface.

The battery presence signal is connected directly to GND, and the thermistor input is connected to GND through a 10 kΩ resistor.

The editable Fritzing project and custom battery connector component are available in the [hardware directory](hardware/).

### Battery connector pinout

The pin numbering corresponds to the connector orientation shown in the wiring diagram.

| Pin | Wire color | Signal | Connection |
| --- | --- | --- | --- |
| 1 | Black | GND | Common GND |
| 2 | Black | GND | Common GND |
| 3 | Black | GND | Common GND |
| 4 | Yellow | BAT_PRESENT | GND |
| 5 | Green | NTC | GND through 10 kΩ |
| 6 | White | SDA | Arduino A4 |
| 7 | Blue | SCL | Arduino A5 |
| 8 | Red | VBAT+ | 8.1 V |
| 9 | Red | VBAT+ | 8.1 V |
| 10 | Red | VBAT+ | 8.1 V |

Always verify the connector orientation and pinout before applying power. Do not rely solely on wire colors.

### Arduino Nano connections

| Arduino pin | Connection |
| --- | --- |
| VIN | LM2596 OUT+ (8.1 V) |
| GND | Common GND |
| A4 | SMBus SDA |
| A5 | SMBus SCL |

Do not connect the 8.1 V supply to the Arduino 5V pin.

## Firmware

The Arduino firmware is available in the [firmware directory](firmware/battery_emulator/).

The firmware uses the standard Arduino `Wire` library.

### Emulated battery parameters

The firmware returns predefined battery parameters based on the original HP GB02XL Smart Battery.

| Parameter | Emulated value |
| --- | --- |
| SMBus address | 0x0B |
| Manufacturer name | 333-17-DA-A |
| Device name | GB02047XL |
| Chemistry | LION |
| Voltage | 8100 mV |
| Design voltage | 7700 mV |
| Design capacity | 6150 mAh |
| Full charge capacity | 6150 mAh |
| Remaining capacity | 4920 mAh |
| State of charge | 80% |
| Current | 0 mA |
| Cycle count | 70 |
| BatteryStatus | 0x00C0 |
| OperationStatus | 0x0000038F |

These values are predefined and do not represent actual electrical measurements.

### SMBus implementation

The firmware implements a subset of the Smart Battery System specification required for communication with the Chromebook Embedded Controller.

It also supports the TI-style OperationStatus transaction observed during communication with the original battery controller.

The OperationStatus subcommand `0x0054` is selected through ManufacturerAccess (`0x00`), and the response is returned through ManufacturerBlockAccess (`0x44`).

### Serial debugging

The firmware provides serial logging of SMBus transactions for debugging and further development.

The logging implementation is designed to work within the limited memory resources of the ATmega168 microcontroller.

## Physical installation

The emulator and DC-DC converter are installed inside the original battery compartment.

Several components of the LM2596 module were relocated in the demonstrated installation to reduce its overall height and allow the Chromebook enclosure to close.

![DC-DC converter](photos/dc-dc-converter.jpg)

The Arduino Nano is installed separately inside the battery compartment.

![Arduino Nano](photos/arduino-nano.jpg)

An external DC barrel jack and a green power indicator LED were installed directly into the Chromebook enclosure.

![External power input](photos/external-power-input.jpg)

Additional installation photographs are available in the [photo gallery](photos/).

## Results

The Chromebook successfully powers on and operates without its original battery.

The Embedded Controller recognizes the Arduino-based emulator as a Smart Battery and exposes the emulated battery information to the operating system.

![Battery status in Linux](photos/battery-status-linux.png)

The Linux power management system reports:

- Battery charge: 80%.
- Battery voltage: 8.1 V.
- Design energy: approximately 47.4 Wh.
- Full charge capacity: 100% of design capacity.

The Chromebook operates entirely from an external DC power supply, without physical battery cells installed.

## Limitations

- Battery parameters are predefined rather than measured.
- The reported state of charge remains constant.
- The emulator does not measure actual current, voltage or temperature.
- Battery charging and protection are not implemented.
- Only a subset of the Smart Battery System specification is implemented.
- The external power supply must remain connected during operation.
- Unexpected power loss results in immediate shutdown.
- Compatibility with other Chromebook models has not been verified.

## References

- [Smart Battery System](https://sbs-forum.org/)
- [SMBus specifications](https://www.smbus.org/)
- [Arduino Wire library](https://docs.arduino.cc/language-reference/en/functions/communication/wire/)
- [Texas Instruments LM2596](https://www.ti.com/product/LM2596)
- [Fritzing](https://fritzing.org/)

## License

This project is released under the [MIT License](LICENSE).

This is an independent experimental project and is not affiliated with HP, Google, Arduino or Texas Instruments.

