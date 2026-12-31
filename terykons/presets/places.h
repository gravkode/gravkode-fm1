/* (0.48) The names a sound can have: towns, settlements and villages of Donetsk oblast, Ukraine, by their Ukrainian
 * names (as since 2016's renamings), in Latin letters by Ukraine's official transliteration (2010), at most 16
 * characters (the presets' browser's width). A user's sound takes one as it is saved (SAVE held, SELECT); the factory
 * sounds have theirs (presets.c). In the order SELECT goes through them: A to Z. A name's number is its place here, so
 * add new ones at the end (a sound saved keeps its number), or keep the order and accept that saved sounds rename.
 * Included by presets.c alone. (1.16) P(its name in the code, its name); the site reads them here (site/gen/extra.py) */
#ifndef TERYKONS_PLACES_H
#define TERYKONS_PLACES_H

#define PLACES_LIST(P) \
    P(AMVROSIIVKA, "AMVROSIIVKA")               /* Амвросіївка, місто */ \
    P(ANDRIIVKA, "ANDRIIVKA")                   /* Андріївка, селище */ \
    P(AVDIIVKA, "AVDIIVKA")                     /* Авдіївка, місто */ \
    P(BAKHMUT, "BAKHMUT")                       /* Бахмут, місто */ \
    P(BAKHMUTSKE, "BAKHMUTSKE")                 /* Бахмутське, село */ \
    P(BERDYCHI, "BERDYCHI")                     /* Бердичі, село */ \
    P(BERESTOVE, "BERESTOVE")                   /* Берестове, село */ \
    P(BILENKE, "BILENKE")                       /* Біленьке, село */ \
    P(BILOZERSKE, "BILOZERSKE")                 /* Білозерське, місто */ \
    P(BILYTSKE, "BILYTSKE")                     /* Білицьке, місто */ \
    P(BLAHODATNE, "BLAHODATNE")                 /* Благодатне, село */ \
    P(BOHOIAVLENKA, "BOHOIAVLENKA")             /* Богоявленка, село */ \
    P(BOHORODYCHNE, "BOHORODYCHNE")             /* Богородичне, село */ \
    P(BUNHE, "BUNHE")                           /* Бунге, місто */ \
    P(BYLBASIVKA, "BYLBASIVKA")                 /* Билбасівка, село */ \
    P(CHASIV_YAR, "CHASIV YAR")                 /* Часів Яр, місто */ \
    P(CHERKASKE, "CHERKASKE")                   /* Черкаське, селище */ \
    P(CHYSTIAKOVE, "CHYSTIAKOVE")               /* Чистякове, місто */ \
    P(DEBALTSEVE, "DEBALTSEVE")                 /* Дебальцеве, місто */ \
    P(DOBROPILLIA, "DOBROPILLIA")               /* Добропілля, місто */ \
    P(DOKUCHAIEVSK, "DOKUCHAIEVSK")             /* Докучаєвськ, місто */ \
    P(DOLYNA, "DOLYNA")                         /* Долина, село */ \
    P(DONETSK, "DONETSK")                       /* Донецьк, місто */ \
    P(DONSKE, "DONSKE")                         /* Донське, село */ \
    P(DROBYSHEVE, "DROBYSHEVE")                 /* Дробишеве, село */ \
    P(DRONIVKA, "DRONIVKA")                     /* Дронівка, село */ \
    P(DRUZHKIVKA, "DRUZHKIVKA")                 /* Дружківка, місто */ \
    P(HIRNYK, "HIRNYK")                         /* Гірник, місто */ \
    P(HORLIVKA, "HORLIVKA")                     /* Горлівка, місто */ \
    P(HRANITNE, "HRANITNE")                     /* Гранітне, село */ \
    P(HRODIVKA, "HRODIVKA")                     /* Гродівка, селище */ \
    P(ILLINIVKA, "ILLINIVKA")                   /* Іллінівка, село */ \
    P(ILOVAISK, "ILOVAISK")                     /* Іловайськ, місто */ \
    P(IVANIVSKE, "IVANIVSKE")                   /* Іванівське, село */ \
    P(IVANOPILLIA, "IVANOPILLIA")               /* Іванопілля, селище */ \
    P(KALMIUSKE, "KALMIUSKE")                   /* Кальміуське, місто */ \
    P(KAMIANKA, "KAMIANKA")                     /* Кам'янка, село */ \
    P(KARLIVKA, "KARLIVKA")                     /* Карлівка, село */ \
    P(KATERYNIVKA, "KATERYNIVKA")               /* Катеринівка, село */ \
    P(KHARTSYZK, "KHARTSYZK")                   /* Харцизьк, місто */ \
    P(KHRESTIVKA, "KHRESTIVKA")                 /* Хрестівка, місто */ \
    P(KHRESTYSHCHE, "KHRESTYSHCHE")             /* Хрестище, село */ \
    P(KLISHCHIIVKA, "KLISHCHIIVKA")             /* Кліщіївка, село */ \
    P(KODEMA, "KODEMA")                         /* Кодема, село */ \
    P(KOSTIANTYNIVKA, "KOSTIANTYNIVKA")         /* Костянтинівка, місто */ \
    P(KOSTIANTYNOPIL, "KOSTIANTYNOPIL")         /* Костянтинопіль, село */ \
    P(KRAMATORSK, "KRAMATORSK")                 /* Краматорськ, місто */ \
    P(KRASNA_HORA, "KRASNA HORA")               /* Красна Гора, село */ \
    P(KRASNOHORIVKA, "KRASNOHORIVKA")           /* Красногорівка, місто */ \
    P(KURAKHIVKA, "KURAKHIVKA")                 /* Курахівка, селище */ \
    P(KURAKHOVE, "KURAKHOVE")                   /* Курахове, місто */ \
    P(KURDIUMIVKA, "KURDIUMIVKA")               /* Курдюмівка, село */ \
    P(LASTOCHKYNE, "LASTOCHKYNE")               /* Ласточкине, село */ \
    P(LUHANSKE, "LUHANSKE")                     /* Луганське, селище */ \
    P(LYMAN, "LYMAN")                           /* Лиман, місто */ \
    P(MAIORSK, "MAIORSK")                       /* Майорськ, село */ \
    P(MAKARIVKA, "MAKARIVKA")                   /* Макарівка, село */ \
    P(MAKIIVKA, "MAKIIVKA")                     /* Макіївка, місто */ \
    P(MANHUSH, "MANHUSH")                       /* Мангуш, селище */ \
    P(MARINKA, "MARINKA")                       /* Мар'їнка, місто */ \
    P(MARIUPOL, "MARIUPOL")                     /* Маріуполь, місто */ \
    P(MOSPYNE, "MOSPYNE")                       /* Моспине, місто */ \
    P(MYKOLAIVKA, "MYKOLAIVKA")                 /* Миколаївка, місто */ \
    P(MYRNOHRAD, "MYRNOHRAD")                   /* Мирноград, місто */ \
    P(MYRONIVSKYI, "MYRONIVSKYI")               /* Миронівський, селище */ \
    P(NESKUCHNE, "NESKUCHNE")                   /* Нескучне, село */ \
    P(NETAILOVE, "NETAILOVE")                   /* Нетайлове, село */ \
    P(NEVELSKE, "NEVELSKE")                     /* Невельське, село */ \
    P(NIKOLSKE, "NIKOLSKE")                     /* Нікольське, селище */ \
    P(NIU_YORK, "NIU-YORK")                     /* Нью-Йорк, селище */ \
    P(NOVOAZOVSK, "NOVOAZOVSK")                 /* Новоазовськ, місто */ \
    P(NOVOBAKHMUTIVKA, "NOVOBAKHMUTIVKA")       /* Новобахмутівка, село */ \
    P(NOVODONETSKE, "NOVODONETSKE")             /* Новодонецьке, селище */ \
    P(NOVOEKONOMICHNE, "NOVOEKONOMICHNE")       /* Новоекономічне, селище */ \
    P(NOVOHRODIVKA, "NOVOHRODIVKA")             /* Новогродівка, місто */ \
    P(NOVOLUHANSKE, "NOVOLUHANSKE")             /* Новолуганське, селище */ \
    P(NOVOMYKHAILIVKA, "NOVOMYKHAILIVKA")       /* Новомихайлівка, село */ \
    P(NOVOTROITSKE, "NOVOTROITSKE")             /* Новотроїцьке, селище */ \
    P(OCHERETYNE, "OCHERETYNE")                 /* Очеретине, селище */ \
    P(OLEKSANDRIVKA, "OLEKSANDRIVKA")           /* Олександрівка, селище */ \
    P(OLHYNKA, "OLHYNKA")                       /* Ольгинка, селище */ \
    P(OPYTNE, "OPYTNE")                         /* Опитне, село */ \
    P(OZARIANIVKA, "OZARIANIVKA")               /* Озарянівка, село */ \
    P(PANTELEIMONIVKA, "PANTELEIMONIVKA")       /* Пантелеймонівка, селище */ \
    P(PARASKOVIIVKA, "PARASKOVIIVKA")           /* Парасковіївка, село */ \
    P(PAVLIVKA, "PAVLIVKA")                     /* Павлівка, село */ \
    P(PAVLOPIL, "PAVLOPIL")                     /* Павлопіль, село */ \
    P(PIKUZY, "PIKUZY")                         /* Пікузи, село */ \
    P(PISKY, "PISKY")                           /* Піски, село */ \
    P(PIVNICHNE, "PIVNICHNE")                   /* Північне, місто */ \
    P(POKROVSK, "POKROVSK")                     /* Покровськ, місто */ \
    P(PROHRES, "PROHRES")                       /* Прогрес, село */ \
    P(RAIHORODOK, "RAIHORODOK")                 /* Райгородок, селище */ \
    P(RAISKE, "RAISKE")                         /* Райське, село */ \
    P(RIZNYKIVKA, "RIZNYKIVKA")                 /* Різниківка, село */ \
    P(RODYNSKE, "RODYNSKE")                     /* Родинське, місто */ \
    P(ROZDOLIVKA, "ROZDOLIVKA")                 /* Роздолівка, село */ \
    P(SARTANA, "SARTANA")                       /* Сартана, селище */ \
    P(SELYDOVE, "SELYDOVE")                     /* Селидове, місто */ \
    P(SEMENIVKA, "SEMENIVKA")                   /* Семенівка, село */ \
    P(SEREBRIANKA, "SEREBRIANKA")               /* Серебрянка, село */ \
    P(SHAKHOVE, "SHAKHOVE")                     /* Шахове, село */ \
    P(SHAKHTARSK, "SHAKHTARSK")                 /* Шахтарськ, місто */ \
    P(SHCHUROVE, "SHCHUROVE")                   /* Щурове, село */ \
    P(SHEVCHENKO, "SHEVCHENKO")                 /* Шевченко, селище */ \
    P(SHYROKYNE, "SHYROKYNE")                   /* Широкине, село */ \
    P(SIVERSK, "SIVERSK")                       /* Сіверськ, місто */ \
    P(SLOVIANSK, "SLOVIANSK")                   /* Слов'янськ, місто */ \
    P(SNIZHNE, "SNIZHNE")                       /* Сніжне, місто */ \
    P(SOLEDAR, "SOLEDAR")                       /* Соледар, місто */ \
    P(SPIRNE, "SPIRNE")                         /* Спірне, село */ \
    P(STAROBESHEVE, "STAROBESHEVE")             /* Старобешеве, селище */ \
    P(STAROMAIORSKE, "STAROMAIORSKE")           /* Старомайорське, село */ \
    P(STARYI_KRYM, "STARYI KRYM")               /* Старий Крим, селище */ \
    P(SVIATOHIRSK, "SVIATOHIRSK")               /* Святогірськ, місто */ \
    P(SVITLODARSK, "SVITLODARSK")               /* Світлодарськ, місто */ \
    P(SYDOROVE, "SYDOROVE")                     /* Сидорове, село */ \
    P(TALAKIVKA, "TALAKIVKA")                   /* Талаківка, селище */ \
    P(TERNY, "TERNY")                           /* Терни, село */ \
    P(TONENKE, "TONENKE")                       /* Тоненьке, село */ \
    P(TORETSK, "TORETSK")                       /* Торецьк, місто */ \
    P(TORSKE, "TORSKE")                         /* Торське, село */ \
    P(TSUKURYNE, "TSUKURYNE")                   /* Цукурине, селище */ \
    P(UDACHNE, "UDACHNE")                       /* Удачне, селище */ \
    P(UKRAINSK, "UKRAINSK")                     /* Українськ, місто */ \
    P(UMANSKE, "UMANSKE")                       /* Уманське, село */ \
    P(UROZHAINE, "UROZHAINE")                   /* Урожайне, село */ \
    P(URZUF, "URZUF")                           /* Урзуф, селище */ \
    P(VELYKA_NOVOSILKA, "VELYKA NOVOSILKA")     /* Велика Новосілка, селище */ \
    P(VODIANE, "VODIANE")                       /* Водяне, село */ \
    P(VOLNOVAKHA, "VOLNOVAKHA")                 /* Волноваха, місто */ \
    P(VUHLEDAR, "VUHLEDAR")                     /* Вугледар, місто */ \
    P(VUHLEHIRSK, "VUHLEHIRSK")                 /* Вуглегірськ, місто */ \
    P(YAKOVLIVKA, "YAKOVLIVKA")                 /* Яковлівка, село */ \
    P(YALTA, "YALTA")                           /* Ялта, селище */ \
    P(YAMPIL, "YAMPIL")                         /* Ямпіль, селище */ \
    P(YAMPOLIVKA, "YAMPOLIVKA")                 /* Ямполівка, село */ \
    P(YASYNUVATA, "YASYNUVATA")                 /* Ясинувата, місто */ \
    P(YENAKIIEVE, "YENAKIIEVE")                 /* Єнакієве, місто */ \
    P(ZAITSEVE, "ZAITSEVE")                     /* Зайцеве, село */ \
    P(ZALIZNE, "ZALIZNE")                       /* Залізне, місто */ \
    P(ZARICHNE, "ZARICHNE")                     /* Зарічне, селище */ \
    P(ZHDANIVKA, "ZHDANIVKA")                   /* Жданівка, місто */ \
    P(ZHELANNE, "ZHELANNE")                     /* Желанне, селище */ \
    P(ZUHRES, "ZUHRES")                         /* Зугрес, місто */

#define P(id, name) PLACE_##id,
enum { PLACE_NONE, PLACES_LIST(P) PLACES_END };   /* a place's number, as a saved sound keeps it: from 1 */
#undef P
#define P(id, name) name,
static const char *const PLACES[] = { PLACES_LIST(P) };   /* number 1 first */
#undef P
#define PLACES_N (PLACES_END - 1u)

#endif
