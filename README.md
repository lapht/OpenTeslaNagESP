# OpenTeslaNagESP

Open-source ESP32 firmware that suppresses the Tesla Autopilot steering-wheel
nag ("Apply light force to the steering wheel") by echoing the EPAS hands-on
torque frame on the Party CAN bus. **Nag only — no FSD unlock.**

> ⚠️ **This firmware transmits on the CAN bus.** It is **not** self-driving,
> it is **detectable by Tesla**, it can **void your warranty**, it can **break
> local law**, and it may lead to **VIN-level bans**. The driver stays fully
> responsible and attentive at all times. Read
> [docs/safety-and-legal.md](docs/safety-and-legal.md) before anything else.

Full README, docs and firmware land in the first pull request. See the
[open milestones](https://github.com/lapht/OpenTeslaNagESP/milestones).

## License

[MIT](LICENSE). Not affiliated with Tesla, Inc.
