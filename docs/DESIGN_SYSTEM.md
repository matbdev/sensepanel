# Design system — Graphite / Porcelain / Electric Blue

## Direção artística
Aplicativo de desktop contemporâneo, silencioso e preciso, inspirado no contraste do DualSense: estrutura grafite, áreas off-white, azul elétrico como acento. Não reproduzir UI, logo, ícones proprietários ou fontes da Sony. Criar identidade própria: ícone geométrico abstrato de dois arcos (controle/sinal), linhas precisas, poucos detalhes luminosos. Sem visual genérico de dashboard SaaS: hierarquia editorial, superfícies amplas, grupos de controles alinhados, gráficos quando necessários, sem coleções excessivas de cards idênticos. Não usar emojis como ícones.

## Tokens centralizados
Criar singleton QML `Theme`/`Tokens`, sem hex hardcoded em componentes. Usar paleta semântica; adaptar cores em runtime ao tema. Off-white é superfície principal no claro e texto no escuro.

| Token | Dark | Light |
|---|---|---|
| canvas | #171A20 | #F3F3F0 |
| sidebar | #1C2027 | #E9EBED |
| surface | #242932 | #FCFCF9 |
| surfaceRaised | #2C323C | #FFFFFF |
| text | #F4F4F1 | #20252C |
| textMuted | #B0BAC8 | #535E6D |
| border | #3A4350 | #CED4DC |
| accent | #72ABFF | #1455BD |
| accentFill | #2464D0 | #1758C4 |
| onAccent | #FFFFFF | #FFFFFF |
| focus | #9AC2FF | #1455BD |
| success | #79C7A5 | #216948 |
| warning | #E5B567 | #825514 |
| danger | #F18D92 | #AA2637 |
| disabledText | #8893A2 | #687382 |

Validate WCAG contrast >=4.5:1 normal text, >=3:1 large text/meaningful UI boundaries. Adjust tokens if needed, including accentFill hover/pressed. Status color always accompanied by text/icon. Don't rely on saturated blue text over accent surfaces.

- Typography: use system sans (e.g. Inter if installed, fallback Noto Sans/system); no network fonts. Heading 28–32 px medium/semibold, page title 24–28, section 17–20, body 14–15, labels 12–13; numeric telemetry 30–40 with tabular figures if available. Avoid all-caps headings. Use native font scaling and avoid fixed text clipping.
- Spacing: 4, 8, 12, 16, 20, 24, 32, 40; shell margin 24 (compact 16), control gap 12, page group 24. Corners 8 controls, 12 surface, 16 hero. Border 1px logical. Shadows minimal, only popover/elevation. No gradients except optional very subtle hero illumination; no glassmorphism.
- Icons: original or permissively licensed SVG monochrome, 20/24 logical px; consistent stroke. License/attribution in assets. Do not copy images from other GUI repos. Render controller illustration as original geometric SVG with no trademarked glyphs; no remote assets. Decorative art must not replace text.
- Motion: 120–180ms hover, 180–240ms page/selection transitions, ease-out; battery updates animate only on real change. Reduced-motion setting disables nonessential transitions. No startup animation blocking use.

## Components
- Shell: left rail with icon + text; bottom diagnostics/settings; top bar current device selector, live connection status, theme and actions. Compact rail icons with accessible labels, tooltips and keyboard navigation.
- BatteryIndicator: large numeric estimate, segmented or linear bar with accessible value, status text and last update; unknown uses dash, not 0%. Charging icon only when observed.
- StatusChip: connection/capability/status only; not decorative badges.
- SettingsRow: label, short help, control, optional validation. Sliders always paired with numeric spinbox or text value. Keep units explicit; accessible step. States default/hover/focus/pressed/disabled/error.
- ControllerPreview: vector silhouette, LED colors from desired values, subtle outline; clearly label preview not hardware state. L2/R2 selection affordance and keyboard alternatives. No mandatory 3D.
- TriggerChart: 10 zones, intensity axis, editable per-zone controls, read-only schematic for other modes. Numeric controls are authoritative; no fake force curves. Separate target selection and Apply/Disable buttons.
- ProfileList: list with search and one detail/editor pane; row actions via menu; destructive confirmations.
- InlineNotice, EmptyState, LoadingState, ErrorState, Toast: messages actionable; persistent errors inline, transient feedback toast; no duplicate errors every poll.
- ConfirmationDialog: explain actual side effects, target device and action; focus safe cancel. Keyboard escape/cancel.
- Primary button blue, secondary outlined or neutral; destructive red only on destructive actions. Min click target 36 logical px; use 44 for compact/touch-friendly mode.

## Layout
At >=1080 px: rail 210–228, content max 1280, two-column where natural. 850–1079: rail 64–72, single-column content for complex forms. Scroll content, not top bar; no horizontal scrolling of core controls. Use `Layout` with sensible implicit sizes, avoid hardcoded absolute coordinates except SVG. Respect system window decorations. Prefer coherent page compositions with controls and previews rather than a grid of boxes.

## Visual quality gate
Capture actual screenshots in light and dark at 1180×780 and 850×580, at least dashboard, triggers, profiles, and input tester. Review screenshots for overflow, alignment, density, contrast, focus, legibility, no generic AI templates and no fake telemetry. If GUI capture unavailable, record limitation and run QML layout tests. Do not deliver generated mockup as implemented screen.
