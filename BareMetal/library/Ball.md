# Ball

**three bouncing balls for the terminal demo; elements `Ball.Init` and `Ball.Update`.**

## Include

```
import <Console.ele>
import <ConsoleGfx.ele>
import <Ball.ele>
```

Ball needs `Basic.Random` and `ConsoleGfx.DrawSprite/MoveSprite`. `Ball.ele` brings `Ball.ibyt` itself (`needs <Ball.ibyt>`); the `.ele` files of Console and ConsoleGfx bring their modules, so do not import Basic again.

## Overview

```text
Purpose:    A small demo of sprites and element chains: every ball is a sprite with the same number as the ball (0, 1, 2).
Method:     The state of a ball lives in arrays indexed by the ball number (position, direction -1/+1, visible, timer).
            Init gives a random start (x 5..30, y 3..15) and a random direction. Ball 0 is drawn at once, ball n appears after n * 30 frames.
            Update moves a visible ball one step and turns it around when the border blocks it.
Data:       BALL_COUNT 3 (number of balls), BALL_DELAY 30 (frames between the balls appearing). All arrays are private.
Limits:     The sprites 0..BALL_COUNT-1 must exist before Init (build them with ConsoleGfx.BuildSprite).
```

## Methods

### `Ball.Init(_, base, temp, work, index, counter, admin, keep peta)`

*method*  ·  prepare `$base@Ball`

```text
Init: $base = ball number. Sets the random start and direction; ball 0 is drawn at once. Element: `element 0 | Ball.Init`.
```

### `Ball.Update(_, keep base, temp, work, admin, keep peta)`

*method*  ·  prepare `$base@Ball`

```text
Update: $base = ball number. One frame: a hidden ball counts frames and appears when its time has come, a visible ball moves.
Element: `element 0 | Ball.Update`.
```

## Example

```
ibyt_regcheck
import <Console.ele>
import <ConsoleGfx.ele>
import <Ball.ele>

// BuildBall - make sprite number $work: a small ball of 2 x 2 dots (the number goes in $work)
prepare $work@Sprite
private methode BuildBall(_, base, temp, keep work, item, admin){
    prepare $pBase: "##", $temp: 0, $work
    call ConsoleGfx.BuildSprite(_, keep base, keep temp, keep work)
    prepare $pBase: "##", $temp: 1, $work
    call ConsoleGfx.BuildSprite(_, keep base, keep temp, keep work)
}

Start{
    call ConsoleGfx.RawOn(_, item, admin)
    call ConsoleGfx.CursorOff(_, item, admin)
    call ConsoleGfx.Clear(base, item, admin)

    $work: 0                                             // three sprites 0, 1, 2 (BALL_COUNT = 3)
    loop ($work < 3){
        prepare $work
        call BuildBall(_, base, temp, keep work, item, admin)
        $work++
    }

    element 0 | Ball.Init                                // chain: the number goes in, a random start comes out
    element 1 | Ball.Init
    element 2 | Ball.Init

    $counter: 0                                          // 300 frames, ball n appears after n * 30 frames
    loop ($counter < 300){
        element 0 | Ball.Update
        element 1 | Ball.Update
        element 2 | Ball.Update
        prepare $base: 30
        call ConsoleGfx.Sleep(keep base, item, admin)
        $counter++
    }

    call ConsoleGfx.CursorOn(_, item, admin)
    call ConsoleGfx.RawOff(_, item, admin)
}
```

The program draws three 2 x 2 balls that bounce for 300 frames of 30 ms.

## Pitfall

Call `Ball.Init` once per ball before the first `Ball.Update`, and build the sprites first. Do not import Basic again next to the `.ele` files (importing the same module twice is an error).
