# Validation

Nothing in this project is validated until a report says so. "It builds" and
"the logic is unit-tested" are not validation; validation means someone observed
the behaviour on a real car and wrote down the conditions.

## What counts as validated

| Claim | Needs |
|---|---|
| The gate ID/bus is correct | sniffer log on a named car showing `DAS_status` on the Party CAN |
| `DAS_autopilotHandsOnState` decodes correctly | the decoded state matching the car's actual nag escalation |
| The `0x370` layout | a cited DBC entry, or a labelled capture reverse-engineered on a car |
| The nag is suppressed | an encoder exists **and** a report shows the nag stopped escalating |
| "Safe" from bans | never claimed — see [safety-and-legal.md](safety-and-legal.md) |

## Reports

File a [car validation report](https://github.com/lapht/OpenTeslaNagESP/issues/new?template=car_validation.yml)
with the car/year/firmware, which bus and tap you used, which frames the sniffer
saw, and what happened. **Never include your VIN or an identifying log.**

Validated results will be summarised here as they come in. (None yet.)
