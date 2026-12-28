# ExpressLRS Surface HD

**DJI goggles telemetry and configurable throttle control for surface FPV.**

[![Surface HD CI](https://github.com/Dammerhaft/ExpressLRS-Surface-HD/actions/workflows/surface-baseline.yml/badge.svg?branch=surface-hd)](https://github.com/Dammerhaft/ExpressLRS-Surface-HD/actions/workflows/surface-baseline.yml?query=branch%3Asurface-hd)

Surface HD is an ExpressLRS 4.1.0 receiver firmware fork for FPV cars, crawlers and other surface RC vehicles. The receiver sends battery voltage and an on-screen display directly to a DJI Air Unit over MSP DisplayPort. A flight controller is optional.

**Bench-tested hardware** · BETAFPV 5CH PWM 2.4 GHz receiver (ESP8285) + DJI O4 Air Unit

[Download Wi-Fi OTA (Releases)](https://github.com/Dammerhaft/ExpressLRS-Surface-HD/releases) · [Development builds](https://github.com/Dammerhaft/ExpressLRS-Surface-HD/actions/workflows/surface-baseline.yml?query=branch%3Asurface-hd) · [Changelog](CHANGELOG.md) · [Install](#install-over-wi-fi) · [Wire DJI](#connect-and-configure-dji) · [Set up drive modes](#three-position-drive-switch)

| Feature | What you get |
| --- | --- |
| DJI battery telemetry | Calibrated pack voltage in the native DJI display and on the ELRS transmitter |
| Custom OSD | Link quality, RSSI, steering, throttle and estimated battery charge |
| In-goggle warnings | Configurable blinking low-battery and low-RSSI alerts |
| Surface Drive | Three-position disarm, precision and full throttle, plus optional forward dead-zone compensation and acceleration ramp |

## Why Surface HD?

On an FPV car or crawler, the receiver already has the inputs that matter to the driver. Surface HD brings battery voltage, link quality, steering and throttle into the goggles while the same receiver drives the steering servo and ESC over PWM. It is designed for builds where an extra flight controller would add wiring and take up space.

- **Crawling and tight maneuvers** benefit from a lower throttle limit and an adjustable forward acceleration ramp.
- **Trail driving** benefits from battery and link warnings that stay visible in the goggles while you drive.
- **Bench setup** is easier when you can see what the receiver reads from the steering and throttle channels while checking the model.

## Updates and versions

Surface HD publishes versioned pre-releases with both regional board-specific OTA packages and checksums in [Releases](https://github.com/Dammerhaft/ExpressLRS-Surface-HD/releases). Every successful Surface HD workflow run identifies the firmware by its Git commit. Use that short commit ID and the build domain when comparing builds or reporting problems. The changelog links firmware milestones to their source and build runs. [Changelog](CHANGELOG.md) · [Build history](https://github.com/Dammerhaft/ExpressLRS-Surface-HD/actions/workflows/surface-baseline.yml?query=branch%3Asurface-hd)

## Hardware and features

- **Receiver:** BETAFPV PWM 2.4GHz RX, five-channel ESP8285 version (`betafpv.rx_2400.pwmp`).
- **Video:** DJI O4 Air Unit tested. Other air units, goggles and receiver models may behave differently.
- **OSD:** link quality, RSSI in dBm, forward/reverse throttle percentage on CH2, and one to three steering arrows on CH1. Neutral throttle reads `0%`. The center mark shows when steering is within its deadband.
- **Battery:** calibrated pack voltage goes to the native DJI display and standard ELRS telemetry. The custom OSD shows an estimated charge percentage and a separate blinking `LOW BAT` warning.
- **Link warning:** blinking `LOW RSSI` while connected. Thresholds, visibility and positions are adjustable in the receiver WebUI.

## Install over Wi-Fi

1. Save your receiver settings, especially binding, PWM assignments, failsafe and voltage calibration. Runtime overrides may reset during an update.
2. Open [Releases](https://github.com/Dammerhaft/ExpressLRS-Surface-HD/releases) and download the `BETAFPV-5CH-PWM-ESP8285-WiFi-OTA` ZIP for your transmitter's regulatory domain. For development snapshots, select a successful `surface-hd` run in [GitHub Actions](https://github.com/Dammerhaft/ExpressLRS-Surface-HD/actions/workflows/surface-baseline.yml?query=branch%3Asurface-hd) and download the corresponding artifact. Use `ISM_2400` for ISM and `EU_CE_2400` for EU CE/LBT. The `baseline-*` archives are general-purpose build outputs. [Bench-tested build](https://github.com/Dammerhaft/ExpressLRS-Surface-HD/actions/runs/46755296695)
3. Extract the ZIP. It contains `firmware.bin.gz` and `SHA256SUMS`. Keep the `.gz` file compressed.
4. Open the receiver WebUI. In access-point mode, join **ExpressLRS RX** (default password `expresslrs`) and open `http://10.0.0.1`. In **Update**, upload `firmware.bin.gz` and wait for the receiver to reboot. If the updater reports a target mismatch, check the receiver model and the archive before continuing.
5. Reopen the WebUI and confirm that **Options → Surface DisplayPort OSD** is present. Reload the page after updating.

## Connect and configure DJI

1. In **Connections**, assign the receiver's UART-capable outputs to **Serial TX** and **Serial RX**. Each reassigned output is then used for UART, so map the steering servo and ESC to the remaining PWM outputs as needed. OSD steering and throttle refer to the radio's input channels CH1 and CH2, regardless of the physical outputs you choose.
2. With power off, connect receiver **TX → Air Unit RX**, receiver **RX ← Air Unit TX**, and **GND ↔ GND**. The O4 uses 3.3 V UART signaling. Power the Air Unit separately according to the voltage limits for your exact model. [DJI O4 Air Unit manual](https://dl.djicdn.com/downloads/DJI_O4_Air_Unit_Series/UM/DJI_O4_Air_Unit_Series_User_Manual_v1.0_en.pdf)
3. In **Serial**, set **Serial 1 Protocol → DisplayPort**, save and reboot. Surface HD uses 115200 baud for DisplayPort.
4. In **Voltage Calibration**, check the receiver's VBAT reading against a multimeter. On the transmitter, `RxBt` should report the pack voltage. Then check the native battery indicator in the goggles.

## Configure the OSD

Open **Options → Surface DisplayPort OSD**. Each item has a visibility toggle and a column and row. Coordinates start at zero in the top left. The default driving readouts are grouped in the lower left, with the two warnings nearer the center.

| Setting | Default | What it controls |
| --- | --- | --- |
| Empty pack | 6600 mV | 0% on the OSD battery estimate |
| Full pack | 8400 mV | 100% on the OSD battery estimate |
| Low battery threshold | 7000 mV | Blinking `LOW BAT` below this voltage. Set to 0 to disable. |
| Low RSSI threshold | −95 dBm | Blinking `LOW RSSI` below this signal level while connected. Set to 0 to disable. |

The battery percentage is a linear estimate from pack voltage. The defaults are for a 2S LiPo. Set the endpoints and warning threshold for your pack and account for voltage sag under load. The RSSI warning is advisory. Set its threshold for the RF mode and operating conditions you use.

## Three-position drive switch

In EdgeTX, assign an unused AUX channel from CH5 to CH16 to the three-position switch. Confirm the channel monitor shows a low, center and high value and the selected ELRS mode transmits all three positions. In **Options → Surface Drive**, select that channel. The feature is off by default and applies to servo PWM outputs mapped to CH2.

| Switch position | Receiver behavior |
| --- | --- |
| Low | Disarm. The ESC output holds 1500 µs neutral. |
| Middle | Precision. Throttle travel is limited to the configured percentage in both directions. The default is 30%. |
| High | Full. Throttle can use the full 1000–2000 µs range. |

To arm, hold the switch low with CH2 at neutral for at least half a second, then move the switch to the middle or high position while keeping CH2 at neutral. Repeat this after receiver failsafe. Configure the ESC output's stock ELRS failsafe to neutral or no pulses. The Surface Drive profile uses a ±15 µs neutral window and follows the PWM output's inversion setting. The DisplayPort throttle value shows the CH2 stick request.

- **Forward starting output** skips the initial ESC dead travel. Start at zero and increase in small steps with the wheels clear of the ground. The first forward command can jump to the configured starting output, limited by the active drive mode.
- **Forward acceleration time** sets the forward ramp rate from neutral to full scale in milliseconds. Zero disables the ramp. Reducing throttle or selecting neutral takes effect immediately. Reverse/brake commands continue to follow the stick within the selected limit, so the ESC handles its own brake and reverse sequence.

## Troubleshooting and known limitations

| Symptom | What to check |
| --- | --- |
| Surface settings are missing from the WebUI | Confirm the installed artifact is a Surface HD Wi-Fi OTA for the BETAFPV 5CH ESP8285 receiver, then reload the WebUI. |
| OSD is missing from the goggles | Check crossed UART TX/RX, shared ground, and the DisplayPort protocol setting. |
| DJI shows 0 V or an unexpected voltage | Compare the transmitter’s `RxBt` reading against a multimeter and check receiver voltage calibration. If `RxBt` is correct, record the Air Unit and goggles firmware versions. |
| The drive switch stays disarmed | Check the AUX channel’s three positions in the transmitter monitor. Hold the switch low and CH2 neutral for at least half a second before arming. |

The tested combination is BETAFPV 5CH PWM ESP8285 and DJI O4. OSD rendering may vary with the goggles or video system. The battery percentage is a voltage-based estimate. ESC braking and reverse behavior depend on the ESC configuration.

To report a problem, include the build commit and domain, receiver model, DJI hardware and firmware where relevant, steps to reproduce, and what you expected to happen. For Surface Drive, include the ESC model, AUX channel, and the switch and throttle positions that reproduce the behavior.

## Roadmap

- **Switchable OSD profiles.** Use a spare AUX channel to switch between full and minimal overlays. Keep battery and link warnings visible in both.
- **Drive mode in the goggles.** Show `DISARM`, `PRECISION` or `FULL` so the driver can confirm the selected mode without looking down at the transmitter.
- **Receiver and ESC compatibility.** Document tested combinations, including how individual ESCs handle braking and reverse, so builders can use settings that match their hardware.
- **DJI recording control.** Investigate whether DJI O4 exposes a recording command over UART. A dedicated transmitter button depends on confirming that the Air Unit can start and stop recording through that interface.

## Build from source

Use Node.js 22.12+ and PlatformIO. From the repository root, regenerate the ESP8285 WebUI and build the receiver:

```sh
cd src/html
npm ci
npm run build:sx128x-rx-8285
cd ..
PLATFORMIO_BUILD_FLAGS=-DRegulatory_Domain_ISM_2400 pio run -e Unified_ESP8285_2400_RX_via_UART
```

For EU CE/LBT builds, use `-DRegulatory_Domain_EU_CE_2400`. The command produces a unified receiver binary. The [Surface HD workflow](.github/workflows/surface-baseline.yml) embeds the BETAFPV board profile, verifies the embedded WebUI and packages the board-specific Wi-Fi OTA for both domains.

### Publishing a new pre-release

After validating a build, push a version tag such as `surface-hd-v0.2.0` from the desired commit on `surface-hd`. The Surface HD workflow rebuilds both domains, verifies the OTA images and publishes a pre-release with the two ZIP archives and SHA256 checksums. Alternatively, use **Actions → Surface HD baseline → Run workflow** on `surface-hd` and enter the version tag in `release_tag`. Leave that field empty for an ordinary CI build. Existing releases are not overwritten.

## Disclaimer

Surface HD is an independent community fork. It is not an official product of ExpressLRS LLC, DJI or BETAFPV. The firmware is provided as is, without warranty. You are responsible for choosing the correct firmware and regulatory domain, wiring the hardware, and verifying that the vehicle is safe to operate.

Before driving, bench-test with the wheels off the ground or the motor disconnected. Verify neutral, steering and throttle direction, and confirm that the PWM outputs enter the configured failsafe when the RF link is lost. Check recovery when the link returns. Treat OSD and battery alerts as aids. Follow the battery manufacturer's limits and use a suitable cutoff.

## License and credits

Licensed under the [GNU General Public License v3](LICENSE). Surface HD builds on the [ExpressLRS project](https://github.com/ExpressLRS/ExpressLRS) and its existing SerialDisplayport implementation. See the [driver source](src/src/rx-serial/SerialDisplayport.cpp) for its original credits.
