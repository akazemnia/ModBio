# ModBio — start here

Your dashboard now starts by asking for **30 mL, 2 L, 6 L, or a custom reactor size**. Choose **Demo** to practise or **Connect the mixing motor** to use your UNO.

## Open it

In VS Code, open this **ModBio** folder. Choose **Terminal → New Terminal** and run:

```sh
python3 run.py
```

Open **http://127.0.0.1:8765** in **Google Chrome or Microsoft Edge**. Keep the terminal running. If this dashboard is already running, refresh the browser. If another app uses that port, run `python3 run.py --port 8766` and open port 8766 instead.

## First: try the demo

1. Choose your reactor size → **Practice with demo data** → **Open dashboard**.
2. Click **Start**. This records readings; it does not start the motor.
3. Enter **20** under **Power %**, then click **Set & run**. Watch the simulated RPM.
4. Try **Heat**, **Cool**, or **Auto** and watch the temperature graph.
5. Click **Stop all outputs**, then **Download CSV**.

This tests the interface and recording, using invented readings. It does not test equipment or predict its performance.

## Next: test the real motor

Follow [the motor test guide](docs/MOTOR_TEST.md). It explains the upload, existing wiring, connection, and first run.

The short version: upload **firmware/ModBioMotor/ModBioMotor.ino** in Arduino IDE → close Serial Monitor/Plotter → choose **Connect the mixing motor** in the dashboard → **Connect Arduino** → choose UNO → **Start** → set a previously tested motor power.

The updated sketch uses your existing pins and adds a three-second connection timeout. Hiding the browser page disconnects the motor. Reconnecting never restarts it automatically. Your original sketch in Downloads is unchanged.

**Power % is not a target RPM.** Encoder RPM stays labelled unverified until you check the sketch’s example 600 counts per revolution against your actual motor. See the motor guide.

## What the size choice does

It records vessel capacity with each experiment. It does not measure liquid volume, change power settings, or calibrate equipment. After stopping, use **Change reactor / mode** to select another size.

## Test the new pH and DO probes

**Calibrate your confirmed SEN0237-A analog DO kit:** follow [DO calibration](docs/DO_CALIBRATION.md), and open **firmware/ModBioDOCalibration/ModBioDOCalibration.ino**. It saves one or two calibration points on the UNO and reports estimated mg/L after you enter the measured water temperature. Use Serial Monitor; this standalone sketch is not yet connected to the dashboard.

**Use this for the DO board in your photo:** [analog DO connection test](docs/ANALOG_DO_START.md). Upload **firmware/ModBioAnalogDO/ModBioAnalogDO.ino**. This three-wire board uses 5V/GND/A0 and differs from the RS485 sensor linked earlier. The first test shows raw electrical readings, not calibrated oxygen measurements.

Follow [the pH and DO test guide](docs/WATER_QUALITY_START.md) for the SEN0161-V2 pH kit. Its RS485 DO section refers to the earlier SEN0680 product link, not your actual SEN0237-A kit; leave that DO option disabled. Open **firmware/ModBioWaterQuality/ModBioWaterQuality.ino** for the pH test. These standalone sensor sketches replace the running motor program and are not connected to the dashboard yet. Disconnect actuator power for these tests.

## Keep your data

Download CSV before closing/reloading the page. Each row includes experiment ID, reactor capacity and source: `SIMULATED` or `ARDUINO_ENCODER`. Earlier sessions remain in the download when you change size. **Reset** clears tab data after confirmation. Maximum: 10,000 samples.

## What is ready, and what is next

- Ready in software: Chi.Bio-style control layout, size selection, demo, one USB motor, encoder display, graphs, CSV.
- You confirmed the motor/dashboard test worked. Still needed: RPM calibration, pH/DO bench tests and dashboard integration; then confirm the thermal driver and add heating, cooling and pumps.
- pH and dissolved oxygen (DO) have dedicated panels and empty trend areas until their probes are connected. Real temperature and pump controls are disabled. No physical motor was operated during software verification.

The laser panel is retained, with controls disabled until its hardware is configured. Coloured LED outputs, the spectrometer, optogenetics, and fluorescence panels have been removed for your setup. Optical density (OD) is separate from dissolved oxygen (DO).

The layout is adapted from [Chi.Bio’s interface](https://chi.bio/operation/), with ModBio additions; it is not pixel-identical. USB uses [Web Serial](https://developer.chrome.com/docs/capabilities/serial). GitHub publication remains paused. Developer checks are in [VERIFICATION.md](VERIFICATION.md).
