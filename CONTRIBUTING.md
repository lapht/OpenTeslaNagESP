# Contributing

Thanks for helping. The rules here are the same as in [CLAUDE.md](CLAUDE.md);
this is the human-readable short version.

## Ground rules

1. **Nag only.** No FSD/region unlock, track mode, boost or any other injection.
   The only frame this firmware transmits is `0x370`. PRs that widen the scope
   will be declined — a minimal scope is what keeps the project honest and
   lower-risk.
2. **Never invent CAN data.** Cite every signal's source (DBC file + commit +
   `SG_` line, or repo + commit) in a comment next to the decoder. If a layout
   is unknown, open an issue — do not guess. The `0x370` layout is currently
   unsourced on purpose.
3. **Be honest about validation.** Mark new signals "not validated"; label demo
   values as demo. Do not claim the nag is suppressed, or that use is "safe",
   without a report that proves it.
4. **Keep the disclaimer intact** in README, firmware, site and `data/`.
5. **No secrets, no VINs, no identifying logs** in the repo or issues.

## Workflow

- One issue per PR, small and focused. Branch from latest `main`; reference the
  issue (`Closes #N`, or `Refs #N` if part needs a real car).
- Keep nag logic pure and tested: add a `test/test_<name>/test_main.cpp` for new
  pure functions. Run `pio test -e native`.
- Fill in the PR template; tick only what you actually ran.
- CI must be green before merge. Fix red CI at the root cause; never skip or
  disable a test.
- Issues needing a real car (validation, sourcing `0x370`, measurements) are not
  closed from code: implement what you can, comment what remains, keep them open.

## Good first contributions

- A [car validation report](https://github.com/lapht/OpenTeslaNagESP/issues/new?template=car_validation.yml).
- Sniffer captures confirming which bus/ID carries the gate and target frames.
- Docs and wording fixes that keep the risk picture accurate.
