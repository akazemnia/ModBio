# First pH and dissolved oxygen test

**Hardware correction after your photo:** your photographed DO board is a three-wire analog board, not the SEN0680 RS485 model linked earlier. For that board, use [the analog DO guide](ANALOG_DO_START.md) and `ModBioAnalogDO`. The DO instructions below apply only to the earlier linked RS485 hardware. Do not apply 12 V to the photographed analog board.

**Goal:** get reliable readings in test liquids, before connecting these readings to motor, heating or pump control. No target reactor pH is needed yet.

Open **firmware/ModBioWaterQuality/ModBioWaterQuality.ino** inside the ModBio folder. Keep its companion `WaterQuality.h` file in the same folder. No extra library installation is needed.

## Hardware from the earlier product links

| Part | What it does |
|---|---|
| [SEN0161-V2 pH kit](https://www.dfrobot.com/product-1782.html) | Measures acidity/alkalinity. Its small board converts the probe signal into a voltage the UNO can read. |
| [SEN0680 freshwater DO probe](https://www.dfrobot.com/product-3008.html) | Uses an internal optical measurement to measure oxygen dissolved in water. It also measures water temperature. |
| [DFR0845 adapter](https://www.dfrobot.com/product-2392.html) | Translates the DO probe's RS485 messages for the UNO. It also provides an isolated 12 V output for this probe. |

DO means dissolved oxygen; OD means optical density. These are different measurements. The DO probe's internal light measurement does not require your separate laser or a spectrometer.

## 1. Start with pH

Switch off/disconnect motor, pump and heater power before uploading. Uploading this sensor sketch **replaces the motor program on the UNO**. The saved motor files remain available to upload again. Close the browser's Arduino connection.

Unplug USB while wiring. Use the labels on the pH board:

| pH kit connection | Connect to |
|---|---|
| Probe's round BNC plug | BNC socket on its pH board |
| Board `+` | UNO `5V` |
| Board `-` | UNO `GND` |
| Board `A` (signal) | UNO `A1` |

Keep the pH board and BNC connector dry, raised off the bench. Follow the [probe preparation and storage instructions](https://wiki.dfrobot.com/sen0161-v2/docs/20941): condition the probe in 3 mol/L KCl for 8 hours for first use, and keep the glass bulb moist in its storage cap afterward. Do not store it in distilled water.

1. Connect USB. Open the sketch in Arduino IDE; select **Arduino Uno** and its USB port.
2. Leave `#define MODBIO_DO_ENABLED 0` as it is for this pH-only test.
3. Click **Upload**. Open **Serial Monitor**, choose **115200 baud** and **Newline**.
4. Lines appear once a second. `ph_adc` is the raw electrical reading; pH shows `NA,NEEDS_CALIBRATION` until you calibrate. `DO DISABLED` is expected.

## 2. Calibrate pH

Have fresh **pH 7.00 and 4.00** buffers ready. These commands are specific to this sketch; they differ from DFRobot's example. Use buffers and samples at a similar, measured temperature, preferably near 25°C for this initial test. This version does **not** compensate pH for temperature.

1. Type `PHBEGIN` and send it.
2. Rinse the probe with distilled water, gently blot excess droplets without rubbing the glass, and place it in pH 7.00 buffer. Wait until the reading settles—allow roughly two minutes or longer if necessary.
3. Send `PH7`. The program requires a stable ten-second reading window. If it says “Not stable,” wait and retry.
4. Rinse, move to pH 4.00 buffer, let it settle, then send `PH4`.
5. Send `PHSAVE`. Both points are now saved in the UNO and survive power-off.
6. Rinse and check fresh portions of both buffers. Readings should return close to their labelled pH. Record the difference and liquid temperature; investigate if the error exceeds your test's tolerance. Then try your water sample.

`PHCANCEL` abandons a calibration in progress. `PHCLEAR` erases this sketch's saved calibration. Never calibrate using unknown water as a buffer. If calibrating above pH 7 will be important, we should extend the procedure for standards that cover that range.

## 3. Add DO using your DFR0845

Disconnect USB again. **These connections are for DFR0845 specifically.** It converts the UNO's 5 V supply to an isolated 12 V output; the DO probe must not connect directly to UNO 5 V. Leave the adapter's separate **12V-IN** socket unused for this low-power sensor test.

| From | To |
|---|---|
| UNO `5V` | DFR0845 UART-side `+` |
| UNO `GND` | DFR0845 UART-side `-` |
| UNO `D6` | DFR0845 `T` (adapter transmits) |
| UNO `D7` | DFR0845 `R` (adapter receives) |
| DFR0845 RS485-side `12V` output | DO brown wire |
| DFR0845 RS485-side `GND` | DO black wire |
| DFR0845 `A` | DO yellow wire |
| DFR0845 `B` | DO blue wire |

Both boards need 5 V/GND connections: use a suitable distribution connector or breadboard rail for the low-voltage UNO side if needed. Keep the adapter's isolated RS485 ground on the sensor side; do not add a wire across the isolation to UNO ground. Follow [adapter labels](https://wiki.dfrobot.com/dfr0845/) and [DO cable labels](https://wiki.dfrobot.com/sen0680/).

Remove the DO probe's protective rubber cover before measuring; avoid touching/scratching the optical tip. Immerse the sensing end in clean water with no bubbles trapped against it. Keep connector joints and electronics dry.

1. Change `#define MODBIO_DO_ENABLED 0` to `#define MODBIO_DO_ENABLED 1` and upload again.
2. Open Serial Monitor at 115200. Allow the probe to settle; the stated response time is up to 60 seconds.
3. Read `do_mg_L` (oxygen concentration), `do_sat_pct` (air-saturation percentage), and `water_temp_C` (actual probe temperature).
4. `OK_UNVERIFIED` means a valid message arrived, **not** that measurement accuracy has been verified. `TIMEOUT` means no reply: check power, T/R, A/B, and factory address 1 / 4800 baud. Failed or stale readings become `NA`, never zero oxygen.

The code reads the probe's existing calibration; it does not change DO calibration, pressure or salinity settings. Compare with a reference instrument or a properly prepared standard before relying on the results. Follow DFRobot's [DO calibration procedure](https://wiki.dfrobot.com/sen0680/docs/21672) with your lab instructor; ordinary tap water is not automatically a 100% reference.

## What this test establishes

- pH: wiring works, both calibration points can be saved, buffer readings repeat after unplug/replug.
- DO: readings arrive consistently and temperature agrees reasonably with an independent thermometer.
- Both together: readings remain stable when both probes share the same water. Compare with each probe alone if pH shifts.

Save the Serial Monitor text with the date, liquids and temperature. Rows are CSV; lines beginning `#` are instructions/status. The dashboard does not read this new format yet.

## Before combining with the reactor

We still need your operating temperature, expected pH range, medium/salt content, and intended run duration. These do not block the bench test. This pH probe is lab-grade and can drift over extended measurements; DFRobot recommends an industrial version for continuous use. The DO model is freshwater and specified for 0–40°C. Neither link establishes compatibility with your sterilization process.

The pH ADC input cannot reliably detect an unplugged probe; plausible numbers do not prove a working sensor. Recheck calibration after changing the UNO supply, wiring, or probe. Nominal millivolts assume 5.000 V and are diagnostic only.

Next we will add verified readings to the dashboard and integrate motor control. Although D6/D7 avoid motor 1's existing pins, SoftwareSerial can delay encoder interrupts and lose counts. D7 also conflicts with the optional second motor. Integration needs a serial-interface and encoder-timing check, not simply pasting sketches together.
