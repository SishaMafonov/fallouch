# Mechanics research

[Plan](README.md) · [Visual atmosphere](Atmosphere.md) · [Implementation order](Roadmap.md) · [Test plan](Verification.md)

The [English manual](https://cdn.akamai.steamstatic.com/steam/apps/38400/manuals/Fallout_manual_English.pdf) describes the intended player experience.
The [walkthrough](https://lemmings19.github.io/fallout-1-walkthrough/#intro) is Per Jorner's guide, version 1.1.1.
It includes observations from a particular game version, opinions and uncertain reports.
Use those as playtest warnings. The table mixes implemented chapter rules and longer-term proposals.
See [combat movement and costs](Rules.md#combat) for the playable chapter.

## Reading map

Numbers refer to PDF viewer pages, starting with the cover at 1.
The walkthrough links open the corresponding sections. Both documents have local copies in the ignored library.

| Manual | Guide | Implication for Fallouch |
| --- | --- | --- |
| [Tutorial, 14–19](https://cdn.akamai.steamstatic.com/steam/apps/38400/manuals/Fallout_manual_English.pdf#page=14) | [Preparation](https://lemmings19.github.io/fallout-1-walkthrough/#prep) | Teach inspection, movement and the first consequential choice in the room. Keep help available after the first input. |
| [Character creation, 21–38](https://cdn.akamai.steamstatic.com/steam/apps/38400/manuals/Fallout_manual_English.pdf#page=21) | [Build advice](https://lemmings19.github.io/fallout-1-walkthrough/#char) | A choice can look useful in a menu yet lack opportunities in play. Give each specialty a visible use before expanding the list. |
| [Cursors and actions, 47–55](https://cdn.akamai.steamstatic.com/steam/apps/38400/manuals/Fallout_manual_English.pdf#page=47) | [Items](https://lemmings19.github.io/fallout-1-walkthrough/#items) | Make the intended verb and target visible. Keep evidence outside ordinary stacks so selling or moving supplies cannot hide a critical clue. |
| [Reputation and dialogue, 59, 67–69](https://cdn.akamai.steamstatic.com/steam/apps/38400/manuals/Fallout_manual_English.pdf#page=68) | [Limited dialogue](https://lemmings19.github.io/fallout-1-walkthrough/#stupid) | Knowledge can unlock responses. Give every build a plain-language way to learn the stakes and finish. |
| [Barter, 70–71](https://cdn.akamai.steamstatic.com/steam/apps/38400/manuals/Fallout_manual_English.pdf#page=70) | [Item edge cases](https://lemmings19.github.io/fallout-1-walkthrough/#items) | Preview both sides of a trade. Validate capacity and ownership together before moving anything. |
| [Journal and travel, 60–66](https://cdn.akamai.steamstatic.com/steam/apps/38400/manuals/Fallout_manual_English.pdf#page=60) | [Route timing](https://lemmings19.github.io/fallout-1-walkthrough/#areas) · [Encounters](https://lemmings19.github.io/fallout-1-walkthrough/#encounter) | Show elapsed time and the next deadline before travel. Avoid unseen time costs while reading. |
| [Turns and movement, 79–82](https://cdn.akamai.steamstatic.com/steam/apps/38400/manuals/Fallout_manual_English.pdf#page=81) | [Combat](https://lemmings19.github.io/fallout-1-walkthrough/#combat) | Movement, gear and attacks compete for a turn. Derive the preview and charge from one calculation, including detours. |
| [Accuracy and damage, 83–91](https://cdn.akamai.steamstatic.com/steam/apps/38400/manuals/Fallout_manual_English.pdf#page=83) | [Combat](https://lemmings19.github.io/fallout-1-walkthrough/#combat) · [Companions](https://lemmings19.github.io/fallout-1-walkthrough/#npc) | Check obstruction on every attack. Prevent friendly fire and off-map pursuits before introducing allies. |
| [Advancement, 99–111](https://cdn.akamai.steamstatic.com/steam/apps/38400/manuals/Fallout_manual_English.pdf#page=99) | [Character design](https://lemmings19.github.io/fallout-1-walkthrough/#char) | Reward resolving the objective once, with equivalent advancement for peaceful and violent routes. |
| [Saving, 72–74](https://cdn.akamai.steamstatic.com/steam/apps/38400/manuals/Fallout_manual_English.pdf#page=72) | [Reported bugs](https://lemmings19.github.io/fallout-1-walkthrough/#addenda) · [Endings](https://lemmings19.github.io/fallout-1-walkthrough/#end) | Test hostility after reload, changes in event order, skipped areas and an explicit fallback for each outcome. |

## Three decisions this changes

1. **A quest can end while enemies live.** The original kill counter could not represent a diversion.
   The [chapter](FirstChapter.md) now stores the route chosen separately from creature health.
2. **Menus must not change action costs.** The manual distinguishes opening inventory from using items.
   The guide reports alternative ways to use items during combat. In Shaft Nine a dressing costs 2 AP
   after opening inventory for 2 AP. Saving with the pack open preserves the access already paid for.
3. **A scene cannot be the only record of a decision.** The guide describes outcomes that depend
   on previous visits and event ordering. Resolve the ending from saved facts and show the reasons.
   See [campaign outcomes](Story.md) and [boundary tests](Verification.md).

The annotated source documents remain research material. Treat reported exploits as regression cases,
and use the game's own tuning values and original events.
