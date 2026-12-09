# Custom Fritzing Parts

This directory contains custom Fritzing components created for the Chromebook Smart Battery Emulator project.

## HP GB02XL Battery Connector

File: [HP_GB02XL_Battery_Connector.fzpz](HP_GB02XL_Battery_Connector.fzpz)

A custom 10-pin battery connector based on the HP GB02XL battery connector used in the HP Chromebook 11A G6 EE (AMD Careena).

The component includes Breadboard and Schematic views with individually accessible pins.

### Pinout

| Pin | Wire color | Signal |
| --- | --- | --- |
| 1 | Black | GND |
| 2 | Black | GND |
| 3 | Black | GND |
| 4 | Yellow | BAT_PRESENT |
| 5 | Green | NTC |
| 6 | White | SDA |
| 7 | Blue | SCL |
| 8 | Red | VBAT+ |
| 9 | Red | VBAT+ |
| 10 | Red | VBAT+ |

### Installation

1. Download the `.fzpz` file.
2. Open Fritzing.
3. Select **File → Open**.
4. Open the downloaded `.fzpz` file.
5. Find the imported component in the **My Parts** bin.
6. Drag the component into your project.

### Limitations

- The connector artwork is a simplified representation of the original connector.
- The physical dimensions and PCB footprint have not been verified.
- This component is intended for wiring diagrams and documentation, not PCB manufacturing.
- Always verify the connector orientation and pinout before connecting power.

## License

The custom battery connector component is provided under the [MIT License](../../LICENSE).
