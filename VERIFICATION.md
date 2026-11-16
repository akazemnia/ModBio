# Starter verification

Checked on 2026-11-16.

- Local Python server returned HTTP 200 for the page, stylesheet, and both JavaScript modules. Git metadata is outside the served directory; requesting it returned 404.
- Browser checks: mixing command applies power and simulated RPM rises; Heat and Cool alter the displayed temperature; a new target applies; Auto is selectable; stop-all sets applied power to zero and thermal output to Off; RPM subsequently settles to zero.
- Logging start/stop and download worked. The downloaded CSV contained 52 rows, all marked `SIMULATED`.
- Desktop and narrow/mobile layouts were inspected; no horizontal overflow was observed in the narrow view. No browser console errors were reported.
- Model checks passed for startup, motor response, heating/cooling direction, automatic target behavior, stopping, invalid input rejection, background-time limits, CSV fields, and new-session defaults.

Optional developer model checks: `node tests/simulator.test.mjs` using Node 18 or newer. Node is not needed to run the dashboard. On this Mac the checks used the Node runtime bundled with VS Code.

No Arduino connection, physical sensor measurement, motor actuation, Peltier actuation, pump control, or GitHub publication was tested. This version is a browser-only demonstration with a static local server.
