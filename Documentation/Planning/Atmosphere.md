# Visual atmosphere · reading the room

[Plan](README.md) · [First chapter](FirstChapter.md) · [Mechanics research](Research.md) · [Art pipeline](../Implementation.md#art-pipeline)

**Research and playtest guide · 2026-12-29.** Compare the 0.1.0 baseline with The Empty Shift in local 0.7.0.
The table below gives the original treatments and questions for a player review.

## What to look at in Fallout (1997)

| Compare | Look for |
| --- | --- |
| [Cave](https://shared.akamai.steamstatic.com/store_item_assets/steam/apps/38400/ss_b0af8ed55a0a71c8d3560de34897ac4ed0b2f004.1920x1080.jpg?t=1572025441) and [machine room](https://www.rpgfan.com/wp-content/uploads/2024/04/Fallout-Screenshot-005.webp) | The stone edge is irregular, the machine room sharply cut away. Both make the space around the moving figure quieter than the perimeter. The bright bones in one and cable in the other invite a second look. |
| [Scrap gate](https://shared.akamai.steamstatic.com/store_item_assets/steam/apps/38400/ss_b3df403b5700498031ae09a5fe888741641da402.1920x1080.jpg?t=1572025441) and the farm in [Bethesda’s gallery](https://fallout.bethesda.net/en-US/games/fallout) | One community reuses discarded metal, another tills straight rows. Each landscape makes a specific kind of daily labor visible before anyone speaks. |
| [Street](https://shared.akamai.steamstatic.com/store_item_assets/steam/apps/38400/ss_6c578ed231f8320c003c9ca2684e5d00aa0dfc69.1920x1080.jpg?t=1572025441) and [night travel](https://www.rpgfan.com/wp-content/uploads/2024/04/Fallout-Screenshot-008.webp) | Open ground separates figures from clutter. At night the feedback panel can become the brightest thing on screen. Check what it pulls attention away from. |
| [Portrait](https://shared.akamai.steamstatic.com/store_item_assets/steam/apps/38400/ss_87e2a0835387d9a01b1dbcd51f5baa68bc95fe1b.1920x1080.jpg?t=1572025441) and [overhead dialogue](https://www.rpgfan.com/wp-content/uploads/2024/04/Fallout-Screenshot-003.webp) | The speaker can fill the image or stay inside a room. A stable reply area helps the player recognize the decision in either case. |
| [Printed map](https://www.rpgfan.com/wp-content/uploads/2024/04/Fallout-Screenshot-007.webp) and [partly explored terrain](https://www.rpgfan.com/wp-content/uploads/2024/04/Fallout-Screenshot-009.webp) | A familiar set of controls survives a major change in what the map reveals. Test whether a player can distinguish known information from a possible destination. |

## Why the presentation holds together

- **Scale.** [Tim Cain’s GDC slides, pp. 21 and 30–32](https://media.gdcvault.com/gdc2012/slides/Design%20Track/Cain_Timothy_Classic_Game_Postmortem_Fallout.pdf#page=21)
  describe a cavalier oblique view and a 640 × 480 display with 256 simultaneous colors.
  The useful question for our orthographic camera is what survives at small size.
  Keep [decision 002](../Decisions.md#002--fixed-orthographic-cave) while testing that question.
- **Material.** In [World on Fire](https://www.shacknews.com/article/114982/world-on-fire-the-oral-history-of-fallout-and-fallout-2), Scott Everts describes varying repeated floors
  and Leonard Boyarsky treats the interface as something a person in the setting could find.
  Compare how wear locates a handle on a machine and how it signals a button on a panel.
- **Tone.** In [Art of the Title](https://www.artofthetitle.com/title/fallout-a-post-nuclear-role-playing-game/), Cain and Boyarsky discuss a cheery recording
  over an increasingly bleak reveal. Watch the change in scale from screen to surroundings.
  The mismatch tells the player something is wrong before an explanation arrives.
- **Sound.** [Mark Morgan’s account](https://www.pcgamer.com/interview-mark-morgan-composer-on-wasteland-2-fallout-and-fallout-new-vegas/) describes a dark ambient approach.
  A [player review](https://www.rpgfan.com/review/fallout/) barely registers the music.
  The [soundtrack reviewer](https://www.rpgfan.com/music-review/fallout-the-soundtrack/) hears possible distant voices.
  An ambiguous texture can suggest a place. A clue that changes the objective needs a clearer signal.

## Apply the questions to Shaft Nine

The 0.1.0 render shows the exit spur ending in rubble near the crawlers.
Both banded chests have lamps, and four crystal beds already glow at the perimeter.
See [scenery](../../Source/Fallouch/CaveScenery.cpp) and [spawn positions](../../Source/Fallouch/CaveEncounter.cpp).
These details informed the [playable investigation](FirstChapter.md).

| Art review question | Original treatment to compare | How to check it |
| --- | --- | --- |
| Can the miner investigate safely? | Expose a short length of rail near the starting boots. Show the same worn edge disappearing under shale toward IX. Leave the existing exit track in place. | Before moving, ask where the knocks came from. A first inspection must be possible without crossing the danger line. |
| Which chest belongs to the shift crew? | Give the near chest a hinged tally rack, six rubbed brass hooks and a square painted label. Leave the distant chest plain. | Hide markers. Ask which box might hold attendance records. Check the lid silhouette in grayscale. |
| Is the rail signal different from the exit? | Keep steady warm light at IX. Give the rail a row of six latching indicators, a synchronized caption and six spaced impacts. Leave crystal glow steady. | With sound muted, identify the count and next action. With no color, distinguish a new signal from an open exit. |
| What does the radio choice change? | Keep the room in view. Place a channel name and intended audience beside each reply. A moving needle can confirm transmission. | Cancel once, then call. Read back who heard it from the journal after reload. |
| What happened to the people below? | Leave a freshly whitewashed end-of-shift notice above older tide marks. Under it, show the blank row where the tags belong. | Ask what contradicts the notice before giving the player the explanation. |

## Review sequence

1. Compare baseline and chapter at both viewport sizes in the [setup guide](../Setup.md#verification).
2. At thumbnail size, point to the miner, both threats, the possible clue and IX. Repeat without color.
3. Listen for the gap between the last impact and the room tone. Repeat muted with captions.
4. Start combat. Ask the player to trace a gold route around a pillar and find a violet diamond.
   Hover over it. Can the player match each hit percentage to its crawler when both stand close together?
   Can they still see both crawlers and predict the [cost of reaching and pulling the switch](Rules.md#combat)?
5. Record missed cues and the first place each player looked. Change one cue at a time.
   The [test script](../Setup.md#verification) captures both scenes. Player review is still open.
