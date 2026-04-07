# P0 Screen 01 Visual Gap Checklist

## Already Close To The Reference Direction

- The page now has a dedicated P0 focus instead of a generic process prototype.
- The main process screen is centered on conveying, crushing, chute transfer, and storage routing.
- The right-side summary and bottom strip already coexist with the main process chain without taking over the page.
- Device semantics are clearer than in the earlier prototype stage.

## What Still Did Not Look Enough Like The Reference Before PR-Q

- The main process geometry was still too loose compared with the target reference layout.
- Conveyor head-tail relation, crusher-to-feeder spacing, and chute-to-storage routing still felt schematic.
- Equipment shapes had improved, but key blocks still lacked enough subpart detail and support structure.
- Process annotations and route labels were still too sparse for a production-facing process page.
- Designer support had become page-focused, but not yet device-focused for this exact P0 screen.

## Gaps Reduced In This PR-Q Pass

- Compressed the main process geometry so that the raw bin, conveyors, crusher, feeder, chute, and dual-silo routing now sit in a tighter industrial chain.
- Rebalanced the process region against the right summary panel and bottom strip so the screen reads more like a reference process-monitoring page.
- Added device subpart cues: conveyor end structures, drive/tail accents, equipment support modules, silo hatch/outlet detail, and connector node marks.
- Increased annotation density with local route notes, equipment callouts, and process markers that directly support flow understanding.
- Tightened Designer support from page-focused process categories into more device-focused groups such as Main Conveyor, Drive End / Tail End, Crusher Unit, Feeder Unit, Transfer Chute, Route Marker, and Local Annotation.

## Remaining Gaps After PR-Q

- Conveyor assemblies still need richer roller/support logic and clearer drive-end differentiation.
- Chute and transfer structures still need more physical depth and stronger relation to the storage route split.
- Warehouse and silo accessories are still lighter than a true production SCADA page.
- The whole page still needs another round of geometry tuning against the owner reference image, especially in the middle transfer region.
- Designer now exposes device-level buckets, but still lacks richer device-specific presets for this exact page.

## Next-Round Priority

- Push conveyor mechanical detail and transfer-junction structure one level deeper.
- Continue shrinking geometric deviation against the reference screen, especially in the central transfer path.
- Add more production-grade small labels, route tags, and process note density without clutter.
- Move Designer from device grouping to more screen-specific insertion presets for the P0 page.
