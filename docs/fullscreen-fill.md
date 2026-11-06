# Full desktop presentation

Full screen now covers the complete desktop. SDL's aspect-preserving logical viewport previously added bands whenever an existing `display = classic` or `display = widescreen` setting did not match the monitor ratio. Desktop layout selection alone did not fix these existing settings, monitor changes, or fallback layouts.

`winpresent_view` disables SDL's logical viewport only in full screen, resets the viewport to the complete renderer output and applies separate X/Y scales. The whole picture is retained: it is stretched when its ratio differs from the monitor, rather than cropped. The final texture copy uses an explicit picture rectangle; using a null destination under fractional scaling can leave a one-pixel strip on the software renderer.

The existing `fullscreen` option still enables/disables full screen. Window mode retains aspect-preserving logical size and SDL's mouse conversion. Full screen maps mouse coordinates from window points to picture coordinates on each axis, independently of renderer pixel size, so high-DPI output does not offset clicks. Script/keyboard-generated clicks already use picture coordinates.

Sharp-picture rendering restores the full-desktop viewport after returning from its intermediate texture. Direct rendering, intermediate rendering and screenshots use the same presentation. Display reports identify full-desktop versus aspect-preserving window presentation.

The original guest surfaces and Desktop memory budget are unchanged. Choosing a larger monitor therefore does not expand the original static allocator beyond its existing limits.

Validation: `winpresent_test` runs the production presentation helper against the actual SDL software renderer. It first reproduces the old bands, then checks all four output corners, the intermediate-texture overlay, and repeated full/window transitions for Classic to 1920x1080, Widescreen to 1920x1080 and Widescreen to 3440x1440. `winscale_test` checks the independent mouse axes, bounds, 150% DPI coordinates and intermediate texture factor. These local tests do not replace a Windows in-game visual check.
