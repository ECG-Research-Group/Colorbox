# Colorbox

**A standardized open-source instrument for measuring sample colour.**

Colorbox measures colour using an Atlas Scientific EZO-RGB sensor. It displays RGB values, CIE x/y chromaticity coordinates and Luminance reading on an OLED screen.

Originally developed to study post-mortem color changes in fish fillets, however Colorbox can be adapted to other laboratory and environmental applications.


<a href="docs/images/08_rgb_assembly_combined.png">
  <img src="docs/images/08_rgb_assembly_combined.png" alt="Colorbox assembly showing the main frame, detachable control panel, embedded magnets, acrylic window, RGB sensor, buttons and OLED display" width="900">
</a>


The sample rests on 1mm acrylic glass above the sensor. Separate Read and Calibrate buttons provide control from a detachable front panel secured by embedded magnets.

## How it works

The EZO-RGB sensor communicates with a microcontroller over I2C. Its built-in illumination lights the sample through the acrylic glass.

Pressing Read triggers 20 sampling attempts. It then proceeds calculating the median of the available values for each field and displays the results on the OLED.

Before measuring, position a white calibration reference sheet over the sensor and press Calibrate.

>[!IMPORTANT] 
Keep the lighting and sample position consistent between calibration and measurements.

## Built to be shared

Colorbox brings together commercially available electronic modules, a custom perfboard and a 3D-printed enclosure. This repository shares the firmware, parts list, assembly illustrations and instructions to help others understand, reproduce and adapt the instrument.

The project is still being documented. The wiring guide remains provisional and needs to be reconciled with the controller listed in the parts list.

## Build and use

1. Review the [hardware and parts list](hardware/README.md) and confirm the [wiring](hardware/wiring/README.md) for your controller.
2. Follow the [assembly guide](docs/assembly.md).
3. [Configure the RGB sensor](firmware/ezo_rgb_setup/README.md) for I2C communication and set its LED brightness.
4. [Upload the firmware](firmware/colorbox/README.md), [calibrate](docs/calibration.md) and follow the [operating procedure](docs/operation.md).
5. Check the [data format](docs/data-format.md) for an explanation of the displayed readings.

## Repository layout

| Path                                    | Contents                                        |
| --------------------------------------- | ----------------------------------------------- |
| [firmware/](firmware/README.md)         | Microcontroller code and setup status           |
| [hardware/](hardware/README.md)         | Parts list, wiring and mechanical designs       |
| [docs/](docs/README.md)                 | Assembly, calibration, operation and references |
| [example-data/](example-data/README.md) | Examples and availability                       |
| [LICENSES/](LICENSES/README.md)         | License scope and notices                       |

