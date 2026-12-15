# First live connection and remote rendering repair

Evidence: user-provided client log from original Call of Pripyat 1.6.02, level zaton, 0.4.2-dev. Confirmed markers: session admitted, participant joined, participant ready, repeated host position, visual proxy created and removed, session closed. User reports successful game startup but no second character visible. These observations establish transport and proxy lifecycle, not actual rendering or bidirectional movement.

0.4.3 changes: separate named model, visibility reset, checked animation cycles, invalid sector retry and render submission diagnostics. No arbitrary position offsets; the observer distance helps distinguish overlap from rendering failure. A render submission does not prove that pixels are visible.

Install the new overlay DLL into both existing test copies (back up old DLL first). Keep the same pinned upstream base. Launch host and client using the existing start-playtest scripts and same level. Check the version marker in both logs. Review these fields:
- registered: spatial database registration.
- sector_valid: renderer found a sector.
- bones: visible/total bones.
- submissions: calls to add_Visual since previous report.
- distance: distance from local actor to proxy.
- cycles: whether each model-specific cycle was found.
 
First report may have zero submissions because it precedes the render pass. Inspect subsequent reports. Verify model visibility, movement, idle/walk transition and disappearance on disconnect visually. Check both host and client logs. No actual test of 0.4.3 is claimed until new results are available.
