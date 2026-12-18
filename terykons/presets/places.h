/* (0.48) The names a sound can have: towns, settlements and villages of Donetsk oblast, Ukraine, by their Ukrainian
 * names (as since 2016's renamings), in Latin letters by Ukraine's official transliteration (2010), at most 16
 * characters (the presets' browser's width). A user's sound takes one as it is saved (SAVE held, SELECT); the factory
 * sounds have theirs (presets.c). In the order SELECT goes through them: A to Z. A name's number is its place here, so
 * add new ones at the end (a sound saved keeps its number), or keep the order and accept that saved sounds rename.
 * Included by presets.c alone. */
#ifndef TERYKONS_PLACES_H
#define TERYKONS_PLACES_H

static const char *const PLACES[] = {
    "AMVROSIIVKA",       /* Амвросіївка, місто */
    "ANDRIIVKA",         /* Андріївка, селище */
    "AVDIIVKA",          /* Авдіївка, місто */
    "BAKHMUT",           /* Бахмут, місто */
    "BAKHMUTSKE",        /* Бахмутське, село */
    "BERDYCHI",          /* Бердичі, село */
    "BERESTOVE",         /* Берестове, село */
    "BILENKE",           /* Біленьке, село */
    "BILOZERSKE",        /* Білозерське, місто */
    "BILYTSKE",          /* Білицьке, місто */
    "BLAHODATNE",        /* Благодатне, село */
    "BOHOIAVLENKA",      /* Богоявленка, село */
    "BOHORODYCHNE",      /* Богородичне, село */
    "BUNHE",             /* Бунге, місто */
    "BYLBASIVKA",        /* Билбасівка, село */
    "CHASIV YAR",        /* Часів Яр, місто */
    "CHERKASKE",         /* Черкаське, селище */
    "CHYSTIAKOVE",       /* Чистякове, місто */
    "DEBALTSEVE",        /* Дебальцеве, місто */
    "DOBROPILLIA",       /* Добропілля, місто */
    "DOKUCHAIEVSK",      /* Докучаєвськ, місто */
    "DOLYNA",            /* Долина, село */
    "DONETSK",           /* Донецьк, місто */
    "DONSKE",            /* Донське, село */
    "DROBYSHEVE",        /* Дробишеве, село */
    "DRONIVKA",          /* Дронівка, село */
    "DRUZHKIVKA",        /* Дружківка, місто */
    "HIRNYK",            /* Гірник, місто */
    "HORLIVKA",          /* Горлівка, місто */
    "HRANITNE",          /* Гранітне, село */
    "HRODIVKA",          /* Гродівка, селище */
    "ILLINIVKA",         /* Іллінівка, село */
    "ILOVAISK",          /* Іловайськ, місто */
    "IVANIVSKE",         /* Іванівське, село */
    "IVANOPILLIA",       /* Іванопілля, селище */
    "KALMIUSKE",         /* Кальміуське, місто */
    "KAMIANKA",          /* Кам'янка, село */
    "KARLIVKA",          /* Карлівка, село */
    "KATERYNIVKA",       /* Катеринівка, село */
    "KHARTSYZK",         /* Харцизьк, місто */
    "KHRESTIVKA",        /* Хрестівка, місто */
    "KHRESTYSHCHE",      /* Хрестище, село */
    "KLISHCHIIVKA",      /* Кліщіївка, село */
    "KODEMA",            /* Кодема, село */
    "KOSTIANTYNIVKA",    /* Костянтинівка, місто */
    "KOSTIANTYNOPIL",    /* Костянтинопіль, село */
    "KRAMATORSK",        /* Краматорськ, місто */
    "KRASNA HORA",       /* Красна Гора, село */
    "KRASNOHORIVKA",     /* Красногорівка, місто */
    "KURAKHIVKA",        /* Курахівка, селище */
    "KURAKHOVE",         /* Курахове, місто */
    "KURDIUMIVKA",       /* Курдюмівка, село */
    "LASTOCHKYNE",       /* Ласточкине, село */
    "LUHANSKE",          /* Луганське, селище */
    "LYMAN",             /* Лиман, місто */
    "MAIORSK",           /* Майорськ, село */
    "MAKARIVKA",         /* Макарівка, село */
    "MAKIIVKA",          /* Макіївка, місто */
    "MANHUSH",           /* Мангуш, селище */
    "MARINKA",           /* Мар'їнка, місто */
    "MARIUPOL",          /* Маріуполь, місто */
    "MOSPYNE",           /* Моспине, місто */
    "MYKOLAIVKA",        /* Миколаївка, місто */
    "MYRNOHRAD",         /* Мирноград, місто */
    "MYRONIVSKYI",       /* Миронівський, селище */
    "NESKUCHNE",         /* Нескучне, село */
    "NETAILOVE",         /* Нетайлове, село */
    "NEVELSKE",          /* Невельське, село */
    "NIKOLSKE",          /* Нікольське, селище */
    "NIU-YORK",          /* Нью-Йорк, селище */
    "NOVOAZOVSK",        /* Новоазовськ, місто */
    "NOVOBAKHMUTIVKA",   /* Новобахмутівка, село */
    "NOVODONETSKE",      /* Новодонецьке, селище */
    "NOVOEKONOMICHNE",   /* Новоекономічне, селище */
    "NOVOHRODIVKA",      /* Новогродівка, місто */
    "NOVOLUHANSKE",      /* Новолуганське, селище */
    "NOVOMYKHAILIVKA",   /* Новомихайлівка, село */
    "NOVOTROITSKE",      /* Новотроїцьке, селище */
    "OCHERETYNE",        /* Очеретине, селище */
    "OLEKSANDRIVKA",     /* Олександрівка, селище */
    "OLHYNKA",           /* Ольгинка, селище */
    "OPYTNE",            /* Опитне, село */
    "OZARIANIVKA",       /* Озарянівка, село */
    "PANTELEIMONIVKA",   /* Пантелеймонівка, селище */
    "PARASKOVIIVKA",     /* Парасковіївка, село */
    "PAVLIVKA",          /* Павлівка, село */
    "PAVLOPIL",          /* Павлопіль, село */
    "PIKUZY",            /* Пікузи, село */
    "PISKY",             /* Піски, село */
    "PIVNICHNE",         /* Північне, місто */
    "POKROVSK",          /* Покровськ, місто */
    "PROHRES",           /* Прогрес, село */
    "RAIHORODOK",        /* Райгородок, селище */
    "RAISKE",            /* Райське, село */
    "RIZNYKIVKA",        /* Різниківка, село */
    "RODYNSKE",          /* Родинське, місто */
    "ROZDOLIVKA",        /* Роздолівка, село */
    "SARTANA",           /* Сартана, селище */
    "SELYDOVE",          /* Селидове, місто */
    "SEMENIVKA",         /* Семенівка, село */
    "SEREBRIANKA",       /* Серебрянка, село */
    "SHAKHOVE",          /* Шахове, село */
    "SHAKHTARSK",        /* Шахтарськ, місто */
    "SHCHUROVE",         /* Щурове, село */
    "SHEVCHENKO",        /* Шевченко, селище */
    "SHYROKYNE",         /* Широкине, село */
    "SIVERSK",           /* Сіверськ, місто */
    "SLOVIANSK",         /* Слов'янськ, місто */
    "SNIZHNE",           /* Сніжне, місто */
    "SOLEDAR",           /* Соледар, місто */
    "SPIRNE",            /* Спірне, село */
    "STAROBESHEVE",      /* Старобешеве, селище */
    "STAROMAIORSKE",     /* Старомайорське, село */
    "STARYI KRYM",       /* Старий Крим, селище */
    "SVIATOHIRSK",       /* Святогірськ, місто */
    "SVITLODARSK",       /* Світлодарськ, місто */
    "SYDOROVE",          /* Сидорове, село */
    "TALAKIVKA",         /* Талаківка, селище */
    "TERNY",             /* Терни, село */
    "TONENKE",           /* Тоненьке, село */
    "TORETSK",           /* Торецьк, місто */
    "TORSKE",            /* Торське, село */
    "TSUKURYNE",         /* Цукурине, селище */
    "UDACHNE",           /* Удачне, селище */
    "UKRAINSK",          /* Українськ, місто */
    "UMANSKE",           /* Уманське, село */
    "UROZHAINE",         /* Урожайне, село */
    "URZUF",             /* Урзуф, селище */
    "VELYKA NOVOSILKA",  /* Велика Новосілка, селище */
    "VODIANE",           /* Водяне, село */
    "VOLNOVAKHA",        /* Волноваха, місто */
    "VUHLEDAR",          /* Вугледар, місто */
    "VUHLEHIRSK",        /* Вуглегірськ, місто */
    "YAKOVLIVKA",        /* Яковлівка, село */
    "YALTA",             /* Ялта, селище */
    "YAMPIL",            /* Ямпіль, селище */
    "YAMPOLIVKA",        /* Ямполівка, село */
    "YASYNUVATA",        /* Ясинувата, місто */
    "YENAKIIEVE",        /* Єнакієве, місто */
    "ZAITSEVE",          /* Зайцеве, село */
    "ZALIZNE",           /* Залізне, місто */
    "ZARICHNE",          /* Зарічне, селище */
    "ZHDANIVKA",         /* Жданівка, місто */
    "ZHELANNE",          /* Желанне, селище */
    "ZUHRES",            /* Зугрес, місто */
};
#define PLACES_N (sizeof PLACES / sizeof PLACES[0])

#endif
