# Ai

**A small self-learning decision maker (tabular Q-learning) for games and other programs.**

## Include

```
import <Ai.ibyt>
```

Call: `call Ai.Method(...)` (register lists and effects are given at the methods below). Needs no heap, no operating system and no floating point: the module also runs on BareMetal. To save and load the brain as a file on Linux add `import <AiFile.ibyt>` (see AiFile.md).

## Overview

```text
Idea:     The program describes its situation as a state number (0 .. states-1) and asks Ai for an action number (0 .. actions-1).
          With events the program tells Ai what was good or bad. From that Ai learns by itself which action pays off in which state.
Brain:    Everything Ai knows lives in ONE int64 array that belongs to the programmer: int64 Brain[80 + states * actions] (Ai.Bytes gives the size).
          Settings, reward table and learned values are all inside, so one file or one block of memory is the whole AI.
Rewards:  A table in the brain (32 rules): event number -> reward (signed number). The program defines the events and numbers itself.
Round:    Every decision:  Event ... Choose.   End of a round (game over, goal reached, caught):  Event ... End.
          Choose credits the step before (the events since then are its reward, the new state is where it arrived) and then picks the next action.
Learning: Q-values are kept times 256 (whole numbers). After every step  Q = Q + alpha * (reward + gamma * best Q of the new state - Q).
          alpha = how fast it learns, gamma = how far it looks ahead, explore = share of random actions while learning (all in percent).
Switches: AI_LEARN = 0   use what is known and do not change it any more (no learning, no random exploring).
          AI_SKILL = n   n percent of the decisions are made by the AI, with the rest Choose says carry = 0 ("not decided"): the program
                         then uses its own classic rule. Use it as a difficulty level (100 = always the AI, 0 = never).
Carry:    1 = success, 0 = refused / not decided.
All methods leave the register values unchanged except the listed ones (and the scratch registers).
```

## Settings (`Ai.Set`)

| Setting | Meaning | Default |
|---|---|---|
| `AI_ALPHA` | learning rate in percent | 25 |
| `AI_GAMMA` | look-ahead in percent (0 = only the next reward counts) | 90 |
| `AI_EXPLORE` | share of random actions while learning, in percent | 10 |
| `AI_LEARN` | 1 = learn, 0 = only use the brain | 1 |
| `AI_SKILL` | share of the decisions that the AI makes, in percent | 100 |
| `AI_SEED` | start value of the random numbers (any number) | fixed |

Percent values above 100 are cut to 100.

## Example

A small agent learns the way through a maze (tested: after training 100 of 100 rounds reach the goal, an untrained brain 6 of 100). The maze is a 6 x 6 field, the state is the field number (36 states), the actions are up, right, down, left (4 actions):

```
import <Basic.ibyt>
import <Ai.ibyt>

define EV_STEP: 1
define EV_GOAL: 3

int64 Brain[224]                                  // 80 + 36 * 4 entries

Start{
    prepare $pBase: Brain, $work: 36, $value: 4 call Ai.Init(keep base, keep work, keep value, focus _, item, admin)

    prepare $base, $temp: EV_STEP, $work: -1 call Ai.Rule(keep base, keep temp, keep work, focus _, item)       // every step costs 1
    prepare $base, $temp: EV_GOAL, $work: 100 call Ai.Rule(keep base, keep temp, keep work, focus _, item)      // the goal pays 100

    // every step of a round:
    prepare $base, $temp: 17 call Ai.Choose(keep base, keep temp, focus counter, focus _, item, admin)         // state 17 -> $counter = action
    // ... the program carries out the action and reports what happened:
    prepare $base, $temp: EV_STEP call Ai.Event(keep base, keep temp, focus _, item)

    // goal reached: report it and end the round
    prepare $base, $temp: EV_GOAL call Ai.Event(keep base, keep temp, focus _, item)
    prepare $base call Ai.End(keep base, focus _, item, admin)
}
```

The complete test program (`AiMaze`: training, Save, Load without learning, skill throttling, a file that does not fit) is in the project as `apps/aimaze/Main.ibyt`.

## Use in a game (for example one AI per ghost)

```text
Own brain per figure:  int64 BrainRed[...], int64 BrainPink[...] ... each with its own reward table. Same code, different behaviour,
                       because every brain learns from its own rewards (a ghost that is paid for being close to the player behaves differently
                       from one that is paid for keeping its distance).
Decide:                Choose gives the action. Only when the figure really has a choice (a junction) call Choose.
Difficulty:            AI_SKILL = 100 strong, 50 half of the decisions follow the classic rule, 0 plays without the AI.
Training:              Let it learn while a bot or you play (AI_LEARN = 1), save the brain, ship the file.
Playing:               Load the file and set AI_LEARN = 0: the brain is used as it is and does not change.
```

## Methods

### `Ai.Bytes(keep work, keep value, focus counter, focus _)`

*asm method*

```text
Bytes: $counter = size of the brain in bytes for $work states and $value actions (= (80 + states * actions) * 8).
Example:  prepare $work: 49, $value: 4 call Ai.Bytes(keep work, keep value, focus counter, focus _)
```

### `Ai.Init(keep base, keep work, keep value, focus _, item, admin)`

*asm method*

```text
Init: turns the array at $base into an empty brain for $work states and $value actions (everything 0, settings at their defaults).
carry = 1: ok, carry = 0: states or actions are 0. The array must have 80 + states * actions int64 entries.
Example:  prepare $pBase: Brain, $work: 49, $value: 4 call Ai.Init(keep base, keep work, keep value, focus _, item, admin)
```

### `Ai.Set(keep base, keep temp, keep work, focus _, item)`

*asm method*

```text
Set: changes a setting. $temp = which one (AI_ALPHA, AI_GAMMA, AI_EXPLORE, AI_LEARN, AI_SKILL, AI_SEED), $work = the value.
Percent values above 100 are cut to 100, AI_LEARN: any value but 0 means 1. carry = 0: unknown setting.
Example:  prepare $base, $temp: AI_LEARN, $work: 0 call Ai.Set(keep base, keep temp, keep work, focus _, item)
```

### `Ai.Rule(keep base, keep temp, keep work, focus _, item)`

*asm method*

```text
Rule: defines the reward of an event ($temp = event number, any number; $work = reward, signed, for example 100 or -50).
An event that exists already gets the new reward. carry = 0: the table is full (32 events).
```

### `Ai.Event(keep base, keep temp, focus _, item)`

*asm method*

```text
Event: something happened that has a reward in the table. Its reward is added to what is collected for the next Choose or End.
carry = 0: no rule for this event (nothing changes).
```

### `Ai.Reward(keep base, keep work)`

*asm method*

```text
Reward: adds a reward directly ($work = amount, signed), without a rule in the table (for rewards that depend on a value, for example the distance).
```

### `Ai.Choose(keep base, keep temp, focus counter, focus _, item, admin)`

*asm method*

```text
Choose: the program is in the state $temp (0 .. states-1) and wants an action.
First it credits the step before (if learning is on): the events since then are its reward, $temp is where it arrived.
Then it decides: carry = 1: $counter = action (0 .. actions-1). carry = 0: the AI does not decide (skill throttling, or $temp is no state):
the program uses its classic rule. Learning on: with the probability "explore" the action is random. Learning off: always the best known.
Equal values: one of them at random.
```

### `Ai.End(keep base, focus _, item, admin)`

*asm method*

```text
End: the round is over (game over, goal reached, caught): credits the last decision with the events since then, nothing follows.
The next Choose starts a new round. Without learning End only forgets the last step.
```

### `Ai.Best(keep base, keep temp, focus counter, focus _, item, admin)`

*asm method*

```text
Best: $counter = the best known action for the state $temp, without learning and without exploring. carry = 0: $temp is no state.
```

### `Ai.Value(keep base, keep temp, keep work, focus counter, focus _)`

*asm method*

```text
Value: $counter = the Q-value (times 256, signed) of the action $work in the state $temp. carry = 0: no such state or action.
```

### `Ai.Forget(keep base, focus _, item, admin)`

*asm method*

```text
Forget: the brain forgets everything it learned (all Q-values and the last step become 0). Settings and reward table stay.
```

## Notes

- A state that was never seen has only zeros: the AI then picks any action (at random among the equal ones). A coarse state (few values) learns fast, a fine state (many values) learns slowly: 50 to a few hundred states is a good start.
- Report an event only once per thing that happened; a reward that is reported twice counts twice.
- Learning is online: rewards that arrive late (a ghost is eaten many steps after the decision) reach the earlier decisions through `gamma`.
- Layout of the brain in int64 entries: 0 id, 1 states, 2 actions, 3 alpha, 4 gamma, 5 explore, 6 learn, 7 skill, 8 last state, 9 last action, 10 reward collected, 11 random state, 12 number of rules, 13 number of decisions, 14 last step valid, 15 free, 16..79 reward table (event, reward), 80.. Q-values (state * actions + action).

## Status and limits (7 December 2026, compiler 1.45)

Stage 1 is finished and tested. The test program `AiMaze` (`apps/aimaze/Main.ibyt`) gives with compiler 1.45:

| Check | Result |
|---|---|
| Training in 800 rounds | goal in 90 to 98 of 100 rounds while still exploring (20 percent random) |
| Saved brain, loaded into a new brain, learning off | takes the shortest way: 10 steps (`DDDDRRRRDR`) |
| Trained brain, 100 rounds | 100 of 100 reach the goal |
| Untrained brain, 100 rounds | 6 of 100 |
| `AI_SKILL` 50, 1000 decisions | the AI decided 482 times |
| File of a brain with 36 states into a brain with 37 states | refused (carry = 0) |

Limits:

- Tabular learning: one number per state and action. It is meant for a few dozen up to a few hundred states; a state that combines many values (a whole game board) learns too slowly. Make the state coarse (for example: distance in 4 steps, direction in 4 values).
- Reward table: 32 events per brain.
- Integer only: Q-values times 256, percent values for alpha, gamma, explore and skill.
- The credit goes only to the last decision plus what `gamma` carries back through the next ones (no traces over many steps).
- One brain belongs to one figure; two figures that should learn together need to be given the same brain (the program decides who uses which array).
- Saving and loading (`AiFile`) work on Linux; on BareMetal the brain is an ordinary array that can be part of the image.

Later (not decided): traces over several steps, a helper that builds a state number from several values, a readable dump of the Q-values and statistics.

