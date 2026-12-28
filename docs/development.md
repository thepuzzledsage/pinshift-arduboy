# Making Pinshift

**E.L. Pineau · House of Pineau**

Pinshift began as three rooms. The design question was how to make a puzzle feel alive without making the player race a clock. Runner keeps moving while the player studies the board. A flip changes the route immediately.

## A rebound inside Runner

Early prototypes used a physics lab to compare rebounds. In the game, the spring is part of Runner's response to contact. Hooke's law makes the restoring force proportional to compression. Boyle's law increases the internal pressure as Runner's volume shrinks. The solver uses the work stored during compression to calculate the impulse. The lab eventually left the game.

## Building the ladder

The first five rooms introduced the grid. At 20 rooms the game gained its illustrated title. By 25 rooms, Easy and Hard shared the same layouts, with a flip allowance in Hard. The 30-room build added the hidden room selector so later puzzles could be tested directly.

AI-assisted design and automated searches helped generate candidate layouts and compare routes. Human playtesting shaped the controls, art, and feel of Runner's turns. A solver checked fixed arrangements and looked for shortcuts available when the player flips pieces while Runner moves.

## Why the last two rooms feel different

<details>
<summary>Final-room design notes with solution spoilers</summary>

With 16 deflectors, there are 65,536 possible arrangements. Last Holdout and Full Tilt each have one winning arrangement. In Last Holdout one piece already faces the right way. In Full Tilt every piece has to turn. The last room asks for one more flip, though spotting which piece to leave alone in Room 49 can be harder.

</details>

## Making room for the ending

The Room 49 completion card went slightly over the 60 Hz frame budget. Drawing each wall directly into the two display pages it spans kept the same pixels and brought the slowest recorded frame below 15 ms. Full Tilt ends with a crown for Runner.
