# DualSensectl integration contract

Reference: `nowrep/dualsensectl` main.c blob `9c92b4b689c620d156c509c41cfbfa5f1ad38a29`, Meson version 0.7.0 (source inspected 2026-12-01). Main is mutable; verify local `-v`, `--help`, current source if different; do not assume a version number uniquely identifies a build. Source: https://github.com/nowrep/dualsensectl/blob/main/main.c . Machine-readable catalog in `contracts/cli-contract.json` is an implementation aid, not a substitute for source.

## Global commands and target selection
`dualsensectl -h` / `--help`, `-v` / `--version`, `-l` list. Device actions use `dualsensectl -d SERIAL COMMAND ARG...`; never put `-d` after command or apply to list/help. Source selects first matching HID device by serial (case-insensitive), not hidraw path. For multiple transports sharing serial, disable writes until ambiguity is resolved. CLI with no explicit serial may select first device: never do this for app writes. Serial from list may be `???`; never target it. `-w` is parsed only after `monitor` in inspected code, despite help grouping under options.

## Complete command catalog
All commands below, except global/monitor, are device-specific and require validated `-d SERIAL` in app. Numeric validation must occur **before** cast to uint8 (some CLI paths wrap values), using integral decimal tokens. Do not send extra arguments.

| Command args | Parameters / semantics | UI |
|---|---|---|
| `battery` | read estimate and state | Dashboard/tray |
| `info` | hardware and firmware metadata | Dashboard |
| `power-off` | BT only | confirmed action |
| `lightbar on` / `lightbar off` | setup state | Lighting |
| `lightbar R G B [BRIGHTNESS]` | each 0–255; brightness default 255, scales channels | Lighting |
| `led-brightness N` | 0–2, auxiliary LED dim level | Lighting |
| `player-leds N [instant]` | N=0–7; optional literal instant | Lighting |
| `microphone on/off` | mute/unmute hardware mic | Audio |
| `microphone-led on/off/pulse` | independent LED state | Audio |
| `microphone-mode chat/asr/both` | mic input mode | Audio |
| `microphone-volume N` | 0–255 | Audio |
| `speaker internal/headphone/monoheadphone/both` | output routing flags; monoheadphone supported by inspected source but omitted in help | Audio |
| `volume N` | 0–255; maps to headphone and speaker levels together | Audio |
| `attenuation RUMBLE TRIGGER` | both 0–7; 0 least attenuation | Haptics |
| `trigger TARGET off` | stop adaptive effects | Triggers |
| `trigger TARGET feedback POS STRENGTH` | POS 0–9; strength 1–8 | Triggers |
| `trigger TARGET weapon START STOP STRENGTH` | start 2–7, stop start+1..8, strength 1–8 | Triggers |
| `trigger TARGET bow START STOP STRENGTH SNAP` | start 1–7, stop start+1..8, strength/snap 1–8 | Triggers |
| `trigger TARGET galloping START STOP FIRST SECOND FREQ` | start 0–8, stop start+1..9, first 0–6, second first+1..7, freq 1–255 (<=8 recommended) | Triggers |
| `trigger TARGET machine START STOP A B FREQ PERIOD` | start 1–8, stop start+1..9, A/B 0–7, freq 1–255, period 0–255 | Triggers |
| `trigger TARGET vibration POS AMP FREQ` | pos 0–9, amp 1–8, freq 1–255 | Triggers |
| `trigger TARGET feedback-raw S0 S1 S2 S3 S4 S5 S6 S7 S8 S9` | exactly 10 strengths 0–8; 0 disables zone | zone editor |
| `trigger TARGET vibration-raw A0 A1 A2 A3 A4 A5 A6 A7 A8 A9 FREQ` | exactly 10 amplitudes 0–8; app restricts frequency to 1–255 (raw implementation accepts 0) | zone editor |
| `trigger TARGET MODE [P1 ... P9]` | numeric mode and up to 9 byte values 0–255; defaults missing params to zero | expert, confirmed, no autoapply |
| `monitor [ -w ] [add COMMAND] [remove COMMAND]` | runs user-provided shell commands; DS_DEV env on events | excluded; use Qt/BlueZ/udev |
| `update FILE` | firmware flash from local file, not shown in upstream README | excluded, never invoke |

TARGET is exactly left, right or both. Use separate left/right desired settings; `both` is a convenience operation only when intended settings match. Chart is schematic; not force in Newtons or Hz calibrated. Keep conservative defaults, disable on demand, no unintended writes during startup or testing. Raw numeric mode requires warning about unknown effects, explicit per-operation confirmation, never in autoapply/profile export. Reject unknown textual effect (CLI falls through to raw numeric conversion).

### Player LED mapping
Bits from source, bit 0–4 (render left/right orientation according to physical validation, not assume):
0=00000, 1=00100, 2=01010, 3=10101, 4=11011, 5=11111, 6=10001, 7=01110. Optional `instant` sets bit 5. Auxiliary brightness numeric semantics (0 bright/1 medium/2 dim) must be checked on real device before labeling direction; show levels numerically if unverified.

## Parsing stdout
`-l` source format:
```
Devices:
 00:11:22:33:44:55 (Bluetooth)
 66:77:88:99:AA:BB (USB)
```
The values above are synthetic. Allow whitespace, CRLF, optional extra header; parse line by final `(USB|Bluetooth)` and serial before it, validate MAC-style serial for targeting per source help (if non-MAC format appears, mark unsupported until validated); no device is `No devices found` stderr and exit 1. Do not confuse missing CLI, permission, timeout, malformed output, or ambiguous serial with no device. List may succeed even when access to HID fails.

`battery` format: `85 discharging`, `95 charging`, `100 full`, `0 not-charging`, `0 unknown`. States enumerated; percent 0–100, typically midpoint 5/15/.../95, capped at 100. `0 unknown` / `0 not-charging` may indicate charging fault rather than empty; display unknown estimate, not literal 0%. Unexpected tokens => ParseError, keep last reading marked stale. Timestamp when received; no runtime estimate. Battery input timeout in CLI 1s.

`info` fields exactly as source: Hardware (hex), Build date (text), Firmware (hex + type), Fw version (three integers), Sw series (integer), Update version (hex). Parse known keys, keep unknown fields for diagnostic text; permit missing optional fields, reject blank/malformed response as unknown. Firmware does not automatically identify exact controller model; cross-reference trusted HID metadata when available.

## Error semantics
Exit 0 does not guarantee hardware effect: `dualsense_send_output_report` logs `Error:` on hid_write failure but returns void, callers return 0. `command_info` may return false (0) on invalid report. Check exit code, exit status, stderr and expected output. Allow known benign stdout warnings (galloping frequency) explicitly; unexpected stderr prevents success classification. For commands with no readback, display SentUnverified even on clean exit. No retry writes automatically. Profile partial apply is expected behavior.

## Version compatibility
Probe help at start, use capability registry based on known verified implementation. Hidden `monoheadphone` only expose for confirmed support; if unsupported show reason. Unknown CLI version: read-only safe discovery/battery/info if verified formats; writes only after compatibility established by comparing supported command schema, no probing unsafe effects. Never implement new commands from guessed output. Tests cover unsupported version/help differences and malformed output. The upstream CLI has no JSON format, no full configuration readback, no real-time input API and no arbitrary main rumble playback. Audio routing flags may overwrite each other (mic mode and speaker share audio flags); do not present these as independent readback values. Steam or games may overwrite device settings.


## Charge monitoring and physical cutoff

The verified CLI reports approximate midpoints (5, 15, …, 95) and 100 when full. It has a battery read command but no supported charge-stop or resume command. The Linux hid-playstation power-supply interface exposes battery readings. USB runtime suspend and device deauthorization are not proof that charging stopped. A hub that advertises per-port switching may leave VBUS energized or switch multiple ports together.

No DualSense or DualSense Edge / host combination is validated for physical cutoff in SensePanel. The preference is visibly unavailable on both USB and Bluetooth. Disconnect the charging cable to stop charging and reconnect it to resume. Exiting or restarting SensePanel does not change USB power. No hub command or privileged helper is installed.

References: [dualsensectl manual](https://manpages.debian.org/testing/dualsensectl/dualsensectl.1.en.html), [Linux hid-playstation](https://github.com/torvalds/linux/blob/master/drivers/hid/hid-playstation.c), [Linux USB power management](https://www.kernel.org/doc/html/latest/driver-api/usb/power-management.html), [uhubctl hardware limitations](https://github.com/mvp/uhubctl#how-do-i-check-if-my-usb-hub-is-supported).

Physical validation on COSMIC is pending. For notification testing, enable the charge alert with a USB-connected controller, observe the desktop alert at a fresh charging/full reading, then reconnect and restart the app above the threshold. Check that a second alert requires a discharge below the threshold and another charge. With two controllers, check the name and serial suffix in each alert.
