# unlistedd

A free Geode mod for Geometry Dash. Orange, gray and light gray theme.

| Feature | What it does |
|---|---|
| **Menu** | Orange "u" button on the main menu, pause menu and editor pause menu opens the unlistedd panel. |
| **Frame Count** | In-level overlay showing, for every click, the frame gap since the previous click, how many frames the button was held, the running average and click count. Gaps at or under the "tight-click window" setting turn orange. |
| **Auto Deco** | Editor only. Scans your layout, finds exposed block faces and scatters small non-collidable deco along them. Density slider in the menu. Fully undoable. |
| **Claude Gen** | Editor only. Describe the look ("dark neon city, spiky grass on top"); Claude picks the deco style (objects, density, size, placement, color channel, palette) and Auto Deco applies it. |

## Build

1. Install the [Geode SDK + CLI](https://docs.geode-sdk.org/getting-started/) and set `GEODE_SDK`.
2. `geode build` in this folder. The `.geode` file lands in `build/`.
3. No toolchain? Push this folder to GitHub and run the included **Build unlistedd** workflow.

## Claude Gen setup

Create an Anthropic API key, then paste it into **unlistedd > Settings > Anthropic API key**. Requests go straight to api.anthropic.com and are billed to your key. The key is stored in your local Geode save data, so do not share that folder.

Claude only returns style parameters. Objects are filtered against the **Deco object IDs** setting (default `1,40`: block and slab), so it can never place hazards. Every deco object is flagged no-touch.

## Notes

- Not affiliated with Jade. This is an independent implementation written from scratch.
- Written against Geode 4.x (`geode::Popup<>`, `EventListener<web::WebTask>`). Not yet compiled; bump `geode` in `mod.json` and adjust for API drift if your SDK differs.
- Frame Count counts rendered frames, not physics steps.
