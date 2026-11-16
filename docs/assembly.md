# Assembly

## Prepare

- [ ] Gather the components in the [BOM](../hardware/BOM.csv).

## Make the perfboard

- [ ] Build the custom-perfboard using the [wiring guide](../hardware/wiring/README.md).


## Assembling 
- [ ] Mount the RGB probe in the threaded hole.
- [ ] Mount the custom perfboard on the inside wall of the enclosure using hot glue.
- [ ] Connect the control panel to the perfboard using JST-XH cables, then attach the panel to the enclosure.

## Assembly drawings

![Combined RGB enclosure and control panel assembly drawing](images/08_rgb_assembly_combined.png)

## Set up the firmware

1. [Switch the sensor from UART to I2C](../firmware/ezo_rgb_setup/README.md).
2. Upload the [ColorBox firmware](../firmware/colorbox/README.md).
3. Set the desired LED brightness (*50% was used in this setup*).

## Calibrate and verify

1. Follow the [calibration guide](calibration.md).
2. Take a reading and check the [OLED output](data-format.md).

