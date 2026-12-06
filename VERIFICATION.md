# Verification — ModBio v0.2

## Completed

- Existing demo model tests: startup, limits, thermal response, stop, CSV.
- Integration tests: capacity conversion (30 mL / 2 L / 6 L / custom), invalid inputs, power-to-PWM mapping, strict telemetry parsing, signed RPM, source/capacity in CSV.
- Mock Web Serial device: fragmented lines, firmware handshake, no automatic motor start, motor setting, reported status, stop, heartbeat, stale telemetry disconnect.
- Firmware compiles for `arduino:avr:uno`: 7,976 bytes flash; 318 bytes static RAM.
- Actual firmware logic exercised with a host Arduino stub: startup stopped, PWM pin mapping, heartbeat expiry, no restart on late heartbeat, invalid and overlong commands rejected, STOP.
- Browser: 2 L demo start, power 30% → PWM77 and simulated RPM180, heat response, stop output to zero, data download, custom 1.5 L live selection, start/motor/heat disabled while disconnected, live temperature absent, session-change flow.
- Downloaded CSV inspected: 14 simulated rows retain 2000 mL capacity even after selection changes to 1.5 L live mode. No fabricated encoder counts.
- Setup screenshot saved outside the repository. Four-column desktop structure and compact layout inspected; no horizontal overflow in inspected DOM widths. In-app browser viewport override produced unreliable cropped screenshots and was reset. No console errors.
- `git diff --check` passes.

Run JS tests with Node 18+:

```sh
node tests/simulator.test.mjs
node tests/integration.test.mjs
```

Compile with Arduino IDE Verify or:

```sh
arduino-cli compile --fqbn arduino:avr:uno firmware/ModBioMotor
```

## Not yet bench verified

No firmware has been uploaded by this task and no physical motor has been operated. A user must verify USB permissions/port ownership, encoder wiring, CPR calibration, power/driver suitability, stopping, unplugging USB, and computer sleep at the bench before using live control. The existing Downloads sketch remains unchanged.

## Design scope

Based on Chi.Bio Operation Manual V1.2 (19 February 2025), interface reference pages 9–11. Retains four control columns, coloured light rows, pump stack, lower graphs, and status terminal. Deliberate adaptations: ModBio name, mandatory size selection, one reactor, Demo/Arduino modes, explicit connection and stop controls, unsupported modules disabled, RPM graph, FP2/FP3 combined placeholder. This is not pixel-identical to Chi.Bio.

The browser serves on loopback only. Browser serial access requires an explicit port selection. No server USB access, remote control API, automatic reconnect, automatic output restoration, or hardware thermal/pump control exists. Data is tab-local with CSV export; no persistent experiment database exists.

Host firmware test (C++17):

```sh
c++ -std=c++17 -I tests tests/firmware.test.cpp -o /tmp/modbio-firmware-test
/tmp/modbio-firmware-test
```

## Connection troubleshooting update

Connection setup now owns cleanup when a serial read fails during the handshake, preserving the original error instead of reporting a missing writer. The page-hidden handler applies only after the connection is ready, avoiding teardown during port selection/opening. UI reports port selection, opening, and sketch-check stages; busy-port and missing-identity errors provide specific recovery steps. Regression tests pass for a read interruption during handshake and a port-open failure. This change is browser-only; no Arduino re-upload is required. Physical reconnection remains to be confirmed by the user.

## Probe-panel update

Removed wavelength/light output controls, spectrometer, optogenetics, and fluorescence placeholders at the user's request. Added pH and dissolved oxygen reading panels and empty trend areas; these show Not connected in both modes and generate no invented values. Expanded OD labels to Optical Density to distinguish OD from DO. Browser demo page renders successfully with no console errors. Firmware and serial transport were not changed. Earlier design notes describe v0.2 before this update.

## Water-quality starter — 2026-11-30

User subsequently confirmed the motor/dashboard test was working. This update adds a separate sensor sketch, not a combined controller, and does not change motor firmware or dashboard code.

Hardware identified from supplied links: SEN0161-V2 analog pH kit, SEN0680 RS485 optical freshwater DO probe, and user-confirmed DFR0845 isolated UART adapter. Primary documentation and wiring links are in `docs/WATER_QUALITY_START.md`.

- UNO compile, default pH-only mode: 8,166 bytes flash, 624 bytes static RAM.
- UNO compile, DO enabled: 9,740 bytes flash, 685 bytes static RAM.
- Host tests exercise the actual sketch plus its shared parser/calibration header: manufacturer's known request/response bytes, CRC, big-endian floats, saturation scaling, truncated frames, wrong address, Modbus exceptions, NaN and out-of-range rejection, fragmented serial data, timeout/recovery and stale output suppression.
- pH tests cover absent calibration, unstable/partial calibration rejection, two-point interpolation, EEPROM persistence/checksum validation, cancellation, erasure, preservation of earlier EEPROM addresses and overlong command rejection.
- Uses only Arduino AVR built-in EEPROM and SoftwareSerial libraries. No library install or hardware upload performed.
- pH results remain unavailable until two points are saved. No pH temperature compensation; nominal mV assume 5 V. Calibration uses raw ADC counts and requires stable reference voltage. Analog disconnection cannot reliably be detected.
- DO read-only function 03, address 1, 4800 8N1, 2-second polling, 1-second timeout. Reports valid messages as OK_UNVERIFIED; does not write calibration, salinity or pressure registers.
- DO starts disabled for the first pH test. SoftwareSerial uses D6/D7. Future motor integration needs encoder timing validation or hardware serial; optional motor 2 also uses D7.
- Sensor bench accuracy, combined-probe interference, power stability and compatibility with the actual reactor medium remain untested. No simulated measurements are substituted for missing data.

Run from the ModBio folder:

```sh
c++ -std=c++17 -Wall -Wextra -I tests/water_quality tests/water_quality/test.cpp -o /tmp/modbio-water-quality-test
/tmp/modbio-water-quality-test
arduino-cli compile --fqbn arduino:avr:uno firmware/ModBioWaterQuality
arduino-cli compile --fqbn arduino:avr:uno --build-property compiler.cpp.extra_flags=-DMODBIO_DO_ENABLED=1 firmware/ModBioWaterQuality
```
