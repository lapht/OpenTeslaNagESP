# Architecture

## Tasks

- **`canTask`** (FreeRTOS task, priority 6): blocks on `CanBus::read`, decodes
  `DAS_status` into the gate, stores the latest `0x370` as the echo source,
  and — when all guards pass — builds and transmits the echo. All shared state
  is updated under a `portMUX` critical section.
- **`loop`**: prints a serial heartbeat (`rx/tx/txerr/gate/target/paused`) every
  5 s.
- **Async web server** (ESPAsyncWebServer): serves the status page and the JSON
  API off the SoftAP; no task of its own, no blocking in handlers (they read a
  copied snapshot).

## Transmit guards (all must pass)

```
OTN_TX_ENABLED (build)  &&  OTN_FRAME_SYSSTATUS_SOURCED (build)
  &&  !runtimePaused (default paused)
  &&  NagGate::shouldTransmit(now)      // car is asking, gate frame fresh, not struck out
  &&  SysStatusTx::build(...) == true   // currently always false: layout unsourced
```

Today the chain never reaches a transmit because the last two are off by
default and the encoder is blocked. This is intentional: a freshly flashed
device is a detector, not a transmitter.

## Modules

| Path | Pure? | Role |
|---|---|---|
| `src/can/CanBus.*` | no (TWAI) | normal-mode 500k read + guarded transmit, stats |
| `src/nag/CanSignal.h` | yes | little-endian bit extraction |
| `src/nag/HandsOnState.h` | yes | decode `DAS_autopilotHandsOnState`, classify |
| `src/nag/NagGate.h` | yes | DAS-gated transmit decision + safety stops |
| `src/nag/OrganicTorque.h` | yes | bounded random-walk torque (deterministic per seed) |
| `src/nag/SysStatusTx.h` | yes | `0x370` echo encoder (gated: refuses while unsourced) |
| `src/nag/GateObserver.h` | yes | read-only watch of candidate gate IDs (0x399 / 0x39B) for diagnostics |
| `src/nag/NagSnapshot.h` | yes | status snapshot struct for the web layer |
| `src/net/ApCredentials*` | mixed | SoftAP SSID/password |
| `src/web/WebUi.*` | no | SoftAP, DNS/captive portal, mDNS, HTTP API |

Pure modules have no Arduino/ESP-IDF headers and are unit-tested on the host.

## HTTP API

### `GET /api/status`

```json
{
  "tx": { "compiled_in": false, "layout_sourced": false, "paused": true,
          "transmitting_now": false, "can_suppress": false },
  "gate": { "seen": true, "hands_on_state": "visual", "nag_requested": true,
            "frames": 1234, "last_frame_age_ms": 40 },
  "target": { "seen": false, "frames": 0, "last_frame_age_ms": null },
  "gate_candidates": [
    { "id": "0x399", "dbc_cited": true,  "seen": true,  "frames": 842,
      "last_frame_age_ms": 40, "hands_on_state": "visual", "nag_requested": true },
    { "id": "0x39B", "dbc_cited": false, "seen": false, "frames": 0,
      "last_frame_age_ms": null, "hands_on_state": "unknown", "nag_requested": false }
  ],
  "can": { "received": 98765, "transmitted": 0, "tx_errors": 0, "missed": 0,
           "bus_errors": 0, "last_frame_age_ms": 12 },
  "stale_ms": 3000,
  "uptime_ms": 123456
}
```

`tx.can_suppress` is `compiled_in && layout_sourced`: the page uses it to show
"detector only" vs "able to suppress". Ages are `null` when nothing has been
seen. Values are demo/illustrative here, not from a real car.

`gate_candidates` is a **read-only diagnostic**: the firmware watches each
candidate `DAS_status` ID (`0x399` DBC-cited, `0x39B` the unverified HW4 variant)
and reports whether it appears on the tapped bus and what hands-on state it
decodes to. It does not drive transmission — the gate still uses the single
configured `OTN_ID_DAS_STATUS`. Its purpose is to answer, on a real car, which ID
and bus actually carry the hands-on request.

### `POST /api/toggle`

Flips the runtime pause switch. Returns `{"active": <bool>, "paused": <bool>}`
where `active` means unpaused (will transmit when the gate asks, if TX is
otherwise possible). Defaults to paused on boot.
