# Changelog

Surface HD builds are identified by the Git commit. Version 4.1.0 refers to the upstream ExpressLRS base. Download the board-specific `BETAFPV-5CH-PWM-ESP8285-WiFi-OTA` artifact for your regulatory domain from a successful build.

## Surface Drive

- Added three-position AUX control for disarm, precision and full drive on CH2 PWM outputs.
- Added optional forward dead-zone compensation and acceleration ramp.
- Added neutral arming and re-arming after receiver failsafe.

[Source `aa32261`](https://github.com/Dammerhaft/ExpressLRS-Surface-HD/commit/aa3226110dce9a27738462ed4aeb017301baa382) · [OTA build](https://github.com/Dammerhaft/ExpressLRS-Surface-HD/actions/runs/46841809293)

## DJI O4 and configurable OSD

- Added native DJI pack voltage via MSP battery state.
- Refined the throttle display and steering arrows based on O4 bench testing.
- Added battery percentage and independently configurable blinking battery and RSSI warnings.
- Rebuilt the receiver WebUI in CI and verified that the OSD settings are embedded in the firmware.

[Source `35cc35a`](https://github.com/Dammerhaft/ExpressLRS-Surface-HD/commit/35cc35af231d6105a2c307f3b5d70caa181d547f) · [OTA build](https://github.com/Dammerhaft/ExpressLRS-Surface-HD/actions/runs/46755296695)

## Initial Surface HD OTA

- Added calibrated VBAT telemetry and configurable MSP DisplayPort OSD.
- Packaged hardware-specific BETAFPV 5CH PWM ESP8285 Wi-Fi OTA builds for ISM and EU CE.

[Source `52118e6`](https://github.com/Dammerhaft/ExpressLRS-Surface-HD/commit/52118e62cfaaf2167481ba1ce1d77d687c0dbc79) · [OTA build](https://github.com/Dammerhaft/ExpressLRS-Surface-HD/actions/runs/46723062739)
