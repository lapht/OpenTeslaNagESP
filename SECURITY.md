# Security

## Reporting

For a security issue in the firmware or web interface, open a GitHub issue with
enough detail to reproduce, or use GitHub's private vulnerability reporting.
**Do not include your VIN, raw CAN logs with identifying data, tokens or keys.**

## Threat model (read this)

This device **transmits on a vehicle CAN bus**. That is inherently risky and
**detectable**; see [docs/safety-and-legal.md](docs/safety-and-legal.md). The
WiFi interface is a convenience, not a hardened boundary:

- The SoftAP password is **fixed and public by default** (`teslanag`) so a phone
  can join unaided. Anyone in WiFi range who knows it can reach the status page
  and the pause toggle. Set your own with `OTN_AP_PASSWORD` at build time.
- `/api/toggle` flips the runtime pause with no authentication. Treat the AP as
  trusted-local-only; do not expose it.
- The device never connects to the internet; data stays on its access point.

## Hard safety invariants

- A freshly flashed device **does not transmit**: `OTN_TX_ENABLED` defaults to
  `0`, the runtime pause defaults to on, and the `0x370` encoder refuses to build
  a frame while the layout is unsourced.
- No secrets, keys or VINs are stored in the repository.
