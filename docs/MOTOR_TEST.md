# First real motor test

Use the same motor, driver, encoder, and wiring you already tested.

Use your existing tested motor wiring and its appropriate power supply. The Arduino sends control signals; USB/Arduino 5 V is not the motor power supply.

1. Open **firmware/ModBioMotor/ModBioMotor.ino** in Arduino IDE.
2. Select **Arduino Uno** and its USB port, then click **Upload**. This replaces the sketch on the board. Your original file in Downloads is unchanged.
3. Close Arduino IDE's **Serial Monitor and Serial Plotter** so the browser can use the port.
4. In the dashboard select your reactor size and **Connect the mixing motor**.
5. Click **Connect Arduino** and choose your UNO in the browser's port chooser. Wait for **Connected · motor stopped**.
6. Click **Start**. Enter the lowest power you already verified runs this motor reliably, then click **Set & run**.
7. Check that the motor turns, **Reported PWM** updates, and encoder counts change. RPM comes from the encoder, not an invented value.
8. Click the motor's **Stop**. Confirm reported PWM reaches **0** and the motor comes to rest. Click experiment **Stop**, then **Download CSV**.

**First bench test:** verify connection → run briefly → check encoder → stop → save data. Stay at the apparatus. This software integration has been tested with a simulated serial device and compiled for UNO; the actual bench test remains to be done.

### Same wiring as your tested sketch

| Arduino UNO | Existing connection |
|---|---|
| D8 | Motor driver IN1 |
| D9 | Motor driver IN2 (PWM input) |
| D2 | Encoder channel A |
| D4 | Encoder channel B |
| GND | Shared driver/encoder ground |

Driver enable stays configured as in your working setup. These are signal connections, not a complete power-wiring guide.

### Two things to understand

- **Power % is not an RPM target.** The Arduino reports measured speed but does not automatically regulate it. The sketch still contains your example **600 counts per output revolution**. Check this against known shaft rotations before trusting RPM. Then update `countsPerOutputRev` in the sketch, set `ENCODER_CALIBRATED = true`, and upload again. Until then, the dashboard labels RPM as unverified.
- **Lost connection stops motor output within about 3 seconds.** The new sketch requires regular messages from the dashboard. Switching browser tabs, minimising/hiding the page, disconnecting, or losing readings closes the connection; reconnect and issue a new command to restart. Stopping output does not instantly stop a coasting impeller. Do not use the original sketch with this dashboard: it lacks the connection timeout.


The original motor code is at Downloads/BioreactorMotorEncoder; it has not been modified. The dashboard requires this project’s updated sketch.
