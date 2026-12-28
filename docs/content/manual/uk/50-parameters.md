# Параметри всіх сторінок {#parameters}

Тут кожна ручка, крім власних ручок рушіїв: ті описані в [картках рушіїв](#engines). Сторінки йдуть за кнопками. На одному аркуші їх видно в розділі [Кнопки й ручки](#controls-buttons).

Як читати таблиці. «Типово» це значення на новому FM-1. Мітка **L** означає, що ручку можна залочити на кроці. **A/B** означає, що її запам'ятовують сцени LIVE. **CC** і номер означають, що її крутить MIDI-контролер.

## HOME {#par-home}

HOME і `TEMPO` мають ті самі чотири ручки. На HOME їх не намальовано, але вони працюють.

![TEMPO](screen:tempo "row") ![PATTERN](screen:pattern "row") ![SONG](screen:song "row")

### TEMPO

{{params TEMPO}}

### PATTERN

{{params PATTERN}}

### SONG

{{params SONG}}

## SEL: мікшер {#par-mixer}

Ручки діють на вибрану доріжку. `RETURN` на [[K3]] це `AMOUNT` сторінки `HALL`, `PAN` на [[K4]] взято із сусідньої вкладки: обидві тут, щоб були під рукою.

![MIXER](screen:mixer "row") ![PAN](screen:pan "row") ![FILTER мікшера](screen:mix-filter "row")

### MIXER

{{params MIXER}}

### PAN

На барабані [[K2]] порожня: барабани завжди в моно.

{{params PAN synth}}

### FILTER мікшера

{{params MIXER FILTER}}

### SIDECHAIN

{{params SIDECHAIN}}

### SC TIME

{{params SC TIME}}

## EDIT: спільні сторінки синтезаторів {#par-synth}

Перші сторінки звуку в кожного рушія свої. Ці однакові на всіх [[S1]]–[[S4]].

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

## EDIT: барабани {#par-drums}

`DRUM` і `SHAPE` залежать від моделі, їх описано в картках барабанів. `CLICK` і `OUTPUT` спільні.

### CLICK

{{params CLICK drum}}

### OUTPUT

{{params OUTPUT drum}}

## ENV і LFO {#par-env}

Лише для синтезаторів. Барабан має власний спад, `DECAY` на сторінці `DRUM`.

### ENV

{{params ENV}}

### ENV 2

{{params ENV 2}}

### MOD

{{params MOD}}

## ARP {#par-arp}

На барабанній доріжці кнопка [[ARP]] відкриває одразу `RANDOM`, а друге натискання `EUCLID`.

### ARP

{{params ARP}}

### ARP 2

{{params ARP 2}}

### RANDOM на синтезаторі

{{params RANDOM synth}}

### RANDOM на барабані

{{params RANDOM drum}}

### EUCLID

{{params EUCLID}}

### KEYS

{{params KEYS}}

## FX: ефект і майстер {#par-fx}

`HALL`, `TAPE` і `ECHO` це одне коло ефекту, `MASTER`, `GLUE` і `EQ` стоять на всьому міксі.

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

## Крок {#par-step}

Ці ручки з'являються, коли на сітці затиснуто крок, а з затиснутою [[EDIT]] на їхнє місце стає друга четвірка.

{{params STEP}}

## LIVE {#par-live}

Зміни, зроблені тут, накладаються на мікс і нічого в ньому не стирають.

### LIVE

{{params LIVE}}

### MAP

{{params MAP}}

## GLO: налаштування {#par-glo}

[[K4]] на всіх цих сторінках гортає до наступної. Сторінка `USB` ручок не має, вона показує з'єднання. На `BT AUDIO` [[K1]] вмикає звук у навушники, [[K2]] вибирає пристрій, а [[K3]] з'єднує: [Звук у навушники](#bt-audio). На `DEMOS` [[K1]] завантажує те, що вибрала [[K2]], демо чи пісню, а [[K3]] оновлює давні демо: [Демо і заводські пісні](#data-demos).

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
