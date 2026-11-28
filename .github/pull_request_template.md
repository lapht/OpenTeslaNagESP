## What

## Why

## How it was tested
- [ ] `pio test -e native`
- [ ] `pio run -e esp32dev` / `-e esp32c6`
- [ ] On a real car (model / year / firmware):

## Checklist
- [ ] Scope is still nag-only: this PR adds no new transmitted frame beyond `0x370`, and no FSD/track/boost/other unlock
- [ ] Any new CAN signal cites its DBC source (file + commit + `SG_` line) and is marked validated or not
- [ ] No invented byte layouts; if a layout is unknown, an issue is opened instead
- [ ] The disclaimer is intact and not softened
- [ ] Docs and site updated in this PR (or "no user-visible change")
