# Лицензии и благодарности {#licences}

Terykons написал один автор, GRAVCODE. Но звучит и запускается прошивка благодаря многим людям, которые открыли свой код. Эта глава о них и о том, что разрешено тебе.

![Заставка Terykons](screen:logo)

## Что тебе можно {#lic-you}

Прошивка бесплатна. Играй на ней, записывай, выступай, продавай свою музыку: на твои записи лицензия не распространяется, они твои.

Прошивку можно также копировать, менять и раздавать дальше. Условие одно: вместе с ней передавай её исходный код под той же лицензией. Код лежит на GitHub, ссылка есть на главной странице сайта.

Гарантий нет. Ты ставишь прошивку на свой риск.

## Лицензия {#lic-firmware}

Прошивка в целом распространяется под **GNU General Public License версии 3 (GPL-3.0-only)**. Этого требует её реализация Ableton Link. У собственных файлов Terykons отдельно лицензия MPL-2.0, о чём сказано в первой строке каждого из них.

| Часть | Авторы | Лицензия |
| --- | --- | --- |
| Terykons: дорожки, секвенсор, микшер, эффекты, экраны, сайт | GRAVCODE | MPL-2.0 |
| fm1-base, основа для прошивок FM-1 | Charles Vestal | MPL-2.0 |
| Felucca и felucca-bsp, работа с железом FM-1 | Leo Kuroshita, Hügelton Instruments | MPL-2.0 |
| Движки Plaits, реверберация и лента Beads, библиотека stmlib | Émilie Gillet, Mutable Instruments | MIT |
| Bluetooth и Wi-Fi | Henri David, из проекта Optimist | MPL-2.0 |
| Ableton Link на языке C | Henri David, по исходному коду Ableton | GPL-3.0-only |
| Протокол и правила Ableton Link | © 2016 Ableton AG | GPL-2.0-or-later |
| Синхронизация MIDI, сжатый запуск | keremimo (Kerem Kilic, Ellic Studio) | MPL-2.0 |
| UPKR, распаковка | Dennis Ranke | общественное достояние |
| Кодировщик SBC для Bluetooth-звука | Android Open Source Project, Broadcom | Apache-2.0 |
| micro-ecc, ключи Bluetooth | Kenneth MacKay | BSD-2-Clause |
| Части AC79 SDK, данные радио | Zhuhai Jieli Technology | Apache-2.0 |
| Заголовки libc++ | проект LLVM | Apache-2.0 с исключением LLVM |
| Заголовки newlib | авторы newlib | в стиле BSD |
| Поиск FM-1 в установщике | Chris Farrell, fm-static | MPL-2.0 |
| m-bootloader, по желанию | Julius Vitkauskas | MIT |
| Шрифты Barlow, Fira Sans, Terminus | The Barlow Project Authors; The Mozilla Foundation и Telefonica S.A.; Dimitar Toshkov Zhekov | SIL OFL 1.1 |

Идея запускать прошивку FM-1 в браузере пришла от Groove OS, её автор Peter Gombos.

## Mutable Instruments {#lic-mutable}

Голос Terykons это Plaits, модуль Mutable Instruments, код которого открыт для всех. Пространство и ленточные окраски выросли из Beads, другого модуля той же фирмы. Автор обоих Émilie Gillet. Terykons добавляет отдельные ручки, фильтр, огибающие, микшер и всё вокруг, а математика тембров принадлежит Plaits.

*Plaits: Copyright 2016–2021 Emilie Gillet. Beads: Copyright 2014–2021 Emilie Gillet. stmlib: Copyright 2012 Emilie Gillet. MIT License.*

Mutable Instruments не участвует в Terykons и не отвечает за него.

## Торговые марки {#lic-marks}

M-VAVE и FM-1 принадлежат их владельцам. Ableton, Live и Link принадлежат Ableton AG. Mutable Instruments, Plaits и Beads названы здесь, чтобы указать происхождение кода. Terykons не связан ни с одной из этих компаний, они его не проверяли и не одобряли.

## Где полные тексты {#lic-texts}

Все лицензии лежат в репозитории вместе с кодом: `LICENSES`, `base/LICENSES`, `terykons/vendor`. Уведомления Mutable Instruments есть и на главной странице сайта. Благодарности платформы собраны в файле `base/CREDITS.md`.

{{qr https://github.com/gravkode/gravkode-fm1 Исходный код Terykons}}
