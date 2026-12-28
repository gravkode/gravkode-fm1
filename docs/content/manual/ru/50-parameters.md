# Параметры всех страниц {#parameters}

Здесь каждая ручка, кроме собственных ручек движков: те описаны в [карточках движков](#engines). Страницы идут по кнопкам. На одном листе их видно в главе [Кнопки и ручки](#controls-buttons).

Как читать таблицы. «По умолчанию» это значение на новом FM-1. Метка **L** означает, что ручку можно залочить на шаге. **A/B** означает, что её запоминают сцены LIVE. **CC** и номер означают, что её крутит MIDI-контроллер.

## HOME {#par-home}

У HOME и `TEMPO` одни и те же четыре ручки. На HOME они не нарисованы, но работают.

![TEMPO](screen:tempo "row") ![PATTERN](screen:pattern "row") ![SONG](screen:song "row")

### TEMPO

{{params TEMPO}}

### PATTERN

{{params PATTERN}}

### SONG

{{params SONG}}

## SEL: микшер {#par-mixer}

Ручки действуют на выбранную дорожку. `RETURN` на [[K3]] это `AMOUNT` страницы `HALL`, `PAN` на [[K4]] взята с соседней вкладки: обе собраны здесь, чтобы были под рукой.

![MIXER](screen:mixer "row") ![PAN](screen:pan "row") ![FILTER микшера](screen:mix-filter "row")

### MIXER

{{params MIXER}}

### PAN

На барабане [[K2]] пустая: барабаны всегда в моно.

{{params PAN synth}}

### FILTER микшера

{{params MIXER FILTER}}

### SIDECHAIN

{{params SIDECHAIN}}

### SC TIME

{{params SC TIME}}

## EDIT: общие страницы синтезаторов {#par-synth}

Первые страницы звука у каждого движка свои. Эти одинаковы на всех [[S1]]–[[S4]].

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

## EDIT: барабаны {#par-drums}

`DRUM` и `SHAPE` зависят от модели, они описаны в карточках барабанов. `CLICK` и `OUTPUT` общие.

### CLICK

{{params CLICK drum}}

### OUTPUT

{{params OUTPUT drum}}

## ENV и LFO {#par-env}

Только для синтезаторов. У барабана свой спад, `DECAY` на странице `DRUM`.

### ENV

{{params ENV}}

### ENV 2

{{params ENV 2}}

### MOD

{{params MOD}}

## ARP {#par-arp}

На барабанной дорожке кнопка [[ARP]] открывает сразу `RANDOM`, а второе нажатие `EUCLID`.

### ARP

{{params ARP}}

### ARP 2

{{params ARP 2}}

### RANDOM на синтезаторе

{{params RANDOM synth}}

### RANDOM на барабане

{{params RANDOM drum}}

### EUCLID

{{params EUCLID}}

### KEYS

{{params KEYS}}

## FX: эффект и мастер {#par-fx}

`HALL`, `TAPE` и `ECHO` это один контур эффекта. `MASTER`, `GLUE` и `EQ` стоят на всём миксе.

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

## Шаг {#par-step}

Эти ручки появляются, когда на сетке зажат шаг. Зажми ещё и [[EDIT]], и на их месте встанет вторая четвёрка.

{{params STEP}}

## LIVE {#par-live}

Всё, что сделано здесь, ложится поверх микса и ничего в нём не стирает.

### LIVE

{{params LIVE}}

### MAP

{{params MAP}}

## GLO: настройки {#par-glo}

[[K4]] на всех этих страницах листает к следующей. На странице `USB` ручек нет, она показывает соединение. На `BT AUDIO` [[K1]] включает звук в наушники, [[K2]] выбирает устройство, а [[K3]] соединяет: [Звук в наушники](#bt-audio). На `DEMOS` [[K1]] загружает то, что выбрала [[K2]], демо или песню, а [[K3]] обновляет старые демо: [Демо и заводские песни](#data-demos).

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
