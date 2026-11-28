# Hardware

Rough bill of materials (~15-25 €):

| Part | Notes |
|---|---|
| ESP32 DevKitC (WROOM-32) **or** ESP32-C6 DevKitC-1 | classic is the primary target |
| SN65HVD230 CAN transceiver (3.3 V) | **must transmit** — this is not a listen-only project. Some ESP32 "CAN" boards integrate a transceiver. |
| CAN tap onto the **Party CAN** | typically a Model 3/Y intermediate connector at **X179 pin 2/3**. Verify per harness. |
| 12 V → 5 V buck or USB power bank | the port is powered and keeps the car awake; unplug after use |
| Dupont wires, small enclosure | do not leave a bare board loose in the car |

## Alternative: MCP2515 (SPI)

If you follow the Flipper/ESP reference hardware, an MCP2515 module on SPI works
too, but the firmware here targets the ESP32's native TWAI controller. MCP2515
support is not implemented; open an issue if you need it.

## Transceiver vs the battery project

The read-only [OpenTeslaBatteryESP](https://github.com/lapht/OpenTeslaBatteryESP)
can use any transceiver because it never drives the bus. Here the transceiver
**must** be able to transmit, and the controller runs in normal mode — see
[safety-and-legal.md](safety-and-legal.md).
