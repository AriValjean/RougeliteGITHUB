# Pacts

Pathfinder: Other Earth \| Design draft

Pacts offer a temporary handicap in exchange for a benefit earned after completing a set number of combats. The player chooses whether the trade fits their current build.

## Core concept

A Pact applies a Sacrifice until its combat condition is completed, then grants a Blessing for the rest of the run. Effect values and combat counts remain TBD.

## Pact flow

1.  Discover a Pact offer during a run. Show the handicap, reward and required combat count before acceptance.

2.  Accept or decline. On acceptance, apply the handicap and display the remaining combats.

3.  After each qualifying combat, reduce the counter. When it reaches zero, remove the handicap and grant the reward.

4.  Show a notification when the Blessing activates. It lasts for the remainder of the run.

## Example Pact

Handicap One skill cannot be used for the next three combats.

Reward After the third combat, all skills gain X% cooldown reduction for the rest of the run. The value and whether the disabled skill is chosen or random are TBD.

## Pact Gates

- After an eligible combat room is completed, a Pact Gate has a 25% chance to spawn. After a gate spawns, wait two combats before another can spawn. These are starting values for playtesting.

- When the gate spawns, show a toast message on the left side of the screen and display the gate on the minimap.

- Players cannot accept Pacts during combat. They can interact with the gate after the room is complete.

## Pact rules

- Each cleared normal combat room, cave combat room, elite fight or boss fight counts once toward Pact progress. Shops, non-combat rooms and individual waves do not count.

- Pacts cannot be accepted during combat. The Sacrifice begins when the player accepts the Pact at the gate after room completion.

- Only one Pact can be active at a time. Already-earned Blessings cannot appear in later Pact offers during the same run.

- When the run ends, all Pacts, Sacrifices, Blessings and Pact progress reset.

- Gate frequency starts at 25% after eligible combat rooms, with a two-combat cooldown after a gate spawns. Gates cannot spawn when too few combats remain to complete a Pact.

- Players cannot cancel a Pact. An active Pact ends only when its condition is completed or the player dies.

## Pact Sacrifices

A Sacrifice is the temporary drawback applied when a Pact is accepted. The examples below are candidates for discussion. Values and combat counts are TBD.

- Reduced Vitality — Reduce maximum health by X%.

- Heavy Steps — Reduce movement speed by X%.

- Diminished Might — Reduce attack damage by X%.

- Lingering Fatigue — Increase skill cooldowns by X%.

- Sealed Skill — Disable one skill for the duration of the Sacrifice.

- Gold Drought — For the next X combats, enemies do not drop gold.

## Pact Blessings

A Blessing is the benefit granted when the required combats are completed. Earned Blessings last for the rest of the run. Values are TBD. Already-earned Blessings cannot be offered again during the run.

- Restored Vitality — Increase maximum health by X%.

- Astral Stride — Increase movement speed by X%.

- Astral Force — Increase attack damage by X%.

- Flowing Power — Reduce skill cooldowns by X%.

- Life Steal — Increase life steal by X%.

- Damage Reduction — Gain X% damage reduction.

The Sacrifice and Blessing are shown together before acceptance. Offers randomly pair them from compatible combinations. Already-earned Blessings are excluded.

## Example effect pairs

These are example combinations for testing. The final compatibility list remains TBD.

| **Temporary handicap** | **Reward after completion** |
|------------------------|-----------------------------|
| Reduced maximum health | Increased maximum health    |
| Reduced movement speed | Increased movement speed    |
| Reduced attack damage  | Increased attack damage     |
| Longer skill cooldowns | Shorter skill cooldowns     |

## Player feedback and testing

Show the active handicap and remaining combats in the run UI. Preview the reward on the offer and announce completion. Test whether each handicap remains playable across classes and whether the reward justifies the risk.
