## Creatures beside the corridor

- The Atari ST change has a unit test, but has not been run on original Atari
  ST media.
- A closed door straight ahead still hides a group on its own square. F0115
  draws the back row before the door.

## CSB from New Game to the ending: order of work

Found while walking the whole route with the original media, highest
priority first. The faults that stopped the route are fixed, see
`DONE-csb.md` ("CSB from New Game to the ending").

1. Nobody has played the whole game by hand. A script has walked the main
   dungeon to the victory page on Atari ST 2.1 and Amiga 3.1, with health,
   mana and food refilled. FM Towns and the prison have not been walked in one
   piece. Play it through in a window, on at least one edition, and compare
   with an original or an emulator.
2. A Dungeon Master party still starts in the prison (`MINI.DAT`). The
   original utility disk sends it there too, but the launcher does not say so,
   and its next step, "make new adventure", has to be found in the save list.
3. Atari ST and Amiga share one quicksave file. A save in the main dungeon
   replaces the prison save.
4. Atari ST: F0436's palette fade on the victory page, see below.
5. `csb_v1_dsa_copy_runtime_handoff` still fails: two checks of a CSBWin
   TELEPORTPARTY script that puts the party on a creature. Only custom
   dungeons can reach it.

6. Between a click on an action and the next tick the action area shows icons
   instead of the old menu.
7. In GROUP.C F0209 a wandering archenemy that finds no free direction jumps
   two squares one time in four (T0209089). CSB only turns it.
8. MOVESENS.C F0267 returns early when a teleporter sends a group back to the
   square and cell it came from. Check that the CSB copy leaves the group's
   behaviour alone.
9. Wounds from creature hits use the shared wound mask in
   `memory_combat_pc34_compat.c`, which numbers head, torso and action hand
   differently from DATA.C G0024 and from CSB's champion records.

## CSB rules against the original Atari ST program

Measured in an emulator on main at 2ae0ca34, see
`docs/parity/ORIGINAL_EMULATOR_COMPARISON.md`. Open differences:

- Champions keep facing the wrong way until a creature has attacked.
  `CHAMPION.C` F0331 compares G0361 (initially -200) as signed on Atari ST. The
  runtime compares it as unsigned. A signed comparison made map 4 identical for
  160 ticks. Check each edition before changing it.
- Black flame Ranges are 0x1314 on Atari ST, not 0x1312, and nine creature types
  have other Properties (`DUNGEON.C` G0243).
- A group that arrives on the party's map through a delayed C60 or C61 event
  gets no F0183 start and no C37 event (`MOVESENS.C` F0267), so it stands still.
- A group teleported within the party's map is handled as an ordinary step
  (`MOVESENS.C` F0262, F0267).
- A creature sent to a map where F0139 does not allow its type must be removed
  and drop its possessions, also on the party's map.
- Maps 0, 2, 3, 6, 7 and 8 still differ at some point within 160 ticks.

## CSB Modern creature bodies

Rive, Black Flame, Zytaz and the Hellhound's fire do not light the walls
near them. Play-test the bodies on a real graphics card.

## CSB Modern on Windows, macOS, Atari ST and Amiga

See [docs/csb/MODERN_3D_PLATFORMS.md](docs/csb/MODERN_3D_PLATFORMS.md).

- macOS: the code and shaders follow Apple's OpenGL 3.3 limits, but nobody has
  run it on a Mac.
- Windows: run it on a real Windows computer with a graphics card. So far a
  cross build has run under Wine with software OpenGL.
- Amiga 3.5: start it with its own disks. Only its pictures' numbering is
  shared with 3.1 and 3.3, which were run.
- Atari ST and Amiga campaign: walk through it in the 3D view from a save. The
  views were compared with the FM Towns campaign and each edition's pictures.
- FM Towns Japanese on Windows and macOS uses the same code, not run there.

## CSB native action review

Check Freeze Life, the frighten actions, item charges, item spell mana, the
Amiga action menu and the special weapons in natural play. Controlled
coverage is in `csb_v1_f0407_native_action_owner`. On 2026-12-30 a one-off
probe also ran them on the original Atari ST 2.1, Amiga 3.1 and F31E
`MINI.DAT` dungeons; see `DONE-csb.md`.

## CSB endings and party death

- Atari ST: F0436's palette fade before and after the F0444 champion page is
  not drawn. Compare the page with an original or emulator capture.
- Modern mode builds the same death and victory pages as Original on Atari ST,
  Amiga and FM Towns. Look at them once in a real window.
- Party death: compare the F0444 pages with an original or emulator capture.
  Amiga 3.3/3.5 has the restart box from `F1011` untested on original media.

## CSB real-media tests that need missing media

`csb_v1_fmtowns_archive_launch_real` and its Japanese variant need the 429 MB
FM Towns ZIP. They have not been run here. The other start, menu and picture
tests pass with original media, see `DONE-csb.md`.

## CSB Modern carved stone

See [docs/csb/MODERN_CARVED_STONE.md](docs/csb/MODERN_CARVED_STONE.md).

- Check the stone on a real graphics card at 4K. Only software OpenGL was used.

## CSB Modern C01 live motion

Inspect the skirt contact, fold intersections and transition between
G588 and G589 in live F31E/J encounters. Check frame cost with multiple
Slime Devils visible. The procedural timing remains inferred.

## CSB Modern C21 live motion

Compare G654 turns and G656 onset and recovery with matched F31
encounters. Inspect leg flex near the planted and raised feet at full
stride. The viewport cycle does not simulate individual footfalls.
Recheck lateral limits if the Bob joint guides change.

## CSB Modern C04 Hellhound live motion

Check paw contact through natural square changes and the reflected G597
turn. Inspect the G599 jet as the jaw advances above its fixed floor
contact. Compare attack onset and recovery in a live encounter. The
current cycle uses viewport ticks and does not model individual steps.

## CSB Modern C02 live motion review

Check both reflected G591 turns, hand clearance and foot contact during
natural square changes. Compare the lean at full stride against G590
and G592 bounds. The lower legs still hold their authored stride pose.

## CSB Modern C15 live motion review

Check the raised fork through G632 reflections and the transition to
the elevated rear jaw in G633. Watch the lower coil during square
changes and compare G634 recovery in a natural encounter. Check the
animated silhouette at peak sway against the original sprite bounds.

## CSB Modern C07 motion review

Check the eye and arc attachments against the fixed timber in natural
G605/G606 transitions. Watch for gaps between the rocking upper stones
and the planted base during turns and crowded encounters. Recheck the
packed part offsets if the Bob import order or triangulation changes.

## CSB Materializer live cowl review

Compare the updated C19 side, front and attack views in the live viewport.
Check fringe clearance, hover-to-strike transitions and frame cost in
a moving group on both editions.
The E/J source-pixel projection tests establish coverage, not final visual
quality or independent animation parity.
## CSB Modern Vexirk visual review

Check the hood and sleeve joins, hem contact and G630 spark alignment in
natural encounters, including a packed group transitioning out of a cast.

## CSB Modern animation review

Review all creature joints in natural encounters, including foot contact,
turns, attacks and transitions between source poses. The procedural rigs
need individual anatomical review. Simulation-tick sampling and the
controlled original-media probes do not establish smooth motion at every
display refresh rate. Continue improving the Red Dragon's head, teeth and
surface seams toward the requested photorealistic quality.

## CSB Skeleton animation review

Verify the C12 motion API in the viewport through a natural turn,
packed group movement, a G622 strike and recovery. The authored pitch
curves animate each G619–622 pose separately. Review knee contacts
and sliding as the game moves the group anchor between squares.

## CSB Stone Golem shadow and club

Separate the dark slab on the imported mesh beside the leg from the
painted floor shadow in G609–612. Review the shortened club in profile
and its attachment during an actual swing. The G611 balance check
covers static poses with a substituted group.
## CSB Red Dragon motion integration

Check live C24 stride, head and jaw motion in idle, walk and attack
including G666 reflection, with the viewport clock and pose cache.
The rig uses authored curves. Check for sliding during square changes
and popping when F0115 switches between different bind geometries.

## CSB Red Dragon joint transitions

Review G665 gum attachment and the residual neck crease in live
combat. Compare tooth highlights and the near eye across light levels. The side and rear share
the old feet. Check the raised G666 upper muzzle in perspective and
review the remaining lower jaw gap against the source during motion.
Check the G667 tail root against the haunch and the revised tip for flicker during movement.
Check all four views in natural play after the static MINI review.

## CSB Modern Red Dragon shell review

Check the rounded scale highlights under moving torches. Inspect
stretched flecks on the upper legs and along the G667 tail.
Review the shared shell tile on the dragon's joints and tail during
natural turns. A controlled F31E Tsugaru front was compared. Check
other poses and natural encounters at 4K. Check palette changes in a live
transition to map 3 or 9. Investigate the 818 background pixels at
x=372..447 that differ between fresh and reused 448 by 272 views of
the placed dragon on map 9.

## CSB Modern structural shader performance review

Measure the structural variant on other GPU drivers and in varied
moving scenes, including startup compilation and planar reflections.

## CSB Modern shadow candidate performance review

Measure the per-receiver shadow masks in natural crowds on physical GPUs,
including CPU mask construction and multiple moving lights.

## CSB Modern creature intershadow review

Inspect overlapping creatures in motion under nearby flames and the
camera key. Measure sustained cost with crowded scenes and many lights.

## CSB Modern reflected ceiling review

Review grazing ceiling reflections during turns and measure the
half-resolution planar pass on physical GPUs.

## CSB Modern Red Dragon focus review

Review front and attack eye focus during turns and partial occlusion.
Measure sustained CPU and GPU cost in crowded scenes.

## CSB Modern Flying Eye focus review

Review iris focus during turns and partial occlusion. Measure the extra
triangle scans in crowded scenes. Add anchors to other creatures only
when their authored meshes identify reliable eye regions.

## CSB Modern reflected contact review

Review reflected masonry and ceiling joins during camera movement.
Measure the additional planar-pass contact shading on physical GPUs.

## CSB Modern source ceiling tint review

Compare the restrained G079 tint with natural F31 ceiling views during
turns. Measure the additional filtered samples on physical GPUs.

## CSB Modern subpixel wall relief review

Review mortar relief at the subpixel transition during turns and at
reduced scene scales.

## CSB Modern bloom knee motion

Review near-threshold sparks during natural motion and check the halo
strength against bright source surfaces.

## CSB Modern filtered aperture motion

Review the continuous filtered aperture during focus changes and camera
movement. Nearest-color sampling retains its subpixel grid.

## CSB Modern wall-face contact review

Review the wall and floor joins during movement and in other source
wall sets. Measure sustained GPU cost.

## CSB Modern corner contact review

Review the stronger indirect occlusion at perpendicular wall corners
during movement and measure its sustained GPU cost.

## CSB Modern environment specular occlusion review

Review reflected highlights in floor contacts and material recesses during
movement. Measure sustained cost on physical GPUs.

## CSB Modern oblique flame projection review

Review shadows from slanted flame rays at door corners during motion.
The projected footprint is capped and uses nine samples for masked doors.

## CSB Modern binary-mask shadow review

Review moving flames near non-grate door cutouts. The controlled GL
continuity test uses original G248 alpha through the binary-mask path.

## CSB Modern grazing grate shadow review

Review shadows from moving flames at oblique G248 openings during play.
Measure sustained cost with multiple nearby masked doors.

## CSB Modern rough diffuse review

Review the direct diffuse response of grazing stone and moving torches
during natural play. Measure sustained cost and check the blend on
different source wall sets.

## CSB Modern near-flame scattering review

Review near-flame scattering during camera movement and across shadow
boundaries. Six samples still approximate visibility and phase.
Measure sustained cost with multiple nearby flames on physical GPUs.

## CSB Modern finite flame highlight review

Review highlight width during natural torch motion on glossy objects.
Profile crowded scenes and sustained GPU cost. The angular GGX broadening
approximates an extended source without integrating its full shape.

## CSB Modern torch bounce review

Review local flame bounce at wall openings and during natural motion.
The virtual source uses direct visibility and cannot resolve paths around
corners. Measure sustained cost with several nearby flames on physical GPUs.

## CSB Modern contact motion review

Review contact shading during natural creature movement and uneven
foot poses. The current height weight is shared by both feet.
Measure sustained cost in crowded scenes on physical GPUs.

## CSB Modern camera-key shadow review

Review actor shadows from the camera key on floors, walls and ceilings
during natural encounters, especially large Stone Golems near corners.
The controlled F31E/J ceiling checks use ellipsoidal body proxies.
Measure sustained frame cost in crowded scenes on physical GPUs.

## CSB Modern G546 natural throws

Compare the rock's floor and flight silhouettes during a natural
throw with Tsugaru. The controlled F31E/J tests cover projection,
distance switching and restoration, not live timing.

## CSB Modern Slogar route follow-up

Review the thinner, less branched Rockpile attack arcs and weaker amber
highlights on map 1 (18,4) south. Review the landing's slightly heavy
middle step during movement and on ultrawide displays. The full HUD replay
shows the door button and Slogar's slightly brighter portrait. The
[Japanese C015 replay](docs/csb/TSUGARU_CAPTURE.md#japanese-message-visibility)
confirmed the message glyphs and their disappearance after expiry.

## CSB Modern Ant Man clearance follow-up

Compare the narrower Ant Man side view and reduced club reach against
Tsugaru during live combat. The fixed map 6 checks establish wall clearance
at rest. They do not measure motion, timing or display performance.
Check the G635 brow, red mouth and fang seams at 4K while a live group
turns or strikes. The diagnostic camera shares a square with another group.
Check G638 in a natural encounter against Tsugaru, especially the
diagonal wood grain, the wrist across the chest and the club's reach
near a wall. The test camera shared the striking group's square.
Compare the G637 rear seams and blue highlights while a group turns.
Check the heels at a distance where they clear the lower viewport edge.

## CSB Modern crowded Ant Man corridors

Check temporal history during movement through large groups in F31 MINI
map 6. Draw capacity is now 32. Measure lighting and shadow differences
when more than 16 candidates are present, and investigate any scenes
exceeding 32 draws.

## CSB Modern Viper Demon follow-up

Compare the G657 Tripo front with the Bob profile, rear and strike in
motion against matched Tsugaru frames. Watch the transition at the
rattle, arm depth, shoulder highlights, projection seams at oblique angles
and attack timing. Fixed F31E/J MINI map 0 views cover the
centered demon and a pack of four with a controlled attack. Review the
new G657 scales in motion and check the claw and tail seams at 4K.
Measure first appearance and palette changes during live play. The map 2
probe found no adjacent plain-floor camera for group 0x1081.

## CSB Modern Flamitt review

Compare G536 glove orientation and charge appearance in natural encounters
with Tsugaru.

## CSB F0266 distinct-cell follow-up

Verify natural timing and lethal outcomes. Mixed-square pairs, more than
two projectiles and other categories remain guarded.

## CSB F0266 same-cell follow-up

Verify natural timing and lethal outcomes. Different-cell pairs,
mixed-square chains and other projectile categories remain guarded.

## CSB Modern Poison Dart review

Compare G547 during natural combat and flight with Tsugaru.

## CSB Modern throwing star review

Compare G548 floor and flight views in natural combat with Tsugaru.

## CSB F0266 multiple-impact follow-up

Verify natural timing and lethal outcomes. Multiple projectiles in one
square, other destination categories and more complex chains remain guarded.

## CSB Modern temporal review

Inspect disocclusion and distant floor stability during fast turns and
moving creature encounters. Measure temporal stability on physical displays.
Check the stricter color bounds during natural overlaps and inspect
thin features for shimmer after display scaling. Static geometry and
separate parts of a single actor still share their respective tags.

Check motion blur during natural attacks and turns with nearby actors.
Check fine repeating patterns during slow acceleration, especially at
two-pixel spacing and when the streak crosses a silhouette.
Measure sustained UHD presentation and motion costs on other GPUs.
The G624 benchmark isolates three moving actors and a fast pan.
The current gather samples only the visible pose.

Review overlap within a single moving mesh and the cost of checking
individual color taps on large creatures. The G624 test covers two
distinct actors with keys and a controlled translation.

Check native temporal AA edge softness and the cost of the four additional
texture reads during sustained high-resolution camera movement.

Measure the frequency and cost of first frames after temporal resets
during natural palette changes, turns and actor transitions.

## CSB Modern wooden stick review

Compare G549 floor and flight views in a natural encounter with Tsugaru.

## CSB F0266 source grace follow-up

Verify natural timing and lethal outcomes. Two active C49 impacts and
other destination projectile categories remain guarded.

## CSB F0266 grace follow-up

Verify natural timing and lethal outcomes. Multiple active impacts and
other destination projectile categories remain guarded.

## CSB Modern wooden club review

Compare G542 floor and flight views in a natural encounter with Tsugaru.

## CSB Modern aperture review

Review moving bars and partially obscured creatures as they enter
and leave each screen edge at changing scene scales. Check contact
shading at the same borders. The depth-filtering check isolates
individual samples with controlled depths. The aperture disk remains
a bounded approximation without lens aberrations.

Review the f/3.2 aperture while the party moves between creatures.
Watch for residual jumps around the four-pixel blur threshold,
especially at occluding edges and when sampling nearest texels.
Check for shimmer along close mortar joints and residual horizontal
streaks on distant ceilings at grazing angles on a large display.
Check the finer G079 and G097 grain during turns at reduced scene
scales. The 4K comparison used a stationary camera and a controlled
Golem group. Review the G078 stipple filter during full turns and
steps, especially contrast at the distant horizon and the transition
from the original projection to the wide floor. The camera test covers
a short translation in a controlled corridor.
Measure the finer material on additional GPUs and scene scales.

## CSB F0266 occupied-cell follow-up

Verify natural noncentered encounters and lethal outcomes. Mixed and
multiple-projectile chains and other destination categories remain guarded.

## CSB Modern Rock review

Compare G546 in natural floor and flight encounters against Tsugaru.

## CSB Modern post-processing review

Review large-aperture and fast-motion scenes on physical 4K and 32:9
displays. Measure sustained frame times with the effects enabled.

## CSB F0266 projectile follow-up

Verify natural timing and lethal outcomes. Mixed and multiple-projectile
chains, other destination projectile categories and noncentered groups
remain guarded.

## CSB Modern Stone Club review

Compare G543 in a natural encounter with Tsugaru, especially the head
silhouette and the descending haft during flight.

## CSB F0225 projectile impacts

Resolve F0266 projectile impacts during Chaos relocation, including source
and adjacent destination checks. One owned source C14 is supported.
Destination and multiple-projectile chains remain guarded. Verify lethal
outcomes and natural timing.

## CSB Modern Ra door review

Reach a set-three door in the MINI adventure and compare its opening
and destruction with Tsugaru. Check oblique motion and flips under
the destruction mask. The fixed D1C mask and material are verified.
Controlled tests cover F0111 reflections on closed
and rising front panels at D1C, D2C and D3C. Check the first preview
before a committed F0128 page and natural timing separately.

## CSB Modern round shield review

Compare G553 in a natural encounter with Tsugaru, especially the rim
depth and twin grips during flight.

## CSB Modern riveted door review

Find a natural set-two encounter and compare G254 against Tsugaru.
Review oblique views, natural movement and destruction. Controlled front
views cover all three rising states and the damaged material at D1C.
Only complete closed front panels have modeled rails and fasteners.

## CSB Modern door frame

Review natural lateral encounters and side-facing doors, including the
G86 track. Compare G453 button contrast across distances against Tsugaru,
particularly in a natural D3R view.

## CSB Modern carried projectile coverage

Extend the source-backed wide C14 admission beyond scrolls, keys and
the Firestaff only when the corresponding source aspect and direction
rules are verified. Review natural encounters in the emulator.

## CSB Modern distant special surfaces

Review peripheral horizon behavior on displays. D4 walls, stairs,
doors and pits now retain floor/ceiling extension without special geometry.
Natural pit verification remains open.

## CSB Modern natural scene review

All five sampled Tsugaru poses now render in the wide probe. Compare
source-selected objects, effects and lighting visually against the
matching emulator captures. Other unsupported scene content still uses source framing.

## CSB F31J utility text controls

Compare a naturally occurring control-bearing utility dialog against
Tsugaru if one can be reached. The focused regression injects controls
into original UTILJ text.

## CSB archenemy victory verification

Compare the natural Chaos encounter and victory transition against the
original. Controlled tests cover C29 and C31 reaction guards after
victory, including substituted groups in F31E/J dungeon data.

## CSB F31 outer-square verification

Capture visible D3 stairs and other stair zones, D2 outer
teleporters, floor ornaments and mixed foreground objects against Tsugaru.
The D3L2 stair was occluded by a nearer wall. A controlled D1 front stair
at (19,6,S) now matches the complete viewport.

## CSB empty-party group arrival

Verify naturally reached empty-party arrivals and groups with carried
possessions or fixed drops against the original. The focused original
dungeon checks use controlled groups with fixed drops and carried possessions.
Compare F0165 discard effects on naturally reached sensor-bearing squares
and verify fixed-drop allocation during combat against original captures.

## CSB Modern large displays

Measure sustained frame times on a physical 4K and 32:9 display.
Check temporal depth reuse on discrete GPUs during sustained camera
movement and repeated scene-scale changes, including actual presentation.
Calibrate an asynchronous producer GPU timer against SDL composition
and presentation before enabling adaptive scaling on the shared path.
Skip unavailable query results without blocking and retain the CPU
policy when timer support or context ownership cannot be established.
The current renderer synchronously reads its RGBA8 framebuffer back to
the CPU, where the frame bridge composites source HUD and post overlays.
M11 then uploads the result to the selected SDL renderer. Investigate an
opt-in shared OpenGL texture path with explicit context sharing and
synchronization. Preserve the CPU path for screenshots, unsupported
backends and failures. Verify orientation, brightness, overlays, resize
and Original mode against F31E/J captures before enabling it.
Evaluate a wider 3D aperture while preserving the original HUD and
gameplay coordinates. The current path retains source framing.

## CSB PC-9801 runtime verification

The pcrecomp comparison covers launcher load-module windows. The packed
CSBGAME has separate entry candidates and a character-generator port
pattern. The separate NEC16 driver has a source-matched static graphics
initialization path and FFh vector setter candidate. Trace its BIOS
requests, vector installation and game calls in a PC-98 emulator, then capture a matched video frame. Static
paths and isolated instruction comparisons do not establish execution.
The temporary harness adjustments remain necessary for this host.

## CSB Stone Golem PBR

Review projected Tripo normals on the simplified mesh in matched
interactive scenes on hardware and Mesa. Check seams and attack poses.

Inspect the Stone Golem's mineral detail through a moving attack,
especially near the hip bend and during the fade to distant views.
Measure sustained rendering cost and review silhouette corners in
a natural C09 encounter.

## CSB overlapping 3D fields

Extend the guarded F31 field compositor to mixed inner and outer fields
and nearer objects using the source draw order. Combined inner and paired
outer D3 masks, paired outer D3 fluxcages, mixed D3 teleporters and paired D2 side fields have
clear-foreground checks, including inner fluxcages after outer teleporters.
Combined outer teleporters and inner fields, intervening geometry and
objects still require interleaved composition. Exact source RNG cadence
and matched original captures remain open.

## CSB F31 live 3D presentation

Verify the V2.2 launch and fallback through the full application on a
matching F31 edition. Compare interactive frames against Tsugaru at matched
source poses and verify complex overlapping scene elements. Other CSB
platforms currently retain V2.1 when V2.2 is requested.

The F31 startup resume dialog now uses the native screen-space hit boxes.
A focused trv2 test passed and failed against the previous coordinates.
Full interactive original-dialog comparison remains open.

The F31 graphics test now verifies C435/C436 blits against original C011
pixels and C696 coordinates in both languages. All 393 isolated graphics
checks pass with local original media. The live M11 wait-frame comparison
remains pending.

## CSB FM Towns floor pressure-plate coordinates

Original F31E/J binaries confirm the zero coordinate prefix for 04/07.
A focused original-media probe matched all 44 C696/F0635 view/edition
pairs, including offscreen clipping. Compare the complete live viewport
against matched original frames before closing visual parity.

## CSB F31J held-bones raster verification

Compare the F0034 held champion name against a matching F31J original capture with the Japanese font ROM. The data-free name-selection test passes, and the original-media handoff test checks the name receipt when media is available. Full raster parity remains unverified.

## CSB native startup and resume verification

Verify the Amiga ENDA-to-APPB host restart with matching original media
and compare the FM Towns damaged-save dialog against an original capture.
Focused dispatch and text tests do not establish full interactive parity.

## CSB remaining native handoff checks

Investigate the remaining F31 English/Japanese and Atari original-media
handoff failures against matched source state. The focused eye timing and
entrance audio changes do not establish complete interactive parity.
Original-frame comparisons and skipped cases remain open.

The full F31 original-media handoff on 2026-12-19 reports 11 English
and 2 Japanese assertion failures. The focused C008 and switch checks pass.
Full handoff parity remains unverified.
The English and Japanese native CLI boot suites pass, including original
Entrance captures and start-menu routes.

## CSB Atari and F31J presentation verification

The normal SDL Atari STX route keeps the entrance DB2 instruction visible
through the first Mirror Resurrect, while Hatari fast-forward expires it
before the corresponding capture. A settled 900-frame SDL wait makes the
Escape frame match Hatari at all 64,000 RGB pixels. The first complete
instruction frame at party (9,2), runtime tick 1 also matches Hatari at
all 64,000 pixels. A settled expired-text frame at the same pose also matches
Hatari at all 64,000 pixels. One intermediate C015 scroll surface matches
Hatari at all 8,960 pixels. The boot-probe `wait69`/`wait70` transition
matches the intermediate and cleared Hatari surfaces respectively; the
ordinary SDL loop's complete visible cadence remains open.
Normal-speed Hatari C015 captures at six stable intermediate frames match
the original-font source model exactly at VBlank steps 14, 15, 17, 18, 20,
and 21. The remaining work is to present source wait states at host VBlank
edges without changing source text order, receipt rollback, or expiry; see
the parity evidence for the current logical-raster ownership boundary.

Compare the Atari native-origin composition and inventory against a
matching original capture. Verify F31J editor raster with the original
font ROM and complete Japanese input and file-dialog parity. The editor
handoff currently reads the source save without writing it.
The original-media F31 handoff has pre-existing failures in several HUD and
input checks. Compare each against matched source state before claiming parity.

## CSB FM Towns full handoff

The focused F31E/J original MINI handoff and startup/CDDA checks pass with
the matching language media. Continue comparing interactive source paths
and matching original captures before claiming complete visual parity.

## CSB Amiga original-media coverage

The focused, consistently linked Amiga handoff tests now pass for A31M,
A33, A35M and A35E. A31E also passed with verified graphics from a
modified disk. Obtain an unmodified A31E disk for a complete original
comparison. The scroll-to-food transition is skipped when the selected
dungeon has no native scroll. Full interactive visual parity remains open.

## CSB Atari rest-view verification

The first stable Atari rest screen, HUD and pointer now match a Hatari
capture at all 64,000 RGB pixels after a C145 inventory click. The focused
original-media check verifies the source cache and wake glyphs. The first
C146 wake frame also matches Hatari at all 64,000 RGB pixels. Compare later
rest timing and other pointer positions with Hatari. The
consistent trv2 M11 handoff run passed 21,570 checks with one skip.

## CSB Amiga interactive presentation verification

Compare native rest-view composition and wall interactions against matching
original captures. Focused source and synthetic runtime checks cover click
geometry, press lifetime and light selection, but do not establish full
interactive pixel parity.

## CSB F31J equipment raster

Compare equipment descriptions with matching original ROM captures; the source checks do not establish pixel parity.

## CSB visibility and stair ceiling captures

Compare native stair ceilings and creature visibility against matching original captures; the source checks cover bounded cases.

## CSB F31J and D0C raster verification

Compare compass text and front stairs with matching original captures. The source and synthetic placement checks do not establish pixel parity.

## CSB D2 ceiling and F31E object follow-up

Extend ceiling pit composition to corridors with objects and dynamic fields.
Compare the F31E ordinary junk and compass descriptions with original frames.
The source fixtures do not establish full visual parity.

## D1 ceiling composition follow-up

Extend the bounded D1 ceiling pass to corridors with objects and fields,
then compare source frames for each edition.

## Native CSB side ceiling and object presentation

Extend D0 side ceiling composition to cases with intervening objects and
fields. Compare F31E weapon and torch descriptions against original pixels;
F31J object descriptions remain a separate path.

## Native D0C ceiling pit follow-up

Extend source ordering to party squares with objects and fields, then compare
the original raster for each supported edition.

## Native CSB presentation and state follow-up

Compare the D0 mixed fields and F31J scroll raster against matching original
frames with the required font ROM. Source fixtures cover ordering and glyph
selection; they do not establish full visual parity.

## CSB wake input and F31 original HUD verification

Connect a CSB-owned awake mouse resolver if raw pending clicks become reachable
through the host input route. The existing English F31 save corpus is invalid
for the embedded dungeon map count; use a valid matching save for English
original HUD comparisons. The Japanese corpus passes native decoding.

## CSB native timing and HUD follow-up

Compare monster behavior and spell controls with matched original gameplay
frames. The controlled source and original-media checks do not prove a full
natural encounter or complete HUD parity on every edition.

## Native message presentation

F31J F0819 Japanese message rendering still needs the Towns ROM and
matching captures. F31J F0045 uses a single EGB partial scroll; the
VBL animation loop belongs to X30J/X31J.
Compare Amiga inventory and message transitions against an interactive
reference at the same game state before claiming full visual parity.

# Off-party group event replay

CSB reference material: [Dungeon Master Encyclopaedia layout coordinates](http://dmweb.free.fr/?q=node/1493) and [GreatStone's Dungeon Master resource browser](http://greatstone.free.fr/dm/index.html). Use HTTP for both sites. ReDMCSB remains the source reference for implementation behavior.

## Atari ST dead champion status boxes (2026-12-15)

ReDMCSB `CHAMDRAW.C:F0292` copies C008 over the status box, prints the
name in C13, and skips the live statistics pass after death. The Atari M11
renderer now uses the original C008 pixels and keeps the live bars off that
box. It also uses the selected inventory champion for the inventory name.
The real Atari MINI.DAT HUD test checks all 67 by 29 status pixels against
decoded C008 and the original font after a controlled health change. The
test restores health before continuing. Full same-pose Hatari comparison
remains open.

## Atari ST title and `PRISON / RESUME` menu parity (2026-12-14)

The C425 CHAOS zoom, an early C426 overlay, the `Presents` raster, two title
fade levels, and two
Entrance fade levels now match normal-speed Hatari raster checkpoints pixel
for pixel. Compare the remaining zoom/fade steps and the title-to-Entrance
cadence at matched VBlanks.

A private Hatari run with TOS 1.62 and the authenticated Atari ST 2.1 English
campaign STX now captures the native startup sequence: FTL logo at 18 seconds,
`Presents` at 36, the CSB title at 54, and the stable `PRISON / RESUME`
entrance at 72. After a timed click at the Prison diamond, later frames show
the corridor open while the menu remains visible. Repeated clicks did not
advance to a stable gameplay HUD in this run. The emulator window is recreated
at the title/menu transition; the reference helper now reacquires its XID
before input and the complete timed capture succeeds. TOS/STX and frame hashes
are kept in the ignored receipts under `.codex-scratch/`.

A separate Firestaff direct Atari ST launch selected the installed French
package's ST runtime. Its private window captures show title text at 20 seconds,
credits at 40, and a dungeon frame at 52. These are different source packages
and different start paths from the English Hatari run, so they do not prove a
visual mismatch. The direct launch did not pause on a `PRISON / RESUME` screen;
verify the same authenticated edition through the normal M12 launch path and
the Atari selection input before deciding whether that menu transition is
missing. ReDMCSB source order is `TITLE.C:F0437` followed by
`ENTRANCE.C:F0441/F0806`, then `F0438/F0807`; no startup, HUD, or viewport
parity claim should use these captures until the states are matched.

## Atari F0438 opening cadence comparison

A paired private capture used the same English Atari ST 2.1 game and utility
STX files. Hatari 2.6.1 ran in STE PAL mode with TOS 1.62SE, sound off and
frame skipping disabled, under an isolated Xvfb display. Firestaff used the
same files and a 640×400 window. Both were clicked at the Prison control.
Lossless window recordings were reduced to 320×200 by nearest-neighbor
sampling. No original media or captures are included in Git.

The corridor aperture advanced in approximately eight-pixel steps in both
recordings. At 50 captured frames per second, the first visible eight-pixel
aperture to a near-full aperture took approximately 4.56 s in Hatari and
0.52 s in Firestaff. Hatari's VBlank trace delivered 49–50 VBlanks per
second during the recording. The image threshold and capture timestamps
make these estimates approximate. This does not establish a universal
hardware timing constant.

A separate Hatari CPU profile counted 4,991 executions of each of the
four adjacent MOVEM instructions in F0438's T0438004 copy loop, matching
161 rows for each of 31 steps. The profiled loop consumed approximately
3.19 million cycles in total, or 12.84 ms per step at Hatari's reported
8,021,247 cycles/s. These are measurements of this executable and emulator
configuration, not a portable fixed delay.

A second run placed debugger markers at the step start, copy start and
copy end. Across 31 steps the elapsed time from step start to copy start
was 104–204 ms (median 144 ms), and the copy interval was 12–16 ms
(median 16 ms). Consecutive step starts were 120–219 ms apart
(median 161 ms). This calculation uses VBL and FrameCycles with
160,256 cycles per PAL VBL. Elapsed intervals include interrupts and
any waits inside called routines, so they cannot be treated as exclusive
CPU costs. The PCs are specific to the tested executable. ReDMCSB
`ENTRANCE.C` F0438 copies and blits before waiting for VBlank. A fixed
delay inferred from this run would not establish timing parity on other
hardware or editions. The host now schedules Atari ST door-opening composites
at a rounded 160 ms after the first step, preserving the 20 ms PAL cadence
for the rest of startup. An instrumented normal SDL run with the original
STX measured 4.641 s from step 1 to 30 across 29 intervals, versus the
earlier Hatari recording's approximately 4.56 s between the corresponding
visible apertures. The host trace's 30 consecutive intervals from step 1
to 31 were 160–161 ms. A new paired video capture and measurements on other
Atari configurations remain open. The fixed host interval cannot reproduce
the original run's 120–219 ms step variation.

## Atari F0349 held-food route

The authentic F31J `CSBGAME-JP.DAT` corpus has a verified empty timeline
(`eventCount=0`), including zero off-party C29-C41 entries; the save-corpus
test now reports this directly from the decoded F0435 state. It cannot provide
a natural event-chain fixture. The Atari Utility `MINI.DAT` likewise starts
with zero off-party C29-C41 events, so the existing F0209 real-media trigger
remains controlled. Find or produce a naturally played, source-authentic save
with a queued off-party C29-C41 event before claiming unmodified timeline
parity. See `DONE-csb.md`.

Verified 2026-12-09: `csb_v1_atari_f0349_mouth_route` passes against the
original Atari ST 2.1 package and Utility `MINI.DAT`. The controlled test uses
the original map-linked food Thing `0xe893` (icon 174), checks exact source
pixels for all four C205/C206 frames, waits eight 50 Hz VBlanks per frame, and
verifies hand/Thing/load ownership and one final C08 request. The save has only
the leader, so the inventory consumer is an in-memory clone of its authentic
champion record. Natural multi-champion gameplay and the full pickup-to-mouth
sequence remain open. See `DONE-csb.md`. ReDMCSB `PANEL.C:F0349:1743-1949`.

Verified 2026-12-08: Atari save normalization now preserves byte-sized
`GROUP.Type`/`GROUP.Cells` and `MAP.OffsetMapX`/`OffsetMapY`. This corrected the
earlier false creature values 108/177/198 in the authentic `MINI.DAT` walk;
the corresponding creature types are 16/17. The source-triggered two-step
C37 probe now passes on the corrected 145-group map census. See the latest
entry in `DONE-csb.md` for exact assertions and the six-byte trailing metadata
bound, now enforced by a six-versus-seven-byte regression. Native save-format
parity across editions and an untouched natural off-party timeline remain
open.

The off-party C37 movement bridge now also runs against the original Atari ST
2.1 `MINI.DAT` save, hash-locked at MD5
`531ea104a2fbc2011ea73d11f274c57d`. It verifies one source-selected move,
the saved RNG draw, destination C37 timing/priority, and unchanged ActiveGroup
ownership on an authentic 11-map dungeon. The save has no pre-existing
off-party C29-C41 events, so the C37 trigger is controlled; the result does not
establish an untouched save timeline or an authentic cross-map route.

ReDMCSB `GROUP.C:F0209`'s MEDIA240 C32/C33/C37/C38 one-step route, event
filter, shared RNG draw and C37 delay are now mirrored by the native runtime
and covered by a deterministic source fixture. Return-to-party-map C04
handoff also mirrors ReDMCSB `MOVESENS.C:F0267` calling
`GROUP.C:F0183/F0180`, and is covered by a two-map teleporter fixture. Continue
toward authenticated live parity by exercising off-party groups on original
CSB maps, including open/blocked pits, stairs, creature-scope teleporters, and
the full off-party event timeline. No matching return-to-party-map route has
yet been confirmed in the hash-pinned original FTL media. The current native
F0202/F0267 bridges remain incomplete for other consequence chains; synthetic
fixtures do not establish original-map gameplay parity.

Verified 2026-12-08: the same authentic save probe now dispatches a second
source-requeued C37 after exactly 48 ticks, consumes exactly one further draw
from the saved RNG stream, and leaves one correctly prioritized future C37 at
the source `max(map distance * 16, MovementTicks * 2)` delay. ActiveGroup
ownership remains unchanged across both off-party dispatches. Both movements
are still controlled triggers: the save has no pre-existing off-party C29-C41
events, so this does not prove a natural save timeline or pit/stair/teleporter
route.

## CSB F0170 map-local floor ornament selection (2026-12-09)

The live CSB D3 floor-ornament selector previously hard-coded map index zero
in ReDMCSB `DUNGEON.C:F0169/F0170`'s `value2`. It also interpreted the shared
`0x08` bit on pits and teleporters as random-ornament permission, although
`F0172` only invokes `F0170` for corridors and open fake walls. The viewport
now carries the active map index and uses a separately tested F0170 ordinal
calculation for fallback callers. The live M11 route obtains `M558` through
`M11_GameView_GetFloorOrnamentOrdinal`, preserving F0172 sensor overrides,
including an explicit ordinal zero. A focused test locks map-zero/map-one
vectors to the original source formula.

Still open: original-media final-frame assertions for a nonzero or
sensor-overridden `M558` ordinal, coverage of F0108 calls inside D3 and other
view depths, and source-coordinate pixel comparisons. This change does not
prove complete F0108 parity.

## ReDMCSB F0489 production cache parity (2026-12-07)

The earlier statement that the live CSB renderer has no F0108/F0111 source
fetch was too broad. The production viewport binds its graphics callback in
`src/engine/m11_game_view.c:8636-8639`; the active provider loads floor
ornaments and door materials with `M11_AssetLoader_Load` before the viewport
blits those pixels in `src/csb/csb_v1_viewport_pc34_compat.c`. The separate
`native_bitmap_fetches_via_f0489` trace field remains only a source-call
receipt; it does not prove that the production pixels match ReDMCSB.

Compare the production provider against ReDMCSB `DUNVIEW.C:4218-4334,
6270-6286, 6337-6355` and `MEMORY.C:2505-2582`. The F31 EN/JA Prison spawn
now checks selected wall-set graphic, decoded dimensions, cache reuse, and
every visible F0111 panel pixel in the final framebuffer against independently
decoded original IMG2 pixels. Repeat the final-raster oracle against Atari and
Amiga media through each edition's decoder before claiming platform parity.
Existing source-call receipts and loader calls alone do not prove final raster
parity.

ReDMCSB `DUNVIEW.C:3394-3472` is the F0791/F0132 bitmap-sized zone blit.

Verified 2026-12-07: the real F31 EN/JA Prison spawn has a front D1C door at
map `(22,19)`. F0111 selects native IMG2 item 248 from MAP.D/DB0; its decoded
96x88 pixels match an independent decode, and the M11 cache reuses the loaded
slot. ReDMCSB F0791 sends the bitmap's native dimensions to F0132 within the
resolved zone. Firestaff's shared source door-frame adapter had rejected the
F31 102x4 G2112 bitmap because G0177's destination zone is 128x4, preventing
the following F0111 panel callback. It now clips source pixels to the zone.
The focused EN/JA integration test and three DM1 D1C door regressions pass.
This verifies the one real spawn route only; it is not final visual parity or
coverage for other maps, door states, CSB platforms, or editions.

## Source ownership follow-up (2026-12-06)

- Extend original-media new-game and bonus startup/drop coverage beyond the
  source fixtures and three original-payload reserve probes. The original
  300-row reserve is fixed and its bounded checks pass in both build modes;
  full original gameplay remains unverified. See
  [evidence](docs/csb/csb_newgame_square_first_thing_reserve.md).
- Define and repair borrowed-handle movement fallback semantics: without the
  production singleton, the old fallback retains an empty flagged source
  row and consumes finite capacity. The native boot path compacts correctly.
- Verify original-media campaign, complete RNG/lifetime and ending parity;
  the source-shaped timing/admission gates do not establish these.

See [verified scope](docs/csb/csb_source_timing_and_admission.md).

2026-12-06 Atari ST D3C writer trace: `--debug` reports changed pixel counts
and bounding boxes for writes inside the viewport from F0128's D3C ceiling/pit
and F0115 layers. The authentic Atari ST v2.1 campaign boot-probe reached map 0
`(9,0)`, facing south, and ran 180 runtime frames. All 364 D3C receipts
identified map `(9,3)`, raw square `0x20`, and `changed=0`; this excludes the
ceiling/pit helper and F0115 object, creature, projectile, explosion, and
Fluxcage drawing as owners of the patch at that pose. A D3C-projection diff
then identified adjacent stone-wall writes at the left edge: F3L1/F0116 from
map `(10,3)`, raw square `0x00`, graphic 88 changed 493 pixels in `x=74..83`,
`y=25..75`; F2L1/F0119 from map `(10,2)`, raw square `0x00`, graphic 87 changed
31 pixels at `x=74`, `y=25..75`. These writes are consistent with their
projections overlapping the D3C rectangle boundary; the original-emulator
frame is still needed to decide whether their pixels or the base composition
are visually wrong. New Hatari captures reach the stable `PRISON / RESUME`
entrance and open corridor, but not the recorded map 0 `(9,0)` facing-south
gameplay pose. Do not change source order or clipping without that same-pose
oracle. Full CSB Atari viewport parity remains unverified.

2026-12-05 source-only F0252 admission now preserves legitimate detached
C60/C61 ownership and rejects freed C04 slots. Three focused retry/transaction
fixtures pass Release and ASan/UBSan; original-media CSB retry gameplay and full campaign parity
remain separate unverified requirements.

2026-12-04 Local.Multiple format corrected and verified by fourteen focused
source/synthetic tests on trv2: local rotations/XP, launcher energy/native
reload, generator health/ticks and source-bound receipts. This closes the
encoded-field contract issue, not original-media CSB gameplay, native audio,
rendering or complete-campaign parity. Those original-media gates remain open.

# Firestaff TODO — CSB

## F31 natural object-pile verification (2026-12-09)

The authentic English/Japanese FM Towns MINI.DAT contains four floor objects
on map 4 `(27,14)`. At `(27,15)`, facing north, the production M11 renderer
shows all four at D1 with no creature overlays. Its original-media test
reconstructs the four source G0209 rasters in Thing-chain order using the
F0129 sampling, C696/F0635 placement, G0217/G0223 shifts, palette mapping, and
transparency, then compares the full 101x31 composite region against the live
framebuffer. Both languages match. A same-pose original-emulator capture is
still needed for independent pixel parity. Atari and Amiga object-pile pixels
also remain unverified; see `DONE-csb.md` for exact results.

## F31 floor-pit viewport routes (2026-12-08)

The F31 FM Towns renderer now resolves authentic MEDIA720 C696 floor-pit
zones for D3L2/D3R2 (C850/C851, G049), D3L/D3R (C852/C854, G050), D3C
(C853, G051), D2 side/center (C855-C857, G052/G053 and hidden G058/G059),
D1 side/center (C858-C860, G054/G055 and hidden G060/G061), and D0 side/center
(C861-C863, G056/G057 and hidden G062/G063). Right-side lanes use the source's
horizontal flip. The D0C route is handled without a wall-frame spec, as in
ReDMCSB `DUNVIEW.C:F0127`; the other source cases follow `F0676/F0677`,
`F0116/F0117`, `F0118`, `F0119-F0121`, `F0122/F0123`, `F0125-F0127` and
`COORD.C:F0635`.

Verified against the packed English and Japanese F31 retail media: the
synthetic C696 parser test and both production M11 viewport tests pass. Each
pit graphic is checked against its exact decoded original pixels in the final
framebuffer after only the in-memory dungeon square is changed to a pit. This
closes the listed F31 pit drawing routes only; it is not a same-pose comparison
against the original executable, nor proof of full FM Towns viewport or CSB
parity. The A31M Amiga M11 production callback verifies ordinary D3L/D3R
M754/C852/C854 pixels against original media. The shared renderer's
original-media checks now also verify M756-M761 selection, C855-C863 geometry,
and visible clipped pixels for D2-D0. This does not yet verify the top-level M11 callback
at every depth or an original-executable matched frame. Atari ST viewport
parity, same-pose original-renderer comparisons, A35 coverage, and other CSB
viewport routes remain open; see `DONE-csb.md` for the bounded Amiga results.

## ReDMCSB F0349 mouth-route platform coverage (2026-12-07)

CSB's F0349 live M11 path is bound for the authenticated PC3.4 compatibility
runtime. Its runtime mutates supported potion C06-C14 effects, C15 water,
charged waterskins, and C168-C175 food; Atari ST has its own verified input
hitboxes. PC34 runtime fixtures do not prove the distinct platform runtime
and event paths. Amiga 3.1/3.5 and Atari still need original-media held-item
mouth-route checks for hand/slot ownership, potion RNG and timers, food/water
caps, potion emptying, sound, and presentation ordering. Keep F0349
`PARTIAL` until those platform routes and remaining FM Towns branches are
compared. ReDMCSB `PANEL.C:1743-1949`, `ATARIST.H:192`.

2026-12-08 layout audit: ReDMCSB's C545-to-C105 chain resolves to viewport
`(56,13)` with size `16x16` in original Amiga 3.1 English/Multilingual and
3.5 English/Multilingual C696 data. The ordinary M11 pointer route now opens
and closes the empty-hand food/water panel against authentic A31E, A31M, A35E,
and A35M packages. This validates C545 geometry and the empty-hand route only;
held-item consumption remains open. The original Atari ST fresh-start test now
recruits a C127 champion, opens C017, and confirms the C232 mouth route opens
and closes the empty-hand food/water panel. Its optional MINI.DAT D1C fixture
is skipped when the installed save does not contain the expected map-6 item.

The original-media C545/C232 handoff checks also pass for the Amiga 3.3 archive
and Atari ST campaign. A focused probe of the authenticated Amiga 3.1 fresh
start found zero Junk Things in its initial `DUNGEON.DAT` Thing table (counts
by type: `4,0,26,30,12,0,0,0,0,0,0,0,0,0,0,0`). Therefore this fresh-start
route cannot supply an original held-food instance for F0349; the controlled
food-consumption parity gap needs a later campaign state that actually contains
food, or an explicitly marked injected-record test. The diagnostic was removed
after the probe and was not retained in the test binary.

The authenticated Japanese F31 `CSBGAME-JP.DAT` is a valid later campaign
state and its saved dungeon contains 140 Junk Things. A separate
`csb_v1_fmtowns_ja_saved_f0349_real_media_handoff` CTest is registered only
when this external corpus file is present. It resumes the save through F0435
and M11, selects an edible Thing from that saved original dungeon, assigns it
to the leader hand as a controlled setup, then exercises the regular C545
pointer route. The test verifies exact food/cap, Thing and load removal,
gameplay lock, four C205/C206 frames, eight source VSync waits per frame, and
the final C08 request. Both this test and the unchanged-save corpus check pass.
This verifies F31J held-food consumption from a real later save; it does not
prove natural pickup or close the Amiga/Atari held-item gaps.

2026-12-08 source implementation: ReDMCSB `PANEL.C:1928-1944` draws four
alternating C205/C206 frames into C545, presents each with F0097, waits eight
F0022 units after each frame, then requests C08. Retained drinks and potions
still refresh their icons and request C08 immediately. CSB's F0349 runtime now
commits food/hand state without prematurely requesting C08; M11 presents and
acknowledges each frame, blocks gameplay during the 32 source waits, and asks
the CSB audio runtime for C08 only after the final wait. The source-owned
food-panel value remains visible until completion.

Verified 2026-12-08: the F31 EN/JA original-media handoff test locates an
edible, mouth-allowed Thing in the authenticated `DUNGEON.DAT` table, installs
it in the controlled leader-hand state, then sends an ordinary C545 pointer
click through M11. Both editions assert the exact G0242 food gain and cap,
source Thing detachment, hand/load update, movement lock, alternating C205/C206
presentation, four exact eight-VSYNC waits, and one C08 request after the final
wait. This proves the controlled FMTowns food-consumption route only; it does
not cover natural pickup, potions, waterskins, or Atari/Amiga input paths.

F31 timing is resolved from the original `CHTWE.EXP` P3 image: its `DELAY`
loop at virtual address `0x1e484` decrements the argument and calls `0x22b80`
once per iteration. That helper reaches Phar Lap `FS:[0x20]` TBIOS with `AH=4`.
This matches the symbolized DM1 Towns `DELAY` loop at `0x1cec8`, which calls
`VSYNC`; `FMTOWNS.H` maps F0022 to `DELAY` and F0693 to `VSYNC`. The source
clock binds F31 to nominal 60 Hz and Atari/Amiga VSync/WaitTOF editions to
nominal 50 Hz. The focused CSB food state-machine and C08 audio tests pass,
and the original F31 M11 handoff asserts its 60 Hz binding. Rechecked
2026-12-08: both English and Japanese F31 original-media M11 handoff tests
pass, including the assertion that the selected original CUE/IMG PCM is queued
in the live CD-DA stream. That verifies the handoff audio assertion for these
two language variants; the controlled F0349 food test is documented above.

2026-12-04 Atari ST opening viewport stripe trace: the authentic STX M11 frame
at map 0 `(9,0)`, facing south, reports central D3C as map `(9,3)`, raw square
`0x20` (open corridor). ReDMCSB F0128 sends this corridor through F0108 and
F0115; F0172 grants no random ornament and raw bit `0x10` indicates no sensor
or Thing list. Firestaff correctly skips D3C wall material, but the captured
frame has a striped patch aligned to the D3C projection. Hatari did not reach
the original STX gameplay screen, so no same-pose source frame was available
to identify which Firestaff pass writes those pixels. Treat this as a
confirmed unexpected-looking occupancy with unresolved pixel ownership, not a
proven renderer bug. Next evidence needed: source-ordered D3C write receipts or
a same-pose original-emulator capture before changing composition. References:
ReDMCSB `DUNVIEW.C:F0128/F0108/F0115/F0172`.

2026-12-04 Atari F0115 ordinary-object pile shift: the live compositor now
advances its G0217 ordinal from the admitted native G0218 Y coordinate before
considering the framebuffer blit's pixel result. ReDMCSB `DUNVIEW.C:F0115`
increments the source pile index before `F0132`; transparent or clipped objects
therefore still shift later objects. A focused ordinal regression covers a
missing coordinate and a visible coordinate independently of pixel writes. The
real-media regression now exercises the actual F0115 blitter with a controlled
in-memory pair of authentic Atari objects: the first is clipped to zero written
pixels, its positive G0218 Y advances the next object, and the second object's
full 320x200 raster matches an independent G0217/G0223 oracle. This proves the
bounded clipping/ordinal/render path, not a naturally occurring campaign chain;
original-runtime chain capture and full viewport parity remain open. See
`DONE-csb.md` for the tested STX identity and hash.

2026-12-04 Atari F0115 party-only list head: the overlay-cell collector now
retains a one-byte Atari square with `THING_LIST_PRESENT` when F0161 returns
the `THING_PARTY`/`THING_NONE` sentinel. This prevents a party-only chain from
being discarded before the F0115 object and group walks. A focused synthetic
collector regression covers a present list whose head is the sentinel; the
`csb_v1_viewport_phase3_rendering` test passes. ReDMCSB `DUNGEON.C:F0160/F0161`
and `DEFS.H:433-435` remain the behavior references. An authentic viewed-square
route receipt is still needed for runtime confirmation.

2026-12-04 Atari F0108 floor-ornament evidence review: ReDMCSB compiles
`DUNVIEW.C:F0108` for MEDIA009 and contains ordinary D3-to-D1 floor dispatches.
However, the hash-verified Atari retail `HardDisk/2009-02-22 PP/DUNGEON.DAT`
(MD5 `6695d2acebce49f95db1d8f3a5c733de`) has two maps, both with zero
`FloorOrnamentCount` and zero `RandomFloorOrnamentCount`. A scan of all map
thing chains found every nonzero `SENSOR.Remote.OrnamentOrdinal` on a type-0
wall square; no walkable floor, corridor, pit, or teleporter has a valid
floor-ornament ordinal. Do not treat ordinary F0108 floor pixels as a current
retail-campaign regression or add a renderer without a valid source record.
The separate D3L2/D3R2 door-front calls that pass a front-wall ordinal to
F0108 remain unresolved and need an exact source-data case before being
classified as floor-ornament coverage. The authentic Atari ST startup, HUD,
campaign input, menu, and combat CLI regression passed on the current M11
build; this does not establish physical display parity.

2026-12-03 CSB Atari F0115 party-only floor chain: `F0161` can return the
`THING_PARTY` sentinel for a square whose chain contains no floor object.
M11 now treats both `THING_PARTY` and `THING_ENDOFLIST` as valid chain ends,
including at the list head, instead of passing the sentinel to the Thing-record
accessor and aborting the whole object pass. This follows ReDMCSB
`DUNGEON.C:F0159/F0161` and `DEFS.H:433-435`. `git diff --check` and exact-flag
syntax-only compilation pass; the local regression build expanded to many
unrelated M10 dependencies and was stopped. A focused original-media viewport
regression is still needed before treating this path as runtime-verified.

The first `--debug` encounter with an Atari F0115 `THING_PARTY` list head now
logs its map, view square, party pose, cell order, and explicit empty-chain
skip. The authentic Atari ST 2.1 `--debug` run from `wait:2036,enter` presented
the ANIMATE.SCR sequence with zero skipped source frames, entered map 0 at
`(9,0)` facing south, and published a nonzero viewport hash. That start pose
did not emit the new F0115 sentinel trace, so it does not yet verify the
party-only chain branch; a route that reaches such a viewed square remains
needed.

2026-12-03 authentic M12 edition/default matrix: the Amiga multilingual
English selector, Atari ST runtime, and FM Towns runtime all passed with
original media. Two additional mixed-install tests put authentic Amiga or
Atari media beside Towns and confirmed that FM Towns remains the default;
both exercised Back/reselect and reached the original Towns runtime. The
tests verify their source archive hashes before and after the sessions. This
confirms the tested launch and default-selection routes only; it does not
establish native display, physical input, or visual/gameplay parity.

2026-12-03 authentic Amiga 3.5 M12 runtime recheck: the English CTRaw original
passed `test_m12_main_menu_csb_amiga35_runtime_real_media.sh` from the no-game
picker through the Amiga launch intent, authenticated SWSH intro, and first
runtime frame. The separate authentic Amiga 3.5 menu test passed both keyboard
and production pointer selection through launch intent. The runtime script
checks the source archive hash before and after the session. These are SDL
dummy-driver startup checks; native display, physical input, and visual or
gameplay parity remain unverified.

2026-12-03 authentic Amiga 3.5 menu selection recheck: the real-media
`test_m12_csb_amiga_version_menu_real_media` passed with the installed Amiga
archive. Keyboard and production pointer input both selected `amiga35-en` and
produced a CSB/Amiga launch intent retaining that exact edition. The check ends
at launch intent; it does not start the runtime or establish gameplay or visual
parity.

2026-12-03 authentic M12 pointer launch coverage: the isolated priority-game
pointer route now also selects CSB Amiga from the platform cards and launches
the hash-matched original A31/A33/A35 archive through the Original presentation
card. The media source is symlinked into an isolated CSB root and its hash is
checked before and after the menu session. This closes a pointer-input coverage
gap only; it does not establish Amiga visual or gameplay parity.

2026-12-03 Atari ST original-media campaign combat recheck:
`csb_v1_atari_campaign_group_events_real` passed against the installed
original Atari ST STX and campaign MINI data. Its controlled scenario uses
original map, group, and champion records; production M11 pointer input
selected PUNCH and reduced group `0x1003` HP from 411 to 401. This verifies
that bounded Atari ST combat route only. The scenario does not prove normal
campaign navigation to that encounter, physical input, other platforms,
complete combat behavior, or viewport/HUD parity.

2026-12-03 authentic Atari ST launcher route: the
`m12_main_menu_csb-atari-st_runtime_real_media` CTest passed against the
installed original Atari ST media (121.65 seconds). It selected CSB from the
no-game M12 menu and reached the Atari runtime. This verifies that scripted
headless menu-to-runtime route only; it does not resolve the reported Atari
viewport/HUD and graphics gaps or establish physical-input parity.

2026-12-03 authentic incomplete A31M/A33M admission: separated the matched
Amiga graphics/title/program identity from the required `DUNGEON.DAT` role.
ReDMCSB assigns the A31M/A33M startup programs in `COMPILE.H:246-272`, while
`LOADSAVE.C:F0435` opens the dungeon separately (`LOADSAVE.C:2358-2375`). An
authentic-media probe previously reported both graphics and dungeon missing
when only the dungeon was absent. The real-media CTest stages unchanged
original `Graphics.DAT`, `TITL.DAT`, `APPA.FTL`, `ANIM.FTL`, `APPB.FTL`, and
`KAOS.FTL`, then confirms that CLI and M12 identify graphics, report the
missing dungeon, and block launch. It also places an authentic FM Towns
`DUNGEON.DAT` beside the incomplete Amiga files and confirms that the Amiga
edition does not borrow it: `m12_fill_required_files` now binds A31M/A33M
dungeon admission to the selected Amiga package and its expected hash. The
complete CSB FM Towns menu handoff and Amiga 3.1/3.3 runtime routes pass. This
improves incomplete-install diagnosis; it does not establish Amiga visual or
full gameplay parity.

2026-11-27 Atari ST native campaign recheck: rebuilt the focused F0115
alcove-shift unit target locally and passed its bounds/coordinate/wrap cases.
Then `csb_v1_atari_stx_native_cli_boot` passed against the installed original
STX and campaign archive (181.81 seconds), exercising the authenticated
startup, runtime, input, champion, door, stair, and creature route. This
confirms that campaign path only; it does not expose a populated alcove,
projectile, or ordinary explosion encounter, nor establish Atari viewport
pixel parity. Those CSB gaps remain open.

2026-11-27 CSB hidden-code raster gate: the live M11 source-graphic provider
now maps authenticated Atari ST and Amiga editions to the
Greatstone/CSBWin-backed hidden-code table before image decoding. Known code
items are rejected, while normal Atari items retain the DMCSB1 LZW/IMAGE1
path. The existing skip-table and raw-loader checks cover the table and
source records. CMake configuration and syntax-only compilation pass for the
changed production units; the full application link and original interactive
routes remain unverified. CSB viewport and all-platform parity remain open.

2026-11-01 follow-up to the missing Amiga intro report: the A31E English
no-game-menu launch also skipped SWSH because M11 incorrectly required the
generic `dataDir` argument even though this menu route supplies the matched
edition through its launch intent. The Amiga prelude now resolves the
authenticated adjacent `SWSH.FTL` from that selected graphics member, with
exact hashes for supported A31E/A31M/A35E/A35M media. Real-data menu/runtime
checks pass for A31E, A31M, A33 multilingual, A35E and A35M CTRaw. They confirm
17 decoded animation frames and 30 source VBlanks on the host's SDL dummy
drivers; native display/audio playback and other platforms' independent intro
paths are not covered. Published v3.0.422 predates this correction.

The authentic `csb_v1_amiga_native_cli_boot` regression now also requires the
selected Amiga SWSH startup receipt (`17` decoded frames and `30` source
VBlanks) on direct CLI startup; it passed against the installed original A31
archive. A separate `--debug --boot-probe` run selected A31M from that archive,
reported the completed SWSH prelude, and entered its TITL animation. This
verifies the host's headless startup path; native Amiga hardware playback and
physical display timing remain unverified.

2026-11-01 CSB Amiga intro missing in v3.0.422: the no-game picker can select
the authentic A31M multilingual disk, but the FTL prelude previously rescanned
the whole CSB data directory and could bind an A31E sibling instead. The
prelude now uses the selected launch intent's matched `GRAPHICS.DAT` and admits
only the authenticated A31M package before reading its adjacent `SWSH.FTL`.
An SDL dummy-driver launch from the no-game menu on the original Amiga archive
reported `amiga-swsh-ftl` complete (`source-vblanks=30`) and advanced the A31M
title animation through frame 30. The debug build is not in v3.0.422. This
confirms the headless A31M route only; other Amiga editions and native display
playback were not yet verified. Source inspection found separate PC, Atari ST
and FM Towns intro paths, which this change does not alter.

On 2026-11-01, after rebuilding current `main` at `93c644549`, the authentic
`m12_main_menu_csb_amiga_multi_runtime_real_media` test passed (46.71 s). The
no-game M12 path selected the A31M package from the original archive, verified
the `amiga-swsh-ftl` source-VBlank receipt and title animation, then reached
the authentic first runtime. The test confirmed that the source archive stayed
unchanged. This does not establish native-window playback or other Amiga
editions.

On current `main` at `0236f029a`, the authentic Amiga 3.3 English/French/German
archive also completed the SWSH prelude (`frames=17`, `source-vblanks=30`) and
advanced the A31 title animation through frame 30 before reaching its first
runtime. The A33 real-media regression now requires both animation receipts,
closing the earlier gap where that test checked only the handoff. The A31M
and A33 menu/runtime tests both pass with SDL's dummy display; native-window
playback and other Amiga editions remain unverified.

2026-10-31 ReDMCSB `MOVESENS.C:F0275` C013 HOLD resolution: the source moves a
stored object before resolving `EFFECT_HOLD`; pickup leaves the leader's hand
occupied and resolves to CLEAR, while deposit empties it and resolves to SET.
The shared CSB runtime now computes that predicate for the post-transfer hand
state; the supported Atari ST, Amiga, and FM Towns variants all enter this
runtime through `csb_v1_runtime_init` and have no separate F0275 C013 owner.
A two-direction regression checks the exact queued fakewall effects. The
source-level behavior is therefore shared across those platform lanes, while
original-media HOLD outcomes and complete F0275 platform parity remain
unverified.

2026-10-31 ReDMCSB F0046 message expiry: `TEXT.C:1663-1666` assigns 70 game
ticks to MEDIA099, which covers Firestaff's supported A31/A35 Amiga variants,
as well as the PC and FM Towns lanes. MEDIA413 assigns 200 ticks to the older
A20/A21/A22 Amiga editions, which are not represented by the current Firestaff
variant IDs. A regression now checks all four supported Amiga variants at the
69/70-tick boundary. This verifies the source timer contract, not the complete
Amiga message-area rendering or timing on original hardware.

2026-10-31 ReDMCSB F0032 object type and F0275 result semantics: F0032 maps
the loaded Thing through F0141 and returns `G0237.Type`; weapon subtype 8 maps
to Type 32 and subtype 27 to Type 51. The CSB wall-click and moving-object
sensor paths now use this mapping rather than the raw subtype. F0275 now
returns the source boolean “at least one sensor triggered”, while still
processing every matching sensor and preserving event order. C002 HOLD maps
the hand-empty/RevertEffect predicate to SET or CLEAR. Focused regressions and
DM1, CSB, and DM2 FM Towns no-game menu launches pass on original media; full
CSB sensor, edition, and platform parity remains open.

2026-10-31 Atari ST original-media startup regression: the local
`csb_v1_atari_stx_native_cli_boot` test passed in 203.38 seconds against the
installed original English v2.1 STX image. It exercises CLI and no-game menu
starts, title/runtime handoff, source-derived input outcomes, champion
recruitment, HUD structure, door activation, stairs, and monster movement.
This is headless startup/gameplay evidence, not physical Atari input, combat
damage, or visual parity.

2026-10-31 ReDMCSB F0275 wall-click list traversal: the runtime previously
read a Thing's cell from its low index bits and stopped after the first
successful wall sensor. ReDMCSB `DEFS.H:398` defines `M011_CELL` as bits 14–15,
and `MOVESENS.C:1390-1550` walks the complete sensor list in source order
before F0271. The bounded CSB PC34 path now uses the source cell bits, queues
multiple matching events in order, and defers local sensor rotation until the
list boundary. C001 triggers on click without checking hand or wall-cell
occupancy (but skips Effect=HOLD); C002 uses hand-empty/RevertEffect only;
C003/C004/C011/C017 compare the hand object's F0032/G0237 ObjectInfo.Type with
Sensor.Data and apply RevertEffect as in MOVESENS.C:1399-1420. The runtime
refreshes the hand Thing after each mutation, preserves a C017 at the Thing-list
head per MOVESENS.C:1415-1427, and resolves C002 HOLD from its predicate so a
false predicate dispatches CLEAR. It no longer applies a blanket revert
inversion to every sensor type. Focused regressions verify ordered dispatch,
C001/C002 semantics, C017 head preservation, hand chaining, F0032 type mapping,
and the Thing cell bit layout. Other F0275 sensor types, editions, platforms,
and original-media outcomes remain open.

2026-10-31 ReDMCSB F0275 reverted object sensors with an empty hand:
`OBJECT.C:F0032` returns `C0xFFFF_ICON_NONE` (`-1`) for the empty-hand Thing,
and `MOVESENS.C:1412-1414` compares that value with Sensor.Data before applying
RevertEffect. Therefore reverted C003/C004/C011/C017 sensors can trigger while
the leader's hand is empty. Firestaff now preserves that predicate, avoids
removing an absent hand object, and applies C017's source unlink only when a
previous Thing exists; ReDMCSB skips the unlink when C017 is the list's first
Thing (`MOVESENS.C:1415-1427`). Focused tests cover the head-preservation and
non-head unlink cases. This is PC34 runtime
coverage; Atari ST, Amiga, FM Towns, other editions, and original-media sensor
outcomes remain open.

2026-10-31 CSB Atari ST authentic campaign regression: the local
`csb_v1_atari_stx_native_cli_boot` CTest passed (199.49 s) using the installed
original Atari ST STX and shared CSB media root. It verified the native title
and ANIMATE.SCR handoff, map-0 start pose, first movement and source-derived
input outcomes, original-media champion recruitment, Atari HUD structure,
button-door activation, stair transition to map 1, monster movement, and
champion health changes. Its no-game M12 route also selected the Atari
campaign and retained source identity. This is a headless runtime regression,
not physical Atari input or visual parity. The CSB source was unchanged
between the test executable's build revision and `main` (`0a503955`).

2026-11-01 CSB Atari original-media melee regression: the campaign test now
mirrors the loaded C127 champion into M11, opens the source G0489 action set,
and selects PUNCH through `M11_GameView_HandlePointerButton`. Against the
authentic Atari campaign's map-1 C04, the M11 pointer path reduced group
`0x1003` HP from 411 to 401. `csb_v1_atari_campaign_group_events_real` passed
with the existing C38/C39 champion-damage and original MINI.DAT projectile
checks intact. This proves the production M11 action-menu dispatch reaches
the CSB runtime melee bridge on this Atari campaign route. The fixture now
finds an attackable original C04 with two clear approach squares on map 1,
starts the champion two squares away, and reaches melee distance through one
`M11_GameView_HandleInput(M12_MENU_INPUT_UP)` dispatch before activating C37.
The PUNCH subtest preserves that current runtime position and selects only a
live C04 adjacent to it; it does not relocate the player before M11 input.
Natural navigation from the campaign start to a melee encounter, physical
mouse delivery, other CSB platforms or editions, complete combat parity, and
visual parity remain open.

2026-10-31 ReDMCSB F0116/F0117 D3L/D3R review: the shared PC3.4 viewport
contracts cover bounded side-wall scheduling, ornament, door, pit/stairs,
floor-ornament, thing-order, and field slices, including the D3R side-door
button. The full side-square dispatch still has edition/platform-specific
material branches and early-return/teleporter conditions. Keep CSB D3L/D3R
parity open until the source behavior is compared against every supported
CSB platform and edition; shared PC3.4 tests are not proof of that coverage.

2026-10-31 Atari C05 ornament hit-zone correction: the older 2026-10-29
"live-renderer coverage gap" below overstates the missing Atari wall-ornament
pass. Firestaff does render selected source-derived wall ornaments in
`m11_csb_atari_st_draw_wall_ornament` using the G0194/G0205 tables. ReDMCSB
F0107 copies each visible ornament's G0205 rectangle into
`G0291[C05]` (`DUNVIEW.C:3724`, `4168`); F0377 then hit-tests that byte box
with the viewport Y origin removed (`CLIKVIEW.C:409`). Firestaff now records
the latest rendered G0205 ornament or ReDMCSB G0208 door-switch rectangle
each Atari F0128 frame and routes Atari C080 through that inclusive box; PC
keeps its separate box. G0208's D3R/D3C/D2C/D1C rows come directly from
`DUNVIEW.C:1210-1216`; Atari button rendering and C05 hit testing now share
those exact destination bounds and native source dimensions. The bounds
regression covers C05 overwrite versus F0115 floor-box union, and the updated
M11 translation unit compiles. A
matching original-media sensor or door-button click has not run locally
because the Atari package is absent.
This correction does not close the still-open Atari floor/door ornament,
creature, projectile, or explosion rendering and hit behavior.

2026-10-30 CSB Atari ST hard-disk startup coverage: the installed original
Atari package contains a separate `st20-21-hd-en` installation. The new
real-media test extracts only `HardDisk/2009-02-22 PP` into ignored build
scratch, verifies the original `GRAPHICS.DAT` and `DUNGEON.DAT` fingerprints,
and runs the selected hard-disk edition through direct CLI startup, title
acceptance, first runtime viewport, and the no-game M12 menu. The local test
passed and the outer 7z archive hash remained unchanged. SDL dummy verifies
source startup and menu handoff, not native Atari display or physical input.

2026-10-30 CSB Amiga M12 startup recheck: both
`m12_main_menu_csb_amiga35_runtime_real_media` and
`m12_main_menu_csb_amiga_multi_runtime_real_media` passed against the installed
original archives. Each test selects CSB through the no-game M12 menu and
checks the authentic first runtime and unchanged source archive. These
headless SDL routes verify menu selection and media handoff; native display,
audio output and physical input remain unverified.

2026-10-30 CSB Atari S21E Fluxcage capture route audit: ReDMCSB identifies
the installed edition as Atari ST 2.1 English (S21E). Its authentic Utility
`MINI.DAT` starts on map 4 at (22,18). A generous static reachability graph
that treats every door as passable reaches 54 cells but no stair or open pit;
reachable teleporter records return to their own map/coordinates, and no
reachable sensor changes the map. The map-2 Firestaff at (13,7) is therefore
not reachable from this save without crossing a closed fakewall. Do not use
ReDMCSB `CLIKVIEW.C` F0664's held-click fakewall behavior as S21E evidence:
the entire routine is guarded by MEDIA720, which excludes S21E, and the older
S21E F0372 route only triggers an existing wall sensor. Source review used
`Documentation/Readme.htm:21-22`, `COMPILE.H:602-603`, `DEFS.H:1025-1034`,
`CLIKMENU.C:124-169`, `DUNGEON.C:1534-1581`, `MOVESENS.C:475-493,564-575`,
`CLIKVIEW.C:4-27,29-76,403-448`, and `MEDIA81.H:258`. The live F0113 renderer
is now source-derived and its mask/no-mask pixel composition is checked
against authentic `GRAPHICS.DAT`. The available authentic save still does not
reach a C050 Fluxcage; a controlled original-media F0115/F0113 route now checks
C15 binding and RNG progression. Natural campaign access and original-emulator
frame comparison remain open.

2026-10-30 CSB Atari MEDIA020 F0113 Fluxcage renderer: source-table planning,
F0115 deferred C15-chain binding, and F0133/F0132 Atari pixel composition are
implemented from ReDMCSB `DUNVIEW.C`, `BLITMASK.C`, `BLIT.C`, `DEFS.H`, and the
G0188/G0163 tables. The plan test passes; the authentic Atari `GRAPHICS.DAT`
asset/composition test checks masks 69–72, C074's 64 source units, masked D3L
and unmasked D2C output fingerprints.

Verified 2026-12-10: `csb_v1_atari_f0113_fluxcage_live_real` boots the original
Atari ST 2.1 English package and sends a controlled C050 through the live M11
F0115 per-square schedule into the deferred F0113 field pass. At D2C, original
C074 pixels match the source-indexed composition and the RNG state advances by
exactly the two source draws. A detached C15 record and a linked C050 outside
the visible D3C range produce no pixels and consume no RNG. This closes the
controlled live-route gap, but not a naturally played reachable Fluxcage
scenario, original-emulator frame comparison, or full CSB Atari viewport
parity.

2026-10-30 CSB Atari-only return/rescan regression: the shared return-to-menu
test now has an isolated mode that stages only the authentic Atari ST archive.
The local original-media run reached the Atari runtime, returned to M12, and
reported CSB available while DM1/DM2 remained unavailable; the original
archive's SHA-256 stayed unchanged. This verifies only the exercised startup,
return and rescan path, not gameplay or presentation parity.

2026-10-30 CSB Atari F0115 selectors: source-backed C14 selectors now load
from the selected original GRAPHICS.DAT C559 item. F0141/G0237 object classes
and F0158/G0238 M066 weapon ordinals are decoded from the Atari v2.1 layout
confirmed in ReDMCSB `STARTUP2.C` and the matching `csb.s` disassembly. The
renderer uses the native G0209 projectile-object pass for positive selectors;
weapon ordinals outside the 14 aspects supported by the projectile planner
remain safely rejected. Build, C559 unit checks, the real-media Atari C559
cache comparison, and the real-media projectile-plan test pass. The stock
campaign has no live C14 scenario, so the rendered projectile path still lacks
an end-to-end gameplay assertion. Ordinary explosion gameplay and full
viewport parity remain open; F0113 source and authentic-asset composition are
implemented, but its live C050 route still lacks an end-to-end assertion.

2026-10-30 CSB Atari D0C F133 pattern pass: the live F0115 route now selects
the original M636 graphics 351–359 and tiles their indexed 8-byte units into
the full D0C viewport. It consumes M004_RANDOM(4) then M003_RANDOM(64) from
the shared G0349 stream, wraps the source unit index at the exclusive
`lastUnit`, applies the source smoke palette and color-10 transparency, and
logs the selected bitmap, unit range, and written pixel count in debug mode.
The compositor has a synthetic contract test, and the real-media Atari asset
test decodes all nine selectable M636 patterns. The source check used
ReDMCSB `VIDEO.C` F133 around lines 839–1006 and `DUNVIEW.C` around lines
1860–1877. F0113 rendering now has a source-derived implementation and
authentic asset-composition checks; an end-to-end live explosion capture
remains open. This work alone does not establish full viewport parity.

2026-10-30 CSB Atari F0115 ordinary explosion implementation: the
planner encodes ReDMCSB `DUNVIEW.C` G0211/G0212/G0216/G0225/G0226/G0228 and native
M614 mapping. The live Atari route reads C15 records in SFT order, validates
them against the runtime explosion list, uses the shared G0349 random stream
for flips, and draws ordinary M600-M611 explosion sprites from original
graphics. C101 now uses its separate G0227 coordinates/scales and checks the
last processed view cell before consuming flip randomness; it no longer falls
through to an ordinary fireball placement. C100 now uses the authentic C558
G0210 lightning bitmap and G0228 placement/scale rows, with the same final
visible-cell gate. The live asset path draws native bitmap 326. Source
comparison used
`.codex-scratch/redmcsb-source/DUNVIEW.C`:
F0114 around lines 4490-4545; F0115 explosion dispatch around lines
6025-6215; tables around lines 1319, 1533, 1565, and 1871-1905. Build and
eight focused Atari plan, asset and viewport tests pass, including the
original-media native-asset test. D0C pattern compositing is now implemented
and source-asset checked. F0113 now has a source-derived renderer and
authentic-asset composition checks, but an end-to-end live explosion capture
is still missing. Do not claim the CSB Atari viewport or explosion behavior
is complete based on these checks.

2026-10-29 CSB FM Towns renamed-ZIP discovery: the scanner previously
admitted only two hard-coded ZIP basenames, so an authentic archive selected
under a neutral name was reported unavailable. It now enumerates ZIP files in
the selected CSB data root, parses the in-archive CUE and raw CD image, and
requires the recognized CSB FM Towns graphics and dungeon hashes. Explicit
file selection remains scoped to that exact archive; automatic directory
discovery checks its direct ZIP children. A real-media regression reaches the
TITLE.ANM handoff through direct CLI selection, and a separate no-game M12
regression discovers an isolated renamed ZIP and hands it off. The existing
native CSB FM Towns CLI test and the new menu test pass against the installed
original archive, whose SHA-256 is checked before and after. This adds ZIP
discovery only; it does not broaden RAR support or establish gameplay parity.

2026-10-29 CSB Atari source-order verification: corrected the F0128 wall
traversal to dispatch F0116-F0126 in ReDMCSB call order, with F0127/D0C
after D0L/D0R. F0115 cell dispatch now uses a tested event plan for each
cell's object-then-creature order and the source creature scale mapping
D3=16/32, D2=20/32, D1/D0=32/32. Front-facing door passes remain split around
the door material. The app build, F0115 cell/creature planner tests (2/2),
projectile planner test (1/1), F0128 schedule test (1/1), and full original
Atari STX CLI campaign (1/1, including the
source animation handoff) pass. This verifies ordering contracts and startup
against original media, not viewport pixel parity. A standalone projectile
planner decodes authentic C558 G0210/G0215/G0218 data; the live renderer now
uses it for source-matched C14 projectiles with C15 selectors, original M613
bitmaps, G0075 palette changes, flips and C10 transparency. Its item/weapon
C14 selectors now consume original C559 G0237/G0238 data; positive selectors
use the native G0209 object-as-projectile route. The stock campaign does not
contain a live C14 scenario, so rendered projectile pixels still lack an
end-to-end gameplay assertion. Explosion/Fluxcage gameplay still lacks an
end-to-end runtime assertion; F0113 source and authentic-asset composition
are implemented. The Atari HUD also lacks ReDMCSB's complete dynamic champion
presentation. Add live gameplay regressions before claiming functional parity.

2026-10-29 CSB Atari alcove-order correction: the order-zero F0115 object
pass is now dispatched only for the D1C front-wall view square. ReDMCSB
`DUNVIEW.C` F0107:7843 calls it only after drawing that wall and confirming
the front ornament is an alcove; side-wall and D2 alcoves do not open this
pass. The M11 app build and original Atari dungeon metadata probe pass. The
available original v2.1 game disk's `DUNGEON.DAT` contains only the two Prison
maps, no G0192 alcove selectors and no floor-item records, so a populated
campaign alcove still needs a separate original-media runtime capture.

2026-10-29 CSB Atari F0115 cell compositing correction: the live scheduled
renderer now processes each F0128 view cell in source order, drawing that
cell's floor objects before its creature. Door cells retain separate ordered
passes. This follows ReDMCSB `DUNVIEW.C` F0115:4820-5201, where the object
chain is traversed and the matching creature is drawn before advancing to the
next packed view-cell ordinal. The previous renderer drew all objects for a
square before all creatures, allowing a nearer sprite to cover an unrelated
far object. The M11/app build, F0115/F0128/F0132 unit tests, all 5,184
authentic Atari C558 creature plans, and original-media Atari ST campaign
regression pass after the correction. The F0107 front-wall path now recognizes
the three G0192 alcove selectors and dispatches order-zero F0115 against the
opposite-facing cell using original G0209/G0218 data. A real-media run that
reaches a populated alcove still needs to verify this branch. Projectile and
explosion composition remains open; this does not establish visual parity.

2026-10-29 CSB Atari F0107 source-data correction: the MEDIA379/G20E
wall-ornament presenter now reads the ReDMCSB MEDIA353/MEDIA009 G0194 and
G0205 source constants and the G0198/G0199 palettes. These values are not
stored at the corresponding-looking offsets in CSB C558; C558 remains the
owner of the live object metadata used by F0115. The presenter now selects
the source bitmap pair by wall orientation and scales from the source depth
dimensions into the selected view rectangle. Packed Atari assets may expose a
smaller decoded pixel surface than F0129's logical G0205 source span, so that
surface difference now clips the optional ornament sample instead of aborting
the entire viewport. The app build and native-asset loader test pass; the full
original-media Atari CLI campaign regression also passes, including the HUD
bar screenshot assertion, recruitment, inventory input, the C05 door button,
map-1 stairs, monster movement/damage, and launcher handoff. F0107's D2
front-wall crop is now represented in the unpacked-pixel presenter: it derives
the intermediate width from the D2C G0205 coordinate. ReDMCSB aliases
`AL0089_i_PixelWidth` and `AL0089_i_X` to one local; the D2L source X is the
D2C `X2-X1` span minus the D2L `X2-X1` span, while D2R starts at source X 0.
F0132 then clips those ranges to the selected D2 box. Atari ST is
`S10EA`/`MEDIA009`, where
F0132 receives a signed `int16_t` source X and aligns packed 4-bit source and
destination nibbles; the unsigned `MEDIA351` declaration belongs to the
`G14ED/G20E/G21E` family and must not be used to infer ST behavior. The
pixel-level clipping is equivalent after asset unpacking. The updated M11
build and `csb_v1_atari_f0132_clip` unit test pass; the unit test checks all
eight source G0205 sets. The full `csb_v1_atari_stx_native_cli_boot` campaign
also passes with the original STX game disk and Atari ST Software 7z utility
disk. Its screenshot assertions cover viewport presence and HUD bars, not
ornament pixels, so this is not yet an ornament visual-parity claim.

2026-10-29 CSB Atari creature coverage expansion: the live F0115 creature
drawer now accepts an Atari view-square, orientation, and authentic cell-order
word, then consumes active C04 records at every F0116-F0127 square in the
F0128 schedule. Front-facing doors dispatch both source door passes. D0L and
D0R retain their distinct MEDIA020 view indices instead of collapsing to D0C.
The Atari C558 plan/asset tests, F0128 schedule unit test, and the full
original-media Atari CLI campaign regression pass after this expansion. This remains
an interim source-coverage step: object and creature sprites now follow the
F0128 cell order but remain composited after the static wall plan, so exact
geometry interleaving/occlusion, alcove and
wall ornament passes, projectile/explosion handling, and visual parity are
still open.

2026-10-29 CSB Atari cell composition correction: the F0128 renderer now
composites each scheduled cell's floor-object pass immediately before that
cell's creature pass. Previously it painted every scheduled floor object
first and overlaid all creatures afterward, allowing distant objects to
incorrectly cover nearer creatures. Door-front cells retain both object
passes and both creature passes. The source cell-plan, native C558/bitmap
tests and build pass; the full real-media Atari campaign test remains the
runtime regression check. This corrects one compositing order only; static
walls and ornaments still precede the scheduled sprites, and alcove,
projectile, explosion, and full visual parity work remains open.

2026-10-29 CSB Atari floor-object coverage expansion: replaced the ad hoc
D0C/D1C object selection with the ReDMCSB F0128 square schedule and F0115
ordered-cell decoder. Each authentic map thing chain is re-walked in source
order for every requested cell; floor objects use F0141/G0237 aspect lookup,
native C558 G0218 coordinates, source scaling/palette/flip logic, and the
absolute-cell G0217 pile row. Door-front squares dispatch both object passes.
The C558 object/creature loader, F0115 plan, and F0128 schedule tests pass
against original media. The full Atari CLI campaign regression also passes
with the installed STX/retail campaign media. Alcove-only F0115 calls, exact
interleaving with F0107/F0108/F0109 wall material, and projectile/explosion/
field passes remain open; this expansion is not visual parity.

2026-10-29 Atari ST F0115 object-buffer bounds: the live D0C/D1C object pass
renders through `m11_draw_dm1_media009_object`, whose destination coordinates
include the full-screen Atari viewport origin `(48,33)`. Its temporary buffer
was only 224 pixels wide and copied the viewport at x=0, so object writes were
shifted and could corrupt adjacent rows. The staging surface is now 320x200
with the source viewport copied in and out at `(48,33)`. The app-only CMake
build succeeds. The captured starting pose contains no visible floor object,
so it does not verify item pixels or pile placement. The original-media
Atari ST CLI regression now passes recruitment of two C127 champions, F1/F2
inventory input, the C05 door button, the map-1 stair transition, monster
movement and champion damage, and start-menu C200 handoff. Its earlier
recruitment failure was a test-route defect: it stopped one square short and
clicked at window x=224, which mapped to source x=112 instead of the C127
portrait at x=160. The campaign door click also omitted the viewport origin.
The corrected full test now passes against both the Atari v2.1 STX and retail
campaign media; the nested ZIP is selected from the preservation archive.

2026-10-29 CSB Atari live-renderer coverage gap: source review shows that
`m11_csb_present_atari_st_runtime_viewport` currently builds a CSBWin material
plan for stone walls, pits, stairs, facing doors, a limited set of door
switches, and nearby weapons. ReDMCSB Atari `DUNVIEW.C` also executes separate
passes for floor ornaments (`F0108`), door ornaments, map-specific wall
ornaments and alcove contents (`F0107`/`F0109`), floor objects, and creatures.
The current Atari viewport path calls `m11_csb_atari_st_draw_near_objects` for
ordinary floor items on selected D0/D1 cells, but still has no full counterpart
to `F0115`'s per-cell THING schedule for creatures, projectiles, or explosions.
This explains why startup and movement can succeed while play still looks
broken. Implement the missing source passes from Atari runtime records and the
Atari `GRAPHICS.DAT` decode. Preserve the native Atari coordinate source and its
actual draw bounds for `CLIKVIEW.C F0377` hit testing; do not assume Amiga or
PC34 geometry can stand in for Atari. ReDMCSB anchors: `DUNVIEW.C F0107`
3502-3938, `F0108` 3940-4008, `F0109` 4013 onward, and `F0115` 4547 onward;
`COORD.C F0635` is the coordinate-zone resolver where the selected platform
provides those source zones. Verify each pass against the original Atari
campaign media before claiming parity. The Atari intro itself is separately
clocked at 50 Hz. A fresh original-media `--debug` run on the M4 with SDL's
dummy video driver recorded 2,035 tracked presents, zero skipped source frames,
and 2,036 required VBlanks; the last tracked frame was at 41.8 seconds. This
confirms the local source cadence, not the visible timing on the user's display.
Keep the source clock unchanged until a physical-display trace shows missed or
accelerated frames.

2026-10-29 CSB Atari HUD coverage gap: `m11_csb_present_atari_st_runtime_hud`
composes the static C232 material plan on ordinary gameplay frames, then adds
inventory-only C017, backpack icons, food/water, chest, and life-force values
when the inventory panel is active. ReDMCSB `CHAMDRAW.C F0292` calls
`F0287_CHAMPION_DrawBarGraphs` for each champion with statistics enabled.
Atari M11 now applies the authentic G0055/G0056 masks to live champion health,
stamina, and mana in ReDMCSB CHAMDRAW.C F0287's executable calculation order,
while preserving the original 25-row height rounding and champion colors.
This is intentionally distinguished from the DATA.C table comment, which
labels offsets as health/mana/stamina; F0287's Atari loop computes health,
stamina, then mana before applying masks. The data-free
`csb_v1_atari_hud_bar_graphs_unit` test covers masks, pixel positions, empty,
partial, and full bars. The earlier `csb_v1_m11_prison_runtime_hud_pc34`
integration check covered static C232 source-material rectangles. Resolved
2026-12-14: the authenticated Atari C04/C38 campaign
test now captures the following production M11 frame at 282/300 health and
checks the partial 24/25-row fill through F0287 using live runtime data. The
numeric values are intentionally drawn by F0290 only for the selected
inventory champion, so their absence outside inventory is expected. Matched
source screenshots are still needed before claiming complete HUD parity. The
C232 layout, inventory panel, portraits,
icons, and viewport remain separate parity work; do not treat this bar-graph
addition or the static C232 page as the whole HUD.

2026-10-29 CSB Atari F0287 original-media check: the native Atari CLI
regression now captures its real two-champion campaign route and checks all
six health/mana/stamina bars at the G0055/G0056 positions, with distinct
source champion colors and full 25-row height. `csb_v1_atari_stx_native_cli_boot`
passes against the installed Atari STX and Utility media (148.75 seconds).
The check proves live HUD integration and source geometry for two recruited
champions; it does not compare partial bar heights or settle full HUD/viewport
parity.

2026-10-29 CSB Atari creature-table admission: ReDMCSB `DUNVIEW.C` G0219 and
G0224 were located in the selected original C558 record at offsets 832 and 264.
M11 validates and retains the source C558 for the live D1C creature pass. The
original-media asset test verifies every G0219 front-image size against its
corresponding M618 bitmap and bounds-checks the full G0224 table against the
224x136 Atari viewport. The v2.1 hard-disk `GRAPHICS.DAT` passes.

2026-10-29 CSB Atari F0115 creature planning: added a standalone planner that
uses the selected Atari C558 G0219/G0224 bytes and caller-supplied G0243 data
to resolve source cell occupancy, centered/half-square placement, native
bitmap pose, G0224 anchors, Atari base index 446, and D3/D2 transparency
mapping. The original-media probe verifies a centered Scorpion at D3C and the
D0L coordinate fold, including the source-facing front pose. The real C558
test passes. The first live path now connects this planner to the D1C view-cell
order and native M618 bitmap blitter. ReDMCSB review caught an out-of-range
vertical G0223 shift lookup and a mismatch with `M078_SCALED_DIMENSION`; both
are fixed, with exact M078 rounding covered by the unit test. This remains a
narrow D1C pass: D2/D3, D1L/R, door split passes, centered alcoves, special D2
front images, projectiles, and explosions are not implemented. D2/D3 palette
mapping now uses the map-ordered F0093 Atari replacement palette, and `--debug`
records each actual creature blit's map, cell, type, asset, bounds, palette
depth, transparency, mirroring, and pixel count. A real campaign screenshot
still shows the broken view reported by the user; the narrow pass does not
establish visual parity.

2026-10-29 Atari F0115 object pass update: D0C/D1C now walks the complete
visible square THING chain, admits item records through the shared F0141 type
and subtype mapping, selects the native G0209 aspect, and draws the original
Atari C558 bitmap using G0218 placement plus the established source scale,
palette, flip, and pile-shift rules. This replaces the 46-weapon lookup and
hard-coded coordinates. The pass is still limited to D0C/D1C and has no native
projectile, explosion, field, or alcove pass. Build succeeds and
the original Atari object-asset validation passes. A full original-media
campaign CLI test also passes its recruitment route and the subsequent door,
stairs, monster movement/damage, and launcher handoff. This verifies gameplay
input/state paths; it does not prove floor-object pixels, piles, deeper cells,
or complete viewport rendering.

2026-10-29 Atari F0115 pile-shift direction correction: ReDMCSB computes the
G0217 shift-row base from the object's absolute map cell after converting the
current view-cell ordinal through party direction. The Atari renderer used the
relative view cell's parity instead, selecting the wrong source pile shift on
half of the viewing orientations. A shared F0115 helper now reconstructs the
absolute cell and bounds the 16-row G0217 index; its unit check covers all
party directions, four view cells and eight pile positions. The original-media
CSB Atari CLI campaign regression and C558 creature-plan test both pass. The
campaign route does not place a floor object in view, so pixel-level pile
placement still requires an authentic object-bearing view. `--debug` now logs
the source view-square, relative and absolute cell, THING id, subtype, G0217
shift index, and draw result when an Atari object pass runs.

Follow-up comparison against the installed Atari ST v2.1 media verified that
the decoded `GRAPHICS.DAT` item `0x22e` wall rectangles exactly match the
12-row `G0163_aauc_Graphic558_Frame_Walls` values in `DUNVIEW.C`. The loaded
wall bitmaps at indices 84-89 also have dimensions matching their native
frames. This rules out the static wall-coordinate table as the cause of the
reported screen; continue investigating the omitted source passes and their
runtime state instead of replacing correct geometry with guessed values.

2026-10-29 CSB Atari original-media gameplay retest: CTest
`csb_v1_atari_stx_native_cli_boot` passed against the user's Atari ST v2.1
STX and retail 7z campaign media. It exercises title-to-runtime handoff,
movement, champion recruitment, the button door, stairs, map-1 monster
movement and champion damage, plus launcher and default-route selection. A
separate `--debug` input run confirmed the first UP moves the original party
from map 0 `(9,0)` to `(9,1)` and publishes a viewport hash. These checks prove
source gameplay/input paths, not that the current viewport rendering looks
correct; the rendering passes listed above remain outstanding. The 40.7-second
intro timing was measured with SDL dummy video and does not verify a physical
display's cadence.

2026-10-29 CSB Atari startup cadence recheck: ran the current debug build on
Apple M4/macOS with a 1920x1080 60 Hz Cocoa/Metal display, 960x600 drawable,
and VSync disabled. At elapsed 25.7 seconds, the authenticated Atari title
had advanced to source frame 1,274, consistent with the source's 50 Hz VBlank
clock. This does not reproduce an accelerated intro on that host. It does not
verify the user's M5/display path or guarantee that every frame was presented;
keep the source cadence unchanged until a capture demonstrates a timing error.

2026-10-29 CSB Atari door-switch asset index correction: the earlier note
claiming that Atari ST uses index 453 was wrong. ReDMCSB `DEFS.H` assigns
`M634_GRAPHIC_FIRST_DOOR_BUTTON=315` in `MEDIA020`, which explicitly includes
`G20E` (CSB Atari ST). Index 453 belongs to the later `MEDIA720` bank for
IIGS, Amiga, FM Towns, and Macintosh; it is not the Atari ST v2.1 bank. The
native Atari draw correctly requests 315. Keep this platform distinction and
investigate the remaining button layout/hit-zone behavior and omitted Atari
rendering passes separately.

2026-10-29 CSB live pointer geometry gap (updated 2026-10-31): source review
first conflated MEDIA720 F0635/G2210 hit zones with the Atari path. Atari ST
compiles through MEDIA009 and uses native G0291 byte boxes, corrected and
implemented in the following entry. On the non-Atari compatibility route,
Firestaff now retains successfully drawn C2500/F0635 floor-object destination
rectangles and C080 chooses the matching source view-cell instead of a fixed
PC34 pile pane. This removes disagreement between input and Firestaff’s own current sprite
rectangles; it does not close source click-zone parity. The renderer still
uses fixed PC34 placement tables instead of each platform’s live C696/F0635
layout.
The fixed `{160,175,44,52}` door-button rectangle has not been proven equivalent
to every current C05 source zone, and rendered wall-ornament bounds are still
not carried into C080. Atari also still lacks the full source object/ornament
passes; verify remaining interactions and platform behavior against original
campaign media.

2026-10-31 correction and implementation for Atari F0115 floor-object click
bounds: ReDMCSB compiles Atari ST through MEDIA009. `DUNVIEW.C F0115`
computes each rendered object's clipped box and unions it into
`G0291_aauc_DungeonViewClickableBoxes[viewCell]` (`DUNVIEW.C:4915-5160`);
`DUNVIEW.C:8348-8349` clears those boxes each frame. `CLIKVIEW.C F0377:410-440`
hit-tests the byte boxes with screen Y adjusted by the 33-pixel viewport
origin. The preceding 2026-10-29 note incorrectly assigned this Atari path to
MEDIA720's `G2210`/`F0798` zones. Firestaff now unions native Atari F0115
object draw receipts per view-cell and uses those bounds for Atari C080 floor
pickup; no rendered receipt means no pickup hit. A focused union/boundary test
passes. The authentic Atari MINI.DAT D1C weapon regression now clicks the
center of the pixel-verified rendered box and checks that the exact DB5 record
moves to the leader hand and leaves its source square; its test source compiles
as an object. The original Atari STX package is not installed in this workspace,
so this new original-media assertion has not run locally. This does not close
the C05 wall-ornament zone, door-button interaction, or full Atari pointer
parity; verify those separately before claiming completion.

2026-10-29 Atari ST real-session campaign route: the native CLI regression now
uses the original Atari campaign package and hard-disk `DUNGEON.DAT` with
ordinary inputs only. Starting from the original `(9,0)` spawn, it recruits
the two retail C127 champions, clicks the original C05 button on the closed
door at map 0 `(18,6)`, reaches the map-0 stairs at `(19,7)`, and transitions
to map 1 `(18,4)`. The source handoff initializes all 12 original C04 groups
and their C37 behavior events. A subsequent `--debug` wait records authentic
group movement and champion health changes. The complete
`csb_v1_atari_stx_native_cli_boot` CTest passed in 147.79 seconds with the
original media staged. This closes the gap between the earlier controlled
combat pose and a normal launcher-to-campaign route; it does not prove parity
for every map, creature, combat action, or physical display.

2026-10-29 Atari ST real-media handoff test repair: the M12/M11 integration
test extracted the original campaign and Utility STX files into a temporary
root, then incorrectly tried to reopen `MINI.DAT` through the sibling 7z
archive path. It now reads the save directly from the extracted original
Utility STX member. The Atari startup, save-resume, handoff, VBlank, source
text, and real campaign-group test set passed together (8/8) before the
campaign test was tightened to use the original C127 champion. After that
change, the edited campaign-group test was rebuilt and passed individually.
This fixes a test-fixture path mismatch; it does not expand gameplay-parity
claims.

2026-10-29 original Atari Utility save combat check: `--debug` resumed the
authentic `HardDisk/2009-02-22 PP/MINI.DAT` from the original Atari archive
and reported one champion at map 4 `(22,18)`, with zero active monster groups
and no pending monster events. A follow-up `--debug` CLI route moved the
authentic saved party to `(22,19)`, then `(22,20)`, turned east, and recorded a
blocked forward attempt without changing position. This verifies ordinary
Atari movement and turn dispatch from that save, but the save cannot
demonstrate live combat.
Original campaign map 1 does contain authenticated C04 groups, and the focused
source-event test exercises their C37/C38 path using authentic group and
champion records, but relocates the party to a controlled adjacent test pose
rather than replaying a normal saved encounter. Real-session combat behavior
therefore remains unverified.

2026-10-29 CSB Atari mixed-library startup regression: a normal debug launch
from `~/.firestaff/data/csb` selected the authentic Atari ST v2.1 package but
also played the sibling Amiga A31M `SWSH.FTL` prelude before Atari
`ANIMATE.SCR`. ReDMCSB `APPA.C` assigns that prelude to the selected Amiga
program, not to every CSB installation containing Amiga media. M11 now checks
the selected M12 edition architecture before binding the Amiga prelude. A
normal original-media Atari run now starts directly at `csb-atari-st-animation`
with `waited-vbl=2036`; it does not log `amiga-swsh-ftl`. The original Amiga
ADF archive boot and Amiga multi-language CLI startup tests pass after the
change. The user's native display, intro frame presentation, and full campaign
parity still need independent verification.

2026-10-29 CSB Atari intro timing recheck: a full original-media `--debug`
launch from the Atari STX completed ANIMATE.SCR's 2,036 source VBlanks in
40,734 ms and reached map 0 at `(9,0)`, matching the 50 Hz source clock. Debug
now reports `startup-frame-gap` when presented Atari source frames are skipped
and a summary at FTLCODE handoff. This run reported 2,035 tracked loop presents
through VBlank 2,035 and zero skipped intervals; the initial presentation may
precede loop tracking. The native CLI/menu test, source-text real-media test,
campaign monster-event test, M11 Atari handoff test, and startup cadence test
pass against the available original media. The reported acceleration is not
reproduced in this environment; test the user's display path before changing
the source 50 Hz clock. This evidence covers startup and one campaign attack
path, not the reported broader gameplay breakage or complete Atari parity.

2026-10-29 Atari ST/runtime parity finding: ReDMCSB `MAIN.C F003` runs
`F0194 → map load → F0195` on party-map changes; `GROUP1.C F0195` visits
only the first C04 on each square, removes stale group events with F0181,
admits it with F0183, and starts F0180's C37 at `GameTime + 1`. Firestaff's
CSB F0195 had no production callers and only materialized active states. It
now runs during the initial dungeon handoff and after stairs, pits,
teleporters, and DSA party transfers, and mirrors the first-C04/event-start
semantics. The focused `csb_v1_f0195_group_add_all_active_groups_pc34_compat`
CTest passes. The original Atari campaign test also selects authentic map-1
C04 `0x1003` at `(1,10)` and loads AIRWING's champion record from the original
C127 catalogue. In a controlled adjacent party pose `(1,9)`, source C37
changes the group to C6, queues C38/C39, and reduces AIRWING's health from
300 to 275. The group, champion, and campaign data are authentic; the test
pose is controlled, so this proves one real-data combat event path rather
than normal-session combat. Other creature types, attack cells, combat
outcomes, and sustained campaign parity remain open.
Destination-group initialization failures on stairs, pits, and teleporters
now have a dedicated runtime receipt and an M11 debug/status report. This
keeps a completed map change distinct from a failed monster-group handoff;
the helper's invalid-dungeon and full-C37-queue failure cases are fault-tested.
End-to-end transition-caller fault injection remains open.

The Atari STX on trv2 starts and resolves authentic campaign assets, but that
installation has no Utility STX/archive containing `ANIMATE.SCR`; the `--debug`
run therefore stopped before the source title animation/runtime handoff.
The reported fast intro was not reproduced by the local original-media
`--debug` timing run, which measured 2,036 VBlanks at about 50 Hz (40.7
seconds). This does not rule out missed or visually skipped frames on the
affected machine; inspect presented frames on that hardware before changing
source timing.

On 2026-10-29, a normal `--game csb --platform atari --debug` run with the
local original Atari STX logged all 2,036 source VBlanks over 40,707 ms
(49.99 Hz). The live M11 input path also accepted Enter/Action during
`ANIMATE.SCR` and jumped directly to the final VBlank. Ordinary host input is
now ignored throughout that title sequence so a repeated or premature key
cannot shorten it or enter gameplay before the source handoff. The deterministic
boot-probe fast-forward remains available to tests. A focused real-media test
checks ignored Up/Enter/Action/Back input and the natural FTLCODE handoff.
Gameplay parity after the handoff remains unverified for this report.

2026-10-29 CSB Atari `--debug` coverage: the authentic Utility `MINI.DAT`
resume route now reports the live CSB runtime's active-monster count,
positions/cell masks for each active group, projectile count, and explosion
count after a real input. The report reads the source-owned Atari runtime,
not the stale compatibility-world mirror. It does not claim creature health
or full combat coverage: melee result receipts remain the only current
monster-health evidence, and the Atari Utility save has not yet yielded an
authenticated combat encounter. Sustained campaign mechanics remain open.

2026-10-28: Added a shared real-media startup-debug localization regression
for CSB FM Towns. Explicit Swedish and the saved Swedish language profile
both pass, including localized scan task labels, selection of the authentic
English edition from the bilingual archive, and the boot-probe boundary.
This covers startup localization only, not full CSB/platform parity.

2026-10-29 selected-archive return-to-menu regression: the authentic bilingual
FM Towns archive passes direct-file CLI selection through M12, the source
title and entrance, the first runtime, and return to the launcher. The return
scan infers the surrounding `data` root and reports DM1, CSB, and DM2 as
available. The test preserves the archive's original filename because the
earlier renamed-container probe did not resolve an edition; the 2026-10-29
renamed-ZIP follow-up above adds direct CLI and no-game M12 coverage for that
case. This remains bounded startup/return coverage, not full CSB platform
parity.

2026-10-28 Amiga ZIP/ADF test-media availability correction: the exact
`Chaos Strikes Back (FTL).zip` path used by CMake is present under
`~/.firestaff/data/csb/` (901,330 bytes). `unzip -t` passes and the archive
contains `Chaos Strikes Back (FTL) A.adf`. The older note below saying this
wrapper was absent is stale. This integrity inspection did not run the
ZIP/ADF decoder or startup test; verify that route against the original ADF
member before closing the gap. No game data was repackaged for this check.

2026-10-28 Hint Oracle AU2 runtime: the runtime now selects authenticated
Amiga AU2 R2/R3 English HCSB.HTC plus the shared English HCSB.DAT from the
native `0xDEAD` save prefix. It uses the original AU2 strings, font, screen,
and source-derived pointer rectangles. Original-media tests verify these
assets and the initial AU2 LOAD interaction. End-to-end hint selection still
needs an authentic Amiga `1CSBGAME.DAT`; none is installed under
`.firestaff/data/csb`, so do not claim save-to-hint parity until one is
available. The explicit `--save` path is available for that validation.

2026-10-28 AU2 save-format source audit: ReDMCSB `HINTLOAD.C` compiles the
same save-header and word-deobfuscation routines for Atari and Amiga Hint
Oracle builds. The Amiga AU2 utility reads `1CSBGAME.DAT`; its utility-only
header starts with `0xDEAD`, which Firestaff's existing CSB save decoder
already recognizes and routes to the 1408-byte compact champion section. The
installed authentic AU2 utility contains `HCSB.HTC` MD5
`c06862298f193b1fe479eaeff6acd57e` and `HCSB.DAT` MD5
`7496b3b8b9ff6e2368eac9a16be8230b`, both known R3/R2-R3 assets. No Amiga
`1CSBGAME.DAT` or `MINI.DAT` save is installed under `.firestaff/data/csb`,
so end-to-end Amiga save selection is not currently verifiable from this
machine. AU2 asset/profile selection is now implemented; validate the
compact save receipt and hint selection when an authentic Amiga save becomes
available. Do not duplicate or rewrite the already shared save decoder
without contrary real save evidence.

2026-10-27 Atari Hint Oracle real-media test archive binding: the native CLI
test's campaign archive variable pointed to `chaos_strikes_back_ftl.zip`, an
Amiga ADF package with no Atari STX member. The original Atari v2.1 campaign
and Utility Disk STX members both exist in the authentic Atari
`Game,Chaos_Strikes_Back,Atari_ST,Software.7z` archive under
`Floppy Disks STX/`. The campaign member's SHA-256
(`aea724d663554e84393a77c45c010753c5bfb1a3a5a83d1264b5ef2af9aa5c6f`)
matches the already extracted original STX file. CMake now binds both archive
inputs to that Atari package, and the extraction pattern includes the member's
archive path. `csb_v1_hint_oracle_native_cli_boot` now passes and emits the
native in-memory readiness receipt from the original Atari R1 media.

2026-10-27 authentic cross-platform CLI startup matrix: the current-source
real-media cases passed for Atari STX, original Atari, nested Atari ZIP,
native Atari Utility Disk 7z/Hint Oracle, Amiga A31E/A33M/A35E/CTRaw, and FM
Towns English/Japanese. The French preservation archive was absent from that
run. It is now present as `chaos_strikes_back_ftl_france.zip`; its France-labeled
STX resolves to the catalogued `st20-21-en` graphics identity, so it is not
evidence of a distinct French-language game edition. On current main at
`d3ec1ffdd`, `m12_main_menu_csb-atari-st-france_runtime_real_media` passed
against the original archive (120.90 seconds), selecting CSB from the no-game
menu, handing off to Atari ST runtime, and consuming the first movement. The
test confirmed that the original archive remained unchanged. The direct CLI
title/runtime/movement/menu test also passed on this current binary with a
conflicting generic Atari path set; the test-specific archive remained the
selected source. SDL dummy verifies source startup and handoff, not native
display or physical input parity.

2026-10-27 authentic CSB Amiga A31E archive and mixed-picker retest: the
installed `Chaos Strikes Back (FTL).zip` is a 901,330-byte ZIP wrapper around
the original `Chaos Strikes Back (FTL) A.adf`, not the separately locked
1,159,589-byte archive wrapper. Firestaff's native scanner identified the
embedded original Amiga `GRAPHICS.DAT` as MD5
`21197b1d4994fd835c403d5a33dcac2b`; the boot probe reported
`variant=csb-amiga-a31e`. `test_csb_v1_amiga_adf_archive_cli_boot.sh` passed
the authentic ZIP-to-ADF route through the source entrance, menu launch and
native movement. The mixed-platform portion of
`test_m12_main_menu_game_selection_real_media.sh` initially rejected the
locally installed wrappers because its accepted outer ZIP hashes were stale.
The test now admits the known wrapper hashes only; the subsequent original-
media menu run passed DM1 PC, Atari ST and Amiga, CSB Amiga and Atari ST, and
DM2 PC selection. Archive hashes were checked before and after each handoff.
These SDL dummy runs prove source selection and launch routing, not native
display or visual parity.

2026-10-27 Atari ST M12/M11 handoff regression bound: the real-media
`csb_v1_atari_st_m12_m11_real_media_handoff` test stopped after 800 source
VBlanks, while the selected authentic ANIMATE.SCR trace waits 2036. The title
was correctly still active at the old test limit; the production runtime
handoff then appeared to fail and downstream C127/C160 checks were premature.
The test now advances through the authenticated trace's own end-VBlank plus a
three-tick guard. The complete handoff test passes across its presentation
modes, including source palette, runtime, champion selection, movement and
MINI.DAT item checks. This corrects the test bound; it does not change or claim
visual parity for the Atari startup animation.

2026-10-27 CSB Amiga A33M runtime retest: the current `firestaff` build
passed `test_csb_v1_amiga_native_cli_boot.sh` against the installed authentic
`~/.firestaff/data/csb/amiga33-original` package. The script confirmed menu and
direct CLI startup, the source-owned startup phase, the first runtime frame,
movement, and the expanded runtime input matrix. This verifies launch and
input ownership only; its aperture hash is not a pixel-parity check, so the
reported black alcoves/torches, unreadable inscriptions, and missing trapdoors
remain open. At that check, the separate ZIP/ADF family decoder test was
reported unavailable because its expected `Chaos Strikes Back (FTL).zip`
wrapper was not staged. On 2026-10-28, the exact authentic wrapper was tested
with `csb_v1_amiga_adf_archive_cli_boot`: the native ZIP-to-ADF decoder passed,
direct CLI and M12 routes reached the source entrance, and scripted movement
reached the authentic runtime pose. The test also confirms the original ZIP
hash remains unchanged. This closes that startup/decoder gap only; visual,
audio, physical-input and campaign parity remain open. The loose authentic
A33M `Graphics.DAT` remains available for its separate runtime checks.

2026-10-29 CSB Atari ST intro regression: a direct launch from the usual
`.firestaff/data/csb` layout found the selected v2.1 campaign STX but missed
the matching Utility STX nested in `Game,Chaos_Strikes_Back,Atari_ST,Software.7z`.
It silently fell through to the unrelated generic startup route and left the
intro after about two seconds. Discovery now checks the parent media directory,
hash-verifies `ANIMATE.SCR` and `ANIMATE.DAT` inside the authentic v2.0/v2.1
Utility STX members in memory, and binds the script's 2,036-VBlank handoff.
The original-media CLI trace reaches the loaded dungeon after about 40.7
seconds. `asset_multi_member_7z_virtual_read_m12`,
`csb_v1_atari_st_animation_discovery_unit`,
`csb_v1_atari_st_vblank`, `csb_v1_atari_original_archive_cli_boot`, and
`csb_v1_atari_utility_mini_cli_resume` passed with the installed original
media. This closes the direct-launch intro timing regression and verifies the
tested CLI/menu movement and resume paths only; sustained campaign, physical
display/audio, and pixel parity remain open.

2026-10-29 Atari ST wall-clock retest: running the authentic v2.1 campaign
STX with its Utility archive and `--debug` reached the source handoff at
40.727 seconds after 2,036 VBlanks, matching the original 50 Hz trace. This
local build does not reproduce an accelerated intro. A normal, non-probe
SDL run logged frame 2035 at 40.704 seconds and crossed to runtime at 40.737
seconds. The host scheduler uses 20 ms Atari source ticks and carries elapsed
time debt; it does not double-advance the title clock. Process CPU was high in
the SDL dummy run (about 15–35% of one core), so performance on a native host
and the user's original build remain unverified. No timing change is
justified without reproducing the fast sequence on the affected build.
The same normal-timing run from the standard `~/.firestaff/data/csb` root
selected the Atari v2.1 STX nested inside the bilingual ZIP and resolved its
matching Utility archive; it crossed at frame 2036 after 40.737 seconds.
The original-media Atari CLI regression now exercises that same shared data
root and requires the source asset identity, 2,036-VBlank duration, and
runtime handoff; the complete test passed in 146.78 seconds.

A fresh campaign boot has no active champions until the player recruits them
from the original campaign; the native Atari CLI test already exercises two
recruitments and subsequent movement. That is bounded startup/movement
evidence, not combat parity. The authentic Utility `MINI.DAT` tested so far
loads one champion at a pose with no active monster groups. Validate a real
combat encounter and the full utility/import flow before claiming Atari
campaign play is complete.

2026-10-27 Amiga MEDIA720 F0107 placement: the runtime now resolves the source
C696 wall-ornament anchor from authenticated Amiga `Graphics.DAT` item 696 and
applies source MEDIA720 F0107 scales (C30 x/C14 y for the outer D3 side views,
C14 for the other D3 views, and C21 for D2/D1), then resolves the C696
type-0/type-7 center or bottom-center anchor. It uses the complete M615 source
bitmap without PC34 source cropping. This follows ReDMCSB
`DUNVIEW.C` F0107's `1004 + CoordinateSet * 15 + ViewWallIndex` selection and
`COORD.C` F0635's MEDIA720 anchor rules. The G0194 coordinate-set/view ordering
matches the shared compatibility table. The path fails closed if item 696 or
its selected record is invalid. This removes the concrete PC34-layout
placement mismatch, but does not establish visual parity: a matched original
pose is still needed to compare palette/light, alcove/torch appearance,
inscription contrast, and the separate floor trapdoor path. The CLI test above
proves startup and input ownership only. The target compiled, and a focused
utility using the installed original A33M `Graphics.DAT` passed F0635 anchor
checks for C696 zones 1004, 1034 and 1124 (type 0, type 7, type 0). This checks
the parser against real bytes, not their final framebuffer placement.

2026-10-26 F0107 wall-ornament blit: the shared ReDMCSB viewport callback
resolved a layout and material plan, but its final pixel loop copied source
pixels 1:1 and ignored `sourceScaleX32`, `sourceScaleY32`, horizontal flip,
and the source palette map. That made the callback contradict its own plan,
especially for perspective-specific Towns wall assets. It now uses the exact
`DEFS.H M078_SCALED_DIMENSION` rounding, clips the derived-size image to the
layout zone and viewport, applies the selected flip and palette map, and
honors transparent pixels. A focused pixel test covers all four operations.
The authentic English/Japanese F31 packed-M11 runs still pass, but they do
not assert a full source-matched dungeon screenshot. CSB FM Towns wall,
inscription, door-button, trapdoor and overall HUD/viewport parity remain
open pending matched original-versus-Firestaff captures.

2026-10-26 F31 door transaction: D3R's F0110 callback uses the G0208 D3R
clip and then the F0111 D3R side-door plan; it no longer routes that side
panel through the center D3C material plan. ReDMCSB anchors are
`DUNVIEW.C:4119-4216` (F0110/G0208) and `DUNVIEW.C:4218-4337` (F0111).
The F31 native button is M634 item 453, while G0693 is resolved from MAP.D's
DoorSet0/1 and DB0's type bit. D3R DoorSet 3 now consumes its source M004 RNG
value from the F0128-bound G0349 state and applies the resulting horizontal /
vertical flip mask. The opt-in authentic F31 handoff test checks the real
button image, exact D3R raster clip, a MAP.D/DB0-selected panel, and a real
DoorSet 3 panel/flip plan from the installed dungeon. It does not move the
party to a synthetic test pose. Full native F0111 ornament and mask composition
parity remains open.

2026-10-26 FM Towns C151..C154 champion row: the generic PC HUD gate
required C011=14x26 and suppressed the entire party row for authentic F31,
where C011 is 14x39. The F31 route now admits only the source-bound champion
materials, then draws the C696-positioned status panels and C028 icons; its
spell, menu, idle-action and movement regions remain on their Towns-specific
compositors. The packed original-media tests now assert nonblack pixels in
the F31 C151..C154/C113..C116 row and pass for English and Japanese media.
This verifies that the source row is presented, not complete framebuffer or
original-emulator parity. The reported broad Towns viewport/HUD defects are
still open.

2026-10-26 user-reported CSB Amiga defects: the dungeon viewport looks badly
wrong (alcoves and wall torches collapse to black holes, inscriptions are
hard to read, and floor trap doors are invisible), the intro animation is
absent, and there is no audible sound. Static source audit confirms these
gaps and bounds what can be concluded:

- The native A31/A35 viewport path supplies original Amiga DMCSB2 records to
  the shared `csb_v1_boot_render_viewport_frame_pc34` draw core. The Amiga
  provider admits floor/ceiling, wall, stair, door, pit and ornament families,
  including M615 indices 259..384, but the existing CLI/M12 checks only
  require a nonzero aperture hash. They do not compare an Amiga Entrance or
  trap-door frame against the original. The CSB parity matrix likewise keeps
  Amiga pixel parity open. The reported black/illegible/missing materials are
  therefore not ruled out by the current green startup checks. Capture a
  matching original and Firestaff pose, then verify source index selection,
  transparency, draw order, palette/light row and inscription raster before
  changing any asset mapping. Use the installed originals; do not replace
  these records with generated art. A later source-derived pit raster test is
  recorded below; same-state original capture comparison remains open.
- A concrete cross-platform wall-ornament mismatch existed in that Amiga
  viewport route: the M615 provider supplies original Amiga records, while
  F0107's shared PC34 planner derives its initial source plan from PC
  GRAPHICS.DAT layout 696/G0205. The source inventory confirms both PC34 and Amiga M615
  use the base-plus-two-per-ornament family, so the numeric ID stride is not
  itself the defect. MEDIA720 defines `M587_VIEW_WALL_D1C_FRONT` as 14; the
  wrapper maps shared row 14 to the PC34 planner's internal row 12. That
  translation is explicitly intended to bridge the two index orders and is
  not, by itself, proof of a defect. Its final screen placement now uses
  source-native F0107 scales and C696 anchors from authenticated Amiga item
  696, as described above. Palette/light handling and matched-frame comparison remain open before
  concluding which visible failures this causes. The installed authentic A33M
  `Graphics.DAT` has MD5 `61fbfd56887c94adc26888a9491c6611` (749 records);
  its M615 source headers show distinct native dimensions, for example item
  259 is 10x42 and item 260 is 90x56. This confirms the paired originals are
  perspective-specific. The table is not a replacement atlas; any Amiga plan
  must keep these record identities and prove the resulting placement against
  the original renderer.
  Floor trapdoors remain a separate
  capture-gated check because their floor pit/door path uses other families.
- The Amiga D1C readable front-inscription wiring gap is now addressed:
  `m11_csb_render_amiga_runtime_viewport` consumes the existing
  `m11_draw_csb_front_inscription` source path on its candidate frame before
  commit. ReDMCSB DUNVIEW.C F0107:3619-3638 selects M648 and draws each C02
  glyph using the MEDIA720 F0635 line zones; Firestaff's helper uses the
  authenticated Amiga item 258 and item-696 zone table. The real-media runtime
  graphics check now explicitly decodes M648 as well. A source-matched frame
  capture is still needed to assess readability, placement, and contrast in a
  live Amiga pose. The M11 renderer now consumes each C1000..C1003 center X
  from C696 along with its line Y; source-linked tests verify those anchors
  against Amiga and F31 English/Japanese retail records (all currently center
  at 112). Side-wall unreadable plaques still use the shared PC34
  F0107 planner/raster path, but the native path now preserves the source's
  unreadable-plaque clip height when resolving the C696 F0635 anchor. The
  runtime passes F0107's G0204-derived height through the native geometry
  callback, clips the scaled M615 record to that height, and anchors against
  the clipped dimensions. This matches ReDMCSB DUNVIEW.C F0107:3859-3901 and
  COORD.C F0635. A real-media test decodes original CSB Amiga M615 item 259
  and C696 item 696 and verifies the one-line D3L plaque resolves at the
  authentic clipped height. A matched live pose is still required to prove
  full plaque readability and pixel parity.
- The shared F0107 raster loop applies the render plan's horizontal flip,
  palette map, source scale and transparency through
  `dm1_v1_viewport_3d_blit_wall_ornament_pc34`; those operations are not the
  remaining Amiga defect. The production transaction still uses the shared
  planner to select M615, but final ornament placement now uses the native
  anchor from authenticated Amiga C696 item 696. The installed original
  `Graphics.DAT` hash is `61fbfd56887c94adc26888a9491c6611`; do not replace
  its records with reconstructed or generated art. Matched-frame verification,
  palette/light parity, and full viewport parity remain open.
- The common Amiga FTL/SWSH prelude is now wired for the authenticated A31M/A33M
  multi-language Amiga profile. The launcher reads `SWSH.FTL` beside the
  selected `GRAPHICS.DAT`, requires the known original file fingerprint, then
  checks the FTL hunks and palette, logo and sample fingerprints before
  presenting anything. The logo uses the shared bounded F0466 decoder, the 27
  source palette events advance at 50 Hz, and the Paula PCM uses the period
  stored in the FTL. Missing or mismatched optional SWSH media falls through
  to the normal Amiga title route, as ReDMCSB does. Unit and authentic-media
  extraction tests pass; native-screen timing and audible device output still
  need verification. Other Amiga edition variants remain outside this route.
- The later title program still differs by edition. A31M/A33M decodes the
  original `TITL.DAT` schedule. On 2026-10-28, presented-screen captures
  against authentic A33M media at boot-probe idle frames 0, 127, and 300
  produced distinct 320x200 RGB images and title frames 0, 1, and 26. This
  confirms that the decoded A33M animation changes pixels in Firestaff's SDL
  presentation buffer; it does not verify a native display or the user's exact
  edition. A31E/A35E take their documented direct `BJELoad_R` -> `C03_GAME`
  boundary; A35M uses the `C08_LANG` selector and does not enter A31's
  APPA/TITL chain. Original startup captures for A35E/A35M are still missing.
  The report of absent animation on the user's Amiga therefore remains open
  until that machine's edition and native display output are captured.
- CSB Amiga still has no runtime path for its source `ENDA.DAT` victory
  animation. ReDMCSB `ENDGAME.C:F0666` selects `FTL_ENDA` after a win, and
  `ANIM.C:F1177/F1199` executes the stream; the existing Firestaff Amiga
  animation path is limited to startup `TITL.DAT`. The authenticated Amiga 3.3
  `ENDA.DAT` (MD5 `9f2b73ff73ad0032810d79021c900ca9`) contains 301 records,
  285 `DL`, two `SD`, and three `SO` events. A source-locked decoder and
  real-media test now inventory those events: all three select the second
  `SD` buffer, with `(left,right,period)` values `(68,76,282)`, `(68,76,114)`,
  and `(68,76,370)` after 103, 166, and 244 `DL` records. All three cues
  precede the stream's single `FO` record with attribute 8. ReDMCSB
  `ANIM.C:F1186` reads `SO_DATA` directly after the six-byte step header even
  when `ByteCount` is zero, so these four bytes overlap the following `DL`
  header. This evidence does not implement Amiga ENDA presentation, Paula
  playback, the stream's `FO/NE/BN` loop execution, or a full source-frame
  comparison. ReDMCSB `ANIM.C:F1223` scales the channel values and routes
  samples to `ANIMSND.C:F1248` using its fixed period 650; the raw period word
  read by F1186 is not forwarded. Those runtime behaviors remain required for
  this route's parity. The separate
  startup SWSH sample still needs audible-device verification. Authentic A33M
  `TITL.DAT` contains no `SO`, so this gap does not explain a silent title.

2026-10-28 CSB Amiga SWSH audio diagnostic correction: the startup completion
receipt used to print `audio=played` whenever `M11_Audio_Init` returned true.
That API also returns true when the SDL backend or output device is
unavailable, and PCM acceptance alone does not prove samples entered the
device queue. The receipt now distinguishes `device-unavailable`,
`no-samples-queued`, and `queued`. Queueing is still not proof of audible
output; verify on a real audio device. This does not close the separate
ANIMSND animation-cue gap above.

2026-10-28 CSB Amiga title-audio source audit: the original source archive's
`ANIM.C` F1186 (`SO` step), F1207 and F1223 feed `ANIMSND.C` F1248. The
installed authentic A33M `TITL.DAT` hash `5b590ea3a6f5eed513b5678b01468ee4`
has exactly the `AN`, `PL`, `EN`, 30 `DL`, `DO` record sequence and no `SO`
event. Therefore adding the generic `SO` dispatcher would not add sound to
this title animation; its intro audio is the preceding `SWSH.FTL` Paula
sample. Keep device-output verification separate from record parsing.

2026-10-28 A33M presented-frame capture: with the installed original Amiga 3.3
media and the SDL presented-screenshot hook, boot-probe idle frames 0, 127,
and 300 report TITL frames 0, 1, and 26. The captured 320x200 RGB images have
SHA-256 `84a8702a0d7cc71fefd6b3ee6d6ab6d5dc4abd1eed16a44579a86a597ad81f45`,
`8af6ced5fb95f0de23d3b5e2938305d2d870223eed61b468ec9ddeb078d6e595`, and
`8e22ab08a87284a17d54cdd1031edf5159cdb7c41863181d90a2d153486ba5f8`,
respectively. This proves changing animation pixels reach SDL presentation
for A33M in the headless capture path. It does not establish what appears on a
native display or resolve the report for the user's unidentified edition.

2026-10-26 CSB Amiga SWSH runtime: the A31M/A33M FTL prelude now plays from
the selected Amiga source profile instead of falling through to the PC
`SWOOSH` search. The real-media regression verifies the palette events, logo
pixels, sample bytes and Paula period against the installed SWSH.FTL; the
production app and test target link on trv2. Native video/audio playback and
other Amiga editions remain unverified.

2026-10-26 CSB Amiga FTL checksum arithmetic: the authentic 3.3 `SWSH.FTL`
failed the container verifier because its BSS and DATA sums use ordinary
16-bit overflow, while the verifier reduced each addition modulo 65,535.
The checksum accumulator now follows the stored 16-bit result. The focused
real-media test checks all four hunk checksums and confirms that the decoded
palette schedule, 320x200 F31E logo, and 9,078-byte sound sample match the
literal arrays in ReDMCSB `SWSH.C`, `SWSHGDAT.C`, and `SWSHSDAT.C`. Original
bytes remain outside Git. The runtime integration and its remaining native
display/audio limitations are documented in the preceding SWSH entry.

The same real-media checksum audit found that Amiga 3.3 `KAOS.FTL` and
`CNFG.FTL` use the 0x5223 compressed CODE format. Their stored CODE checksums
match the decoded program bytes, not the compressed stream, so the
container-only verifier now reports that checksum as deferred until decode.
The authentic-media regressions decode both modules and compare the resulting
checksums; all ten installed CSB Amiga FTL modules now match their stored
checksums when checked at the correct layer. The SWSH runtime integration is
described in the preceding 2026-10-26 entry; this checksum check alone proves
container/resource integrity, not native display timing or audible output.

2026-10-25 mixed original-media launcher retest: the authentic
`csb_v1_fmtowns_m12_auto_mixed_real_media` matrix passed against the installed
FM Towns, Atari ST, and Amiga originals. AUTO selected FM Towns and reached
the original MINI.DAT party; M12 platform selection reached the Atari C200
runtime and Amiga A31M runtime; mouse selection of the Amiga card also reached
the original runtime. Explicit CLI selection of all three platforms retained
its edition owner, and bare `--game csb` selected the default FM Towns source
from `~/.firestaff/data/csb`. This verifies the scripted routes against
authentic media with SDL dummy video/audio, not native display, audio, or
physical input parity.

2026-10-22 mixed original-media direct CLI default: the CSB AUTO regression
now also starts bare `--game csb` from a collection containing authentic
FM Towns, Atari ST and Amiga editions, with no `--platform` override. It
requires the direct handoff to select FM Towns, retain the original F31 title
and graphics identity, and reach `csb-fmtowns-title`. The full mixed-media
test passed against the installed original archives. This closes the direct
CLI default-selection coverage gap; it does not verify native display or
physical input.

2026-10-21 original-media CLI/menu regression matrix:
`csb_v1_amiga35_ctraw_native_cli_boot`,
`csb_v1_amiga35_ctraw_native_menu_boot`,
`csb_v1_atari_original_archive_cli_boot`, and
`csb_v1_fmtowns_native_cli_boot` passed 4/4 from the current source build.
The tested routes used the installed authentic Amiga 3.5 CTRaw, Atari ST, and
FM Towns media; the CTRaw pair covered both direct and M12 startup. SDL dummy
does not establish native display, audio output, or physical input parity.

2026-10-21 original-media platform follow-up:
`csb_v1_amiga_native_cli_boot` passed against the authentic Amiga 3.1 ZIP.
`csb_v1_atari_stx_native_cli_boot`,
`csb_v1_amiga33_original_adf_cli_boot`, and
`csb_v1_amiga35_original_adf_cli_boot` passed against the installed original
Atari STX and Amiga ADF/source archives. These startup/menu routes used SDL
dummy video and audio; native display, audible output and physical input
remain unverified.

2026-10-21 additional original-media startup coverage:
`csb_v1_hint_oracle_native_7z_cli_boot`,
`csb_v1_hint_oracle_native_cli_boot`,
`csb_v1_atari_nested_zip_cli_boot`,
`csb_v1_amiga33_loose_folder_cli_boot`,
`csb_v1_amiga_adf_archive_cli_boot`, and
`csb_v1_fmtowns_native_cli_boot` passed. These cover the authentic 7z hint
oracle utility route, nested Atari archive, loose Amiga 3.3 files, Amiga ADF
archive, and FM Towns startup through the New Game flow. The final Towns test
reached the first runtime frame after the native title/menu sequence. The two
Hint Oracle tests accepted the original Atari R1 campaign and utility STX
media, including the 7z member path. SDL dummy still does not prove native
display, audio output, or physical input.

2026-10-21 no-game main-menu selection:
`test_m12_main_menu_game_selection_real_media` passed both keyboard and mouse
selection of CSB from the no-game launcher, beginning with
`startup game=none mode=menu` and handing off to the authentic FM Towns
English edition. The current-source `test_m12_main_menu_runtime_real_media`
rerun also reached the first authentic CSB runtime from that no-game menu.
The isolated data root exposed only DM1, CSB and DM2 originals; both tests
verified the selected CSB archive remained unchanged. SDL dummy output does not
prove native display, physical input, or audio parity.

2026-10-20 CSB FM Towns startup scan progress:
The no-game M12 scan previously held one progress value while authenticating
the original 507 MB CD image inside the FM Towns ZIP. The native ZIP reader now
reports bounded decompressed-byte progress to the M12 progress bar and stops
when the scan callback cancels. The original-media
`csb_v1_fmtowns_native_cli_boot` test verifies monotonic bar movement during
default `~/.firestaff/data/csb` discovery and then completes the New Game
route. `firestaff_zip_extract_unit` also verifies 40 monotonic progress
callbacks and cancellation against the installed authentic CSB archive. The
archive remained unchanged. This improves feedback and cancellation; it does
not shorten the time required to authenticate the compressed disc image.

2026-10-21 current-source real-media launcher/rescan integration:
`return_to_menu_rescans_dm1_csb_dm2_real_media` passed its full `returns`
matrix on the current source, including CSB FM Towns, Atari ST and Amiga
routes. Direct `--game csb` exits after Return to Menu; menu-launched sessions
return to the launcher and rescan authentic DM1/CSB/DM2 availability. This run
completed in 1435.20 seconds with no test failures. SDL dummy-driver output
verifies the tested launch/input transitions, not native display, audio or
physical input parity.

2026-10-19 current-source mixed-original-media CSB M12 menu retest:
`csb_v1_fmtowns_m12_auto_mixed_real_media` passed in 367.44 seconds. With
authentic FM Towns, Atari ST and Amiga media installed together, AUTO and the
M12 cards selected their expected original-media routes; explicit platform
constraints were also exercised. SDL dummy output verifies launcher routing
and scripted input, not native display, audio or physical input parity.

2026-10-19 current-source original-media CSB Amiga startup retest:
`csb_v1_amiga_native_cli_boot` passed in 67.44 seconds with the installed
authentic Amiga expansion and FTL ZIP packages. Both M12 input routes reached
their tested runtime handoff. SDL dummy output does not verify native Amiga
display, audible playback or physical input parity.

2026-10-19 current-source original-media CSB Atari STX startup retest:
`csb_v1_atari_stx_native_cli_boot` passed in 137.17 seconds with the installed
authentic STX package. It verified automatic edition discovery, the Atari
M12 start route and scripted title/menu input. SDL dummy output does not
verify native Atari display, audio or physical input parity.

2026-10-19 current-source original-media CSB FM Towns startup retest:
`csb_v1_fmtowns_native_cli_boot` passed in 148.65 seconds with the installed
authentic Japanese/English archive. The test covered direct startup, source
intro/menu handoff, first loaded map, and M12 selection at both 320x200 and
1920x1080. SDL dummy output does not verify native display, audible output or
physical input parity.

2026-10-19 current-source original-media CSB Amiga 3.5 CTRaw startup retest:
`csb_v1_amiga35_ctraw_native_cli_boot`, `csb_v1_amiga35_ctraw_native_menu_boot`,
`csb_v1_amiga35_ctraw_multilingual_menu_boot` and
`csb_v1_amiga35_ctraw_direct_raw_menu_boot` passed 4/4 in 147.63 seconds.
The direct CLI and all three M12 routes reached authenticated loaded runtime
and movement from the original CTRaw archive or byte-preserving staged forms.
SDL dummy output verifies these startup handoffs, not native display, audio or
physical input parity.

2026-10-18 v3.0.386 original-media CLI/menu retest: `test_return_to_menu_rescans_dm1_csb_dm2_real_media.sh returns` passed the authentic CSB FM Towns, Atari ST and Amiga routes. Direct `--game csb` exits after Return to Menu without reopening the launcher, and every tested return scan found DM1, CSB and DM2. The diagnostics regression also passed the mixed-installation AUTO preference for original FM Towns over Amiga. These runs used the published arm64 binary with SDL dummy output; physical display/input and complete platform parity remain open.

Loose Amiga companion case ownership has original A33M CLI/M12 coverage in
`csb_v1_amiga_loose_case_real_media` on case-sensitive macOS storage. Native
Windows/Linux behavior, English A31/A35 action-name presentation and visual
parity remain separate verification work. English A31/A35 required-program
admission is enforced at M12 and native boot; original A35E positive/negative
coverage is in `csb_v1_amiga35_english_package_real_media`.
Loose English candidates and A33M archive title rescue use bounded
enumeration with a 256-path limit and a sentinel overflow check. English
archive graphics are resolved by their edition-specific digest, then accepted
only when the same virtual disk has the authenticated startup program files.
The A33M rescue keeps its buffers off the stack and rejects oversized
candidate sets with a `media-discovery-incomplete` diagnostic. The
`csb_v1_amiga31_title_archive_candidates_real_media` test exercises an
authentic A33M title inside an ADF placed after nine unrelated title matches.
The final loose-file selector pin covers English A31/A35, and the 2026-10-19
FM Towns retest now covers English and Japanese direct `GRAPHICS.DAT` and
`DUNGEON.DAT` M12 launches with authentic loose media. Atari ST and other
non-English explicit-file selector boundaries still require their own
authenticated package audit.

2026-10-19 current-source loose FM Towns launch regression:
`csb_v1_fmtowns_native_cli_boot` passed against the authentic F31 archive and
loose disc tree. English CLI and M12 launches that selected
`CDATA/GRAPHICS.DAT` and `CDATA/DUNGEON.DAT` now reach the source-owned F31
title. Japanese CLI and M12 selected-file starts for both
`CJDATA/GRAPHICS.DAT` and `CJDATA/DUNGEON.DAT` also reach the title. The full
English regression verified the M12 path through the authentic MINI.DAT party
and the C28 closed Entrance in original, modern and custom presentation modes.
SDL dummy output does not prove native display, physical input or audio parity.

2026-10-14 mixed-original-media AUTO/start-menu retest on the Mac mini M4,
current source: `csb_v1_fmtowns_m12_auto_mixed_real_media` passed in 321.96
seconds. With authentic FM Towns, Atari and Amiga archives installed together,
AUTO chose the default FM Towns route; the menu cards and direct platform
routes also reached their tested original-media handoffs for all three. This
uses SDL dummy video/audio on one ARM64 Mac host and does not verify native
window presentation, physical input, audible output or full visual parity.

2026-10-14 CSB FM Towns per-user data-root end-to-end regression on the
Mac mini M4: `csb_v1_fmtowns_native_cli_boot` passed in 147.31 seconds using
the authenticated F31 Japanese/English archive. The test now removes data-root
environment overrides, exposes the original archive under the isolated
`~/.firestaff/data/csb`, starts through M12 without `--data-dir`, and follows
the original TITLE.ANM, SWITCHTW and C004 route to the MINI.DAT party at
`(map 4, x=22, y=18, direction 2)` with a nonzero viewport receipt. This
closes the prior test gap between default-path discovery and the playable
runtime handoff. The run used SDL dummy video/audio on one ARM64 Mac host; it
does not verify physical display/input or audible output.

2026-10-14 current-main authentic-media startup retest on the Mac mini M4:
`csb_v1_atari_stx_native_cli_boot`, `csb_v1_amiga_native_cli_boot` and
`csb_v1_fmtowns_native_cli_boot` passed 3/3 in 318.87 seconds. All three
reached their tested runtime handoffs with original media. These SDL
dummy-video/audio tests do not verify native display, physical input, audio
output or full visual parity.

2026-10-14 fresh Mac mini M4 original-media startup rerun:
`csb_v1_atari_stx_native_cli_boot`, `csb_v1_amiga_native_cli_boot` and
`csb_v1_fmtowns_native_cli_boot` passed 3/3 in 317.42 seconds. The runtime
binary was built from `67b4731ca`; `6dd486e3e` adds only documentation. These
SDL dummy-video/audio routes verify the tested CLI/menu handoffs, not physical
display, input, audio output or visual parity.

2026-10-14 M4 real-media startup retest: `test_csb_v1_amiga_native_cli_boot.sh`
passed against the authenticated Amiga archives. CLI startup, the Original and
Modern title handoffs, the full CLI input matrix, the M12 start-menu route and
the clean-config AUTO route all reached their expected runtime state; AUTO
selected the verified A31E package. These scripted checks use SDL dummy video
and do not establish native display, physical input or audio parity.

2026-10-13 current `c880f066a` real-media retest on the Mac mini M4:
`test_csb_v1_fmtowns_native_cli_boot.sh` passed the authentic FM Towns ZIP
CLI/title route, English M12 launch, and original MINI.DAT party handoff. The
closed Entrance checks passed for C28 and V20/V21; the 1920x1080 FIT route
also mapped the original C004 Enter button. The scripted tests use SDL dummy
video/audio, so they do not verify native display parity, physical input or
audible playback.

2026-10-13 current-main retest on the Mac mini M4, source commit `e7119f2ed`:
authentic Atari STx, Amiga and FM Towns CLI/start-menu regressions all passed
(`csb_v1_atari_stx_native_cli_boot`, `csb_v1_amiga_native_cli_boot`,
`csb_v1_fmtowns_native_cli_boot`). The tests use SDL dummy video/audio drivers;
they establish the tested startup/handoff routes, not native-window parity,
physical input or audible output.

2026-10-13 current-source M4 regression: the authentic Amiga 3.1/3.3 CLI
suite, Amiga 3.3 loose-folder route and A31E archive route all passed against
installed original media (three CTests; 72.63 seconds wall time). The A33M
negative case with `KAOS.FTL` removed was rejected by both scanning and direct
launch; complete A33M/A31M packages and A31E reached their source-owned startup
receipts. This verifies the edition-specific media gate and headless launch
routes, not native-window presentation or audible output.

2026-10-13 local startup matrix on the Mac mini M4 host, source commit
`22bc77676`: the locally built binary passed authentic Atari STx, Amiga and FM
Towns CLI/start-menu regressions (`csb_v1_atari_stx_native_cli_boot`,
`csb_v1_amiga_native_cli_boot`, `csb_v1_fmtowns_native_cli_boot`). GitHub
Actions run `38352901234` passed all jobs on Ubuntu, macOS and Windows. These
local routes used SDL's dummy video/audio drivers; they do not verify the M4's
native Retina window, physical input, audio output or visual parity.

2026-10-13 extended original-media archive matrix on the Mac mini M4, source
commit `458bf820e`: the Atari nested ZIP, original Atari archive, and Amiga ADF
CLI/start-menu tests passed. The France-region Atari preservation ZIP was not
present then, so its test skipped. These headless runs do not verify native
display or audio.

2026-10-30 current-source retest on the Mac mini M4: after the user-provided
original-media collection gained
`~/.firestaff/data/csb/chaos_strikes_back_ftl_france.zip`, both the direct
`tests/test_csb_v1_atari_nested_zip_cli_boot.sh` run and CTest
`csb_v1_atari_french_preservation_zip_cli_boot` passed (1/1, 2.94 seconds).
The test verified the archive's source-owned Atari title, CLI transition into
the original map-0 runtime, first movement, and start-menu launch. Its receipt
identifies the loaded campaign as `csb-st20-21-en`; this verifies the
France-region preservation archive route, not a French-language edition.
Original media remains outside Git. SDL dummy video/audio was used, so this
does not establish native display, physical input, or audible output.

2026-10-12 shared FTL decoder bounds: the ReDMCSB `DECOMPDU.C` F0455 token
reader now fails on truncated input instead of synthesizing zero bits after
EOF. The malformed-stream regression and the authentic Amiga `DUNGEON.DAT`
probe pass. This hardens normal FTL dungeon intake; it does not decode the
separate CTRaw `PACK` representation described below.

2026-10-12 v3.0.379 startup regression retest: the released macOS arm64
binary passed authenticated return-to-menu and all-five-game rescan checks
for FM Towns, Atari ST and Amiga media. Direct `--game csb` exit behavior
passed with original FM Towns media. CLI diagnostics confirmed FM Towns AUTO
priority when original Amiga media was also installed. These runs use SDL's
dummy video driver; native M5 Retina input and pixel parity remain unverified.

Reviewed 2026-09-05. Only open work is listed here.

2026-10-13 A35E source verification: on the Mac mini M4, the current local
build passed the authentic Amiga 3.5 English ADF path after byte-preserving ZIP
transport. Explicit Amiga and automatic platform detection passed direct CLI
and production M12 startup; both M12 routes reached first movement at `(9,1)`
with a nonzero viewport receipt. The dedicated A35E M12-to-M11 boundary test
reported 45 passed, 0 failed, 0 skipped. The original DMWeb archive SHA-256
remained unchanged. These headless checks do not verify native display output
or audible playback. Native CTRaw recovery and launch were subsequently added
on 2026-10-15; see the verification limits below.

2026-10-12 A35E original-ADF retest: the published v3.0.379 macOS arm64
binary authenticated the English Amiga 3.5 original ADF from the DMWeb
software archive (MD5 `d1808d54faf36c6ab7f054908ce7ebd5`). A byte-preserving
ZIP wrapper was accepted by direct `--game csb --platform amiga`: the CLI
reached the native entrance and then the first runtime movement at `(9,1)`.
The released v3.0.380 binary also passed bare `--game csb` and M12 AUTO with
no platform selection: both routes selected authenticated `amiga35-en`
(`Graphics.DAT` MD5 `291e1bc6803e3dc4b974c60117ca5d68`) and reached the first
runtime movement at `(9,1)`. The real-media regression now covers both AUTO
routes so they remain independent of saved platform preferences.
The explicitly pinned production M12 menu also selected the authenticated
`amiga35-en` `Graphics.DAT` (MD5
`291e1bc6803e3dc4b974c60117ca5d68`) and reached the native entrance. A follow-up
menu run now waits through the original entrance, accepts C200, and verifies the
first runtime movement at `(9,1)` with a nonzero viewport receipt. The regression
uses `wait:` in loop frames, not milliseconds. These runs used SDL's dummy
video/audio drivers. The dedicated A35E M12-to-M11 boundary check subsequently
passed 45 assertions on the Mac mini M4. This ADF route is separate from native
CTRaw decoding.

2026-10-11 A35 original-ADF startup verification: the DMWeb software archive
also contains a multilingual Amiga 3.5 original ADF, explicitly labeled
"Original (Not working)." Its extracted bytes match MD5
`4d148dea3fdc6d7098b6a1bbfce7b5c9`; a ZIP stored with no compression retains
the exact bytes. Firestaff identifies its A35M `Graphics.DAT` (MD5
`cefaddfdf5651df2c91f61b5611a8362`) and `Dungeon.DAT`. The direct CLI and
production M12 menu routes both selected `amiga35-multi`, passed the APPB
language selection and entrance, and reached the first runtime movement at
`(9,1)` with a nonzero viewport receipt. The original DMWeb archive remained
unchanged. This verifies this ADF source through ZIP transport in Firestaff;
it does not establish that the disk image works in its original hardware.
Native CTRaw support was still open at that check. Native PACK/sector
recovery and original-file admission now pass separately (2026-10-15); the
ADF member itself is not a decoded CTRaw stream.

2026-10-11 local startup retest: the current source passed the authentic
FM Towns, Atari ST and Amiga ADF CLI/start-menu regressions
(`test_csb_v1_fmtowns_native_cli_boot.sh`,
`test_csb_v1_atari_nested_zip_cli_boot.sh` and
`test_csb_v1_amiga_adf_archive_cli_boot.sh`). The checks reached the Towns
MINI.DAT party, Atari runtime movement and Amiga source entrance/runtime
movement. This does not verify native M5 Retina window/input behavior or full
visual parity.

2026-10-12 follow-up: the authentic Amiga 3.5 multilingual ADF, preserved
byte-for-byte in ZIP transport, now also passes bare `--game csb` direct CLI
and M12 AUTO routes without `--platform`. Both routes select A35M, pass the
English language selector and reach first movement. This closes the A35M AUTO
coverage gap for that ADF source; native intake of the separate original CTRaw
archive was not covered by that ADF test. See the separate native and
development-only conversion evidence below.

- Verify remaining native CTRaw platform/presentation coverage. ReDMCSB
  COMPILE.H lines 274-298 define distinct A35E/A35M executable and
  language-selection routes, so A31/A33 evidence does not cover this edition.
  The native English and multilingual CTRaw paths now authenticate original
  in-memory assets and reach runtime through CLI and M12; the authentic
  no-game M12 Amiga 3.5 English route also passes on local macOS arm64. Native
  Windows/Linux execution, utility-disk interactions, and visual/audio/hardware
  parity remain unverified. Keep emulator/BIOS and oracle dependencies out of
  Firestaff runtime.

  The archive stream regression `firestaff_caps_raw_archive_stream` validates
  the four original members' framing and packed/unpacked CRCs across all 164
  tracks. It also recovers all eleven checksum-valid sectors from every native
  track-0 variant. At this 2026-10-10 checkpoint, full sector-image assembly,
  file admission and launch remained open. Later native implementation and
  verification are recorded below. The separate A35M ADF is not a decoded
  image from this CTRaw archive.

  2026-10-14 development-only oracle and boot verification: the original
  `Chaos Strikes Back for Amiga 3.5 CTRaw.7z` archive in the supplied CSB data
  directory was converted locally using the official SPS
  Decoder Library 5.1 source and public-domain `disk-utilities`, built with
  `caps=y`. The tools, local compatibility/build adjustments, extracted disks,
  and derived images stayed under the ignored
  `.codex-scratch/csb-ctraw-oracle/` directory; nothing was added to Firestaff.
  The source archive SHA-256 remained
  `e4362e36c65fcde533346ac559698a016ec804b748113f73ac6b510ef67397a8`.
  All four members converted to 901,120-byte ADFs. `disk-analyse` reported one
  damaged/unidentified track (`T0.1: Unformatted*`) on each image, but the
  extracted English and multilingual game files matched the expected original
  MD5s recorded in `tests/test_csb_archive_required_split.c:942-964` and
  `data/asset_validator_checksums_m12.json` (including `Graphics.DAT`,
  `ANIM.FTL`, `APPB.FTL`, `KAOS.FTL` and `TITL.DAT`).

  Firestaff then booted the derived English ADF through a ZIP wrapper with
  isolated `HOME`/`XDG_CONFIG_HOME` and SDL dummy video/audio drivers. Both
  `--game csb --platform amiga` and automatic platform detection (`--game csb`)
  passed the 800-frame direct CLI boot probe with `enter,up`, requiring runtime
  and a loaded level. The AUTO receipt selected `platform=Amiga
  edition=amiga35-en`, authenticated `assetMd5=291e1bc6803e3dc4b974c60117ca5d68`,
  and reported `phase=inactive`, `startupActive=0`, `levelLoaded=1`, `map=0`,
  `party=9,1,2`, `runtimeTick=1577` and nonzero `csbViewportHash=3733227093`.
  At the time, this proved only that converted ADF files could feed the
  existing Firestaff ADF/ZIP intake; it did not prove native CTRaw support or
  lossless sector recovery. Native recovery and launch were implemented and
  verified separately on 2026-10-15.

  2026-10-15 native-sector verification: the density and track PACK decoders
  verify all 164 tracks on each original disk. Earlier zero-sector results
  were caused by the shared MFM scanner: it checked decoded-word XOR instead
  of encoded masked XOR and interleaved data words instead of separate odd
  and even planes. After correcting that standard disk layout, all five native
  track-0 variants on all four disks yield eleven unique checksum-valid
  sectors each (220 deliveries). No timing normalization or SPS dependency is
  required. The bounded OFS reader now assembles a presence-tracked volume,
  accepts identical repetitions and rejects conflicting valid sector payloads.
  Missing sectors cannot satisfy file pointers. Original English/multilingual
  graphics and all four startup programs match their independent MD5s through
  native in-memory intake. The original archive remains SHA-256 unchanged.
  English AUTO/explicit CLI and production M12 reach loaded runtime and first
  movement using exact archive::raw::file provenance. Multilingual explicit CLI
  also reaches first movement through a byte-preserving ZIP transport. Both
  language editions now pass M12; the direct original English raw also passes
  CLI and M12. Native Windows/Linux runtime, utility interaction and
  visual/audio/hardware parity still require verification. Keep originals and local oracle artifacts ignored.

  SPS/CAPS is permitted for this non-commercial development environment under
  its stated terms, but not for commercial use or redistribution. Keep this
  oracle local and development-only: do not bundle it, link it into Firestaff,
  copy/adapt its decoder code, or make it a runtime dependency. The public
  `disk-utilities` reader still depends on CAPS/SPS for CTRaw. See the
  [disk-utilities build requirements](https://github.com/keirf/disk-utilities#ipf--ct-raw-support-the-capssps-ipf-support-library),
  [SPS Decoder Library listing and license](https://kryoflux.com/?page=download),
  [SPS source notice](https://github.com/simonowen/capsimage#readme),
  [CAPS decoder source license](https://github.com/rsn8887/capsimg/blob/master/LICENCE.txt),
  and [IPF v1.6 documentation](https://www.kryoflux.com/download/ipf_documentation_v1.6.pdf).
  The native intake has no oracle dependency. Native display/audio, utility
  gameplay and full original-disk parity remain open. Use hashes in
  `data/asset_validator_checksums_m12.json` and
  `parity-evidence/csb_v1_l10n_source_catalog.md` for future oracle checks.

- Verify the natural F31 closed-door melee path on the reported M5. Its
  C04 sound now schedules ReDMCSB's C20 event one tick later, and EN/JA
  original-media tests prove that an injected C20 event selects its sample
  at the due tick. The test does not exercise a naturally triggered melee
  action or audible device output.

- Capture a post-Entrance FM Towns dungeon frame on the reported M5 and
  compare an authentic ornament-bearing pose with its source material. The
  live F0128 path now binds MINI.DAT floor-ornament selectors and seed, and
  English/Japanese F31 tests verify that metadata transaction. Those checks
  do not establish pixel-level dungeon correctness or native input behavior.

- Reconcile the Atari ST SND1 decoder with ReDMCSB SOUND.C F0060/F0061 before
  claiming complete audio coverage. Against the supplied
  `Game,Chaos_Strikes_Back,Atari_ST,Software.7z` hard-disk GRAPHICS.DAT, table
  rows 1, 12 and 16 load but the bounded F0060 decoder returns -2. A new
  preserved-media probe compared all 22 SND1 records in the hard-disk image
  and retail v2.1 STX floppy; sizes and hashes match for every record, including
  the three rejected rows (534: 39 bytes/100 samples, 544: 408/1019, 546:
  452/962). ReDMCSB SOUND.C advances through packed samples until the declared
  sample count ends without checking the source graphic boundary. Do not pad
  or fabricate those streams: resolving them needs an original Atari runtime
  memory-boundary/capture trace. The all-zero PSG-to-PCM fix is separately
  covered by a source-format edge test; that does not establish the three
  rejected sounds or audible parity.
  The separate Atari Timer-A preemption bug is fixed: authentic title cues
  at VBlanks 1107/1128 now replace queued PSG output. That transport proof
  does not resolve these three rejected source streams.

- Complete the remaining C37 wander bridge after its shared-RNG admission was
  corrected. It now consumes persistent `G0349` exactly once for the
  `M005_RANDOM(2)` movement gate and, when admitted, once for absolute
  `M004_RANDOM(4)` direction; its bounded four-direction scan also consumes
  the prior-square one-in-four `M004` gate only when applicable. The remaining
  C37 now uses F0202's creature-owned open-pit/levitation and imaginary
  fakewall gates plus its non-material door exception. The F0202
  archenemy-Fluxcage gate and the C31 party-bump attack transition are
  covered by raw-format regression tests. F0267 now also detaches a C04
  before C60/C61 owns a blocked destination and performs its later placement
  from the detached record, matching TIMELINE.C's
  `CM1_MAPX_NOT_ON_A_SQUARE` route. C29 and C30's bounded reaction branches
  are covered by raw-format regression tests. Remaining work is authenticated
  platform trace evidence for those paths and full F0200 perception input.
  Do not reintroduce map/tick-derived reseeding. See
  `docs/parity/DM1_RAW_RNG_CONSUMER_AUDIT.md` for scan scope.

- Extend the source-profile C37 levitation/pit checks to original platform
  captures and exact RNG evidence. Audit fall-damage Defense=255 semantics
  and moving-group aftermath separately; C25 immunity is not proof of those
  paths. Verify levitation across chained teleporter/pit destinations.

- Extend chest verification to Atari/Amiga pointer geometry, chest switches,
  runtime-driven owner changes and native save boundaries. F31 EN/JP now
  verifies open-slot persistence, pickup and permitted replacement in both
  presentation modes, with synchronized runtime chains. Original oversized
  residents remain forbidden to reinsert; do not loosen G0038 slot masks to
  make such placements appear supported.

- Verify completed-event history for FM Towns distance-volume production.
  The real F31 archive now verifies all 35 source PCM events, the native
  5500 Hz transport, and every 1..127 driver-volume step; direct local events
  use 127. Two different authentic sounds now survive one tick in the F31
  pending queue for English and Japanese. The runtime request branch implements MEDIA551's
  division-before-multiplication distance formula. What remains is an
  end-to-end completed-event receipt at a non-local distance, followed by an
  original capture comparison and physical speaker check.

- Add authentic inscription-bearing Atari, Amiga and F31E runtime fixtures or
  captures and assert the candidate framebuffer pixel delta for the now-wired
  C02/M648/F0635 paths, including the now-wired distant/side zones. Obtain an
  allowed authentic F31J glyph-raster strategy: its exact F0168 second decode
  and F0646 substring route are wired, but F0644 pixels remain fail-closed
  because the retail CD delegates them to the FM Towns EGB system font and
  contains no font ROM. English M648 is never borrowed. Original-capture pixel
  parity remains unclaimed.

- Obtain checksum-verified DSA-bearing saves and per-edition save corpora;
  use them to extend native gameplay, timer and transaction coverage.
- Add original-data HUD, viewport, title, door and audio capture comparisons
  for Atari ST, Amiga and FM Towns. Do not use CSBWin as a PC game route.
  The native Atari ST runtime viewport in `src/engine/m11_game_view.c`
  (`m11_csb_present_atari_st_runtime_viewport`) draws the original ceiling,
  floor, stone walls, pits, stairs and doors, but still lacks general visible
  square thing-chain traversal and most object, creature, projectile and
  explosion rendering. ReDMCSB `DUNVIEW.C` F0115 draws these in the D3
  through D0 cells (for example lines 6816, 7368, 7937 and 8294). The
  original Atari M12-to-M11 startup route only checks the prison map's
  nonzero static viewport;
  that map contains no object or creature things, so its viewport hash cannot
  verify this missing pass. The available M11 sprite callbacks use PC3.4
  F0115 source zones and DM1 placement geometry. Bind the Atari-native
  graphics indices and placement tables before reusing any of them; then use
  an authentic thing-bearing pose and pixel-level assertions. Do not draw
  PC3.4 sprites as an Atari fallback. The original Atari Utility STX
  `MINI.DAT` contains 11 maps and offers a controlled candidate: map 6,
  party (21,17) facing south sees floor square (21,18), whose first thing is
  DB5 weapon `0x1423` (record `fe ff a7 00`, subtype 39). ReDMCSB
  `DUNGEON.C` G0237 row 62 maps that subtype to ObjectAspectIndex 11;
  the Atari MEDIA009 `DUNVIEW.C` G0209 row 11 has
  FirstNativeBitmapRelativeIndex 12. Atari `DEFS.H` sets M612 to 360, so the
  source item is 372. It decodes from the original Atari Game STX
  `GRAPHICS.DAT` as a 64x4 indexed surface through the existing Atari loader.
  Entry 510, used by the PC3.4 mapping, also decodes but belongs to a
  different Atari graphic category and must not be used for this weapon.
  The Atari presenter now uses G0237/G0209 data for all 46 DB5 weapon
  subtypes in the bounded open D1C front/back cells and D0C back cell,
  first matching DB5 per visible cell, using source G0218 coordinates and G0217/G0223
  first-item offsets. F0159 traversal now reaches DB5 records behind other
  things; authentic MINI map 3 (14,11) has a DB3/DB5/DB5 chain verified in
  both D1C cells by the original-media test. D1C executes within the F1 wall-command pass; D0C
  executes after the nearer side-wall passes, matching F0115 ordering.
  All 27 distinct Atari graphics selected by those subtypes decoded from
  the original Game STX at the source dimensions. The original Atari M12-to-M11
  test resumes authentic MINI data in diagnostic D1C and D0C poses, checks
  graphic-372 pixels on screen, and confirms they disappear when F0267 unlinks the real
  weapon from the decoded source square in test memory. A missing or
  malformed admitted graphic rejects the Atari viewport frame instead of
  silently omitting that weapon. The D1C front pass follows Atari F0129's
  fixed-point D2 scaling and G0214 palette; a second genuine MINI map-9
  pose compares all 78 opaque scaled pixels with original graphic 372 and
  checks their disappearance after F0267. No mapped DB5 weapon uses Atari's
  native flip flag. The DB5 route is bounded to the listed D1C and D0C cells
  and first matching weapon per cell. Far view cells, complete mixed thing
  chains, piles, DB10 objects, and wider DB6-DB9 classes still need Atari-native draw coverage
  and real-media receipts. Creature, projectile, explosion, and populated-
  alcove paths have since gained source-owned Atari passes as described in
  the dated F0115 entries above; their remaining encounter and pixel-parity
  evidence is still open. Do not describe those implemented passes as wholly
  absent.
  Amiga RGB4 register expansion is now compared and fixed from an authentic
  FS-UAE/Kickstart 1.3 title route; retain as open only a same-source-VBlank
  image pair plus the remaining HUD/viewport/door/audio comparisons. A
  genuine TOS 1.62 capture boot reaches the protected Atari retail Entrance;
  the ordinary M12-to-M11 menu route now reaches the live Atari dungeon
  runtime after the authentic `ANIMATE.SCR` sequence and FTLCODE handoff. The
  tested source start is map 0 at (9,0), facing south, with zero champions.
  ReDMCSB LOADSAVE.C F0435 initializes a new CSB game with an empty party;
  CLIKMENU.C F0366 documents that empty-party movement is valid on the original
  maps containing champion mirrors and no creature types. An authentic Atari
  M12-to-M11 test drives production input from the untouched spawn to C127
  ordinal 4, selects its C026 portrait, and confirms it through source C160.
  The supplied Atari save-disk MSA has no root files, so there is no authentic
  campaign save available to substitute. This verifies title/menu-to-runtime,
  two consecutive C127/C160 champion recruitments, and movement after the
  second confirmation, not sustained campaign play or capture. The second
  source-authentic route approaches the C127 wall at (12,8) from the open
  corridor at (11,8).
  The real-media CLI route now also sends source F1 and F2 inventory keys
  after the second recruitment and verifies an open inventory panel. A
  separate authentic M12-to-M11 receipt verifies the selected inventory
  ordinal and unchanged leader. Further item handling remains open: both
  recruited champions have empty inventories, and a read-only census of the
  original 20x16 prison map 0 found no object or teleporter things. ReDMCSB
  PANEL.C F0355 closes an open chest when switching inventories; verify that
  transition only after reaching an authentic chest beyond the prison map.
  Legacy loose-file capture tests that labeled CSB as PC3.4 have been removed;
  replacements must name and authenticate one of the three supported retail
  platforms. On 2026-10-01, `csb_v1_atari_original_archive_cli_boot` was added
  and passed against the original Atari ST preservation archive
  `Game,Chaos_Strikes_Back,Atari_ST,Software.7z` (authenticated asset MD5
  `ebf6a57af3f27782e358c0490bfd2f2e`). It covers the `ANIMATE.SCR` title,
  direct CLI runtime movement, C127/C160 recruitment through ordinal 4, then
  a source-verified corridor route to ordinal 5, its C160 confirmation, and
  resumed movement to (11,7), with a nonzero viewport receipt. Host loop-frame
  `wait:32` steps let movement cooldowns expire; these waits are not original
  Atari VBlanks. Sustained campaign play remains open.
  Atari capture/audio comparisons remain open. The separate nested
  ZIP test still skips when its nested ZIP package is not installed.
- Extend source-text extraction beyond the now-bound object/action names and
  reviewed Utility Disk DB2 instruction. Atari ST now
  supplies M564 from item 556 and the G0490 subtable from C560 item 560 to
  both the live runtime and catalog generator;
  FM Towns also binds English/Japanese M564 and DYNA_BUTTONS to its live
  runtime directly from the packed CD. Amiga A31M binds M564/C699 from its
  selected big-endian DMCSB2 media, while A31E/A35E bind compiled G0490 only
  from the hash-locked APPB on the same admitted disk. The live selected
  dungeon now promotes the reviewed utility instruction to the CSB POT while
  rejecting structured champion records and their encoded statistics. The
  native Eye path now walks a real C07 scroll to its platform-specific C02
  reference and authentic text pool without consulting DM1 `world.things`.
  Continue walking square-chain relations at their native presentation
  consumers before promoting further messages and inscriptions.
  Add executable-owned dialogs and Hint Oracle text the same way; never restore
  invented semantic keys or translate encoded champion-stat payloads.
  The final main-draw message-area pass now preserves the live F0168-decoded
  C02/DSA receipt and cannot overwrite it with M11 telemetry; extend the same
  source ownership to the remaining inscription consumers.
  Its persistence is also source-timed: supported Atari ST, Amiga A31/A35,
  and FM Towns rows remain visible for 70 game ticks, per MEDIA099 F0046.
- Keep V2.2 presentation closed until a real source-owned material/pixel
  binding exists.
## Deferred original-data corpus

DSA-bearing saves and visual/audio captures are deferred while native Atari,
Amiga and FM Towns media paths continue to be improved from the supplied
original packages. The external FM Towns corpus contains an authenticated,
language-matched F31J `CSBGAME-JP.DAT`, which passes the full native reader and
now restores into M11 through both direct CLI launch and M12 Quick Resume.
The authentic-media FM Towns regression passes with that corpus supplied and
asserts the restored map, party pose, direction and champion count in both
direct launch and the live M12-to-M11 runtime route. The local CTest registers
the corpus automatically when the authenticated save is present.
Its English `CSBGAME.DAT` candidate is incoherent and remains rejected. The
Atari ST preservation archive does include
`Floppy Disks MSA/Chaos Strikes Back for Atari ST Save Disk.msa`, but that
authentic 720 KiB MSA decodes to a formatted disk with zero root files; its
SHA-256 is `bca3db90f795c633fcb0cc7a10a4811dae616b7d8e7eb8b65b4f59af10598d29`.
The real-media `csb_v1_atari_msa` decoder regression confirms it contains no
campaign save. No Atari/Amiga DSA-bearing campaign save or CSBWin extended
save is currently available. A real Atari TOS 1.62 + protected
campaign-disk run reaches the `PRISON / RESUME` Entrance but cannot establish
a champion-bearing dungeon state without that missing source material. Later
work must record media hashes and provenance before using newly supplied
captures; it must never generate a replacement corpus.

The ordinary M12 Quick Resume path now carries fully validated CSB saves even
when the optional DSA-corpus identity is absent. Wire the separate
`M12_StartupMenu_ConsumeCSBSaveCandidateDiscovery` receipt into the real
CSBWin DSA-bearing save path before claiming DSA resume parity; only the unit
test currently consumes that discovery receipt.

The separately obtained CSBWin compatibility corpus is also not an admissible
substitute: a private non-sanitized CSBWin reference build reaches its
graphics-table decoder but resolves an impossible graphic identifier and then
fails. It therefore cannot be used to manufacture a DSA save, a platform
capture, or any parity claim. Retest only when a corpus is supplied with
edition and source-media provenance that binds its `dungeon.dat`,
`graphics.dat`, and `CSBgraphics.dat` together.
# CSB C30 projectile-hit reaction uses the raw C04 group and source-shaped
# F0199 route. ReDMCSB GROUP.C F0209:2024-2044 first ignores attacking/fleeing
# groups, makes a 3/4 M004 gate, turns without moving if the party is not on
# the unblocked route, and otherwise makes a second 3/4 gate before falling
# through to C29's danger-movement route. The native tick regression now
# covers attack-ignore, blocked-route direction-only, and visible-party C29
# fallthrough branches, including their exact G0349 draw counts. Remaining work
# is full F0200,
# rather than another generic visibility predicate: it must bind each real
# creature's direction(s), sight range, invisibility capability, palette-light
# adjustment, and source-owned range RNG before C30/C32--C37 can claim full
# perception parity. C30 now applies F0200's per-creature facing,
# side-attack, C71 invisibility, complete source range word, source RNG
# jitter, and F0337/G0304 palette-row reduction before F0199. The palette
# row is published directly by the original renderer path, never inferred
# from host brightness. Remaining work is authenticated platform trace
# evidence for this complete consumer.
- The earlier Amiga front-inscription wiring gap is resolved: the
  A31/A35 runtime transaction calls `m11_draw_csb_front_inscription` on its
  candidate frame before commit, using authentic M648 graphic 258 and the
  MEDIA720 F0635 line zones. This wires the source pass but does not yet prove
  live-frame readability, placement, contrast, or pixel parity; keep those
  checks open until a same-state original capture is compared. The previously
  reported floor-trapdoor symptom remains capture-gated: the
  Amiga provider accepts the pit records 49..69, the source dungeon is the
  canonical shared `DUNGEON.DAT` (MD5
  `6695d2acebce49f95db1d8f3a5c733de`), and the map/aspect grids use matching
  fixed 32-cell row strides. At the time of this audit, these checks alone did
  not establish native Amiga pit placement or final raster parity; the dated
  F0104/F0105 follow-up below records the bounded source-derived test.
2026-12-08 A31M F0104/F0105 floor-pit raster follow-up: the source-path probe
exposed a renderer dispatch issue: F0128
  skipped CSB's D3L2/D3R2 and D2L2/D2R2 element handlers when the legacy PC
  wall atlas was absent, even though the source-graphic provider was bound.
  The handlers now run before the atlas-only generic wall fallback. An
  in-memory open-pit probe confirms that the authentic A31M C049 is requested
  by F0104, but the 22x10 source record was not rasterized into the current
  PC34 73x49 wall-frame aperture. The Amiga route now resolves C696 C850/C851
  against C003: C850 places native C049 at the left edge, while C851 right
  aligns and F0105 horizontally flips it. The A31M original-media test
  compares visible final-frame pixels against decoded C049 for controlled
  D3L2 and D3R2 open-pit poses. This verifies source selection and placement,
  not a same-state original-emulator frame or full Amiga viewport parity.
2026-12-08 F31 FM Towns F0104/F0105 floor-pit raster follow-up: ReDMCSB
  DUNVIEW.C selects C049 for D3L2/C850 and flipped C049 for D3R2/C851;
  COORD.C F0635 places those native 22x10 images at `(0,66)` and `(202,66)`
  inside C003. The authentic English and Japanese F31 C696 records are
  little-endian and resolve to those same anchors. The packed original-media
  M11 test opens only in-memory corridor cells as pits and routes them through
  the CSB viewport drawer with original F31 C049 pixels and C696 geometry.
  Both D3L2 and D3R2 produced 93 matching opaque source pixels, including the
  right-side F0105 flip. This closes only the bounded source placement/raster
  path; matched original-emulator frames and full FM Towns viewport/HUD parity
  remain open.
2026-12-08 F31 FM Towns D2 floor-pit raster follow-up: ReDMCSB DUNVIEW.C
  F0119/F0120 select G052 for a visible D2L/D2R pit and G058 for the hidden
  pit image; D2R uses F0105 horizontal flip. C696 C855/C857 place those
  graphics at the native D2 side-lane zones (C855 begins one pixel outside
  the left edge), so the production blitter now clips to the 224x136 viewport
  while preserving source transparency and orientation. The packed English and
  Japanese F31 tests mutate only in-memory pit bytes and compare final frame
  pixels against original G049/G052/G058, covering both sides, visibility
  states, and F0105. This verifies source raster selection and placement; it
  does not establish matched-emulator frames or complete viewport/HUD parity.
2026-12-08 F31 FM Towns center and near floor pits: a follow-up review found
  that the previous real-media D2 test supplied its own C696 callback, while
  M11's production callback admitted only G049/C850-C851. The production
  geometry now shares the same authenticated C696 decoder and accepts the
  source-selected pairs G053/G059-C856, G054/G060-C858/C860 and the existing
  D3/D2-side pairs. The renderer draws D2C visible/hidden pits and D1L/D1R
  visible/hidden pits; D1R applies F0105's horizontal flip. COORD.C F0635 type
  15 centers C856, while types 11/12 anchor C858/C860; all clip to the 224x136
  viewport. Focused geometry and original-media tests now cover those source
  records. This closes only these F31 floor-pit routes; complete viewport/HUD
  parity and matched original-emulator frame comparisons remain open.
2026-10-26 F31 FM Towns spell panel: F31's authenticated C009 panel and
champion tabs no longer depend on the unrelated DM1 PC34 M653 font receipt.
When that receipt is unavailable, Firestaff keeps the source C009 background
and suppresses spell-panel glyph drawing instead of clearing the panel or
using an unverified host font. The packed F31 real-media handoff test now
checks that C009's source border remains intact with the font receipt disabled
for both English and Japanese editions. The F31J system-font owner is still
unresolved, so its glyph parity and full viewport/HUD parity remain open.

2026-10-26 FM Towns F31 stair graphics: ReDMCSB DUNVIEW.C F0094/F0128 selects
M645 + WallSet*M647, where M647 is the 40-image wall-set stride. The shared
viewport plan had been passing the wall-set-zero stair ids unchanged; its
Towns provider now restores the active wall-set bank for M645 offsets 0..17.
Data-free index boundaries pass, and authentic English/Japanese Towns handoff
tests still pass. Frame-level comparison of F31 wall graphics and HUD remains
open.

2026-10-29 CSB Atari static HUD overlap: an original-media runtime capture showed
C232 food/water/poison material covering the middle of the dungeon while the
inventory was closed. ReDMCSB `DEFS.H:8152` declares
`F0345_INVENTORY_DrawPanel_FoodWaterPoisoned` separately from the fixed C232
direction/movement/magic controls. The static
HUD plan now contains only those six always-visible controls; the food/water
panel remains on the inventory path, which already gates it on the selected
champion. The real Atari HUD composition test and M11 prison HUD integration
pass, and a new original-media runtime capture confirms the large panel no
longer covers the viewport. This does not resolve the still-incomplete Atari
F0115 projectile/explosion and object passes, the need for an original-media
alcove encounter check, or establish pixel parity for the remaining blue/noisy
viewport appearance.

2026-10-29 CSB Atari F0128 schedule model: added a source-locked schedule for
the three D4 object-only F0115 calls followed by F0116-F0127 in traversal
order. The table includes MEDIA020's negative D4 view-square ids, ordinary
square order words, conditional zero-order alcove calls, front-door passes,
and static-only D3L2 / D3R2 edges. The live Atari presenter consumes this
schedule and now interleaves each cell's objects and creature in its source
order. It also dispatches front alcove objects after F0107 identifies a G0192
selector. ReDMCSB `DUNVIEW.C:8468-8477` owns the D4
calls, `:6434`, `:6570`, `:6717`, `:6970`, `:7121`, `:7309`, and `:7843`
contain the alcove call sites, and `:8490-8542` owns square-call traversal.
The F0128 schedule unit test and original-media Atari ST startup campaign pass.
The test route has not yet asserted a populated alcove draw or the complete
F0115 projectile/explosion passes.

2026-12-15 Atari ST floor-pit visibility: ReDMCSB DUNGEON.C F0153 sets
M554_PIT_OR_TELEPORTER_VISIBLE from the pit's 0x04 invisible flag, while
0x08 is only PIT_OPEN. DUNVIEW.C F0119/F0121/F0124 consequently selects the
normal 51..56 or invisible 57..62 Atari floor-pit records from 0x04. The
native M11 Atari F0128 path had selected its second graphic column from 0x08,
so all open pits could render with the invisible material. The selector now
uses 0x04 through the shared `csb_v1_csbwin_atari_floor_pit_material()` plan.
The focused unit matrix covers D2/D1/D0 centre and side lanes, normal versus
invisible records, `FloorPitRect` indices and mirroring. Its real-media lane
decodes the 18 selected bitmap variants from the original Atari STX and
compares every projected pixel against the original `C022E` source offsets,
including transparency and right-side mirroring. Both passed against the
local Atari ST 2.1 `GRAPHICS.DAT`. Same-pose in-game comparison against Hatari
remains open for full raster parity.

2026-10-29 CSB dungeon metadata: the source-format loader now exposes a
bounds-checked accessor for original G0261 wall-ornament selector bytes.
ReDMCSB DUNGEON.C F0173 places them after square and creature-type bytes; the
accessor reads those bytes directly from the retained, expanded DUNGEON.DAT
payload instead of copying or synthesizing them. The authentic Amiga and Atari
dungeon probes compare its result byte-for-byte with the expanded original and
pass; the Atari case reads DUNGEON.DAT from the nested 7z member in RAM.
The Atari-specific F0107 presenter consumes the G0261 accessor with authentic
G0192/G0194/G0205 source tables; F0115 now draws G0209 objects in the matching
alcove lane. Later F0115 work added the conditional alcove pass to the live
F0128 traversal and corrected its pile-shift advance gate; see the dated
2026-11-26 entries below. A real-media run that visibly reaches an alcove
with an item and a pixel comparison are still required before claiming that
route verified.


2026-11-26 CSB Atari ST alcove pile shifts: the live F0115 alcove walker
previously advanced the G0217 pile-shift index for every matching floor item,
even when the object pass found no visible G0218 alcove coordinate.
ReDMCSB DUNVIEW.C F0115 advances the index after that coordinate gate and
before blitting, so transparent/clipped sprites still consume a shift. The
Atari walker now reads the bounded source aspect/coordinate tables and advances
only when the source Y-coordinate is nonzero. The focused F0115 helper owns the
G0217 advance/wrap rule and covers absent coordinates, visible coordinates,
and wraparound. This correction and the live conditional alcove pass have not
yet been exercised with an original-media alcove encounter or pixel
comparison, so the route remains partial.

2026-11-26 CSB Atari F0115 status reconciliation: earlier viewport backlog
paragraphs that say ordinary objects/creatures/projectiles/explosions are absent
predate the live F0128 integration and are stale as a current inventory.
`m11_csb_atari_st_draw_scheduled_cell` now dispatches source-ordered object,
creature, projectile, explosion, and deferred Fluxcage passes, and
`m11_csb_atari_st_draw_alcove_objects` handles the conditional zero-order
alcove pass. ReDMCSB `DUNVIEW.C:F0115` remains the behavior reference. This
establishes implementation presence only: the stock Atari campaign has no live
C14 projectile scenario, no suitable ordinary explosion encounter has been
asserted, and no original-media populated-alcove pixel capture verifies the
visible results. Keep these gameplay and visual-parity claims partial; update
older inventory notes with their subsequent dated corrections rather than
using them as statements of current code state.

2026-12-07 CSB Atari original-media alcove runtime: the real Utility
`MINI.DAT` contains map 7's D1C wall at (16,13), whose explicit sensor selects
G0192 ornament 3 and whose source chain contains three cell-2 weapons. The
original-media M12/M11 handoff test now positions the party at (16,14) facing
north, runs the live F0107-to-zero-order-F0115 route, and checks the resulting
G0209-selected GRAPHICS.DAT graphic, C10 transparency, alcove-lane receipt, and
visible destination change. It then removes those three Things from the
original candidate map chain and confirms their final-frame pixels disappear.
It also clicks the source G0205 C05 rectangle's center and verifies a one-pixel
outside click is ignored, using the map's original G0194 coordinate set.
The focused test and `csb_v1_atari_st_m12_m11_real_media_handoff` CTest pass
against the local original Atari package. This verifies one authentic utility
alcove encounter, its runtime draw path, and one live C05 hit target; it is not
a stock-executable paired pixel comparison, a natural campaign route, or
parity evidence for other Atari alcoves/platforms. Those comparisons and the
still-open C14 projectile and ordinary-explosion encounters remain outstanding.

2026-12-07 CSB Atari selected wall-ornament failure handling: the F0107
presenter now rejects a candidate F0128 frame when its selected native
GRAPHICS.DAT ornament is missing, unloaded, has no pixels, or has an empty
source extent. Previously those selected-material failures were reported as
successful no-ops, allowing a wall to commit without its selected torch,
alcove, or inscription bitmap. ReDMCSB `DUNVIEW.C:3575-3589` selects the
native bitmap and platform coordinate set; `DUNVIEW.C:3922` draws the selected
bitmap into the candidate viewport. Debug output identifies the rejected
graphic, ornament ordinal, and view. The authentic Utility D1C alcove test
remains the positive original-media control; the Atari handoff, F0115
cell-order, and F0128 cell-schedule tests pass. The original-media D1C
integration test also forces the selected ornament-3 graphic through the
rejected-material gate and confirms the candidate frame is discarded. No
paired stock-executable pixel comparison was added, and this result covers
the selected-ornament failure contract, not all CSB ornament parity.

2026-12-08 CSB Atari ordinary campaign combat route: the registered
`csb_v1_atari_stx_native_cli_boot` integration test now passes locally against
the original Atari ST 7z campaign. After the deterministic title handoff, its
ordinary CLI movement route recruits two source C127 champions, presses the
authentic button door, takes the stair to map 1 at `(18,4)`, and waits for live
campaign time. The test requires the F0195 handoff to admit 12 original C04
groups, then requires `--debug` to report both `type=monster-moved` and a
`target=champion index=` health change. This proves an ordinary Atari campaign
path into monster movement and monster-to-champion damage; it does not prove
player-initiated damage in that natural encounter, broad combat parity, save
roundtrip, or viewport pixel parity. The separate authentic C04 pointer test
now confirms a PUNCH through M11 pointer input reduces original campaign C04
health from 411 to 399 after the source group has remained active through its
monster-combat ticks. It uses an adjacent controlled party pose and does not
prove damage parity for other actions, creatures, encounters, or platforms.

2026-12-08 CSB Atari original DB9 container frame receipt: the authentic Utility
Disk `MINI.DAT` map 4 container at `(22,14)` is now resumed from the known
original save hash and rendered from its Atari ObjectInfo -> G0237 -> G0209
mapping. The live M11 frame receipt must select the corresponding native
G0209 graphic and dimensions; unlinking the original Thing must change pixels
inside its reported destination rectangle. This adds one real-media DB9
container route beside the existing DB5 and alcove receipts. It validates
source asset selection and live-frame participation, not pixel-for-pixel parity
with the stock Atari executable or all container classes and viewing cells.

2026-12-09 CSB Atari original DB6/DB7/DB10 source-pixel receipts: Utility Disk
`MINI.DAT` map 5 `(25,11)` contains DB7 Thing `0x1c02` behind a leading
record; map 6 `(15,22)` contains `0xd82a -> 0x145b -> 0x182b`; and map 6
`(23,9)` contains a DB10 bones chain ending in `0x284a`. The M11 test checks
each original chain, F0141 ObjectInfo -> Atari G0237 aspect -> G0209 graphic
selection, then isolates the target in its disposable dungeon copy so the
source-raster check is independent of preceding pile members. It derives the
matching G0218 cell and G0217/G0223 first-item offset, applies the native
scale, flip, Atari palette and C10 transparency, and compares every opaque
source pixel with the live D1C frame. The original target is then unlinked and
the frame is checked for change. This proves native source-pixel parity for
these three Utility-disk instances; it is not a paired capture from the stock
Atari executable and does not cover every object, pile ordering or view cell.

2026-12-08 CSB Atari original DB8 potion pile: the authentic Utility Disk
`MINI.DAT` map 0 cell `(12,30)` contains a leading non-potion record followed
by DB8 Things `0x200a -> 0x200b`. The original-media M11 integration test
resumes this cell from `(13,30)` facing west, checks both F0141 ObjectInfo 21
-> Atari G0237 aspect 68 -> G0209 native graphic selections, and requires the
remaining potion's decoded source pixels to match the live framebuffer after
the first unlink. It also checks that the frame changes after each potion is
unlinked in sequence. This adds an authentic same-cell two-item pile receipt
with source-pixel evidence; it does not claim stock-executable pixel matching
or general DB8 visibility parity.

2026-12-08 CSB C7 visibility and last-seen target: both C7 attack entry and
target refresh now use ReDMCSB `GROUP.C:F0209`'s
`F0200_GROUP_GetDistanceToVisibleParty` result. The target path therefore
retains the active group's last-seen coordinates while the party is not visible
instead of retargeting any party on the same row or column. The visibility
probe initializes active-group state only when that group has no state yet, so
probing an existing group does not reset its prior-square or home coordinates.
Regression coverage includes a back-facing party, an adjacent visible attack,
party-facing approach, blocked movement, teleporter rotation, and pit follow-up.
The focused C37 runtime suite passes. This closes target refresh and attack
entry; edition-specific timing and full original-media creature-path
comparison remain open.

2026-12-08 CSB C7 stored-target movement now derives its F0228 primary and
secondary directions from the visible party or last-seen target, then probes
F0202 in source order: primary, RNG-gated secondary, opposite secondary, and
RNG-gated opposite primary. The hidden-target regression blocks the direct
east route and verifies the open south fallback while retaining the stored
target. The existing movement, teleporter, and square-consequence handlers
continue to own a selected step. Visible pursuit halves MovementTicks and C37
requeues use the source `max(1, M004_RANDOM(4) + MovementTicks - 1)` delay. The
focused C37 runtime suite checks visible-run and hidden-walk timing. Source RNG
parity in other C37 paths and original-media creature-path comparison remain
open.

2026-12-08 CSB C7 archenemy fallback now follows ReDMCSB `GROUP.C:F0203-F0204`
after ordinary F0202 probes fail: it retains per-direction Fluxcage receipts,
rejects a Fluxcage on the skipped square, checks the landing square through
F0202, and executes the two-square move with the normal group consequence,
active-state, and movement-sound handoff. The C37 runtime regression confirms
Lord Chaos skips a blocked first square, lands two squares away, requests the
buzz cue, and requeues from the landing square. Visible C7 pursuits now halve
MovementTicks and schedule C37 with `max(1, M004_RANDOM(4) + MovementTicks -
1)`; the mixed generator/combat regression checks the shorter source cadence.
Full source RNG ordering and original-media creature-path comparison remain
open.

2026-12-08 CSB C7 F0204 Fluxcage route: added a runtime regression with a live
C050 on the primary skipped square, blocked ordinary side steps, a hidden
stored target, and an open second-square landing in the secondary direction.
It verifies that the Fluxcage count enables the source-ordered alternate
double-step, with landing coordinates, buzz, and active-group state. This
complements the wall-blocked double-step case; full original-media creature
path comparison remains open.

2026-12-08 CSB Atari F0115 C14 live projectile raster: the real-media test
now boots the original Atari STX, loads its authentic C558/M613 graphics and
palette, and drives the production F0115 renderer with one controlled
in-memory C14 fireball linked through an original-layout map chain. The live
frame matches the raster derived from the admitted native source graphic
(159 nontransparent pixels). A negative control leaves a stale runtime
projectile but unlinks its C14 record and confirms that no framebuffer pixel
changes. This covers live source-chain admission and one C15 C10 fireball
projection with original media; the stock Atari campaign has no suitable
ordinary C14 encounter, so a natural encounter and stock-executable paired
pixel comparison remain open.

2026-12-08 CSB Atari F0115 C15 live explosion rasters: the original-media test
now supplies controlled C000 and C100 records through the map's C15 thing
chain, binds each to the admitted runtime explosion, and invokes the production
F0115 renderer. C000 uses the original M614/G0211 fireball graphic and matches
121 nontransparent samples; C100 rebirth step one uses authenticated C558
G0210 lightning aspect 3, the M613/G0228 depth projection, and original
graphic 326, matching 28 samples. For each draw the test derives vertical and
horizontal flips from an independent copy of the source G0349 seed and checks
the live runtime seed after rendering. Detached-C15 negative cases retain a
stale runtime explosion and verify zero changed pixels and no G0349
consumption. This covers two controlled C15 effects with original media; a
natural campaign explosion and stock-executable paired pixel comparison
remain open.

## CSB F0349 and Amiga pit verification gaps (2026-12-09)

- The Atari F0349 real-media test uses an in-memory clone of the original
  leader champion as a second inventory owner because the authentic Atari
  Utility MINI.DAT starts with only the leader. A natural multi-champion save
  and pickup-to-mouth sequence remain unverified.
- A natural F31 campaign encounter with a charged C009 waterskin or a
  nonzero-power C13 potion remains unverified. Controlled F31 dungeon-pool
  tests now cover their effects and the 900 mana cap. The local Japanese
  campaign save has no charged C009 waterskin.
- D0R/C863 Amiga floor-pit pixels and C696 geometry pass through the shared
  production viewport core with original graphics. The final M11 aperture is
  occluded by the C013 movement panel, so the latest M11 F0128 frame now also
  records requested and accepted Amiga graphic/zone pairs in a compact route
  receipt. A31M and A35M original-media tests assert the exact D0R/C863
  visible and hidden routes. This verifies callback routing and C696 geometry,
  but does not establish an unobscured final-pixel comparison or full Amiga
  viewport parity.

## CSB F0171 random wall ornaments (2026-12-09)

- The live F0107 wall-aspect callback now follows ReDMCSB `DUNGEON.C` F0171
  raw wall-side permission flags, computes the face-specific local ordinal,
  and resolves that ordinal through the current map's G0261 table before
  selecting a global M615 graphic. Ordered F0172 sensor overrides remain
  face-specific. The previous un-faced fallback resolver is no longer wired
  into the production CSB viewport.
- The focused source test checks an allowed east-facing ornament, rejects the
  opposite face, rejects a clear permission bit, and verifies that a matching
  F0172 sensor with ordinal zero suppresses F0171's random result. The
  inscription unit test, phase-3 viewport test, and A31M/A35M original-ADF
  boot tests pass.
  Paired stock-game D3/D2/D1 Champion Mirror side-view screenshots, the
  next left sidestep, a left-side near mirror after turning and the next
  forward step and the next front-wall mirror pose now match Hatari after
  selecting ST20/ST21's M615 base at C121 and using F0107's native D1
  bitmaps without a derived palette. Other wall ornaments,
  wall sets, interactions and complete CSB ornament parity remain open. The
  Atari G0205, G0194, G0198, G0199, G0206 and G0207 match original C558
  after palette index normalization; visible placement at other ornaments
  and depths still needs emulator comparison.

## CSB Amiga D1C Champion Mirror (2026-12-09)

- The live `csb_v1_wall_aspect_inscription_ordinal_callback` returned before
  checking D1C's F0172 sensor. That hid ordinary front-wall ornaments along
  with the unreadable M615 plaque. The D1C exception now applies only when an
  authenticated readable inscription receipt exists; other wall-face sensor
  ordinals continue through the source-backed G0261 resolver.
- The A31M original-media M12/M11 test uses map 0's actual C127 sensor at
  `(10,7)`, G0261 mirror selector 43 and controlled party pose `(10,8,north)`.
  It verifies the D1C ordinal, live M615 graphic 346 and nonzero pixel changes
  inside Amiga C696 zone 1093; a memory-only zero-ordinal control confirms
  that the mirror pixels disappear. The archive data remains untouched.
- This establishes the authentic Amiga renderer's source and geometry route;
  a matched stock-game capture and full Amiga mirror/HUD parity remain open.

## CSB Atari F0115 natural monster projectile (2026-12-09)

- ReDMCSB `GROUP.C` F0207 passes a C15 explosion pseudo-Thing to F0212 for
  monster magic. The live runtime can retain an active creature projectile
  while its imported C14 mirror still has stale free-slot bytes and is absent
  from the raw square chain. Atari F0115 now uses that live runtime owner and
  subtype to resolve the same F0142 C15 selector; other projectiles still
  require their authenticated raw C14 chain and slot data.
- The real-media Atari test launches a natural projectile from a C04 in the
  original Utility MINI.DAT, then compares the production raster against the
  selected original M613 bitmap and C558 plan. The native source image matched
  all 19 nontransparent pixels, and disabling the runtime C14 suppresses the
  draw. This verifies one natural poison bolt; other magical subtypes and a
  paired stock-executable screenshot remain open.

## CSB projectile impact G0349 parity (2026-12-09)

- The C48/C49 runtime now applies `COMBAT_ACTION_APPLY_DAMAGE_CHAMPION` to the
  living champion occupying the impacted party cell, skips dead roster entries,
  and queues F0321 damage/wounds through the normal tick path. The C49 fixture
  confirms empty-cell misses, roster/cell reordering with a dead champion, HP
  damage, `MaximumDamageReceived`, and the C12 HUD hide event. Natural
  C04-to-party C49 impacts now reach the source F0216 callback and apply
  damage in a synthetic Red Dragon integration fixture. Original-media hit
  damage parity, original-media poison behavior, and death side effects remain
  unverified. Synthetic F0217 coverage now verifies both champion-poison
  outcomes and the C75 continuation after a Swamp Slime SLIME C14 hit.
- ReDMCSB `PROJEXPL.C` F0216/F0217 consumes shared `BASE.C` G0349 for eligible
  projectile impacts. The natural C04-owned C14 route now reconstructs the
  encoded spell Thing from its validated subtype and binds a one-entry raw C14
  projection to the dispatched C48/C49 event before calling F0216. The adapter
  selects source branches by variant: Atari ST/F20E/F20J use the older branch;
  Amiga 3.1/3.5 use MEDIA722; FM Towns uses MEDIA720's poison-bolt return with
  the older lightning formula. The persistent seed is committed
  after F0219 and its damage side effects. Swamp Slime launches the source
  `SLIME` pseudo-Thing (`0xFF81`), not `POISON_BOLT`; synthetic C04/C49 coverage
  now checks the F0216 slime poison roll and F0217's conditional M005(2) before
  F0322/C75. The source callback is limited to
  known magical C04 spell subtypes, so C04 DSA object throws and launcher
  projectiles retain the existing path until their C05 ownership can be
  byte-authenticated.
- Synthetic tests verify free flight consumes no F0216 draws, the FM Towns
  lightning formula and G0349 order against an independent oracle, both
  MEDIA720 and F20E poison-bolt returns, and rejection of an unbound C48/C49
event index. The synthetic Red Dragon fixture carries a natural C04 fireball
through C48 into the party square, then dispatches C49 to exercise the runtime
F0216 callback, damage application, and persistent G0349 advancement. The
Swamp Slime fixture verifies both poison-chance outcomes and the scheduled C75
continuation. The existing source-phase test and C48/C49 damage regression
pass. The original Atari Utility `MINI.DAT` was subsequently found in the
user's local original-media archive and is exercised by the real-media test
below. Death side effects, exact source-formula parity for this natural hit,
and cross-platform gameplay remain unverified.

## CSB Atari original-media C14 hit integration (2026-12-09)

- The real-media Atari campaign test advances a source-owned Swamp Slime
  `SLIME` C14 (`0xFF81`) from the original Utility `MINI.DAT` and confirms the
  party hit on that projectile's dispatched C49 event. To make the authentic
  projectile lane intersect the leader, the controlled fixture places the
  leader in cell 0 and resets health and poison before impact. The verified run
  hit after 82 source ticks: HP 602 to 598, poison dose unchanged at 0, and
  persistent G0349 changed from `eb1665fa` to `6ad16590`. The preceding test
  also verifies the live C14 raster against the selected native M613 graphic.
- The controlled hit now removes the selected group's unrelated AI events after
  launch and requires C49 to be the only dispatch on the impact tick. It captures
  the projectile, existing wounds, and G0349 immediately before that tick. An
  independent MEDIA029 oracle checks the resulting G0349 state using F0216's
  SLIME draws, F0313's head and torso rolls and wound penalties, F0321's wound
  check, and F0217's poison roll. The bounded attack excludes further wound
  rolls under Atari's F0307 behavior. A missed poison roll must leave poison
  unchanged. This check covers the isolated source path, not a stock-game replay.
- Correction: an earlier 240-tick result (HP 602 to 559, poison 0 to 15) was
  caused by a C38 Swamp Slime melee event, not by a C14/C49 projectile impact.
  The test proves this controlled original-media projectile hit but does not
  compare F0216/F0217 damage with a paired stock-game run,
  cover death side effects, or establish parity for other projectile types and
  platforms.

## CSB F0213 immediate projectile explosion damage (2026-12-10)

- CSB fireball/lightning C15 creation now resolves F0213's initial blast
  immediately when the runtime has an authenticated CSB G0349 state and a
  valid real-format explosion square. Party damage is processed before group
  damage; group fire resistance comes from G0243 `Resistances[7:4]` via
  `M060_FIRE_RESISTANCE`; `Properties[15:12]` supplies M059 wariness.
  Nonmaterial quartering follows the shared F0213 helper. The F0213 mutation is
  transactional across the profile and raw dungeon bytes. The creation path
  also requests the source explosion sound using the platform-specific weak,
  strong, or spell sound ordinal.
- The C25 target lookup now follows ReDMCSB F0175 through non-group Things
  until it finds a C04 group, rather than assuming the group is first in the
  square's Thing chain.
- The following C25 still consumes its independent AoE RNG value and handles
  door destruction, but an explosion receipt prevents it from applying the
  initial party/group blast twice. C25 commits the shared G0349 state after its
  remaining attack processing.
- `test_csb_v1_runtime_tick_accumulator` checks a natural CSB C04 fireball
  through C49, verifies immediate F0213 damage, receipt creation, and one
  platform-correct creation sound, then confirms the next C25 does not
  duplicate damage or replay the sound. It also checks a C04 behind a C14 in
  the Thing chain and distinguishes the fire and poison resistance nibbles. A
  C19 Materializer fixture verifies nonmaterial quartering and fire resistance
  through the live C49→C15 creation path. A separate direct F0213 arithmetic
  test checks exact RNG use and the corrected resistance source field.
  A lethal C02 Giggler C49 fixture also confirms F0213 removes the group and
  emits only the explosion sound: its missing `DROP_FIXED_POSSESSIONS`
  attribute prevents the F0190 death path from materializing fixed drops or
  requesting F0186's drop sound. Creatures with the attribute retain the
  existing fixed-drop path. The focused CSB runtime suite covers the fixed-drop and C19 cases; the shared
  F0213 arithmetic test independently checks exact RNG and resistance math.
- The authentic CSB FM Towns startup test passed against the local retail
  archive and reached the original MINI.DAT dungeon handoff, including three
  presentation-mode captures. This is startup/presentation evidence, not an
  original-media combat encounter. Original-media F0213 damage/RNG comparison,
  a matched stock-game run, other death-side-effect parity beyond this
  fixed-possession guard, and original-media nonmaterial damage/RNG comparison remain open.

## CSB C05 launcher projectile F0216 (2026-12-10)

- C49 launcher projectiles associated with an ordinary C05 weapon now enter
  F0216 when the association resolves to an in-bounds weapon record in the
  loaded CSB `DUNGEON.DAT`. The source adapter derives the weapon type from the
  authenticated C05 record, resolves its F0158 kinetic energy and F0140
  weight, and rejects invalid records before consuming G0349. Existing C15
  launcher associations continue to use their separate subtype validation.
- `test_csb_v1_runtime_tick_accumulator` checks the source F0216 calculation
  against an independent G0349 oracle, rejects a weapon index outside the
  loaded table without advancing RNG, and drives a C05 launcher projectile
  through C49 into the party to verify champion damage and shared G0349
  advancement. Its C05 oracle covers representative Atari ST MEDIA029, Amiga
  MEDIA722, and FM Towns MEDIA720/029 weight branches. The focused CSB runtime
  suite passes 1,165 assertions.
- The C05 checks use a synthetic dungeon fixture with original-format Thing
  records. A matched stock-game C05 combat comparison, an original-media C05
  combat encounter, and platform-specific live combat parity remain open.
  The local original Atari ST 2.1 `MINI.DAT` and FM Towns F31 saves currently
  provide no identified natural C05 encounter; do not treat a controlled
  fixture as original-media combat evidence.
# F31 FM Towns object full-raster comparison

The FM Towns F0115 object path now applies the authenticated F31 depth buckets,
C2500 placement, F0129 shrink sampling and C10 transparency to original native
G0209 sprites and selects the authenticated OBJ2/OBJ3 map from the F31 CHTWE or
CHTWJ executable by source depth. See `DONE-csb.md` (2026-12-09). Remaining:
the F31 C2500 object lane now resolves through the retained authenticated C696
layout and COORD.C F0635. Its callback receives the C003 viewport pointer, so
the C696-local origin must not receive the outer screen offset a second time.
The English/Japanese MINI.DAT potion test checks the fixed D1 graphic, source
scale, and exact F31 screen rectangle as well as the decoded raster, palette,
transparency, and flip. Still compare a full original F31 frame against a
trusted emulator/reference frame, especially overlapping object piles, before
claiming complete raster parity.

## Atari ST ENTRANCE.C wait-page handoff (2026-12-14)

The Atari ST ANIM.C final-VBlank handoff enters the F0441/F0439 Prison
entrance wait page. The renderer decodes GRAPHICS.DAT C004/C002/C003, draws
F0797's C255/F0128 aperture, and maps Enter Dungeon to COMMAND.C G0445's C200
rectangle. C004 decodes to 320x200 and both C002/C003 to 128x161 in the
installed ST 2.x package. C201 (Resume) loads the quicksave, see
`DONE-csb.md`.

`ENTRANCE.C:F0438/F0807` and `COORD.C` specify G2349=2 pixels per opening
composition and wait two 50 Hz VBlanks before publishing each composite.
`ENTRANCE.C:F0442` emits the switch cue and delays 20 source ticks before the
first door composite; M11 now preserves the closed page through those ticks.
The current ST20/ST21 scheduler uses a calibrated 160 ms after the first
visible door step, based on the original-STX Hatari step-start interval;
its other startup phases retain 20 ms VBlank steps. The real-media regression
passes through the opening-to-runtime state handoff. This verifies state
progression, not each Atari planar source slice or rendered animation frame.
The decoded
C004/C002/C003 assets now enter the M11 cache once and are reused on later
draws; the repeated-draw real-media regression also passes under Valgrind with
no memory errors. Closed-door pixels and the C200 click route are covered by
the same regression. A separate 4,000-frame debug boot probe reaches the
stable wait page. Remaining work:
compare closed and intermediate door frames against Hatari at the same state,
then compare the first post-door C232/F0128 runtime frame. ReDMCSB references:
`STARTUP2.C`, `ANIM.C`, `ENTRANCE.C:F0441/F0439/F0438/F0807/F0797`,
`COORD.C:G2349`, and `COMMAND.C:G0445`.

## Atari ST C232 champion identity text (2026-12-15)

ReDMCSB `CHAMDRAW.C:F0292` writes each living champion's name in the C232
status strip at `index * 69 + 1, y=5`, using gold for the leader and lightest
gray for the others. When that champion's inventory is open, it writes name
and title at viewport `(3,7)` and inserts the source six-pixel gap unless the
title begins with `,`, `;`, or `-`. M11 now draws those strings from the bound
M653 font after the live F0292 panel pass, so the C232 background painter
cannot erase them. The real Atari MINI.DAT integration test checks both
status-name pixels and the selected champion's inventory name/title pixels.
It also excludes those dynamic name rows from its C232 static-material check.
This closes the name/title text slice. The selected living champion's
inventory portrait is covered below; dead-champion presentation and complete
F0292 state parity remain open. Same-pose Hatari comparison remains necessary
for full raster parity.

2026-12-15 Atari ST C232 inventory portrait: ReDMCSB `CHAMDRAW.C:F0292` calls
`PANEL.C:F0354` for the inventory champion; F0354 copies the opaque 32x29
`M516_CHAMPIONS[].Portrait` to `(championOrdinal*69+7, 0)`. Atari portrait data
is retained from C026, so the M11 runtime uses the selected champion's
validated C026 atlas index and source-decoded C026 crop after the C232 status
box pass. The authentic Atari MINI.DAT inventory test compares all 928 pixels
against that independently decoded crop. This closes the selected living
champion portrait slice; dead portraits, all-champion variants, and same-pose
Hatari comparison remain open.

F0115's G0217 object-pile shift row now includes absolute-cell parity as
specified by ReDMCSB. The English/Japanese source-crop tests cover a single
D1 potion. Compare overlapping piles and other cells against a captured
original frame to verify the remaining raster behavior.

2026-12-14 Atari ST dungeon palette selection: ReDMCSB `PANEL.C:F0337`
selects the map's brightest palette when difficulty is zero; otherwise it
adds `PARTY_INFO.MagicalLightAmount` to the five strongest hand-torch
contributions weighted 64/32/16/8/4. The Atari renderer previously required an
unrelated CSBWin body-summary tail, substituted its character-tail brightness
for magical light, and consumed only four torch slots. It now uses the live
party record and C232's source palette/light tables; the layout selector has
coverage where the fifth torch changes the selected row. Retest the original
Atari runtime frame against a same-state Hatari capture to confirm full
displayed-color parity.

Atari ST presentation also had a separate palette override: the final M11
presenter applied a stale PC3.4 CSB special palette over the native ST palette
installed by `ANIM.C`, `ENTRANCE.C`, or the Atari F0128 renderer. The original
Hatari entrance capture has six grayscale viewport colors; the older Firestaff
capture instead showed saturated blue pixels. `M11_GameView_GetPresentationSpecialPalette`
now declines PC3.4 special palettes for ST20/ST21 profiles, and the original
Atari launcher integration asserts that title and entrance frames keep their
source palette. The focused real-media launcher test passes. Capture the same
original and Firestaff entrance frame again to confirm the displayed colors,
then compare the first live Atari dungeon frame against Hatari.
## Atari floor drops (2026-12-15)

The Atari viewport now routes held-object clicks in the four G0462 pile
boxes to the CSB runtime. F0374 determines the square and cell, and the
runtime updates the original thing chain and processes floor sensors and
object consequences. The real MINI.DAT regression checks a controlled
pickup and viewport drop with an original object. Natural walking routes,
alcove drops and full platform parity remain open.
## Vi Altar and Atari alcoves (2026-12-15)

The Atari front-wall renderer now publishes its alcove and Vi Altar
classification for held-object clicks. F0374 places the object in the front
square and schedules C13 for champion bones at the altar. The CSB runtime
dispatches F0255 steps 2, 1 and 0, including the rebirth effect, matching
bones removal and champion restoration. A source-shaped runtime fixture covers
the complete cycle. The Atari real-data HUD regression also passes. A natural
walk to an altar and a rendered altar click remain to be verified. The
renderer now publishes the visible alcove object rectangle for pickup, and
the runtime test checks ordinary alcove pickup and replacement as well.

The Atari MINI.DAT regression now also walks from its saved pose through
connected corridor squares using M11 turn and forward commands, then clicks
the rendered floor object and drops it through the viewport. It uses no
position writes for that route. This covers one reachable object on the
saved level. The Atari MINI route now also walks to the visible Vi Altar,
places an original object through its rendered click bounds, and picks up
the same object. The natural champion rebirth route remains unverified.

Atari S20/S21 F0292 leaves the unused portion of the dead champion's C008
name area intact. The renderer now preserves those pixels and draws only
the name glyphs over C008. The real-media HUD test compares the full box
against the decoded original graphic and the glyph overlay.

Atari ANIM.C opcode 9 resets the VBlank baseline used by opcode 11. Both
the trace and frame replay now use that relative deadline; a regression
checks successive resets and the accumulated wait count.

Atari CSB PSG playback now keeps the MFP Timer A rate as a ratio when
resampling. ReDMCSB `SOUND.C` uses 2.4576 MHz divided by four and the
timer period. Tests check the duration and sample boundaries for periods
112 and 145, as well as rejection of a period outside the byte register.

F31 startup now bypasses the Atari-only entrance presenter. English and
Japanese original-media handoff tests check the closed entrance and the
status panels after entering the dungeon.

Amiga entrance composition now resolves C002/C003 placement from each
edition's C696 C430/C431 zones. The A31M and A35E original-media handoffs
check native image sizes and pixel placement. Matched original animation
captures are still needed for full opening-frame parity.


## CSB source frame and Japanese scroll follow-up (2026-12-16)

- Verify Atari F0002's inner VBlank and input wait cadence against the
  original. The F0128 page and RNG are now owned by the runtime tick;
  this does not establish exact source-loop timing.
- F31 Japanese ordinary scrolls contain high-bit text. The retail archive
  does not include FMT_FNT.ROM; verify the F0340/F0644 glyph raster with
  an authenticated font source. The two ASCII scrolls are special
  MAGICMAP and CREANAME routes.

The Atari F0339 object indicator now uses the native C018/C019 graphics at
(83,57), independently of the eye button. Original-media tests check both
transparent states. Full inventory parity remains unverified.

Atari F0342/F0335 now draw the native object icon and supported object names.
Other object types, their attributes and weight remain open. F31 uses the
native champion attribute for the action hatch; complete display parity still
needs matched original captures. Amiga A35M Quit and credits right-click are
covered by original-media pointer checks.

The Atari F0335/F0336 continuation uses the source name and attribute/weight
origins. F31 English food inspection now uses native panel material and text;
Japanese food descriptions and other object types remain open.

Native inventory detail coverage now includes Atari burnt-out torches and
potion power glyphs, and English FM Towns food, water and potion inspection.
Verify Japanese inspection text against a verified font source and compare
same-state original frames for the remaining platform presentation paths.

Atari F0342 coverage now includes waterskin charge and compass direction.
FM Towns C019 is independent of the description text. Japanese object text
still needs a verified font source.

Amiga language selection now switches the authenticated dungeon and binds the
localized M564/C699/C700 tables. Remaining UI consumers need source checks.
F31J saved-campaign coverage does not establish a natural nonempty chest route.

- Verify F31 Japanese skills/statistics text and recent skill upgrade colors against native output.

- Verify all Amiga consumers of the selected C700 text, including localized statistics and spell names.

## Native champion and Amiga object checks

Compare champion revival and scaled floor objects against matching interactive
captures. The source and pixel fixtures do not establish full visual parity.

Verify the complete FM Towns startup and dungeon handoff with a clean build
and matching original media. The incremental Mac probe only covers the FTL,
title and switch phases.

## Native field and language follow-up

Compare party-square explosion and field pixels against matched original
frames. Verify the complete FM Towns SWITCHTW language and Game/Utility
pointer sequence on the original bilingual media. Source fixtures and the
language rebind probe do not establish full interactive parity.

Verify native fluxcage pixels at other distances and compare the FM Towns
utility Undo pointer sequence against an original session. Original Japanese
HUD font pixels and mixed-width names still need a matching ROM capture.

Verify F31J status names against matching ROM output, including mixed
single and double byte names.

Compare D0 field, projectile and explosion interleaving against matching
original frames. The native source order is covered by synthetic tests.
Extend D0 side teleporter fields to scenes with dynamic effects and ceiling
pits, then compare matching original frames.
Run the updated F31 action icon final-pixel test against original media.

## CSB FM Towns full handoff verification

Resolve the remaining F31 handoff fixture failures. The CDDA check passes
when the original CUE/BIN is present alongside the extracted files. The
targeted rest-view checks pass in English and Japanese. Verify the complete suite and compare
interactive frames before claiming full visual parity.

A35M startup language persistence is implemented in Firestaff's local
settings. See the startup-language note in docs/csb.

## CSB Atari HUD verification

Resolve the remaining source-backed F0292 and palette test failures in the
original-media HUD baseline. The live portrait checks now pass.

The A33 handoff passes with the matching Swedish catalog and the corrected
loose-graphics rollback fixture.

## PC I34 startup source scope

ReDMCSB identifies I34E/I34M as Dungeon Master for PC 3.4, not a
Chaos Strikes Back PC edition (Documentation/Readme.htm). COMPILE.H
assigns DM.EXE to C02 and FIRES to C03. STARTUP2.C excludes I34 from
the F0437 title call and proceeds directly to F0435 LoadGame. LOADSAVE.C
sets the I34 dungeon ID to DM. The 60/20/20/2 compatibility sequence
comes from TITLE.C's A31E/A35E branch and has no verified I34 timing
claim. DM.C launches the selected video executable with IBMIO and FIRES;
it does not call the separately compiled ANIM executable.

Native PC startup parity remains unverified. Establish the intended
product and inspect its original launcher/video data before replacing the
compatibility sequence. No CSB PC I34 media or source route has been
identified in ReDMCSB.

## FM Towns credits timing verification

F31 credits use a separate nominal 60 Hz video clock following
ReDMCSB `ENTRANCE.C` F0442, `BASE.C` F0022 and F0693/VSYNC.
The source does not establish that VSYNC and Timer A are the same clock.
Compare the precise video cadence with a matching hardware or emulator trace
before claiming cycle-exact timing.

## Native presentation follow-up, 2026-12-19

- Complete matched-state original captures for Amiga and Atari viewport/HUD
  composition and verify physical high-DPI presentation.
- Run the F31 real-media handoff regression with original FM Towns media
  and compare the corrected wall and caster regions against a matched capture.
- F31J file-choice dialogs support display and cancellation. File transfers and
  savegame work remain deferred.

## CSB Amiga message scrolling

Compare simultaneous source text requests against matched original captures.
The native C015 raster and 50 Hz scroll now run independently of repaint,
with source waits accounted for in the host clock. Synchronous waits can
advance the stored raster before intermediate frames are presented.
See `parity-evidence/csb-amiga-c015-scroll-20261219.md`.

## CSB Atari C015 scrolling

Compare the native message raster against matched Atari captures. During
synchronous source waits the stored raster can advance before intermediate
host frames are presented. One original Hatari C02 message area matches
the source model at VBlank 18, while the current native capture matches
the initial bitmap three scanlines lower; both are exact 8,960-pixel RGB
matches to those modeled stages. Verify synchronized presentation timing,
later expiration and other interrupt owners.
An isolated 48-frame presentation-queue prototype passed a source-model
unit check but showed a cleared C015 region through `wait12` in the
original-STX entrance probe, where the existing `wait1` intermediate
stage had passed. It was removed pending a measurement of prepaid waits
and host VBlank ownership at the message boundary.
The later trace found that fast boot probes do not drive C015's host VBlank;
the normal SDL loop consumed all 14 prepaid waits. Normal SDL now presents
a cached intermediate C015 stage that matches original-STX Hatari at all
8,960 pixels. Boot probes retain their exact logical raster checks. Compare
other text events and the complete 50 Hz wall-clock cadence; the bounded
48-frame cache can skip late presentation stages in unusually long bursts.
Check the roughly 219 KiB inline receipt increase on other targets and verify long
live message bursts retain acceptable memory and presentation behavior.
See `parity-evidence/csb-atari-c015-scroll-20261219.md`.

## Atari intro presentation cadence

The indexed decoder comparison covers original raster and palette at each
source VBL. Verify actual SDL presentation timing against the source 50 Hz
clock on supported displays and refresh rates.

The ST 2.1 SWOOSH.IMG prelude uses the existing PAL timing policy. Establish
an explicit source-frequency policy for US TOS 60 Hz and compare physical
audio and presentation timing before claiming full startup parity.

## CSB fake-wall and timing capture follow-up

Compare Atari closed-fake-wall ornaments and Amiga gameplay cadence with
matching original captures. The source checks and synthetic regression tests
cover routing and idle timing, and leave interactive presentation unverified.

Compare the Atari food/water panel against matching original raster.

## CSB FM Towns resume and Amiga end sequence

The missing- and damaged-save F31E/J dialogs and the Amiga
F1226-to-APPB host handoff are implemented. Compare the dialogs and the
Amiga restart against matched original interactive captures. A31E retains
the final image; A31M/A35M and A35E return to APPB.

## CSB Atari title follow-up

Compare the ST20/ST21 title zoom and intermediate fades with matching
Hatari frames. The initial palette, CPU-dependent bitmap preparation and
separate FTL boot logo remain unverified.


## CSB zero-damage wake-up follow-up

Compare the zero-damage and positive-damage wake transitions against matched
original interactive captures. The source and synthetic regression cover the
return boundary without claiming full visual or timing parity.

## CSB FM Towns multiline DSA text

Verify F31E/J multiline message raster and scrolling against matching
original captures. The DSA transaction and row publication have a
data-free regression test.

## CSB F31E message raster comparison

Compare the source-owned C015 output with matching original captures.
The focused synthetic tests cover scroll ordering and expiry.

## CSB FM Towns entrance pointer presentation

Compare native menu hover and click behavior with matching original
captures. C696 source-zone boundary checks pass for both languages.

## CSB Amiga message boundary capture

Compare a bottom-row boundary space followed by LF with a matched Amiga
capture to verify visible scroll timing. The A33 original-font regression
covers direct drawing from row zero and bottom-row staging. A matched
emulator raster and VBlank cadence remain open.

## Historical Atari Entrance investigation

The following captures and older-binary diagnostics led to the current
Atari Entrance renderer. The original-STX regression now matches the
closed frame, opening steps 1/13/31, first live dungeon frame, first
forward move, Champion Mirror D3/D2/D1 views and the nearby turn and
movement frames at all 64,000 RGB pixels. The older black-frame findings
below are historical and are not current failures. Intermediate scanline
transitions, fade cadence, later dungeon areas and interactions remain open.

A local Hatari 2.6.1 STE run on 2026-12-22 booted the original CSB v2.1
English STX with the local TOS 2.06 image and captured the Entrance menu.
The transient PNG had SHA-256
`05f3d4328f4c87f79a915660cca5c5da87b592100d3c3b72dea96c237ad346e6`
and 832x588 pixels including Hatari's border and status line. It was not
committed. A matched Firestaff frame and synchronized input are still needed
for pixel-level parity. The local pcrecomp `difftest16.py` compares lifted
16-bit PC instructions and cannot produce Atari screenshots.

A second Hatari STE session made two Entrance screenshots two host seconds
apart. Both have the same SHA-256 as the first capture above, so the
reference scene is stable over that interval. This does not synchronize
Firestaff's animation phase or establish pixel parity.

A 2026-12-20 Firestaff binary from the separate `build-check` directory
accepted the same original STX and reached `csb-entrance-4` in the boot
probe, but its raw and presented BMP captures were entirely black. This
binary predates the current source, so it is unsuitable as a parity result.
A current build on the dedicated host and a matched menu frame are still
needed. The local PC-9801 archives contain raw tracks or HDM disk images,
not a directly supplied executable for pcrecomp's 16-bit differential test.

The pcrecomp PC-9801 spot check now covers 170 isolated instructions and
2,720 Unicorn/C vector pairs from the first 0x400 load-module bytes of
the original HDM's `CSB.EXE` launcher. The packed `CSBGAME` was separately
unpacked and checked at eight entry candidates. PC-9801
video output and a matched Firestaff frame remain open. The temporary
checksum correction and code-segment harness exclusion belong in pcrecomp
itself before relying on unmodified runs.

The stable Hatari PNG contains an exact 2x enlargement of a 320x200 game
surface at rectangle `(96,58)-(736,458)`. All 64,000 two-by-two blocks
have identical RGB pixels. Nearest-neighbor reduction gives 14 distinct
colors and SHA-256 `efbfd38e2b13a92750c5e76ce2c6d3b7c4edccba3f0a3030d4099262599b81ab`
for the raw 320x200 RGB bytes. This is the reference surface for a later
same-phase Firestaff pixel comparison. The derived image remains only in
transient memory, outside Git.

In the current source, `M11_GameView_Draw` clears the full Atari Entrance
frame when `m11_csb_present_atari_st_entrance` fails. That helper can fail
while decoding C002/C003/C004, installing the decoded assets, or drawing
the F0797 micro viewport. The older binary's black capture alone does not
identify which gate failed. A current original-STX draw probe should record
the exact failure before changing the fallback or asserting parity.

A GDB spot check of the older 2026-12-20 binary narrowed its black
Entrance capture: `m11_csb_present_atari_st_entrance` returned zero after
`m11_csb_present_atari_st_entrance_micro_viewport` called
`m11_csb_present_atari_st_runtime_viewport`, which returned zero. C002–C004
were decoded far enough to reach that call. The exact runtime viewport
rejection in the current source still needs a current-build probe.

Further GDB checks on the older binary found that the micro viewport's
`csb_v1_csbwin_viewport_layout_022e_read_graphics_dat` and
`csb_v1_csbwin_viewport_build_f0128_material_plan` both returned success.
Its first two `m11_csb_install_runtime_source_graphic` calls also succeeded,
and the ceiling asset slot had the expected 224x29 dimensions. The failure
is later in that viewport draw. These observations are diagnostic for the
older binary only and need reproduction with the current source.

The C004 background is now pixel-matched to Hatari on 12,480 uncovered
Entrance pixels. C002/C003 door composites, the F0797 viewport, text,
credits and fade phases still need same-phase comparisons. A current
Firestaff presented frame is required to close full visual parity.

The closed-door source composite now matches Hatari on 63,840 of 64,000
pixels outside the original mouse pointer's 10x16 box. Verify the live
Firestaff presenter against the same source frame, then compare door
opening, F0797 viewport reveal and pointer behavior at matched phases.

The original Atari Prison click is now confirmed in Hatari. Door-covered
pixels match source geometry in 45 opening captures. Five intermediate
captures show the new door step above a scanline seam and the prior step
below it, with a few transition-row pixels still unmatched. Compare the
exposed F0797 viewport and source timing with a current native frame.

Once the Atari doors reached step 31, the exposed F0797 viewport at
x=0..223, y=33..168 was stable across captures 34–50 of the normal-speed
Hatari run. Its 224x136 raw RGB SHA-256 is
`91dd8785e70fc61b1159fd2df5403daf867173ef5852928bddfe456c8410290f`
and it contains six RGB colors. This is a matched original target for a
current native F0797 viewport draw, not proof of that draw.

A process-local GDB check of the older native binary identified two failing
content passes in the F0797 micro dungeon: the first F0115 explosion pass and
the following F0115 object pass both returned failure before the live dungeon
handoff was ready. ReDMCSB `ENTRANCE.C` F0797 builds an empty five-by-five
micro dungeon, so those Thing passes have no content to draw. Temporarily
returning success from the two passes in that process produced a native frame
matching Hatari on 63,840 closed-door pixels outside the pointer rectangle.
At opening step 13, all 64,000 RGB pixels matched the corresponding Hatari
frame; the raw RGB SHA-256 was
`f65609de9312998fc629291e9a6ac9ad4cb0e4476fd4295a47cff061eacf4302`.
The current source change bypasses scheduled Thing passes only for the F0797
micro dungeon. Its focused Entrance viewport test and original STX C002-C004
decode check pass locally. A transient native executable linked the current
`m11_game_view.c` and `main_loop_m11.c` objects against copies of the existing
build archives. Its original-STX boot probe produced a closed Entrance frame
matching Hatari at all 63,840 pixels outside the pointer box. The new
original-media regression passes on that executable and fails on the older
unfixed executable. Boot probes for opening steps 1, 13 and 31 from the
changed native renderer match all 64,000 Hatari RGB pixels at each step,
including the revealed F0797 viewport. In a read-only comparison across the
normal-speed Hatari sequence, 42 of 50 frames matched a native opening step
at all 64,000 pixels. Four intermediate screenshots had 39–289 mismatched
pixels and scanline seams; four early screenshots preceded a stable moving
step. The closed native frame now also matches the original pointer raster
at (251,51), giving a full 64,000-pixel match. A complete current-source
build, scanline transition behavior, pointer motion across input and fades,
fade cadence and complete live dungeon parity remain open. The first stable
live frame and the first forward move now match Hatari at all 64,000 RGB
pixels after correcting the D3 and D2 flipped source crops. Compare later
dungeon poses, wall sets, interactions and pointer locations against matching
emulator captures before claiming complete live dungeon parity. After the
second forward move, both paths display the authentic C02 utility message,
but their captured text scroll stages differ. The source C015 model using
the original font exactly matches the stable Hatari message area after 21
VBlanks; the fast native boot probe captures the earlier 7–14 VBlank stage.
Compare later dungeon poses and message expiration with matched clocks before
claiming complete live message-area parity.

ReDMCSB `DUNVIEW.C` F0128:8487-8496 calls D3L and D3R in the same order as
the native plan, and `DUNGEON.C` F0150:1371-1400 plus F0152:1481-1493
confirm the relative coordinate mapping. A transient original-STX trial
forcing the nonflipped Atari wall variant reduced the first-frame match from
62,103 to 59,486 pixels, so that variant alone does not explain the two wall
regions. No source or media was changed by the trial. The actual mismatch
was the Atari F0128 D3/D2 flipped source crop, now covered by the first
live frame original-media regression.
## Atari Champion Mirror candidate details

Compare the first candidate frame after clicking the front mirror with
Hatari at the same pointer position. The C040 center and disabled spell and
movement and action icon areas match exactly. Source-coordinate, load-text,
status-box and pointer fixes now give a 64,000/64,000 RGB match for the
first stable candidate frame. Compare later Resurrect/Reincarnate/Cancel
frames and pointer motion before claiming complete interaction parity.
## Atari Champion Mirror later choices

The first Resurrect result, blocked forward command, right turn and five
corridor steps now match stable Hatari frames at all 64,000 RGB pixels.
The first Cancel result, reopened mirror candidate, blocked forward command,
right turn, five corridor steps and the corridor-end right turn match stable
Hatari frames at all 64,000 RGB pixels. The east side passage after the
third corridor step matches at (10,6), and the route through (13,7)
matches in the full original STX frame. The next step at (14,7) also matches
after restoring the Atari G0198 D3 ornament color table. The focused
original-media route checks both full frames and the south and west passage
through the blocked south end at (13,14), west end at (11,14), and north
return to (11,12). Compare
later dungeon routes,
other ornaments and mouse hotspots after other actions before claiming
complete parity.
The focused original-STX C558 test now also locks the complete G0195/G0196
floor/door selector arrays used by the production planners to source bytes.
It also verifies the G0208 button rectangles and G0200/G0201 door-ornament
palette tables. The latter match the original after accounting for C558's
G0201-before-G0200 order and its tenfold palette representation.
The G0191 bitmap increments at the production decoder's C558 offset also
match all nine Atari source bytes; ordinary-floor visual parity still needs
a source game with such an ornament.
The original ST 2.1 STX dungeon has zero ordinary floor-ornament entries on
both maps, so an ordinary floor capture cannot come from that campaign.
The map-0 button door at (18,6) has ornament ordinal zero; its full-frame
Hatari match checks the panel and switch only. Its empty-party button click
is rejected by `CLIKVIEW.C:F0377` and now matches Hatari after a blocked
forward input. After Mirror Resurrect, the same button opens and the first
forward step matches Hatari in the full original-STX frame.
The original dungeon's ornament-ordinal-one doors are at map-0 (19,2)
and (1,14). The focused original-media test confirms that both start open
(door state zero), so F0109 has no panel on which to display G0196.
The original-media test finds a once-only remote CLEAR wall-click sensor at
map-0 `(1,12)` targeting the G0196 door at `(19,2)`. ReDMCSB
`MOVESENS.C:F0275/F0272` queues that effect and `TIMELINE.C:F0241` closes
the door. A native original-STX runtime click on the sensor's southeast
face now verifies the one-tick delay, target, effect and full four-step
closure. Reach this wall in a natural Hatari route with a recruited leader,
click it, then capture the closed door's same-pose raster. The focused
runtime test does not establish emulator activation or ornament pixels.
The original-STX Hatari/native route now has RAM-checked same-pose full-frame
matches through the imaginary wall at `(8,14)` to `(8,15)` facing south.
ReDMCSB `CLIKMENU.C:F0366` allows movement through an imaginary fake wall
even when its open bit is clear. The recruited route now matches Hatari at
`(8,15)` south and west facing the button door at `(7,15)`. The switch
hover, fully open panel and first forward step to `(7,15)` now match the
RAM-checked Hatari route at all 64,000 RGB pixels. Follow the western
stairs to the wall-click sensor at `(1,12)` and compare the resulting
G0196 ornament door after its CLEAR event. The recruited party has now
crossed the west stair into map 1 at `(5,12)` facing west in both Hatari
and the native original-STX boot probe. Nearby moving groups change the
arrival raster across independent runs; align their state and simulation
tick before asserting full-frame stair-arrival parity.
The original Hatari route with one recruited champion ended at the Chaos
Creators credits after the first west command on map 1, so the subsequent
RAM bytes were no longer party coordinates. ReDMCSB F0366 blocks movement
into a group and triggers its adjacent reaction. Resolve the map-1 encounter
with a viable party before continuing to the map-0 G0196 sensor; compare
monster state and elapsed ticks before treating native and Hatari combat
outcomes as parity evidence.
Check RAM pose at each stage because keyboard injection has dropped inputs.
The original-STX RAM pose and visual evidence are in
`parity-evidence/csb-atari-west-route-pose-20261222.md`.
Keep the exceptional F0108 front-wall path separate.

## Atari Reincarnate form follow-up

The first C027 Reincarnate form, `A` and name-to-title Return frames now match
Hatari at all 64,000 RGB pixels with the pointer at the captured hotspot.
The seven-character name boundary, first title character, 19-character
title limit and rejected 20th title character now match Hatari at every
RGB pixel. Compare other name lengths and title edits against original
Hatari behavior. Cancel's first result now has a full-frame regression
with a matched pointer pose. Mirror reuse and five post-Cancel corridor
steps plus the end turn now match; other dungeon routes remain open.
The boot-probe `key:return` token now moves this form to the title field
and matches the C027 on-screen control and Hatari outside pointer positions.
The live SDL rename route is source-backed; compare it with a physical
keyboard event in a visible session before claiming full keyboard parity.
The boot-probe `key:a,text:A` sequence now reproduces Hatari's first typed
`A` frame exactly. A visible physical-keyboard run remains necessary to
verify the platform's hardware delivery and focus behavior. A separate
normal SDL-loop original-STX regression now reaches C027 through the
Entrance wait states and reproduces the same full Hatari typed-A frame.
The title-field Return no-op now has a matching original Hatari capture.
Title Backspace and the return to the name now match Hatari at every RGB
pixel with a matched pointer position. Continue with longer edits and
physical keyboard input.

## Atari mirror recruit RNG alignment

The second Mirror approach at (10,8) north now matches original-STX Hatari
on the full frame. Its Dema candidate matches outside the independent
pointer pose. The immediate Dema Resurrect result also matches outside
the independent pointer pose. Hatari and native both take the two-champion
route to map 1 (5,12) west. The first west command is blocked by a creature
group in both. Compare the subsequent moving group, damage, and survival
in a time-aligned run. The
single-champion Hatari party died shortly after arrival at (5,12).
The two-champion Hatari party also dies after the blocked map 1 step and
shows `Chaos Creators` credits. Native boot probes at `wait400`, `wait800`
and `wait1200` showed a black game image after their runtime tick stopped at
1566; `ENDGAME.C:F0444` now follows a party death. Capture the normal SDL
death sequence with original STX media and compare its VBlank timing.
The first normal SDL route attempt stopped at map 0 (9,13) west in both
50-second and 75-second captures because later forward inputs were queued
during movement cooldown. Build a live pose-feedback driver or another
reliable traversal before judging the normal SDL death presentation.
A 105-second retry with an extra 20-frame delay before that step instead
stopped at (10,13), so further fixed-delay tuning is not a sound parity
check.

The first original-STX Hatari inventory frame after Mirror Resurrect and the
native boot-probe frame differ in their Food and Water bar lengths. The
source-backed two-draw initialization is implemented and tested, but the
independent Hatari and native sessions do not yet have a proven common RNG
seed and call history. Compare the seed and intervening draws before
claiming exact inventory bar parity. The 69 remaining RGB pixel differences
are confined to x192-201 at the two bar tips; the top HUD edge now matches.
ReDMCSB `BASE.C`:180 initializes Atari S20/S21 `G0349` from the host
`Random()` call, while `BASE.C`:197 sets the PC/I34 seed to zero. The native
Atari boot now supplies a changing host clock seed. `DEFS.H` M003 and `BASE.C`
F0027:1688-1695 confirm the subsequent LCG and 256-value mask. A fixed
Hatari screenshot therefore cannot prove the native session used the same
seed. Verify the exact TOS `Random()` startup value and intervening draw
history before claiming numeric bar parity; preserve deterministic regression
checks outside the bar tips without hardcoding a captured emulator bar length.

## V2.2 Modern 3D renderer

V2.2 Modern is the requested CSB 3D mode. The bounded indexed-palette to
linear-albedo material conversion and PC/I34 view-square coordinate mapping
are implemented, including direction-relative map addresses. A read-only
19-cell source snapshot now records square type and door state. A read-only
adapter builds the snapshot and mesh from the active runtime dungeon and
party pose; M11 does not yet present that scene. A wall/corridor quad mesh is
available for source-only views; fully closed source doors have two-sided
panels and open state-0 doors have no panel. Moving states 1-3 have clipped
geometry for source-vertical doors. Split moving doors have two sliding panels in
the mesh, but the available F31 startup maps contain no split door for
original-media parity. Destroyed state 5 has a source-masked material in the
offscreen GPU diagnostic; a live destruction event remains unverified.
Visible pit shaft and invisible-pit floor geometry are in the source-scene
mesh, but neither F31 startup dungeon nor the authenticated Japanese F31
save corpus contains a pit square. The source-selected D1C visible and
invisible pit bitmaps now decode and reach synthetic GPU probe poses. Obtain
an authentic pit scene to compare their projection and interactions. Build
stair landing continuity, live destroyed-door timing,
teleporter animation and interaction, fake-wall ornaments,
wall-alcove objects, projectiles and explosions. The isolated GL
viewport already uses original-media surface textures and bounded
silhouette meshes for most source creature and floor-object aspects.
Three creature species remain guarded because their F31 images are
3x3 placeholders in at least one required aspect. The normal and
roughness maps are estimates derived from source pixels, not verified
physical measurements or fully modeled volumes. The isolated shader
has GGX materials, source-derived image lighting, atmospheric depth,
filmic tone mapping, low-gain two-radius bloom and bounded grounded-actor
contact shadows. Its source-derived environment is not a measured HDRI;
reflection and shadow calibration still need matched original gameplay.
Temporal AA and velocity-based motion blur are available through the
isolated bridge but remain off by default until M11 supplies live
history reset and motion policy. Measure frame time and memory in M11
on supported hardware. Preserve Original mode and keep V2.2 unavailable
until a complete playable 3D path can be verified with original media.
An offscreen GPU geometry diagnostic passes for the entrance, west door and
synthetic visible/invisible pit poses
with source-image textures from a bounded sRGB atlas;
connect a production GPU viewport to M11 only after source materials and
the remaining object classes are admitted.
The eleven admitted mesh surface classes now translate through a reusable
source-atlas draw packet; the actual M11 GPU context, scene lifetime and
playable presentation connection remain open.
Original FM Towns floor, ceiling, D1C wall, door-set-0 panel, D1C pit,
teleporter-field and destroyed-door mask pixels now
decode to linear albedo and are bound in the probe. Review UVs and the live
F0093 palette changes in the M11 viewport; a read-only material builder now
accepts the active RGB6 registers and boot-profile graphics bytes, but no
live frame consumes it. Add other active sets. A bounded source-image detail
estimate is lit with a direct-light dielectric GGX model in the separate GPU
probe; its UV orientation and physical interpretation still need review.
The offscreen probe also has a linear RGBA16F scene target, source-image
environment lighting and a separate filmic display pass. Integrate and
verify the corresponding live V2.2 path, including physically reviewed IBL,
remaining effects and frame-time budgets.
The isolated renderer now cosine-convolves the original source environment
for diffuse IBL and filters it for roughness-dependent reflections. Calibrate
energy, exposure and source-image orientation across original scenes, then
verify palette updates and moving-scene frame costs in live V2.2.
Its GGX BRDF table and weighted environment prefilter now provide a
split-sum specular approximation. Review exposure and reflection energy
against authenticated scenes. Measure full palette-cycle rebuild latency,
including both CPU convolution and GPU texture uploads, in live M11.
An optional TAA resolve is now verified in the isolated GPU viewport for
static original actors and a shifted projection. Connect its enable/reset
policy to V2.2 mode and live camera lifetime; measure moving actors,
disocclusion, palette cycles and frame pacing. Actor geometry and aspect
changes reset history; bounded translation now supplies actor motion in the
isolated renderer. The owned frame bridge exposes enable/reset and motion
blur strength to a future M11 caller; no live policy has been selected.
Live actor identity, actual source movement and M11
motion-blur policy remain open.
The isolated V2.2 renderer now adds subtle near-depth contact occlusion
to the shared scene/actor display. A real light-space shadow pass, light
placement from source state, wall/door shadow behavior and authenticated
scene review are still needed before claiming realistic contact shadows.
The reusable GL renderer is currently an isolated offscreen module. Connect
its context and output to M11 only after lifecycle, palette update and
render-thread ownership are defined; then verify live movement and memory/
frame-time costs with original media.
The reusable GL material refresh passes a synthetic palette cycle, but must
be driven by actual F31 palette changes in M11 and measured during live play.
The offscreen atmosphere path uses a source-image environment color and
synthetic density. Calibrate distance and scattering with reviewed scenes,
then verify live camera motion and frame-time cost before admission.
The isolated filmic exposure default was reviewed only on the F31 D1C door
scene. Review it across authentic maps and light levels when live V2.2 runs.
The CSB-only GL viewport session consumes current runtime pose and retained
graphics. Its owned-context adapter still needs an M11 palette trigger and
composition path. Verify movement, clicks and mode switches in actual
gameplay before admitting it as the V2.2 renderer.
An owned hidden-context CSB adapter now returns an atomic RGBA frame and
restores the caller's GL context. M11 still needs to call it only for V2.2,
upload its frame into the appropriate viewport texture, preserve source
input routing, and fall back safely for unsupported Things. Validate the
extra context, readback and composition cost in real gameplay.
The optional offscreen benchmark covers one static original F31 door view
with synchronous readback. Measure moving scenes, palette updates, complete
geometry/effects and M11 composition before assigning a real-time budget.
The source Thing collector finds two C04 mummy groups in the map-1 diagnostic
view. Compare their 3D presentation against authenticated game frames;
extend to all group, object, projectile and explosion classes before
enabling V2.2 gameplay.
The viewport admits the source creature groups listed in the later V2.2
entries but still rejects unimplemented Things and unresolved owners.
Add each remaining source actor class with verified geometry, material and
interaction coverage. Rockpile front/attack source
pixels are verified, but a live attack transition and emulator same-state
capture are still needed.
Wall squares, including closed fake walls, with non-group Things still reject
the whole offscreen frame. Decode the source front ornament and `F0107`
alcove decision before drawing or excluding those Things, then test
authentic alcove scenes in English and Japanese media.
Remote closed fake-wall Things are now suppressed using `F0172`'s source
rule; aligned closed fake walls still need that alcove decision.
Creature groups on wall squares now follow `F0115`'s alcove object-only
pass and are filtered; wall objects still need their ornament and source
bitmap treatment.
Map-1 F0195 activation provides five mummy candidates from two groups, but
the verified D1L F0115 cell order culls two in the current pose. D0's
back-cell selection is also checked with original packed mummy cells.
The D4 single back-left order is now checked against an original map-1
group. Extend source cell orders and occlusion to D2-D3 and doors.
The D0/D4 ordinal interpretation was corrected against `M001` and both
original map-1 editions; compare the changed member selection with a
same-state emulator capture when available, and review D2-D3 door passes.
The corrected D4C pose now has an inspected original-media GPU capture
in both editions. Acquire an emulator frame at the same map, coordinates,
direction, active-group state and palette to assess visual parity.
Bounded CPU and GPU aspect caches avoid repeated mesh building and uploads
in a static F31 probe.
Measure moving-scene performance. The source-tick C37 turn now changes the
GPU viewport; verify square-to-square movement and attacks after runtime
ticks. Resolve F0115 occlusion and
other Things before enabling V2.2 gameplay. The isolated viewport now draws
the three admitted mummies in the diagnostic pose, but broader source draw
ordering and actor visibility through doors and walls remain unverified.
The owned GL session and source-coordinate RGBA viewport compositor are
verified with both original F31 media editions, but V2.2 remains outside
the M11 gameplay loop. Connect its frame to the Modern mode texture and
retain the original UI/input layout, then verify mode switching, pacing,
resource lifetime and same-state emulator comparison in live gameplay.
The CSB-owned frame bridge now combines the GL session and compositor
atomically for a scaled RGBA source page. Wire that bridge into M11's
Modern presentation path when its shared files are free, and add its GPU
sources to the relevant build target. The original-media probe covers its
output and rejection contract, not on-screen frame timing.
Its 120-frame original map-1 bridge sample is below 0.8 ms p95 on the
local GPU, including readback and composition. Profile moving scenes,
palette changes, unsupported Things and M11 texture upload before setting
a gameplay budget.
Four-slot exact palette/material and environment caches cover all four
original F31 executable light rows. When the initial palette matches
source row zero, the isolated 3D session prewarms rows 1-3 before the
first frame. Measure the 69-72 ms local bridge-open cost and later row
changes in a live M11 session, along with source F0093 replacement
colors, moving actors and texture upload. A dynamic palette outside the
four base rows still requires source decoding and GGX convolution.
The V2.2 resolver now accepts a separate, default-off source-3D admission
signal. Bind it only after the F31 GL renderer is built and its M11 frame
path is available; gate other CSB editions and preserve V2.1 fallback.
F31 light-row 3 now follows the executable's ordered register writes in
the standalone palette helper. Check live F0097 register retention through
an authenticated palette cycle and emulator capture when V2.2 is presented.
Source creature aspects now receive estimated normal and roughness textures
through the isolated GL renderer. Calibrate these estimates against original
gameplay and authored material references after V2.2 reaches M11; other
Thing classes and live palette/animation changes remain unsupported.
The Linux CMake build now compiles the separate V2.2 GPU bridge; link it into
M11 only with a tested V2.2 admission and frame lifetime route. Verify the
final executable link and original-media gameplay on both F31 editions.
The M11 launch menu currently resolves an unavailable CSB V2.2 request to
V2.1 and rewrites the selected graphics setting before the F31 boot profile
is loaded (`main_loop_m11.c`:11634-11663).
An M11 frame hook alone therefore cannot make V2.2 selectable: integrate
the source-3D admission signal with the F31-only launch decision and verify
the requested mode survives through boot, runtime presentation and return
to the launcher. Keep other CSB editions on their existing fallback.
The offscreen motion buffer now tracks bounded actor translations by source
group/member identity, even when draw order changes. Verify an authentic
moving-creature sequence against an emulator gameplay capture and test
temporal history over real group membership changes.

The isolated V2.2 viewport now draws F31 scroll Things from original art.
Its source-cell placement was tested by inserting a synthetic scroll into
an original Thing chain because neither shipped F31 startup dungeon contains
a scroll. Verify a real scroll in live gameplay or an original save, and
compare its same-state framing with an emulator capture. Projectiles,
explosions and unsupported creature aspects still reject the 3D frame.

F31 potion floor Things now render in the isolated V2.2 viewport. The F31
`G2028` source zone and D0/D3 cell gates are applied, but exact source
coordinate projection is not yet reproduced in 3D.
Verify an original save or live dungeon containing
a potion against a same-state emulator capture, including item pickup and
multiple objects in one source cell. Wall alcove objects remain unsupported.

The F31 floor chest now draws in the isolated 3D viewport with its source
right-side flip. Add the separate native alcove bitmap and source wall
ornament admission before displaying chests embedded in walls. Verify
pickup, container contents, pile shifts and source frame placement against
an emulator capture once the V2.2 path is connected to live M11 gameplay.

All six F31 C05-C10 floor-object families now have bounded original-art
materials and isolated 3D viewport paths. Verify live pickup/drop and
multiple objects per cell with source F0115 pile shifts. The viewport now
admits 16 actor draws, with longer chains still unsupported. Wall alcove
objects, projectiles, explosions and three creature species remain
unsupported. Measure cold first-use and moving
object frames in the eventual M11 presentation, beyond the static local
1.224 ms p95 sample.
## V2.2 crowded scene parity and integration

The GPU path now bounds at 16 actors; a source Thing chain can be longer.
The F31 floor-pile shift indices are exact, but the 3D spacing is estimated
and distant objects still visually overlap. Obtain a matched original
gameplay emulator capture for pile spacing and crowded actors, then check
live V2.2 M11 integration and full-frame performance. The original-media
GPU probes establish decoding and isolated rendering, not emulator parity.
## V2.2 wide source items in live gameplay

The isolated GPU path now accepts 80-pixel F31 floor images. Verify
C05 subtype 16 and other large items in live pickup/drop scenes after
M11 V2.2 integration. The English/Japanese original-media probes confirm
decoding and isolated rendering but do not cover gameplay interaction or
same-state emulator framing.
The optional all-floor GPU probe now draws every mapped subtype in one
synthetic original-dungeon pose. Verify other source cells and occlusion
states in live gameplay.
## V2.2 live Screamer verification

The bend limits are Modern estimates. F31 supplies two sprites without
joint weights. The root lock applies within each actor-local pose.
Check for sliding across authored pose switches and world movement,
and inspect blended trunk normals under moving light.

Compare a moving MINI map 7 Screamer and a naturally triggered attack
with a matched F31 emulator frame. Check the leading root, shadow and
crown under changing light. Current map 7 views use placed groups and
fixed cameras, with diagnostic attack bits on member zero.

## V2.2 live Ghost verification

The isolated V2.2 viewport now draws original F31 Ghost C08
front/attack and mirror states. Check the source's unusually short
decoded front image against a matched original gameplay emulator frame,
then verify live movement and attack after M11 integration. The probe
uses a synthetic C08 record in an original C07 group pose; the shipped
F31 startup dungeons contain only C07 and C10 groups.
## V2.2 live Skeleton verification

The isolated V2.2 viewport now draws original F31 Skeleton type 12
front, side, back and attack aspects. Verify the four states in an
authentic moving/attacking encounter after M11 integration and compare
matched original emulator frames. The original F31 startup dungeons
contain only Rockpile and Mummy groups, so the current GPU probe uses
a constructed type-12 group in an original dungeon pose.
Check sword and shield clearance when the Skeleton turns between
G620 and G621 near walls and adjacent attackers. Watch the transition
from G619 into G622 and back in live combat, including a change
from a packed group to a centered guard.

## V2.2 bridge lifetime in M11

The isolated bridge now rejects invalid frame buffers before a GPU draw.
Once M11 can call it, verify SDL context ownership, presentation mode
switches, temporal history reset, valid live palette changes and full
frame pacing with English and Japanese original media.
## V2.2 live Stone Golem verification

The isolated 3D viewport draws original F31 Stone Golem type 9 in all
four source aspects. Verify a live moving and attacking encounter after
M11 integration and compare matched original emulator frames. The
current probe constructs a type-9 group in an original dungeon pose;
F31 startup maps contain only Rockpile and Mummy groups.
## V2.2 live Black Flame verification

Verify a naturally triggered Black Flame attack and compare matched
emulator frames. Check the transition into and out of G618 during a turn.
The fixed-tick direction test does not cover attack timing.
The native F31 scene path now admits MINI map 2 group
`0x107f` with its neighboring wall item when the original C696 layout
is bound. The legacy fallback still rejects wall Things without that layout.

## V2.2 live Couatl verification

Compare a moving and biting C13 with matched F31 emulator frames. On
MINI map 5 use the placed Couatl at (26,22) and the wall beside (27,6).
Check the G623 tongue, grey scale marks and wing angle as the Couatl
turns. Inspect the extra white point at (31,39) in the original front
image. Compare the closed jaw with the G626 fangs as the bite begins. Verify G624 wing clearance, palette and shadow. Track the
closed jaw and two glints through side turns from (25,22,E) and
(27,22,W), including the approach to a bite. From (26,23)
facing north compare the G625 raised wings, dark bands around the two
tight bends and the painted wing shadow against a moving emulator
reference. Follow the green ray and blue tips of the tail fin as
the group turns away and leaves the square. Use the placed group for spacing checks because the C07
substitution puts two full-size Couatls in one square.
At (27,22) facing west, the near view crops the bottom of the loop
both before and after the wing change. Compare the framing with the
original before changing scale. The fixed views and controlled attack
bit leave flight, live attack timing and occlusion during movement open.
From (26,21) facing south compare the G626 jaw, forked tongue and blue
and cyan wing edges as the Couatl turns and bites.

## V2.2 live Vexirk verification

Check the shared C14 Bob mesh in a natural moving and casting group
against matched F31 emulator frames. Verify cell placement, floor contact,
clipping, hood depth, folded sleeves and eye visibility under map lighting.
Track both G627 eyes from (3,25,S) on MINI map 8 as group 0x105A
turns and starts casting. Compare the G628 hood, covered hands and
trailing hem as the group turns near (4,26,W). The fixed opposite
facing used a direction override.
Compare the timing and pattern of the G630 discharge and the two robe
greys. Check the packed cast at (4,26) facing south in motion. The
authored branches still differ from the original scattered sparks.
Check the material tie under movement and dungeon lighting. The short
end is partly hidden by a sleeve at rest. Keep the rejected stepped H3.5
study out of runtime.
Use the placed map 8 group at (3,26) to check movement and attacks.
Fixed camera checks do not establish live encounter parity. The H3.1
export has nonfinite tangents and lacks the shared casting pose.

## V2.2 live Armoured Worm corridor verification

Review the narrower Armoured Worm profile, body arch, segmentation
and forked tail against matched F31 encounters. The fitted red material
covers 45 of 49 original profile tip pixels before occlusion. Check
the G633 shell points, raised head and three red tips as the worm turns
away. Check the G631 frontal jaw and its yellow highlights at (22,12,S)
on MINI map 4. Compare the transition into the G634 strike, especially
the lower hooks and ground shadow in both attack directions. Fixed
captures use forced aspect bits 0x80 and 0xC0.
Check paired groups in motion, including tight turns near walls.
Investigate rejected views at (22,18) looking east and west on map 4.
Verify natural attack timing.

## V2.2 live Ant Man verification

Check the C16 lean at the knee and the transition into the fixed toe
region, especially as the G638 club recovers. Compare stride timing,
the leading foot, the club swing and the active
map's colors 9 and 10 against matched F31 emulator views. Check the
forward antennae, trailing toes and leg shadows during a natural
encounter. The controlled C07 substitution uses its current map palette.
The two MINI map 6 side views of group `1073` use diagnostic directions
and a second group obscures part of the stride.

## V2.2 live Muncher height and aspect verification

Compare the C17 Muncher with matched F31 emulator views at D1-D3 and
across source cells. Check the estimated hover amplitude and bite
reach during natural pack movement, including attack onset and recovery
at different tick offsets. Check the estimated 0.26 world-unit lift, the depth
of the raised jaws and the tail curl. Review G639 tooth spacing and
the remaining red differences as a pack turns at 4K. Review the
G640 central bite and the four extra red samples at the tail tip
in both directions before the attack begins. Check G642 gum
contact and the 42 missed red samples in motion, especially where
raised mouths overlap. Check the transition to the
separate G641 rear view during natural movement and attacks. Review
the 73 differing palette samples on the rear lobes and tail under live
lighting. The original-media probe uses a substituted C07 group.

## V2.2 live Animated Armour verification

The isolated 3D viewport draws original F31 Animated Armour front/
side/back/attack aspects. Verify live movement and attacks after M11
integration, then compare matching original emulator frames for scale
and wall occlusion. The current GPU probe constructs type 18 in an
original Rockpile pose; F31 startup maps contain only Rockpile and
Mummy groups.
## CSB Modern Zytaz in live play

Compare G647–650 against a natural F31 encounter in Tsugaru. In
particular, verify the timing of the transition through the clear G649
rear and the density of the two stippled poses at a distance. The Modern
renderer now follows F0115 and the decoded alpha. The two MINI map 0
groups used for the fixed camera checks were substituted.

## V2.2 Ruster source-image discrepancy

ReDMCSB `DUNVIEW.C` G0219:1632 lists creature type 5 front, side
and attack aspects at native items 600-602. All three decode as only
3x3 pixels from both original F31 English and Japanese GRAPHICS.DAT.
Resolve the F31 presentation path or locate authenticated full-size
art before admitting Ruster into the 3D viewport. The isolated decoder
check proves the shipped dimensions, not how the original game presents
or omits this creature.

The original English and Japanese F31 startup `DUNGEON.DAT` files each
contain only 12 group records: five Rockpiles and seven Mummies. Their
absence of Ruster, Materializer and Lord Order does not establish
absence from saves or later dungeon data; obtain a matched emulator
encounter before changing the three guarded 3D aspect paths.
## V2.2 live Water Elemental verification

Check the inferred pulse at the walk-to-attack transition, especially
jet clipping and contact between the fixed hem and moving wash.
Controlled G651/G652 projections do not establish natural timing.

Record a naturally triggered Water Elemental attack and movement on
MINI map 6. Compare the pool, spray and reflections with matched
emulator frames. Check how the new highlights behave as the party
approaches and turns. Both editions passed adjacent views of the six
placed groups and controlled poses for group `0x102e` at (5,25).
Those checks set the camera directly and selected the attack bit
for the rising wave. Check the newly exposed streams and their
junction with the pool while the attack starts and ends.

## V2.2 live Oitu and wall occlusion verification

Compare a moving Oitu with matched F31 emulator frames. Check the
raised foot, knee clearance and wall occlusion as the creature turns
between G653-G656. Check the lower legs and shadows in motion, especially
on the front and strike views. The GL probe uses a centered C21 substitution
with map 7 colors. The placed group 0x1045 check used a fixed camera,
controlled facing changes and attack bits.

## V2.2 live Demon verification

Check the Viper Demon against moving emulator frames as described in
the C22 follow-up above. The four-pose Modern GL probe still substitutes
type 22 on the Rockpile group to isolate the renderer. It checks the
dark red G660 belly with map 0 replacements. Compare those scales
during a naturally triggered strike under changing torchlight.

## V2.2 live Lord Chaos verification

Compare a moving Lord Chaos with matched F31 emulator frames. Check
the active palette, crown clearance and claw positions. Follow the
two crown points, brown mask detail and red G662 cloak folds as he
turns in each direction. Review the angular bends of the G661
bindings at the elbows and recover more of the dark red flecks
outside the two front folds. Check the gaps between the upper G663
cloak tips and the uneven hem as he turns away. Compare the G664
sleeve bend, grey glove and four silver tips through a cast and its
reflection. Neither MINI edition had a placed C23 group in the map
census. The Modern GL probe and map 0 review both use substituted
groups.

## CSB Modern G666 profile in motion

Check the side eye under moving light, the visible wrist against
the rear claws and the coil clearance during an actual turn. The
forefoot still overlaps the rear claws in projection. Review the
eleven remaining profile triangles with nonpositive normal alignment
outside the new Bob tail. The controlled profile covers 13 of 20
original yellow eye samples.

## V2.2 live Red Dragon size and occlusion verification

Review the new G665 shoulder and wrist joins during turns. Inspect
the 15 triangles outside the rib cage whose averaged normals face
away from the triangle normal, including the tail cap.
Check the G668 tail and tongue as the mouth opens during a real
fireball cast. Compare the shaded tongue across light levels and check
the small G665 differences from the shared atlas. The controlled pose
still loses some yellow eye samples. Check the raised G666 forefoot,
the G667 rear claws and the eye just visible beyond the rear shoulder.

Verify the centred Modern dragon in a natural encounter against a
matched F31 emulator frame. Check side clearance next to a wall, the
scale markings, attack reach and occlusion at a doorway. Review the
G665 lowered jaw and curled tail as the dragon turns or strikes. Check
the fitted nostril at oblique angles and inspect the brow, shoulder
seams and angular claws at close range. The fixed map 9 front view
still puts the eye about five pixels below the Tsugaru reference
at 448×272. Check its slope as the head moves. Measure frame times
during the encounter. The controlled GL poses use a substituted
group. The separate MINI map 9 test uses the placed dragon with a fixed
camera in each edition. Reaching it through gameplay remains open.

## V2.2 Lord Order appearance review

F31E/J G669 is a transparent 3x3 placeholder. Modern uses an explicitly
authored interpretation of the named Lord Order, with separate cloth,
skin, gold and eye materials. Review the rig in controlled views, especially
hem deformation during walking and cuff alignment during attacks. ReDMCSB GROUP.C:1763 says the original dungeons contain no C25
groups, so no natural encounter or original visual comparison is available.

## V2.2 live Grey Lord verification

Review the cuff joins, beard depth and belt cords through an entire
idle cycle. The rear and sides are inferred from the single G670 front.

Find a natural view of C26 and compare the sleeve edges, belt,
cowl and palette with matched emulator frames. The original map 0
MINI group at (0,26) has walls on all three in-bounds sides.
Current Modern checks use controlled substitutions.

## V2.2 live Giant Scorpion verification

Capture a natural C00 walk in both F31 editions. Check foot contact
and the leg sockets during alternating lifts, including mirrored views.
The current walk translates rigid pairs vertically. Bob's fore/aft
swing and articulation at the sockets remain open.

Check the moving legs, open claws, sting and G0219 coordinate set 1
against matched F31 emulator frames. Compare the framing near walls
on MINI map 4. In the close views east from (0,20) and west from
(18,4), the frame still cuts off parts of the profile. In the G584
front view south from (1,19), the raised claw on the right also
reaches past the edge. Check both orientations of the front pose
during a natural encounter. From (1,21) facing north, compare the
G586 tail bend, claw openings and foot positions against matched
emulator frames as the creature moves. During a naturally triggered
G587 strike compare the vertical pincers, exposed fangs and sting
on both sides of the head. Watch the shell ridges and blue marks as
the creature turns, especially the bright plates above the rear legs.

Compare the MINI map 4 view north from (18,4) with a matching emulator
frame. The closed D2C fake wall covers the D3C field, so the Modern
viewport now accepts this view. The camera and original group `0x104E`
were checked with a controlled placement in both editions. Natural
movement and matching emulator frames remain open. The group is also
visible from (17,3) looking east.

## V2.2 live Slime Devil verification

Compare C01 at rest and attacking with matched emulator frames during
a natural F31 encounter. Check the map palette, the height of the hands
and clearance near walls. The original-media probe puts two Slime
Devils close together in a Rockpile group. Recheck the G588 lip and
horns against the placed group at (10,16) on MINI map 5. The static
4K check used a south-facing camera at (10,15). The unlit mouth
still covers 18 dark positions outside the original hollow.

## V2.2 live Giggler verification

Compare G590..592 against matched emulator frames during a live chase.
Check whether the new G590 jaw clears the knees and whether the tongue
remains visible in profile. Check the G591 wrist and heel and G592 hanging
fingers as C02 turns. The G591 projection still misses 13 of the 39
heel positions and 21 of 61 wrist positions in the source regions.
From behind the ear still partly hides the far forearm. The G592
projection misses 9 of 74 planted leg samples and 11 of 33 raised hand
samples. The toes reach into the last five shadow rows. Review these
along with the brown hide and remaining mesh contacts in motion. Only
the reflected profile used the saved direction for the placed group on
MINI map 6.

## V2.2 live Flying Eye height verification

Check the Modern C03 stroke at full travel and through the G594/G595
transition. The vertical flex and timing are inferred. Verify the wing
roots and tip clearance in motion, including a nonfrontal attack where
the viewport can select a different motion state from the mesh pose.

Compare the C03 wing span, eye height, map palette and tail clearance
with matched emulator frames during a natural F31 encounter. MINI map
4 lists C03, but neither edition had a placed C03 group in the initial
dungeon or MINI. The original-media probe uses a Rockpile group.
The separate 4K check used a substituted group at (1,20) on MINI
map 4. Check the three brown wing folds as the creature turns.
The unlit G594 projection misses 58 of 367 far wing ink samples.
For G595, review the raised wing edges and curled tail during a live
attack. The unlit comparison misses 24 of 142 left and 27 of 155
right red wing samples in rows 0–40.

## V2.2 live Hellhound verification

Compare all four C04 poses with matched F31 emulator frames during a
natural CSB encounter. Check the G596 teeth and eye glints as the
muzzle turns, especially at 4K. Check paw contact and G597 placement
against F0115. On MINI map 1 at (10,20,S) the left wall clips the
tail at delta three and the muzzle at delta one. Review the grey
coat markings and the 19 extra white samples in the profile.
Compare the G599 jet’s reach and timing during
a live attack. Review the angular tips at 4K with motion and
reflections enabled. Check G598's outstretched paw and the
separation of the grey wisps around the ears in motion. Review
the remaining 152 palette differences under live lighting. In the
substituted Rockpile group a second Hellhound overlaps the first and
meets the left wall.

## V2.2 live cache performance

Measure resident memory and whole-frame time in a live M11 V2.2
session after integration. The isolated GPU probes pass with on-demand
source-aspect entries, but do not measure natural gameplay allocation
patterns or host frame pacing.

## V2.2 live contact-shadow calibration

Check the isolated renderer's source-mesh floor shadows during live
F31 gameplay after M11 integration. Compare a matched original emulator
frame for actor placement and floor occlusion, including lifted Wizard
Eye and Giant Wasp poses. The current GPU probe verifies a bounded
English Mummy floor difference and English/Japanese render completion;
it does not establish emulator parity or final 16-actor frame pacing.

## V2.2 live display color validation

Verify the piecewise sRGB display transfer in M11's actual SDL/GL
framebuffer after 3D integration, including caller state restoration,
monitor output and a matched original emulator capture. The isolated
English/Japanese probes validate equal RGBA8 output with framebuffer
sRGB enabled or disabled, not a calibrated display or Original-mode parity.

Check M11's complete GL state contract when connecting V2.2. The
isolated renderer now preserves framebuffer sRGB, scissor, blend,
depth-test and face-culling enable flags and gives an exact image
under deliberately restrictive host settings, but other host bindings
and render state have not been audited in a live M11 frame.
Viewport, draw/read framebuffer bindings and clear color are now also
restored in the isolated probe. Check those values across actual M11
mode transitions and UI composition.
Program, vertex-array, array-buffer and the five used texture-unit
bindings are now restored too. Verify their lifetime with M11's actual
SDL renderer and any host GL state outside this isolated probe.
Palette-dependent material uploads now restore the same bindings;
verify that contract during real F0093 register changes after M11
integration.
The isolated odd-width viewport probe validates dense readback with
host pack/unpack alignment eight. Verify nondefault alignment during
actual M11 resizing, actor texture first use and palette transitions.
The isolated probe now covers nonzero pack/unpack row lengths and skip
offsets, plus a fresh upload of the original odd-width Couatl side
image under alignment eight. Validate odd-size live M11 readback and
first-use actor uploads under the actual host renderer's pixel-store
state.
The isolated probe now covers nonzero host pixel pack/unpack buffer
bindings too. Recheck this contract during actual M11 texture upload,
readback and mode switching.
The isolated renderer now forces its own color and depth write masks
and restores the host masks. Check that behavior during live M11 mode
switching and UI composition.
It also isolates depth-test function, cull-face mode and front-face
winding; verify these settings in the same live transition.
The offscreen draw now isolates the depth range as well; confirm the
range on the actual M11 display target.
It also disables and restores host polygon offset while drawing; check
the live GL state contract when connecting V2.2 to M11.
The renderer constructor now isolates its texture uploads from host
unpack state and restores bindings. Validate a real M11 3D session open,
close and context reset, including a failed constructor.
The source-derived normal and roughness estimates now ignore hidden
transparent neighbor colors. Compare those material edges in a live
F31 3D run and tune them against matched source captures; the isolated
probe does not establish a physically measured material response.
The sRGB lookup reduces isolated detail-generation cost with identical
source-media frames. Profile whole-frame F0093 palette changes and
first-use actor aspects in live M11 before setting a performance budget.
The offscreen draw now isolates host rasterizer discard. Recheck that
state across live M11 renderer/context changes.
The GGX prefilter now reuses invariant per-level samples without changing
the isolated original-media image. Measure live F0093 palette-change
latency and GPU upload before closing the performance work.
The source-light sRGB lookup likewise preserves the isolated image while
reducing CPU material setup. Measure its effect in M11's actual palette
changes after the V2.2 frame path is connected.

For CSB, make `V2.2 Modern` admit only the authenticated F31 3D frame
route. The current resolver and M12 menu still admit the old finished
bitmap pack; update both gates together with the live M11 hook, and
retain Original source graphics and V2.1 fallback. See the M11 handoff
in `docs/design/CSB_V22_3D_PIPELINE.md`.
The BRDF lookup now reuses invariant GGX samples with identical isolated
source-media images. Measure end-to-end live V2.2 session setup after
M11 integration before choosing a loading or warmup policy.
The BRDF lookup also reuses its view geometry factor; verify the total
session-open cost in a live F31 launch after the frame bridge is wired.
Calibrate the isolated CSB V2.2 scene against a matched emulator state before
claiming visual parity. After the Fresnel clamp, forced Mesa software GL and
AMD hardware GL both pass the original-media GPU probe and produce similar
captures, but a playable M11 3D presentation and supported-device policy
remain open.
The F31 C14/C15 Thing collector now retains the source record fields and
the isolated viewport draws controlled fire/spell/poison/smoke C15 effects.
Verify natural effect and projectile timing and placement before admitting
their frames in live V2.2. The `0xff80` fireball
has a verified original F31 material, source-visible cell admission and
isolated GPU silhouette. Slime, default and poison pseudo-Thing materials
and isolated silhouettes are also verified. A bounded C48/C49 direction
receipt now selects the two source lightning images and their horizontal
mirrors in controlled GPU scenes. Carried objects and directional M613 weapon images now resolve their
source records and event directions in the isolated 3D viewport. Natural
event timing, matched emulator placement and live M11 presentation remain
open. Replace the shallow weapon silhouettes with volumetric weapon models.
D0C's M636 pattern,
rebirth and fluxcage still need their own source routes. The
original startup dungeons contain no stored C14/C15 records; exercise a
natural runtime event and a matched emulator capture before claiming parity.

- Compare the corrected F31 M613 projectile images and orientations with a
  matched original emulator frame; the EN/JP GPU original-media probes verify
  source assets and controlled rendering, not emulator visual parity.

- Compare the isolated F31 D0C pattern overlay with a matched FM Towns
  emulator frame, including F0133 random phase and Thing ordering. The
  deterministic tick-based visual phase preserves gameplay state but is not
  the original render RNG. Verify natural C15 events and live M11 admission.
  The original CD now boots in Tsugaru and yields distinct private startup,
  title, and menu framebuffer captures. Resolve menu input in the emulator
  before using any gameplay frame for a same-state comparison. Pointer
  diagnostics changed during the attempted clicks. One sample showed the
  English menu, but subsequent attempts did not reproduce that transition.

- Exercise C003 harm-non-material and C004 open-door explosions in natural
  F31 gameplay and a matched emulator pose. Their isolated original-media
  GPU frames now match the C001 spell aspect in world and D0C views;
  event timing, ordering, and live M11 presentation remain open.

- Compare natural overlapping D0C events with an original emulator frame.
  The isolated 3D path now composites multiple source patterns in Thing
  list order, with full-frame EN/JP original-media and Mesa checks. Original
  render RNG phase and live M11 presentation remain open.

- Connect the indexed F31 page handoff to the M11 present path. The isolated
  bridge verifies both DAC banks and preserves the source HUD. Verify live
  palette selection, session lifetime and presentation switching with EN/JP.

- Compare additional FM Towns animation frames and timing with Tsugaru.
  The final TITLE frame matches one capture after RGB8 palette expansion.
  Dungeon and interactive menu parity remain open.

- Review the source-calibrated V2.2 camera in additional matched scenes.
  The F31 C696 fit covers D1C–D3C geometry, with residual differences from
  the independently painted original distances.

- Verify the CSB M11 render-thread presenter in a complete application
  and interactive EN/JP sessions. The focused hook probe covers resize and
  source fallback. Replace the finished-art launch gate with F31-only 3D
  admission after verifying the live mode switches and gameplay.

- Investigate the single logical bottom-right pixel differing in the
  Japanese F31 switch capture and verify interactive language transitions.

- Compare natural C15 attack-dependent world effect sizes with a matched
  emulator frame. The isolated 3D path now applies the F31 source scale ratio.

- Extend F31 fields to remaining distance zones and complex occlusion.
  D0/D1 and isolated D2/D3 fields, including outer zones, now pass
  original-media GPU checks.
  The isolated GPU path now accepts the source endgame suppression flag.
  Wire it to the live M11 owner and verify original render RNG phase
  against matched emulator frames.

## Shared CSB dungeon PBR preview

Review the opt-in shared material study during interactive F31 gameplay.
Calibrate UV scale, seams and lighting across wall, ceiling, floor and door
surfaces before considering a default Modern rollout. Actors and fields
still use source-derived materials.

For the Tsugaru prison viewport, bind a matching Firestaff runtime capture
and source-state receipts to the paired capture workflow. The viewport
preparation step alone does not establish parity.

## Modern creature coverage

Verify every creature type and animation in live Modern gameplay, including
overlap and occlusion.

- Review the Bob-authored Ruster and Lord Order in interactive
  Modern gameplay. Compare their silhouettes and colors against the
  available original editions. Replace interpreted details where better
  source evidence exists. The remaining types use shared volumetric models
  or Tripo geometry. Review their source-specific poses and materials in
  matched encounters.

- Review the shared Tripo floor chest during a natural encounter and
  compare its placement and palette with F31. Review the three shared
  faceted gems at close range. Remaining floor objects still use the
  source silhouette path.

## CSB Modern Mummy encounter review

Compare G614 foot placement, front-to-side transitions and G616 fist
height in an uninterrupted encounter against matched F31E/J frames.
Check the close-up cloth folds and attack flip as adjacent creatures
overlap. The original-media tests exercise selected poses separately.

## CSB Modern Stone Golem encounter review

Watch a natural C09 stop through the six-tick fade. Check for foot
sliding and club jitter as the last stride gives way to idle.

Review the volumetric Golem during a natural encounter and compare its
front, side, rear and attack poses with matched original frames. The
original-media GL probe uses a synthetic group substitution. Check
G609 clearance between adjacent clubs and the knee shift as the
Golem moves from its planted stance into the attack. Compare the
G610 club clearance near walls and between adjacent Golems during
turns, along with the stance and stone bands on the bent legs.
Check the G611 club at oblique angles. Review the
G612 club against the forearm in motion, especially the foreshortened
tip and the stone detail across the bent shoulder. The fixed projection
check covers the silhouette and crown only.

Compare the Animated Armour's stride, sword clearance and attack flip
during a natural encounter with matched F31 frames. Check the rear
blade against a wall at both sides of the corridor. Current measurements
use orthographic projections and a substituted group in the GL probe.

Review the shared Oitu in a natural encounter. Check its active-map
colors, scale and attack pose against matched source frames.
Review the shared Rockpile, Couatl and Magenta Worm against matched
F31 frames, including close-up materials and source-specific placement.

Review the Modern C10 sword in a natural CSB encounter. Compare its
floor placement, blade proportions and palette against matched F31
frames. Other weapons and airborne weapon models remain open.

## F31 wall parity follow-up

Verify native palette and wall ornament routing against matched Tsugaru
frames beyond the five controlled poses. Extra lateral non-wall squares
still use the existing handoff and need a source-order review. The
controlled comparison is not a full live gameplay parity test. The packed
startup test now waits for SWITCHTW and passes on both F31 editions.

Review the Modern double-bit axe and Hardcleave during natural CSB
encounters. Compare the head silhouette and haft with F31 bitmap 512.

Review the Modern stone club in a natural encounter against F31 bitmap
543, especially the head width and placement of the sloping handle.

Review the Modern wooden club against F31 bitmap 542 in a natural
encounter, including the grip and head proportions.

Review the Modern bow in a natural encounter against F31 bitmap 513,
including the string attachment and stave curvature.

Review the Modern crossbow in a natural encounter against F31 bitmap 544,
including the prod, bolt rail and stock proportions.

Review floor Slayers in natural encounters against F31 bitmap 545.
Review ordinary arrows against F31 bitmap 515 in a natural encounter.
Verify airborne interpolation and extend modeled flight to other weapons.

Compare flying Slayers in a natural encounter against matched F31 frames.
Verify flight interpolation and extend modeled flight to other weapons.

Review the shared F31 bitmap 510 staff in natural encounters and verify
whether individual identities need distinct Modern geometry.

Review weapon normal and roughness variation in a natural close-up
encounter, especially material transitions and dominant-plane seams.

Review the Modern Morningstar chain and spikes against F31 bitmap 532
in a natural encounter.

Review per-band weapon metalness under changing dungeon lighting in
natural encounters.

Review the quarter-resolution bloom on small emissive objects in live
Modern scenes. Measure sustained 4K and 32:9 frame times on physical displays.

Review flying swords, daggers and axes against matched original encounters,
especially their apparent thickness in end-on views.

Review flying wood and stone clubs in natural encounters against F31
graphics 468–473, including their diagonal pose and reflected views.

## CSB standalone FM Towns route coverage

Compare additional source-confirmed Tsugaru poses on later maps and
under different lighting. F31E and F31J matched the 30-pose map 0 route.
The focused wall-geometry test passes independently of the packed
M11 startup route.

The Japanese saved-game route matched 13 captured frames including
a D3 down stair using the live page 1 palette. Compare other stair
zones and floor ornaments. Extend the save probe to front
inscriptions and alcoves before comparing those scenes. Camera
overrides do not replay simulation changes.

## CSB Modern door shadow review

Review the nine-sample torch shadows in natural encounters with
sliding, rising and destroyed doors. Extend the interior G248 motion
check to the outer edges of moving leaves, grazing angles and multiple
overlapping cutouts.
Measure sustained cost with volumetric lighting at high resolutions.

## CSB Modern door edge review

Inspect sliding, vertical and destroyed doors at oblique angles in
live scenes. The shallow section uses boundary UVs on its edges.
Interior holes retain the source alpha mask and have no extruded rims.

## CSB adaptive resolution measurements

Measure sustained frame pacing and quality transitions in live Modern
gameplay on physical 4K and 32:9 displays. The controller measures
scene work and readback only. Page composition and desktop presentation
remain outside its timing budget.

## CSB Modern torch shadow review

Review wall joins and grazing-angle penumbrae in natural torch
encounters. Compare the ellipsoid shadows on floors, walls and
ornaments with detailed creature silhouettes, including natural flight.
Check how shadows cross the ceiling and wall join as a light passes a
tall creature. The G079 check isolates the ceiling in a fixed view.
Evaluate sampled area lights and sustained performance with multiple
nearby torches. The 4K G613 mask comparison uses a fixed formation.
Measure dynamic crowds with changing light counts and atmospheric
scattering on other GPUs.

## CSB F31J inscription framebuffer

Verify a naturally displayed leading-space wrap against Tsugaru.
The source-backed raster regression uses a synthetic narrow plaque.

## CSB F31 resume dialog captures

Compare the two-choice and English resume dialogs with matched Tsugaru
captures. The verified Japanese capture covers the one-choice notice.

## CSB Modern cinematic rendering

Verify the new scattering, haze and focus during live dungeon movement
and measure sustained frame times on physical 4K and 32:9 displays.
Evaluate eye-specific focus if a supported creature mesh exposes an eye
anchor. The current focus uses projected upper-body geometry.

CSB's fountain is a wall ornament and the Water Elemental is a creature.
The current scene has no independent water plane for real-time planar
reflections, or tree canopy for sunlight shafts. The opt-in planar pass
and ripple controls have been tested on controlled source floor geometry.
Connect them only if a source-backed water surface is identified.
Existing environment reflections remain available on PBR materials.


## CSB Modern Rockpile live attack review

Check the narrower quarter-cell footprint under movement, especially
the exposed dark floor edge at (17,5) looking east. Review the dark
timber, rock shading and orange and white details in the G606 strike.
The static map 1 view from (18,4) looking south has an obstructed
sightline. It cannot replace the moving encounter below.

Repeat the natural F31J route in docs/csb/TSUGARU_CAPTURE.md after the
attack material change. Compare front and attack poses, simultaneous
instances and the red arcs with matched original captures. The focused
GL check uses controlled geometry and does not establish live parity.

## CSB closed teleporter movement

Compare a naturally reached group moving onto a closed teleporter
against the original. Creature-scoped open teleporters and mixed destination lists
remain outside the bounded F0225 path.

## CSB Modern wide-cell integration

Connect the standalone wide visible packets to GPU submission. Add Thing
admission and screen-space HUD composition before enabling a wider
aperture in the runtime.

## CSB Modern smooth HUD verification

Check the smooth HUD with original F31J media, HDR output and a physical
4K display. The available F31J MINI.DAT was rejected at launch.

## F31 inventory after a new game

In the presenter test, opening the inventory after New Game and one
recruited champion drew a blank page in every presentation mode. The
F0807 terminal receipt check rejected C017. Confirm in normal play and fix
the receipt or the check.

## CSB Modern full-display HUD integration

Connect the wide HUD layout to the wide world renderer and route HUD
and world input through their respective coordinate transforms. Verify
actual F31E/J frames and interaction at source size, 4K and 32:9 before
enabling the wide presenter.

## CSB Modern wide world integration

Connect wide Thing candidates to the existing per-aspect actor and
object builders, including off-center doors and effects. Complete
input and HUD routing before enabling the wide GL submission in play.
Check real frames and performance on 4K and 32:9 hardware. The current
GPU tests use the available local GL implementation.

## CSB Modern floor and ceiling visual review

Compare the source-projected floor/ceiling tint and solid-wall contact
shading in matched natural F31E/J scenes. Wide views use mirrored source
extension. Review contact radius and performance on physical 4K/32:9
hardware. The original-media GPU checks cover sampling and geometry only.

## CSB wide creature composition

Extend the opt-in GPU path beyond plain corridors and walls as source-backed
ornament, effect and object adapters become compositable. Verify natural
creature encounters and floor/ceiling appearance in the active presenter.

## CSB wide SDL presenter

The opt-in live compositor falls back to source framing for unsupported
content. Verify natural encounters, overlay transitions and presentation on
physical displays before enabling it by default.

## CSB wide floor ornament drawing

Compose the resolved ornaments in world space with occlusion. Door-front
M552, footprints and ceiling pits remain separate paths.

## CSB wide floor object composition

Verify natural object piles and interactions in the active panoramic
presenter after the remaining content adapters are connected.

## CSB floor ornament decal pass

Connect world-projected floor ornament quads to the GPU with homogeneous
texture sampling, depth bias and wall occlusion. Verify natural scenes.

## CSB wide wall ornament drawing

Verify clipped wall decals and source mirroring in natural scenes.
Connect special wall overlays and inscription plaques.

## CSB floor decal viewport hookup

Decode visible source floor ornaments and submit the projected decals from
the wide viewport, including the shared-texture route. Verify natural
occlusion and the source palette roles before enabling presentation.

## CSB Modern Rive attack

Check the inferred lateral pulse and cadence through the G607/G608
transition in a natural encounter. Review light distortion up close,
hardware frame pacing and reflected attacks against emulator captures.

Verify a natural encounter when a dungeon containing C08 is available.
Review the spacing of the red veil and the depth of the floor lights
from several distances. The controlled F31E/J probes cover both poses
and mirror states. The G608 upper strand now clears the ceiling.

## CSB Modern adaptive resolution performance

Measure sustained frame times and image quality on physical 4K and 32:9
displays. The optional GPU timer excludes SDL composition and CPU work.
Evaluate full-frame pacing before making adaptive resolution the default.

## CSB Modern door-frame coverage

Review natural transitions between centered and lateral door frames.
D1/D2/D3 views now use source-specific models for wall set zero.
The F31E/J dungeon and mini-dungeon maps all select set zero. The
other wall sets have uniform placeholder images in these editions,
so they require separate source evidence before adding geometry.

## CSB Modern panoramic peripheral review

Review the transition from source-projected tint to world-space material
in natural scenes on ultrawide displays. GPU tests verify the fade
function and presentation, but do not establish perceptual quality.

## CSB Modern iron grate review

Review the set-zero grate at oblique angles and during opening and
destruction in natural encounters. Closed front panels have relief.
The other states retain their existing geometry, and distant panels
scale the G248 mask.

## CSB Modern timber door review

Compare G251 in a naturally closed set-one door encounter against
Tsugaru. Review the grain at oblique angles and during opening, when
the moving leaves retain their existing geometry.

## CSB Modern resolved bloom review

Review moving torches and Vexirk casts during adaptive scale changes.
Check the halo near screen edges and during temporal blending. The
G630 centroid test covers interior placements at fixed scales.
Measure sustained GPU timings at 4K and 32:9.

## CSB F0266 larger projectile chains

Verify natural timing and lethal outcomes for mixed-square kinetic
triples. Chains above three and other projectile categories remain
guarded pending separate source-backed tests.

## CSB G544 and G500 visual review

Review the Crossbow and Speedbow in natural floor and flight poses,
and the G500 scroll at oblique angles. Controlled GPU probes do not
establish natural encounter appearance.

## CSB G513 Claw Bow review

Review the asymmetric limbs and string in natural floor and flight
poses against the original aspect.

## CSB native D3C stair with group overlay

Verify the map-1 D3C stair in a pose containing a Rock Pile once the
standalone probe includes the group overlay. The D3L pose already
matches the Tsugaru indexed viewport.

## CSB F0266 four-projectile follow-up

Verify natural timing and lethal outcomes for four kinetic projectiles.
More than two per square and other categories remain guarded.

## CSB G516 Dagger review

Review the dagger in natural floor and flight poses against Tsugaru.

## CSB Modern ultrawide contact cache review

Measure the contact cache threshold on discrete GPUs and inspect moving
depth boundaries on physical 32:9 displays. Compare the scaled cache
with direct contact during temporal jitter and camera movement.

## CSB G512 axe review

Review both crescent silhouettes in natural Axe and Hardcleave encounters.

## CSB Modern multi-torch review

Measure per-light wall filtering in natural scenes with several torches,
including masked doors and grazing penumbrae, on additional GPU drivers.

## CSB F0267 self-target teleporter limits

Off-map and attacking cases remain guarded. Original CSB dungeons have no C01 records for a natural
encounter comparison.

## CSB G545 and G515 flight review

Compare the Slayer vanes and Arrow feather strips in natural flight.

## CSB Modern higher-resolution environment review

Measure uncached palette changes and startup on slower CPUs after the
half-grid diffuse convolution optimization. Inspect
rough and polished reflections in natural scenes on 4K displays.
The lighting study remains bounded to a 256×128 input PFM.

## CSB G510 weapon review

Inspect the six shared shaft variants during natural throws and in-hand
presentation.

## CSB F0267 remaining self-target limits

Absolute and relative rotations cover centered active non-attacking
groups and single full-size noncentered groups on silent and audible
self-target C01. Other teleporter and group states
remain guarded and need separate source-backed evidence.

## CSB G511 sword review

Inspect the shared sword mesh in natural throws and close views.

## CSB Modern distant temporal history review

Inspect distant edges and sloping floors during camera turns for ghosting
and history loss on a physical 4K or ultrawide display. Measure sustained
frame times with the extra depth checks on sloping surfaces.

## CSB Modern native contact cache review

Check grazing ceilings and narrow shadow boundaries during motion
at odd viewport sizes and non-integer scene scales. The half-size
cache still interpolates between samples of compatible depth.

Review moving depth edges and measure sustained native 4K and 32:9
performance on discrete GPUs. The controlled corridor A/B is not a
substitute for natural-scene visual review.

## CSB G520 mace review

Inspect the Mace and Mace of Order in natural throws and close views.

## CSB creature teleporter follow-up

Source-test mixed chains, occupied and cross-map C01 targets and projectile
interactions before admitting them. Original CSB has no native C01 records
for natural encounter comparison.

## CSB Modern normal-map rounding review

Check glints on glossy actors and iron doors during camera movement.
Review subtle surface variation near the 8-bit rounding bound at mip
transitions and reduced scene scales.

## CSB Modern grazing ceiling review

Review the bounded anisotropic normal attenuation during camera motion.
The ceiling remains visibly foreshortened in the fixed dungeon camera.

## CSB G541 Vorpal Blade review

Compare the black lower edge, hooked guard and pale ridge during natural
throws and close views, including the C21 to C14 transition. The G541
shadow shares palette index zero with the blade and guard.

## CSB Modern presenter performance

Measure the temporal-enabled presenter on discrete GPUs during natural
movement and with multiple actors and torches. The controlled C22 shared
output benchmark on the local Radeon integrated GPU remains above a 60 Hz
frame budget even at 50% scene scale. Three samples are insufficient for
sustained frame-time or pacing conclusions.

## CSB G550 Serpent Staff review

Inspect the serpent eye and coil in natural throws and close views.

## CSB two-hop teleporter follow-up

Verify natural timing and lethal outcomes. Mixed and longer chains and
cross-map destinations remain guarded.

## CSB G529 Sceptre of Lyf review

Inspect the forked setting and reflections through the C21 to C14
transition during a natural throw. The flight test uses a staged projectile.

## CSB Modern masonry frame review

Inspect side returns and lintels at close range in natural wall encounters.

## CSB G531 Dragon Spit review

Inspect the flared head in close views and through the C21 to C14 transition
during natural throws. The controlled projection now matches the brown tip.

## CSB Modern autofocus review

Inspect focus transitions with partially occluded creatures and verify
the eye region in natural encounters. Check distant and subpixel facets
at reduced scene scale, where a triangle may cover no sampled center.

## CSB G564 Horn of Fear review

Inspect the opening and surface finish in close views and through the C21 to
C14 transition in natural throws. Review the shading of the raised bands.

## CSB G530 Wand and Teowand review

Inspect the shared shape and distinct inventory colors in natural encounters.

## CSB G537 ring review

Inspect the Eye of Time and Stormring during natural throws and close views.

## CSB G581 Firestaff review

Inspect the static flame geometry in close views and natural throws.

## CSB G577 Magnifier review

Inspect the lens and handle in close views and natural throws.

## CSB G576 Lock Picks review

Inspect the leather folds and clasp during natural throws and close views.
Check C21 to C14 visibility during motion. The controlled D2 flight probe
showed only 12 to 15 changed pixels.

## CSB G574 Choker review

Inspect the blue setting and the opening in the black band during close
views and natural throws through the C21 to C14 transition.

## CSB G572 Rabbit's Foot review

Inspect the charm in close views and natural throws.

## CSB G571 Rope review

Inspect the coil in close views and a natural throw through landing.

## CSB G563 Mirror of Dawn review

Inspect the Mirror of Dawn in close views and natural throws. Check the
glint and grip through the C21 to C14 transition. The G563 black trim at
(18,5) and (28,11) differs from both modeled projections.

## CSB G557 Moonstone review

Inspect the chain bends and stone reflection during close views and
natural throws through the C21 to C14 transition.

## CSB G558 pendant review

Inspect the crossed cord and the red stone of both pendants in close views
and natural throws through the C21 to C14 transition.

## CSB Magical Box visual review

Inspect both settings and handles in close views and natural throws.

## CSB Ashes visual review

Inspect the pile and grain in close views and natural throws. Check
whether the 53 palette changes at C14 are visible during movement.

## CSB Bones visual review

Inspect rib placement in close views and natural throws.

## CSB Corbum visual review

Review the core colors against G573. Inspect the sparks and facets of
Corbum and Zokathra in close views and natural throws through C14.

## CSB G514 amulet visual review

Review chain proportions and additional silhouette coverage in close views
and natural throws.

## CSB F31 new-game follow-up

Investigate the pre-existing broad M11 handoff test crash and failures.
Verify longer fresh-dungeon routes and natural saves in the emulator.

## CSB adjacent fireball follow-up

Verify lethal bursts and natural combat timing in original-media routes.

## CSB G517 and G561 key visual review

Review both keys in close views and through natural throws.

## CSB adjacent lightning follow-up

Verify lethal lightning and natural encounter timing.

## CSB adjacent poison bolt follow-up

Verify lethal poison and natural encounter timing.

## CSB coin visual review

Review the three stamps in close views and natural throws.

## CSB Modern sloping depth of field review

Review focus transitions across sloped floors and occlusion boundaries
in natural scenes on physical displays.

## CSB F31 candidate panel follow-up

Complete source-backed slot frames, icons and right-side controls, then
compare the full candidate panel with Tsugaru captures.

## CSB adjacent poison cloud follow-up

Verify natural cloud timing and lethal effects.

## CSB G505 waterskin review

Inspect the strap and closure in close views and natural throws.

## CSB attacking teleport follow-up

Verify natural attacking-group teleports and lethal outcomes.

## CSB flask visual review

Review glass transmission and natural throws in close views.

## CSB Modern object review

Compare all object packets against F31 and Modern captures using the
[object scorecard](docs/CSB_MODERN_OBJECT_SCORECARD.md). Inspect G527
cob edges, coin rims, helmet and waterskin seams, and G498 chest
normal orientation in both mirror states before changing geometry.

## CSB G527 corn review

Inspect leaf depth and natural throws in close views.

## CSB G525 cheese review

Review the wax cap and drips in close views and natural throws.

## CSB F31 cursor follow-up

Extend source cursor ownership beyond the candidate panel and verify
interactive transitions in the native SDL host.

## CSB G526 apple review

Review leaf depth and natural throws.

## CSB G524 bread review

Review scoring and depth during natural play.

## CSB G569 Worm Round review

Review bore depth and folds during natural throws.

## CSB G570 Screamer Slice review

Review thickness and dimples during natural play.

## CSB G504 Shank review

Review the joint depth and natural throws.

## CSB G565 Dragon Steak review

Review reverse, depth and natural throws.

## CSB loose gem review

Review cut depth and natural throws for all three gems.

## CSB round flask review

Review surface finish and natural poses.

## CSB G570 distance transition

Review natural movement across the detail threshold and measure sustained
frame times in crowded 4K and 32:9 scenes.

## CSB G569 distance transition

Review natural transitions and sustained 4K and 32:9 frame times.

## CSB G527 distance transition

Review natural transitions and sustained frame times on 4K and 32:9.

## CSB G525 distance transition

Review natural transitions and sustained frame times.

## CSB G565 distance transition

Review natural transitions and sustained frame times.

## CSB G498 chest distance transition

Review natural side views and sustained frame times.

## CSB G504 distance transition

Review natural throws and sustained frame times.

## CSB Modern panoramic framebuffer review

Measure sustained frame times on physical 4K and 32:9 displays with the
adaptive scaler and effects enabled.

## CSB G526 apple distance transition

Review natural throws and leaf depth, and measure sustained frame times.

## CSB G524 bread distance transition

Review natural throws and crust depth, and measure sustained frame times.

## CSB Modern high-resolution throughput

The integrated GPU benchmark remains below 60 fps at 70% scene scale.
The scaled contact cache, native display variant and shared depth plane
reduced display time on the local Radeon. Zero-torch specialization
reduced native 4K scene time in the fixed C22 benchmark. Bright-wall
parallax skipping reduced native ultrawide scene time.
Profile remaining scene and post costs on other GPUs, then measure
sustained gameplay with the HUD and presentation enabled.

## CSB G566/G567 distance transition

Review natural throws and closure detail, and measure sustained frame times.

## CSB G505 distance transition

Review strap and closure during natural throws and measure sustained frame times.

## CSB cross-map scent tracking

Verify natural monster tracking after a party crosses a pit or teleporter.
The controlled F31E fixture covers scent updates only.

## CSB G540 distance review

Inspect the gaps between ribs and the ends of long bones during natural
throws across C14. Compare the remaining 65 silhouette differences with
the original floor graphic before adjusting the thinner shafts.

## CSB G549 distance review

Inspect the spur and bark of the Stick during natural throws across
C14, especially when the branch is nearly edge-on.

## CSB Rock and Flamitt flight review

Review natural throws and close-up rotation against the source aspects.

## CSB G511 distance review

Compare the G479 guard tips and pommel with the 25 differing silhouette
samples. Check the five grip wraps in natural motion across C14.

## CSB G542 distance review

Inspect the six remaining silhouette differences and the bark near the
knot as the club turns in natural flight across C14.

## CSB F0266 remaining crossings

Owned kinetic pairs now resolve F0216 independently in F0266 scan order.
A single adjacent fireball, lightning, poison bolt or poison cloud can
follow owned kinetic impacts on a corridor. A single source explosive can
also precede an adjacent kinetic or explosive impact. Extend source-backed
tests to other mixed chains and non-corridor crossings. Destination open
doors and open or imaginary fake walls now use the same bounded scan.
Forward and sideways departures from stairs and departures from
teleporters also scan the source and destination. Destination impacts
now use the source rear-cell fallback when a leading cell is empty.
Opening a pit under the party also scans the same source square.
Opening-square group moves on the party map now handle two owned kinetic
C14s, one supported spell C14, or a poison bolt/cloud pair. Thrown armour,
scrolls, ordinary potions and flat containers now use their authenticated
F0216 source instead of stopping the opening-square scan. Nested containers,
other unowned projectiles and larger group projectile chains remain open. The F31E/J
dungeon tests control projectile placement and geometry. Review natural
encounters and the remaining unowned projectile fallback.

- Review floor and ceiling stability during continuous movement in Tsugaru-matched views, including wide and 4K output. The floor regression currently covers one fixed pose.


## CSB G543 distance review

Compare the 31 remaining outline differences along the head and haft
with the original G543 image. Review the pale patches in natural flight.

- Measure sustained shared-output adaptive scaling and transitions at 4K and 32:9 on physical GPUs.


## CSB G548 distance review

Compare the four blade widths with the 58 differing G481 silhouette
samples. Check edge visibility during natural throws across C14.

- Profile the remaining 4K post-processing cost on integrated and discrete GPUs. The local controlled corridor still exceeds 16.7 ms at 70 percent scene scale.


## CSB G547 distance review

Inspect the dark sample at column 23 under the vanes and the visibility
of the needle in natural combat across C14.


## CSB G515 distance review

Inspect the seven feather stripes and silver point in natural arrow
flight at the C14 transition, especially in the narrow G454 view.


## CSB G545 distance review

Compare the seven remaining outline differences with the original
G545 head, nock and feathers. Check natural flight across C14.

## CSB scaled scene resolve review

Review temporal stability and fine detail during natural movement at 70
percent scale on 4K and 32:9 displays. Compare colored contours against
native rendering during motion and measure sustained frame times. The
G248 check uses a controlled background and tests local channel bounds.

## CSB Giggler magic-map panel selection

Verify the F0193 magic-map-panel branch and its random hand selection against
a naturally reached encounter. The queued original-media test covers the
normal action-hand path and possession ordering.

## CSB Modern geometry reuse profiling

Measure end-to-end frame times during continuous movement and door
animation at 4K and 32:9. The current CPU measurement covers stationary
scene preparation only.

## CSB G536 natural flight review

Compare the Flamitt's cuff, thumb and embers during natural throws and
oblique views against Tsugaru.

Measure static GPU upload savings and byte-comparison cost during
continuous movement and planar reflection at 4K and 32:9.

Verify the invalid-query fallback with a live shared SDL window on
drivers that report unusable elapsed times.

Compare G520 Mace bevels and shaft highlights during natural throws and
oblique views against Tsugaru.

Compare G564 Horn of Fear depth and flight against Tsugaru during natural
throws.

## CSB native HDR10 validation

Verify ST2084 swapchain negotiation and output on a physical HDR display.
Profile the CPU PQ encoder at 4K and 32:9 and investigate GPU encoding.

## CSB Modern Sceptre motion follow-up

Compare G529 during natural throws against matched Tsugaru frames.
The controlled tests cover the floor and flight projections only.

## CSB F0349 panel presentation follow-up

Compare the food/water/poisoned panel's final raster during natural
consumption against Tsugaru. The focused original-media checks verify
source redraw ownership and controlled consumable effects.


## CSB F0338 torch timing follow-up

The original MINI fixture checks the 512-tick charge boundary and
palette refresh, including the final charge clearing DoNotDiscard.
It borrows a real C05 record and controls the hand and charge; natural
torch depletion and visual comparison during play remain open.

## CSB Make New Adventure follow-up

Verify the complete F7020 utility interaction before admitting equipped
source champions. DM source imports remain outside the bounded CSB-prison
transfer.

CEDTINCI.C F7090 copies champions with F7088, then passes the source
GAME to F7020 while clearing destination slots. CEDT007.C F7067/F7068
access the passed GAME's champions. The literal call appears to update
source statistics after the copy, unlike the intent in the F7090
comment. Preserve the empty-slot gate until the F31 utility behavior and
subsequent source ownership are established.

## CSB passable geometry group bumps

Verify F0366 group reactions on naturally opened doors and fake walls
during play. The F31E/J regression uses controlled group placement and
passable source-square states.

## CSB F0319 inventory death follow-up

Verify selected-inventory closure and held controls during a natural
F31 combat death. The focused original-dungeon test controls damage
and checks runtime ownership only.

## CSB Modern bloom border motion

Review bright sparks entering and leaving the viewport during
natural movement. The clipped bloom kernel cannot include sources
outside the rendered view. Measure sustained cost on physical GPUs.

## CSB Modern native contact performance

Measure direct native contact shading against the former half cache
on physical 4K and ultrawide GPUs in sustained scenes. Short software
GL runs gave mixed timing results.

## CSB Modern temporal border motion

Review newly revealed pixels at the screen edges during natural turns.
Measure sustained temporal resolve cost on physical GPUs.

## CSB Modern vertical motion review

Review temporal blur on vertically moving objects and actors during
natural play. The controlled original Mummy translation verifies the
renderer motion path without establishing source flight timing.

## CSB Modern scattering transition review

Review torch-lit haze during camera motion and across shadow boundaries.
The six-sample quadrature remains an approximation. Measure sustained
cost with several nearby flames on physical GPUs.

## CSB Modern field extinction review

Review G076/G077 field color during natural movement and at the normal
Modern atmosphere density. The controlled original-texture check uses
extreme density and does not measure sustained field-only GPU cost.

## CSB Modern field filtering motion review

Review G076/G077 tile seams and minification during natural camera
movement. The controlled supersampled comparison does not establish
temporal stability or sustained GPU cost.

## CSB Modern horizontal projection motion review

Review G078/G079 tint during natural turns and transitions between source
squares. The controlled translation check covers only lateral and
forward motion. Sustained GPU cost remains unmeasured.


## CSB F0165 remaining projectile interactions

Off-map group reclamation preserves an independent C14 on the same
square. Authenticated C48 grace projectiles are also preserved on the
party map. C49s in unoccupied F0176 cells and authenticated C05s
against nonmaterial groups can also be preserved. Damaging occupied-cell
impacts and natural generator exhaustion remain open.

## CSB Modern minified masonry motion

Review G097 tint and relief during grazing camera movement and measure
sustained GPU cost at reduced scene scales. The supersampled source test
covers one controlled footprint.

## CSB F0252 changing door state

A queued group move can reach a door that closed after planning.
The bounded solitary-C00 path is verified with original MINI records.
Review mixed door lists and natural timer ordering.

## CSB Modern Slime Devil placement

Compare centered C01 at other depths and viewing directions against
Tsugaru. Review packed-cell groups, occlusion and natural movement.
The D1C fit uses a depth approximation for the source bitmap.

## CSB Modern source lighting coverage

Compare front-wall fill at more source depths and light rows. Check
side-wall, floor and ceiling brightness against matched Tsugaru poses.
The map-5 crop does not establish full-scene lighting parity.

Review distant floor fill during lateral movement and at stair
transitions. The controlled floor crops do not establish shadow
contrast or full-scene lighting parity.

## CSB Modern down stairs

Compare D1C and D2C down stairs while turning and walking onto the stairs.
Review stair transitions and side views during movement against Tsugaru.
The centered G120/G118/G116 and side G123/G124/G122 fits do not
establish the geometry or lighting of the lower level.

## CSB F0267 excluded groups with complex possessions

Up to two flat carried objects and a centered single or up to four
noncentered screamers' fixed drops on an off-party excluded-group hop
are covered by controlled F31E/J MINI tests. Other fixed-drop creatures,
combined fixed and carried drops, longer or nested possessions, exhausted
pools, occupied destinations and natural theft-to-teleporter timing remain
unverified.

## CSB Modern front up stair follow-up

Review the D1 upper opening and D1/D2/D3 rail joints during a natural
stair transition. The distant paintings remain an approximate fit.

## CSB Modern intermediate wall illumination review

Compare side walls in motion and under other light levels. The D2
side crop remains darker than the source and D3 faces have mixed errors.

## CSB Modern occupied stair review

Review the occupied front-down stair during a natural level transition.
Compare the near post taper and rail joints against the F31 view.
## CSB F0267 remaining fixed drops

Verify other fixed-drop creatures, noncentered or multiple golems,
and combined fixed and carried possessions on excluded-map hops.
Natural timing and exhausted-pool reclamation remain unverified.

## CSB F0267 skeleton follow-up

Other skeleton layouts, combined fixed and carried possessions, and
natural excluded-map timing remain unverified. Exhausted-pool
reclamation is outside the bounded path.

## CSB F0267 animated armour follow-up

Verify noncentered or multiple C18 groups and combined fixed and carried
possessions. Natural excluded-map timing and exhausted-pool reclamation
remain outside the bounded path.

## CSB Modern occupied side-stair transitions

The D0C side view keeps its floor and ceiling. Verify natural sideways
entry and exit, including camera interpolation and occlusion near walls.
## CSB F0267 red dragon follow-up

Verify other C24 layouts and combined fixed and carried possessions.
Natural excluded-map timing and exhausted-pool reclamation remain
outside the bounded path.

## CSB Modern near side-stair edge review

Inspect the near timber during natural lateral movement. Controlled
D0L/R views do not prove transition timing or occlusion.

## CSB F0267 rock pile follow-up

Other C07 layouts, carried possessions, natural excluded-map timing and
exhausted-pool reclamation remain outside the bounded path.

## CSB F0267 worm follow-up

Other C15 layouts, carried possessions, natural excluded-map timing and
exhausted-pool reclamation remain outside the bounded path.

## CSB F0267 pain rat follow-up

Other C04 layouts, carried possessions, natural excluded-map timing and
exhausted-pool reclamation remain outside the bounded path.

- Compare natural D1L/R front-down stair transitions against Tsugaru.
  The G119 band tests cover stationary views.

## CSB F0267 pain rat pair follow-up

Larger C04 groups, carried possessions, natural excluded-map timing and
exhausted-pool reclamation remain outside the bounded path.

## CSB F0267 combined possessions follow-up

Verify other fixed-drop creatures carrying objects, nested or longer
Slot chains and natural excluded-map timing. Exhausted-pool reclamation
remains outside the bounded path.

- Compare natural D1L/R front-up stair transitions and improve the
  G112 material brightness against Tsugaru.

## CSB F0267 animated armour pair follow-up

Other C18 group sizes and carried chains, natural excluded-map timing
and exhausted-pool reclamation remain outside the bounded path.

## CSB F0267 animated armour quartet follow-up

Other C18 group and carried layouts, natural crossing timing and
exhausted-pool reclamation remain outside the bounded path.

## CSB F0267 skeleton carried follow-up

Other C12 group and carried layouts, natural crossing timing and
exhausted-pool reclamation remain outside the bounded path.

## CSB Modern palette transition performance

Measure repeated live torch and creature-palette changes at 4K and 32:9.
The controlled F31E/J light-row round trip does not measure atlas upload
latency or natural transition frame pacing.

## CSB F0267 sensor timing

Compare natural levitating and nonlevitating group movement over floor
sensors with the original runtime. The controlled F31E/J tests cover
F0276 bypass on both ends of a single linked-group move.
## CSB Modern four-view creature review

Complete the provisional four-pose review in
[the figure baseline](docs/CSB_MODERN_FIGURE_BASELINE.md). Check each
material under multiple lights and active map palettes, in motion and at 4K.
Review natural encounters and inferred views. C05 and C25 lack native F31
references and C26 has only a front view. Track the source coverage in
[Modern creature references](docs/csb/MODERN_CREATURE_REFERENCES.md).


- Review the corrected Boulder and torch materials in natural gameplay
  under multiple lights and at close range. Their catalog scores remain
  provisional.


- Review the chest's angular corner highlights and timber grain at
  natural gameplay distances and under changing light.
