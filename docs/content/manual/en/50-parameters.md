# Every page's parameters {#parameters}

Every knob is here except the engines' own, which are in the [engine cards](#engines). The pages go by their buttons. To see them all on one sheet, open [Buttons and knobs](#controls-buttons).

How to read the tables. "Default" is the value on a new FM-1. **L** means that the knob can be locked on a step. **A/B** means that LIVE's scenes remember it. **CC** with a number means that a MIDI controller can turn it.

## HOME {#par-home}

HOME and `TEMPO` have the same four knobs. HOME does not draw them, but they work.

![TEMPO](screen:tempo "row") ![PATTERN](screen:pattern "row") ![SONG](screen:song "row")

### TEMPO

{{params TEMPO}}

### PATTERN

{{params PATTERN}}

### SONG

{{params SONG}}

## SEL: the mixer {#par-mixer}

The knobs act on the selected track. `RETURN` on [[K3]] is the `AMOUNT` of the `HALL` page, `PAN` on [[K4]] is the one from the next tab: both are here to be at hand.

![MIXER](screen:mixer "row") ![PAN](screen:pan "row") ![The mixer's FILTER](screen:mix-filter "row")

### MIXER

{{params MIXER}}

### PAN

On a drum [[K2]] is empty: the drums are always mono.

{{params PAN synth}}

### The mixer's FILTER

{{params MIXER FILTER}}

### SIDECHAIN

{{params SIDECHAIN}}

### SC TIME

{{params SC TIME}}

## EDIT: the synths' shared pages {#par-synth}

The first sound pages differ from engine to engine. These are the same on [[S1]]–[[S4]].

![FILTER](screen:filter "row") ![CHARACTER](screen:character "row") ![SUB](screen:sub "row")

### FILTER

{{params FILTER synth}}

### FLT MOD

{{params FLT MOD}}

### CHARACTER

{{params CHARACTER}}

### SUB

{{params SUB}}

### UNISON

{{params UNISON}}

### OUTPUT

{{params OUTPUT synth}}

## EDIT: the drums {#par-drums}

`DRUM` and `SHAPE` depend on the model and are described in the drums' cards. `CLICK` and `OUTPUT` are shared.

### CLICK

{{params CLICK drum}}

### OUTPUT

{{params OUTPUT drum}}

## ENV and LFO {#par-env}

For the synths only. A drum has a decay of its own, `DECAY` on the `DRUM` page.

### ENV

{{params ENV}}

### ENV 2

{{params ENV 2}}

### MOD

{{params MOD}}

## ARP {#par-arp}

On a drum track [[ARP]] opens `RANDOM` at once, and a second press `EUCLID`.

### ARP

{{params ARP}}

### ARP 2

{{params ARP 2}}

### RANDOM on a synth

{{params RANDOM synth}}

### RANDOM on a drum

{{params RANDOM drum}}

### EUCLID

{{params EUCLID}}

### KEYS

{{params KEYS}}

## FX: the effect and the master {#par-fx}

`HALL`, `TAPE` and `ECHO` are one effect loop. `MASTER`, `GLUE` and `EQ` work on the whole mix.

![HALL](screen:fx-hall "row") ![ECHO](screen:fx-echo "row") ![MASTER](screen:master "row")

### HALL

{{params HALL}}

### TAPE

{{params TAPE}}

### ECHO

{{params ECHO}}

### MASTER

{{params MASTER}}

### GLUE

{{params GLUE}}

### EQ

{{params EQ}}

## The step {#par-step}

These knobs appear while you hold a step on the grid. Hold [[EDIT]] as well and the second four take their place.

{{params STEP}}

## LIVE {#par-live}

What you do here lies on top of the mix and erases nothing in it.

### LIVE

{{params LIVE}}

### MAP

{{params MAP}}

## GLO: settings {#par-glo}

On all these pages [[K4]] turns to the next one. The `USB` page has no knobs, it shows the connection. On `BT AUDIO` [[K1]] switches the sound to headphones on, [[K2]] picks the device and [[K3]] connects it: [Sound to headphones](#bt-audio). On `DEMOS` [[K1]] loads what [[K2]] has picked, the demos or a song, and [[K3]] updates old demos: [The demos and the factory songs](#data-demos).

### GLO

{{params GLO synth}}

### MIDI

{{params MIDI}}

### BT

{{params BT}}

### LINK

{{params LINK}}

### SCREEN

{{params SCREEN}}

### DEBUG

{{params DEBUG}}
