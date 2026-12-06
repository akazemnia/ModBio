# Your photographed DO board: start here

Your Amazon order confirms **SEN0237-A**. When ready to calibrate, use [the calibration guide](DO_CALIBRATION.md) and **firmware/ModBioDOCalibration/ModBioDOCalibration.ino**. The raw electrical test below remains useful for troubleshooting.

The photo shows a three-wire Gravity analog DO board, labelled Dissolved Oxygen Sensor V1.0. It differs from the earlier SEN0680 product link. Do not use the RS485 wiring, 12 V supply, calibration instructions or ModBioWaterQuality sketch for this board's DO connection.

## First test: electrical readings

1. Unplug USB. Keep motor/heater/pump power disconnected. Place the sensor board beside the UNO on a dry, nonconductive surface.
2. Check the board labels: red `+` to UNO **5V**, black `-` to **GND**, blue `A` to **A0**. Keep the probe's round plug attached to its board. No RS485 adapter is needed for this analog board.
3. Reconnect USB. Open **firmware/ModBioAnalogDO/ModBioAnalogDO.ino** in Arduino IDE. Uploading replaces the program on the UNO; saved motor files remain unchanged.
4. Select Arduino Uno and its USB port. Upload. Open Serial Monitor at **115200 baud**, with the dashboard disconnected.
5. Readings appear once per second. Send a screenshot after about 30 seconds.

`ADC` is the raw input reading. `approx_mV` is an estimated signal voltage assuming 5.000 V supply. `min`/`max` show variation across ten samples. `DO=NOT_CALIBRATED` is expected. Even an unplugged input can produce numbers; this is not an accuracy test.

## Before liquid measurements

Identify the actual probe and confirm its preparation. The matching [DFRobot analog kit](https://wiki.dfrobot.com/sen0237-a) uses a galvanic probe with filling solution and a membrane; it is not the previously linked optical probe. Ask the lab instructor to check filling and membrane condition before measurement. Do not add chemicals based on the earlier optical-probe instructions.

Next: verify preparation, measure water temperature with a separate thermometer, then calibrate using the analog probe's procedure. This sketch reports neither temperature nor mg/L and does not connect to the dashboard.
