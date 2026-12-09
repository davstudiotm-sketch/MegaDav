# Unreleased — Mobile UI redesign

- Interface: replaced the five top-level tabs with two sections: Mods and Click Assist
- Speed Hack: moved speed scaling into the CCScheduler update delta hook instead of changing the scheduler global time scale; based on review of Eclipse’s scheduler implementation, independently implemented
- TPS Bypass: added guards for zero/invalid time-warp values, invalid deltas and non-finite timestep calculations to prevent division-by-zero and invalid tick conversion
- Interface: increased the default layout to three columns and four rows to reduce pagination
- Interface: reduced card height, spacing, label size and switch dimensions
- Interface: changed switch knobs, stepper controls, settings gears and the close control to circular controls
- About: replaced the empty About action with a dedicated information screen showing version, developer, technical reference and build verification status
- Interface: increased the panel maximum width and height while keeping it constrained to the screen
- Tutorial: updated section guidance for the two-section navigation
- Reference research: reviewed Eclipse implementations for TPS Bypass, Speedhack, VSync, FPS Bypass, Noclip, Show Trajectory and Show Hitboxes; no Eclipse implementation was copied into MegaDav
- Compatibility: no Eclipse hooks or platform-specific patches have been ported in this development step
- Testing: source-level edits only; Android/desktop compilation and in-game interaction remain unverified

# 1.4.0-beta.1

- Pre-release: this is a beta, expect rough edges and report anything that breaks
- New hack: TPS Bypass, set the physics ticks per second from 30 to 1000 with a stepper, a slider and presets. It changes the physics, so saves stay blocked while it is active
- New hack: Frame Extrapolation, a visual smoothing for players and camera that fills the gap between physics ticks. It has a strength slider and a camera switch, and it never touches the real physics
- Change: spam assist cps and the attempt timer now follow the active TPS
- New: layout page with card style (filled, outline, flat), border width, font (big or chat), text size, two or three columns, panel width, animations and ui scale
- New: my themes page with three save slots, random theme, and copy or paste a theme as a short code
- New: 8 more theme presets, 20 in total
- New: launcher page with button style, size, opacity and a switch for the pause menu button
- New: panel cards react when pressed, and tabs and pages fade in. Both can be turned off with the animations switch
- New: the theme card and the slots show a color swatch
- Change: the visual tab was reorganized, ui scale moved into layout and the button style into the launcher page
- Everything from 1.3 is kept

# 1.3.0-beta.1

- Pre-release: this is a beta, expect rough edges and report anything that breaks
- New: the launcher is now a white round button with a black D, it replaces the old MD icon in the main menu and the pause menu
- New: the whole panel was redone, five tabs (hacks, assists, speed, visual, config), pages inside each tab and a gear on every card that has more settings
- New: every gear opens its own settings page with a back button
- New: custom colors, 12 theme presets plus red, green and blue sliders for the accent, the panel and the text
- New: liquid glass mode, translucent panel and cards with a shine edge, adjustable opacity and backdrop dim
- New: ui scale from 70% to 120% and three launcher button styles (white, accent, glass)
- New hacks: jump hack, no particles, no trail, hide ui and noclip practice only
- New overlays: cps counter, click counter, noclip hit counter, attempt timer and an assist status line
- New: safe mode has its own page with auto safe and the safe badge switch
- Spam assist: rewritten from the DavMod logic, it now has its own cps for cube, ship, ball, ufo, wave, robot, spider and swing, a off value per mode
- Spam assist: two ways to start, hold the button or tap fast, with a trigger cps for the fast tap mode
- Spam assist: straight flight keeps ship, wave, ufo and swing level while it pulses, wave path can lean up or down at an angle
- Spam assist: hold percent, quick start and match my cps
- Click assist: separate tick limits for wave, ship style modes and everything else, up to 80 ticks
- Click assist: presets tight, quick, steady, flow, deep, wide, max and ultra, and a scope switch for all modes, wave only or no wave
- Change: fps unlock is locked for now, it cannot be unlocked on mobile
- Change: speed has a slider and quick presets next to the stepper
- Change: auto safe also covers jump hack
- Everything from 1.2 is kept

# 1.0.0

- Initial release
- New touch-first control panel with Hacks, Assists, Speed and Config tabs, same layout on phone, tablet and desktop
- NoClip with separate switches for player 1 and player 2
- Safe mode that blocks progress saving, plus an auto safe option that turns it on while any cheat is active
- Spam Assist: pulses the jump button at a chosen CPS and hold ratio while you keep it pressed
- Click Assist: trims every tap to a fixed number of ticks
- Speed control and FPS unlock
- Guided coach tutorial on first launch, replayable from Config
- English and Spanish interface
