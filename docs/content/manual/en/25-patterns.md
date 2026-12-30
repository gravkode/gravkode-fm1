# Patterns and chains {#patterns}

A pattern is a scene: who plays, what, and with which sound on every step. There are sixteen, one for each white key. A song begins when you start walking between them.

![What a pattern holds](diagram:25-pattern)

## Picking a pattern {#patterns-pick}

![HOME held: sixteen patterns](screen:seq-patterns)

Hold [[HOME]] and press a white key. If nothing is playing, the pattern changes at once. If it plays, the new one queues: `NEXT PATTERN 8`, and `>8` appears under the number at the top. The change comes when the **longest** track of the present pattern reaches its end. The bar is never torn.

[[HOME]] + [[K4]] turns through patterns one by one, which one hand can do.

![Number eight waits its turn](screen:seq-next)

How long a pattern lasts is up to the longest track that has something on it, `SPEED` included. A track of 64 steps at `SPEED` 1/16 makes four bars. If a change is oddly slow to come, look for a track at `SPEED` 1/2: on 64 steps it takes 32 bars.

A small square beside the number on the screen means the pattern has something [of its own](#own-sounds).

## A copy {#patterns-copy}

![Pasting asks twice](screen:seq-paste-ask)

Few patterns start from nothing. Usually you take one that works and change it.

::: steps A second pattern in three moves
1. [[HOME]] + [[OCT-]]: `COPY PATTERN 7`.
2. [[HOME]] + white key 8.
3. Hold [[HOME]] and press [[OCT+]] twice. The first press asks `PASTE INTO 8? OCT+ AGAIN`, the second does it: `PASTE P7 INTO P8`.
:::

Along with the steps goes everything the pattern owns: sounds, mixer, effect, tempo. The copy stays in memory, so you can fill several patterns with it.

With [[HOME]] held there are three more: [[REC]] clears the pattern, [[EDIT]] twice brings back the saved version, [[SEQ]] undoes the last thing. Pasting and going back to the saved version ask first: let go of [[HOME]] after the first press and nothing happens. Clearing does not ask. More on it in [Start over](#editing-clear).

## How patterns are saved {#patterns-save}

[[SAVE]] writes the pattern that is playing. When you move to another, the one you left is written by itself. The only one not saved is the one you stand on, until you press [[SAVE]]. More in the chapter [on data](#data).

## A chain {#patterns-chain}

![A chain of three](screen:seq-chain)

Hold [[HOME]] and press several white keys one after another: `CHAIN 7 8 9`. Let go, and the patterns go round in that order.

Each pattern enters the chain once, for one pass. To leave it, pick any pattern by hand. Stopping does not break the chain, and it is still there after the power has been off.

A chain is good for a draft: do verse and chorus hold together, does the break come in too sharply. When one part should play four times and another twice, or the bass should enter later, go on to [song mode](#song).

::: example Improvising on three patterns
Pattern 7 is the groove, 8 the same without the kick, 9 the same with a tune. The chain `7 8 9` gives three different bars out of one. After that pick them by hand, as the mood takes you: the queue keeps the changes clean.
:::

![A chain goes round until you pick a pattern by hand](diagram:27-chain)

{{shortcuts patterns}}
