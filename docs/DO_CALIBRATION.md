# Calibrate your SEN0237-A dissolved oxygen probe

Open **firmware/ModBioDOCalibration/ModBioDOCalibration.ino** in Arduino IDE.
This is for the analog kit confirmed by your Amazon order, not the SEN0680 optical/RS485 sensor.
It captures calibration values, saves them on the UNO, and then reports estimated dissolved oxygen in **mg/L**. It does not connect to the dashboard or run the motor.

## Before starting

- Have your instructor prepare/check the probe's **0.5 mol/L NaOH filling solution** and membrane. This corrosive electrolyte is needed even for a signal test; it is separate from calibration water.
- Have a separate thermometer. This sketch cannot measure temperature.
- Keep motor, heater and other actuator power disconnected. Uploading replaces the program currently running on the UNO.
- With USB unplugged, connect the signal board **+ to 5V**, **− to GND**, **A to A0**; connect the probe to the board's BNC socket. Plug USB back in.
- Select **Arduino Uno** and its current USB port, then upload. No extra library installation is needed: EEPROM is included with the Arduino AVR board package.
- Disconnect the dashboard. Open Serial Monitor at **115200 baud**, select **Newline**. Commands are uppercase. Do not send the backticks shown in this guide.

## First calibration: one temperature

1. Prepare purified water with an air pump running for 10 minutes. Stop the pump, let visible bubbles clear, then immerse the probe's sensing end. Keep the electronics dry. Gently stir the water during readings without introducing bubbles.
2. Send `BEGIN1`. Keep the probe in this sample for at least 90 seconds and until the signal and thermometer reading settle; longer may be needed. The sketch checks the last 10 seconds for signal stability. `CAL=READY_IF_SAMPLE_IS_PREPARED` only checks the electrical signal; it cannot confirm oxygen saturation or correct probe preparation.
3. Read the thermometer. If it reads **23.6°C**, send `CAL 23.6`. Use your actual value, not this example. The sketch prints the captured temperature and estimated voltage.
4. Send `SAVE`. Wait for **Saved**. Your calibration survives USB disconnection and reset.
5. For a measurement, place the probe in your test water, gently stir, and allow the probe to settle. Measure that water's temperature. For example, send `TEMP 23.4` only if the thermometer reads **23.4°C**. Read the `DO_mg_L` output once stable.

This mode only reports oxygen within **1°C of the saved calibration temperature**. That is a conservative project restriction, not a manufacturer accuracy specification. Update `TEMP` as the sample temperature changes. If you need a wider temperature range, use two points below.

## Optional: two temperatures

Use `BEGIN2` instead of `BEGIN1`. Prepare two oxygen-saturated purified-water samples at different temperatures, both within **0–40°C**. This sketch requires at least **5°C separation** for a usable fitted slope; this separation is a project safeguard.

Capture the first with `CAL <measured temperature>`, move to the second sample, wait at least 90 seconds and for stability again, then capture the second with the same command. Either temperature order is accepted. Send `SAVE` only after both captures. Measurements are limited to the temperature interval between them.

Both calibration points represent **oxygen saturation at different temperatures**. The second point is not a zero-oxygen solution.

## Commands

| Command | Meaning |
| --- | --- |
| `HELP` | Show instructions |
| `BEGIN1` / `BEGIN2` | Start a new calibration; previous saved values remain until SAVE |
| `CAL 23.6` | Capture the current stable signal at the thermometer temperature |
| `SAVE` | Store completed calibration in EEPROM |
| `CANCEL` | Discard the calibration session and retain previous saved values |
| `TEMP 23.6` | Set current sample temperature manually; required after reset or SAVE |
| `STATUS` | Print saved and unsaved calibration points |
| `CLEAR` | Erase only this sketch's DO calibration |

## Understanding the output and limits

- `approx_mV` assumes the UNO reference is 5.000 V. Calibration and measurement should use the same board and stable supply. Changing the probe, electrolyte, reference setting, or wiring calls for another calibration.
- `DO=NOT_CALIBRATED` means no valid saved calibration exists. `DO=ENTER_TEMP` asks for the thermometer reading.
- A zero or above-3 V measurement produces `DO=CHECK_SIGNAL`. Zero can result from a wiring/preparation problem or very low oxygen; software cannot distinguish these. Do not interpret it as confirmed zero oxygen.
- Calibration rejects voltages below 100 mV, above 3000 mV, or a 10-second spread above 3 ADC counts. These are troubleshooting safeguards, not a connectivity or accuracy certification. Check the setup if capture fails; do not invent a calibration value.
- Results use DFRobot's freshwater saturation table with interpolation for fractional temperatures. The single-point formula uses its 35 mV/°C adjustment; two points supply the voltage/temperature slope. No salinity or atmospheric-pressure correction is included. Saltwater or different pressure conditions require additional treatment.
- Saving a point is calibration, not independent validation. Check accuracy against an independent reference before using these readings to control an experiment.
- EEPROM storage begins at byte 256 and has a format marker and checksum. It does not overwrite this project's pH calibration at byte 64. Other sketches do not automatically use these saved DO values.
- The raw `ModBioAnalogDO` sketch remains available. The dashboard currently speaks the motor protocol, so use Serial Monitor for this calibration sketch.

Sources: [DFRobot calibration procedure](https://wiki.dfrobot.com/sen0237-a/docs/22521), [DFRobot measurement equations and table](https://wiki.dfrobot.com/sen0237-a/docs/20892), [probe preparation](https://wiki.dfrobot.com/sen0237-a/docs/22518).

## Software verification

Compiled for Arduino Uno (`arduino:avr:uno`): **10,474 bytes flash; 664 bytes global RAM**. Host tests exercise the sketch's single/two-point capture, reversed temperature order, calibration persistence and corruption rejection, temperature restrictions, formula values, zero/over-range/unstable signal rejection, incomplete SAVE, and malformed commands. These checks passed; the sketch has not been uploaded or physically calibrated as part of this change.

From the ModBio folder, the host tests can be repeated with:

```sh
c++ -std=c++17 -Wall -Wextra -I tests/water_quality tests/do_calibration/test.cpp -o /tmp/modbio-do-calibration-test
/tmp/modbio-do-calibration-test
```
