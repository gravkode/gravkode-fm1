# Ліцензії й подяки {#licences}

Terykons написав один автор, GRAVCODE. Проте звучить і запускається прошивка завдяки багатьом людям, які відкрили свій код. Цей розділ про них і про те, що дозволено тобі.

![Заставка Terykons](screen:logo)

## Що тобі можна {#lic-you}

Прошивка безплатна. Грай на ній, записуй, виступай, продавай свою музику: на твої записи ліцензія не поширюється, вони твої.

Прошивку можна також копіювати, змінювати й роздавати далі. Умова одна: разом із нею передавай її вихідний код під тією самою ліцензією. Код лежить на GitHub, посилання є на головній сторінці сайту.

Гарантій немає. Ти ставиш прошивку на власний ризик.

## Ліцензія {#lic-firmware}

Прошивка в цілому поширюється за **GNU General Public License версії 3 (GPL-3.0-only)**. Цього вимагає її реалізація Ableton Link. Власні файли Terykons окремо мають ліцензію MPL-2.0, про що сказано в першому рядку кожного з них.

| Частина | Автори | Ліцензія |
| --- | --- | --- |
| Terykons: доріжки, секвенсор, мікшер, ефекти, екрани, сайт | GRAVCODE | MPL-2.0 |
| fm1-base, основа для прошивок FM-1 | Charles Vestal | MPL-2.0 |
| Felucca і felucca-bsp, робота із залізом FM-1 | Leo Kuroshita, Hügelton Instruments | MPL-2.0 |
| Рушії Plaits, реверберація й стрічка Beads, бібліотека stmlib | Émilie Gillet, Mutable Instruments | MIT |
| Bluetooth і Wi-Fi | Henri David, з проєкту Optimist | MPL-2.0 |
| Ableton Link мовою C | Henri David, за вихідним кодом Ableton | GPL-3.0-only |
| Протокол і правила Ableton Link | © 2016 Ableton AG | GPL-2.0-or-later |
| Синхронізація MIDI, стиснений запуск | keremimo (Kerem Kilic, Ellic Studio) | MPL-2.0 |
| UPKR, розпакування | Dennis Ranke | суспільне надбання |
| Кодувальник SBC для Bluetooth-звуку | Android Open Source Project, Broadcom | Apache-2.0 |
| micro-ecc, ключі Bluetooth | Kenneth MacKay | BSD-2-Clause |
| Частини AC79 SDK, дані радіо | Zhuhai Jieli Technology | Apache-2.0 |
| Заголовки libc++ | проєкт LLVM | Apache-2.0 з винятком LLVM |
| Заголовки newlib | автори newlib | у стилі BSD |
| Пошук FM-1 в інсталяторі | Chris Farrell, fm-static | MPL-2.0 |
| m-bootloader, за бажанням | Julius Vitkauskas | MIT |
| Шрифти Barlow, Fira Sans, Terminus | The Barlow Project Authors; The Mozilla Foundation і Telefonica S.A.; Dimitar Toshkov Zhekov | SIL OFL 1.1 |

Ідея запускати прошивку FM-1 у браузері прийшла від Groove OS, її автор Peter Gombos.

## Mutable Instruments {#lic-mutable}

Голос Terykons це Plaits, модуль Mutable Instruments, код якого відкрито для всіх. Простір і стрічкові забарвлення виросли з Beads, іншого модуля тієї самої фірми. Автор обох Émilie Gillet. Terykons додає окремі ручки, фільтр, обвідні, мікшер і все навколо, а математика тембрів належить Plaits.

*Plaits: Copyright 2016–2021 Emilie Gillet. Beads: Copyright 2014–2021 Emilie Gillet. stmlib: Copyright 2012 Emilie Gillet. MIT License.*

Mutable Instruments не бере участі в Terykons і не відповідає за нього.

## Торгові марки {#lic-marks}

M-VAVE і FM-1 належать їхнім власникам. Ableton, Live і Link належать Ableton AG. Mutable Instruments, Plaits і Beads названі тут, щоб указати походження коду. Terykons не пов'язаний із жодною з цих компаній, вони його не перевіряли й не схвалювали.

## Де повні тексти {#lic-texts}

Усі ліцензії лежать у репозиторії разом із кодом: `LICENSES`, `base/LICENSES`, `terykons/vendor`. Повідомлення Mutable Instruments є і на головній сторінці сайту. Подяки платформи зібрано у файлі `base/CREDITS.md`.

{{qr https://github.com/gravkode/gravkode-fm1 Вихідний код Terykons}}
