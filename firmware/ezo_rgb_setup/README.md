# EZO-RGB setup

Use this setup to switch the RGB sensor from **UART to I2C** and choose its LED brightness. This build uses **50%**.

## 1. Switch to I2C

Switch the sensor from UART to I2C before using this sketch. Instructions can be found in the [UART-to-I2C switching guide](https://www.instructables.com/UART-AND-I2C-MODE-SWITCHING-FOR-ATLAS-SCIENTIFIC-E/) (use the Pump example for the equivalent RGB connections). After switching, follow the [I2C wiring guide](../../hardware/wiring/README.md).

>[!IMPORTANT] 
> Manually switching to I2C will set the I2C address to 112 (0x70)


![UART-to-I2C switch: connect TX to INT, leave RX disconnected, and wait for the indicator to turn blue](../../docs/images/03_ezo-rgb-uart-to-i2c.png)


Diagram cropped from the [Atlas Scientific datasheet, page 41](https://files.atlas-scientific.com/EZO_RGB_Datasheet.pdf#page=41). 

## 2. Set brightness

1. Upload [ezo_rgb_setup.ino](ezo_rgb_setup.ino).
2. Open Serial Monitor at **9600 baud**, with **Carriage return** enabled.
3. Send these commands one at a time, waiting for each response:

| Command | Purpose                                                                    |
| ------- | -------------------------------------------------------------------------- |
| `112`   | Select the sensor at its default I2C address                               |
| `L,50`  | Set LED brightness to 50%; choose another value from 0 to 100 if preferred |
| `R`     | Check a sensor reading                                                     |


![Target LED brightness examples: L,0 for 0%, L,32 for 32%, and L,100 for 100%](../../docs/images/02_ezo-rgb-brightness.png)

Diagram cropped from the [Atlas Scientific datasheet, page 49](https://files.atlas-scientific.com/EZO_RGB_Datasheet.pdf#page=49). 
