# HydroBot

An ESP32-based smart irrigation prototype that monitors three plant pots and moves a single watering hose between them. A stepper motor positions the hose, a DC pump delivers water, and the mobile app displays sensor data through Firebase.

![HydroBot capstone prototype with three pots, a water tank, and a moving hose carriage](docs/assets/prototype.webp)

**Project:** Multimedia University team capstone, 2024

**My contribution:** Josiah Wong Kee Yi — C++ firmware, circuit soldering, hardware integration, and prototype testing.

## How it works

1. Capacitive probes measure soil moisture in each pot. Temperature, humidity, and tank level are monitored separately.
2. The ESP32 compares the moisture readings with calibrated thresholds and selects a pot for watering.
3. A stepper-driven carriage positions the hose. The pump waters the selected pot for a timed interval, then turns off.
4. The ESP32 uploads readings to Firebase over Wi-Fi for the mobile app. The project also supported scheduled watering and manual controls.

| Function | Hardware or software |
| --- | --- |
| Controller and firmware | ESP32, C++ |
| Soil monitoring | Three capacitive soil-moisture probes |
| Environmental monitoring | Temperature and humidity sensor, ultrasonic tank-level sensor |
| Hose positioning | 17HS4401 stepper motor, L293D driver |
| Water delivery | 5 V DC pump, transistor switch |
| Remote monitoring | Wi-Fi, Firebase Realtime Database, mobile app |
| Prototype power | Rechargeable battery and solar charging circuit |

## What I built and tested

I worked on sensor acquisition, pump and stepper control, manual stop handling, and Firebase updates. I also soldered prototype circuits and tested the integrated hardware with my team.

- **Irrigation:** Checked each of the three pots at hourly checkpoints during the first five hours. The carriage and pump completed the watering sequence at those checks.
- **Telemetry:** Verified sensor updates in the app at hourly checkpoints during a 12-hour run.
- **Troubleshooting:** During a demo, the pump stayed on and the carriage failed to return. Substituting a bench supply restored normal operation and gave us a way to investigate the original power path.

## Proposed improvement

Add per-pot moisture sensor fault detection and a time-limited backup watering schedule. Other pots would keep operating normally, and the affected pot would return to moisture-based control once its sensor produced several valid readings. This feature was proposed after the original prototype tests.

## Project files

The portfolio site source is in [`docs/`](docs/). The prototype photos are from the HydroBot team capstone report.
