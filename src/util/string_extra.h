#pragma once

char* strtok_r(char *str, const char *delim, char **nextp);

extern unsigned short expected_uppercase_transformations[0xFFFF + 1];
extern unsigned short expected_lowercase_transformations[0xFFFF + 1];
void InitializeCaseTransformationsTables(void);

#define CASE_ENTRY(str) .Buffer = str, .Length = sizeof(str)

// TODO: Verify the characters are in correct range of languages.
#define STANDARD_ASCII_WSTR                         L"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ"
#define EXTENDED_LATIN_WSTR                         L"àáâãäåæçèéêëìíîïðñòóôõöøùúûüýþÿÀÁÂÃÄÅÆÇÈÉÊËÌÍÎÏÐÑÒÓÔÕÖØÙÚÛÜÝÞŸ"
#define LATIN_EXTENDED_A_WSTR                       L"āăąćĉċčďđēĕėęěĝğġģĥħĩīĭįıĳĵķĸĺļľłńņňŉŋōŏőœŕŗřśŝşšţťŧũūŭůűųŵŷźżžſĀĂĄĆĈĊČĎĐĒĔĖĘĚĜĞĠĢĤĦĨĪĬĮİĲĴĶĹĻĽŁŃŅŇŊŌŎŐŒŔŖŘŚŜŞŠŢŤŦŨŪŬŮŰŲŴŶŹŻŽ"
#define LATIN_EXTENDED_B_WSTR                       L"ƃƈƌƒƙơƥƨƭưƴƶƹƽǆǉǌǎǜǝǟǯǳǵǻȗɓɔɖɗəɛɠɣɨɩɯɲɵʃʈʊʋʒƁƆƉƊƏƐƓƗƖƜƝƟƩƮƱƲƷƂƇƋƑƘƠƤƧƬƯƳƵƸƼǄǇǊǍǛƎǞǮǱǴǺȖ"
#define GREEK_ALPHA_TOXIKO_WSTR                     L"άέήίΆΈΉΊ"
#define GREEK_STANDARD_SPECTRUM_WSTR                L"αβγδεζηθικλμνξοπρςστυφχψωόύώΑΒΓΔΕΖΗΘΙΚΛΜΝΞΟΠΡΣΤΥΦΧΨΩΌΎΏ"
#define COPTIC_WSTR                                 L"ϣϥϧϩϫϭϯϢϤϦϨϪϬϮ"
#define CYRILLIC_MAIN_ALPHABET_WSTR                 L"абвгдежзийклмнопрстуфхцчшщъыьэюяАБВГДЕЖЗИЙКЛМНОПРСТУФХЦЧШЩЪЫЬЭЮЯ"
#define CYRILLIC_EXTENSION_ALPHABET_WSTR            L"ёђѓєѕіїјљњћќўџЁЂЃЄЅІЇЈЉЊЋЌЎЏ"
#define CYRILLIC_HISTORIC__OCS_WSTR                 L"ѡѣѥѧѩѫѭѯѱѳѵѷѹѻѽѿҁѠѢѤѦѨѪѬѮѰѲѴѶѸѺѼѾҀ"
#define CYRILLIC_EXTENSION_WSTR                     L"ґғҕҙқҝҟҡңҥҧҩҫҭүұфхцчшщъыьэюяҿҐҒҔҘҚҜҞҠҢҤҦҨҪҬҮҰФХЦЧШЩЪЫЬЭЮЯҾ"
#define CYRILLIC_EXTENDED_WSTR                      L"ӂӄӈӌӑӓӕеёжзӣӥӧөӫӯӱӳӵӹӁӃӇӋӐӒӔЕЁЖЗӢӤӦӨӪӮӰӲӴӸ"
#define ARMENIAN_WSTR                               L"աբգդեզէըթժիլխծկհձղճմյնշոչպջռսվտրցւփքօֆԱԲԳԴԵԶԷԸԹԺԻԼԽԾԿՀՁՂՃՄՅՆՇՈՉՊՋՌՍՎՏՐՑՒՓՔՕՖ"
#define LATIN_EXTENDED_ADDITIONAL_WSTR              L"ḁḃḅḇḉḋḍḏḑḓēĕėęěĝğġģĥħĩīĭįıḀḂḄḆḈḊḌḎḏḒĒĔĖĘĚĜĞĠĢĤĦĨĪĬĮİ"
#define GREEK_EXTENDED_WSTR                         L"ἀἐἠἰὀὑὠὰάὲήὶίὸόὺύὼώᾰᾱῐῑῠῡῥἈἘἨἸὈὙὨᾺΆῈΉῚΊῸΌῪΎῺΏᾸᾹῘῙῨῩῬ"
#define ROMAN_NUMERALS_WSTR                         L"ⅰⅱⅲⅳⅴⅵⅶⅷⅸⅹⅫⅼⅽⅾⅿⅠⅡⅢⅣⅤⅥⅦⅧⅨⅩⅪⅫⅬⅭⅮⅯ"
#define ENCLOSED_ALPHANUMERICS_CIRCLE_LETTER_WSTR   L"ⓐⓑⓒⓓⓔⓕⓖⓗⓘⓙⓚⓛⓜⓝⓞⓟⓠⓡⓢⓣⓤⓥⓦⓧⓨⓩⒶⒷⒸⒹⒺⒻⒼⒽⒾⒿⓀⓁⓂⓃⓄⓅⓆⓇⓈⓉⓊⓋⓌⓍⓎⓏ"
#define FULLWIDTH_ANOMALY_WSTR                      L"ａｂｃｄｅｆｇｈｉｊｋｌｍｎｏｐｑｒｓｔｕｖｗｘｙｚＡＢＣＤＥＦＧＨＩＪＫＬＭＮＯＰＱＲＳＴＵＶＷＸＹＺ"
