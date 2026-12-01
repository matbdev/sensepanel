# Screen specification

## App shell
Navigation: Visão geral, Iluminação, Gatilhos, Áudio, Hápticos, Teste de entrada, Perfis; bottom Diagnóstico, Preferências. Top bar device selector (transport label, model if known, short serial suffix), battery/status, rescan. Connection controls in dashboard/device menu. Always keep visible which device is targeted. Empty device state across settings pages: explanation, refresh, help, demo option. No writes when not connected/accessible or when transport capability unknown for risky effects.

## 1 — Visão geral
Desktop composition: broad hero, original controller silhouette on right and primary battery telemetry on left. Under hero, two aligned groups: device details (transport, hardware version, firmware, last read) and quick actions (refresh, turn off BT with confirmation, selected profile, disconnect if available). Below: compact summary of desired profile and capability/diagnostics. No fake activity chart or redundant cards.
States: loading skeleton (brief), none connected, permission denied, CLI absent, unknown battery, stale data with last updated time, multiple devices, connected real, demo. Unknown model named "Controle DualSense" only if vendor identity verified; otherwise generic compatible device.

## 2 — Iluminação
Left: large controller silhouette with color preview and color swatches (blue, white, cyan, violet, amber, red, neutral). Right: RGB numeric fields and sliders, brightness, on/off, optional live preview toggle (default off). Lower: exact 5 LED physical positions previewed for player IDs 0–7, instant toggle, auxiliary brightness. Color hex field validates #RRGGBB; `on` is separate from setting RGB. Brightness scales RGB in CLI, not an independently readable hardware value. Apply desired settings, Revert edits, Reset to app defaults (not factory reset).

## 3 — Gatilhos
Left: segmented L2/R2/ambos, effect selector, parameters with contextual ranges and explanations. Right: schematic chart / controller illustration, explicit effect summary. For raw zone effects use 10 bars with keyboard/numeric editing, zero/all/preset buttons. Apply and Desativar L2/R2/ambos always within reach; no auto-apply on slider moves. Validate cross-field inequalities immediately. Expert raw numeric mode in expandable locked panel with separate confirmation and warning; no presets/automation. If disconnected during an effect write, label unknown and do not promise reset.

## 4 — Áudio
Microfone group: mute toggle, mode chat/asr/both, volume, LED separate from actual microphone state. Output group: internal/headphone/monoheadphone/both, volume slider. Show route limitations (USB vs Bluetooth/host audio support), no claim that HID setting creates audio device. Never record microphone or play unsolicited audio. Some route/mode commands write shared flags; label possible interaction and don't claim both independently verified.

## 5 — Hápticos
Two controls for attenuation 0–7 with "Menos atenuação / Mais atenuação" and mapped strength display if desired (0 attenuation = max nominal power). Apply sends both together. Optional SDL test at low amplitude, bounded <=1s, immediate stop, explicit click; disable if unsupported or Steam contention. Clarify CLI cannot drive arbitrary main-motor patterns or advanced haptic waveform. Trigger vibration is separate.

## 6 — Teste de entrada
Original controller schematic with highlights for known buttons, two circular stick plots and numeric axes [-1,1], L2/R2 progress, deadzone preview configurable 0–0.30 (display-only), optional gyro/touchpad when API reports data. Show device source, availability, last event, controls not exposed. 30–60 Hz display cap; no sampling in background unless active page; no logs of input values. SDL opens only selected supported controller; no evdev grabs or permission escalation. If hardware cannot be mapped unambiguously, ask user to select test device explicitly; never route writes via test device index.

## 7 — Perfis
Search and list of profiles on left, editable summary right. Create from desired settings (not "read from device"), rename, duplicate, delete, export/import, apply. Defaults: Azul, Branco, Noturno (dim), Sem efeitos (triggers off; no unexpected mic change) implemented as local presets, opt-in. Profiles use sparse sections/fields; do not send unrelated defaults. Show diff of changes and apply order; allow cancel remaining writes; show partial results. Associate profile to serial locally and explicit auto-apply toggle; no raw/firmware commands. Prefer compact confirmations.

## 8 — Diagnóstico
CLI location/version/help capability report, HID access, USB/BT state, BlueZ availability, SDL input/rumble capability, system/tray integration. Error detail expanded on demand, copy redacted diagnostics; no serial/mac in export by default. Troubleshooting links to local README, commands as copyable text only. No global changes from application.

## 9 — Preferências
Theme (system/dark/light), language, polling interval 3/5/10/15/30s, low battery threshold 15/25% (estimated buckets), notifications opt-in, tray close behavior opt-in, autostart opt-in, reduced motion (system if detectable or manual). Show storage location and clear desired settings with confirmation; don't delete profiles unless explicit. About: version, license/third-party notices, no affiliation with Sony.

## System tray
Icon shows battery bucket for selected device if available, tooltip with estimated percentage and transport. Menu: open, refresh, device submenu if several, power off BT (confirmation via UI), quit. Do not trap window if tray unavailable. Notification low battery once per crossing, rearm after charge/threshold+10; no demo notifications by default. Closing normally exits unless explicitly enabled and tray available.
