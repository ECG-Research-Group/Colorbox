# Data format

## OLED output

![Example OLED output: Sample 12, Cal No, R 123, G 145, B 178, CIE x 0.321 and y 0.355, Lum 482](images/05_oled-output.png)

- **Sample:** starts at zero; increments after each read/calibration button action and display update.
- **Cal — `Yes`:** The calibration button was pressed and the firmware sent a calibration command. 
- **Cal — `No`:** The reading came from the Read button command. This records the action; it does not indicate whether the sensor is calibrated.
- **R, G, B:** median colour channels (*integer*).
- **CIE x, y:** median chromaticity coordinates (*three decimals*).
- **Lum:** median luminance/light-intensity (*integer*).

>[!NOTE] 
> Each press of the read button triggers 20 sampling attempts, then calculates the median for each field.


