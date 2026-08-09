#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <xboxkrnl/xboxdef.h>

// Public domain strtok_r() by Charlie Gordon
char* strtok_r(char *str, const char *delim, char **nextp)
{
    char *ret;

    if (str == NULL) {
        str = *nextp;
    }

    str += strspn(str, delim);

    if (*str == '\0') {
        return NULL;
    }

    ret = str;

    str += strcspn(str, delim);

    if (*str) {
        *str++ = '\0';
    }

    *nextp = str;

    return ret;
}

unsigned short expected_uppercase_transformations[0xFFFF + 1] = {0};
unsigned short expected_lowercase_transformations[0xFFFF + 1] = {0};
static bool tables_initialized = false;

void InitializeCaseTransformationsTables(void)
{
    if (tables_initialized) {
        return;
    }

    // =================================
    // 1. POPULATE UPPERCASE TABLE RULES
    // =================================
    // Handle Standard ASCII
    for (WCHAR c = L'a'; c <= L'z'; c++) {
        expected_uppercase_transformations[c] = c - (L'a' - L'A');
    }

    // Handle Extended Latin
    for (WCHAR c = L'à'; c <= L'ö'; c++) {
        expected_uppercase_transformations[c] = c - (L'à' - L'À');
    }
    for (WCHAR c = L'ø'; c <= L'þ'; c++) {
        expected_uppercase_transformations[c] = c - (L'ø' - L'Ø');
    }
    expected_uppercase_transformations[L'ÿ'] = L'Ÿ';

    // Handle Latin Extended-A
    for (WCHAR c = L'ā'; c <= L'į'; c++) {
        if (c % 2 == 1) {
            expected_uppercase_transformations[c] = c - 1;
        }
    }
    for (WCHAR c = L'ĳ'; c <= L'ķ'; c++) {
        if (c % 2 == 1) {
            expected_uppercase_transformations[c] = c - 1;
        }
    }
    for (WCHAR c = L'ĺ'; c <= L'ň'; c++) {
        if (c % 2 == 0) {
            expected_uppercase_transformations[c] = c - 1;
        }
    }
    for (WCHAR c = L'ŋ'; c <= L'ŷ'; c++) {
        if (c % 2 == 1) {
            expected_uppercase_transformations[c] = c - 1;
        }
    }
    for (WCHAR c = L'ź'; c <= L'ž'; c++) {
        if (c % 2 == 0) {
            expected_uppercase_transformations[c] = c - 1;
        }
    }

    // Handle Latin Extended-B
    for (WCHAR c = L'ƃ'; c <= L'ƅ'; c++) {
        if (c % 2 == 1) {
            expected_uppercase_transformations[c] = c - 1;
        }
    }
    expected_uppercase_transformations[L'ƈ'] = L'ƈ' - 1;
    expected_uppercase_transformations[L'ƌ'] = L'ƌ' - 1;
    expected_uppercase_transformations[L'ƒ'] = L'ƒ' - 1;
    expected_uppercase_transformations[L'ƙ'] = L'ƙ' - 1;
    for (WCHAR c = L'ơ'; c <= L'ƥ'; c++) {
        if (c % 2 == 1) {
            expected_uppercase_transformations[c] = c - 1;
        }
    }
    expected_uppercase_transformations[L'ƨ'] = L'ƨ' - 1;
    expected_uppercase_transformations[L'ƭ'] = L'ƭ' - 1;
    expected_uppercase_transformations[L'ư'] = L'ư' - 1;
    expected_uppercase_transformations[L'ƴ'] = L'ƴ' - 1;
    expected_uppercase_transformations[L'ƶ'] = L'ƶ' - 1;
    expected_uppercase_transformations[L'ƹ'] = L'ƹ' - 1;
    expected_uppercase_transformations[L'ƽ'] = L'ƽ' - 1;
    expected_uppercase_transformations[L'ǆ'] = L'ǆ' - 2;
    expected_uppercase_transformations[L'ǉ'] = L'ǉ' - 2;
    expected_uppercase_transformations[L'ǌ'] = L'ǌ' - 2;
    for (WCHAR c = L'ǎ'; c <= L'ǜ'; c++) {
        if (c % 2 == 0) {
            expected_uppercase_transformations[c] = c - 1;
        }
    }
    expected_uppercase_transformations[L'ǝ'] = L'ǝ' - (L'ǝ' - L'Ǝ');
    for (WCHAR c = L'ǟ'; c <= L'ǯ'; c++) {
        if (c % 2 == 1) {
            expected_uppercase_transformations[c] = c - 1;
        }
    }
    expected_uppercase_transformations[L'ǳ'] = L'ǳ' - 2;
    expected_uppercase_transformations[L'ǵ'] = L'ǵ' - 1;
    for (WCHAR c = L'ǻ'; c <= L'ȗ'; c++) {
        if (c % 2 == 1) {
            expected_uppercase_transformations[c] = c - 1;
        }
    }
    expected_uppercase_transformations[L'ɓ'] = L'Ɓ';
    expected_uppercase_transformations[L'ɔ'] = L'Ɔ';
    expected_uppercase_transformations[L'ɖ'] = L'Ɖ';
    expected_uppercase_transformations[L'ɗ'] = L'Ɗ';
    expected_uppercase_transformations[L'ə'] = L'Ə';
    expected_uppercase_transformations[L'ɛ'] = L'Ɛ';
    expected_uppercase_transformations[L'ɠ'] = L'Ɠ';
    expected_uppercase_transformations[L'ɣ'] = L'Ɣ';
    expected_uppercase_transformations[L'ɨ'] = L'Ɨ';
    expected_uppercase_transformations[L'ɩ'] = L'Ɩ';
    expected_uppercase_transformations[L'ɯ'] = L'Ɯ';
    expected_uppercase_transformations[L'ɲ'] = L'Ɲ';
    expected_uppercase_transformations[L'ɵ'] = L'Ɵ';
    expected_uppercase_transformations[L'ʃ'] = L'Ʃ';
    expected_uppercase_transformations[L'ʈ'] = L'Ʈ';
    expected_uppercase_transformations[L'ʊ'] = L'Ʊ';
    expected_uppercase_transformations[L'ʋ'] = L'Ʋ';
    expected_uppercase_transformations[L'ʒ'] = L'Ʒ';


    // Handle Greek Alpha-Toxiko
    expected_uppercase_transformations[L'ά'] = L'Ά';
    for (WCHAR c = L'έ'; c <= L'ί'; c++) {
        expected_uppercase_transformations[c] = c - (L'έ' - L'Έ');
    }

    // Handle Greek Standard Spectrum
    for (WCHAR c = L'α'; c <= L'ρ'; c++) {
        expected_uppercase_transformations[c] = c - (L'α' - L'Α');
    }
    expected_uppercase_transformations[L'ς'] = L'Σ';
    for (WCHAR c = L'σ'; c <= L'ϋ'; c++) {
        expected_uppercase_transformations[c] = c - (L'σ' - L'Σ');
    }
    expected_uppercase_transformations[L'ό'] = L'Ό';
    expected_uppercase_transformations[L'ύ'] = L'Ύ';
    expected_uppercase_transformations[L'ώ'] = L'Ώ';

    // Handle Coptic
    for (WCHAR c = L'ϣ'; c <= L'ϯ'; c++) {
        if (c % 2 == 1) {
            expected_uppercase_transformations[c] = c - 1;
        }
    }

    // Handle Cyrillic Main Alphabet
    for (WCHAR c = L'а'; c <= L'я'; c++) {
        expected_uppercase_transformations[c] = c - (L'а' - L'А');
    }

    // Handle Cyrillic Extension Alphabet
    for (WCHAR c = L'ё'; c <= L'ќ'; c++) {
        expected_uppercase_transformations[c] = c - (L'ё' - L'Ё');
    }
    expected_uppercase_transformations[L'ў'] = L'Ў';
    expected_uppercase_transformations[L'џ'] = L'Џ';

    // Handle Cyrillic Historic / OCS
    for (WCHAR c = L'ѡ'; c <= L'ҁ'; c++) {
        if (c % 2 == 1) {
            expected_uppercase_transformations[c] = c - 1;
        }
    }

    // Handle Cyrillic Extension
    for (WCHAR c = L'ґ'; c <= L'ҿ'; c++) {
        if (c % 2 == 1) {
            expected_uppercase_transformations[c] = c - 1;
        }
    }

    // Handle Cyrillic Extended
    for (WCHAR c = L'ӂ'; c <= L'ӄ'; c++) {
        if (c % 2 == 0) {
            expected_uppercase_transformations[c] = c - 1;
        }
    }
    expected_uppercase_transformations[L'ӈ'] = L'ӈ' - 1;
    expected_uppercase_transformations[L'ӌ'] = L'ӌ' - 1;
    for (WCHAR c = L'ӑ'; c <= L'ӫ'; c++) {
        if (c % 2 == 1) {
            expected_uppercase_transformations[c] = c - 1;
        }
    }
    for (WCHAR c = L'ӯ'; c <= L'ӵ'; c++) {
        if (c % 2 == 1) {
            expected_uppercase_transformations[c] = c - 1;
        }
    }
    expected_uppercase_transformations[L'ӹ'] = L'ӹ' - 1;

    // Handle Armenian
    for (WCHAR c = L'ա'; c <= L'ֆ'; c++) {
        expected_uppercase_transformations[c] = c - (L'ա' - L'Ա');
    }

    // Handle Latin Extended Additional
    for (WCHAR c = L'ḁ'; c <= L'ẕ'; c++) {
        if (c % 2 == 1) {
            expected_uppercase_transformations[c] = c - 1;
        }
    }
    for (WCHAR c = L'ạ'; c <= L'ỹ'; c++) {
        if (c % 2 == 1) {
            expected_uppercase_transformations[c] = c - 1;
        }
    }

    // Handle Greek Extended
    for (WCHAR c = L'ἀ'; c <= L'ἇ'; c++) {
        expected_uppercase_transformations[c] = c + 8;
    }
    for (WCHAR c = L'ἐ'; c <= L'ἕ'; c++) {
        expected_uppercase_transformations[c] = c + 8;
    }
    for (WCHAR c = L'ἠ'; c <= L'ἧ'; c++) {
        expected_uppercase_transformations[c] = c + 8;
    }
    for (WCHAR c = L'ἰ'; c <= L'ἷ'; c++) {
        expected_uppercase_transformations[c] = c + 8;
    }
    for (WCHAR c = L'ὀ'; c <= L'ὅ'; c++) {
        expected_uppercase_transformations[c] = c + 8;
    }
    for (WCHAR c = L'ὑ'; c <= L'ὗ'; c++) {
        if (c % 2 == 1) {
            expected_uppercase_transformations[c] = c + 8;
        }
    }
    for (WCHAR c = L'ὠ'; c <= L'ὧ'; c++) {
        expected_uppercase_transformations[c] = c + 8;
    }
    expected_uppercase_transformations[L'ὰ'] = L'Ὰ';
    expected_uppercase_transformations[L'ά'] = L'Ά';
    for (WCHAR c = L'ὲ' ; c <= L'ή'; c++) {
        expected_uppercase_transformations[c] = c + (L'Ὲ' - L'ὲ');
    }
    expected_uppercase_transformations[L'ὶ'] = L'Ὶ';
    expected_uppercase_transformations[L'ί'] = L'Ί';
    expected_uppercase_transformations[L'ὸ'] = L'Ὸ';
    expected_uppercase_transformations[L'ό'] = L'Ό';
    expected_uppercase_transformations[L'ὺ'] = L'Ὺ';
    expected_uppercase_transformations[L'ύ'] = L'Ύ';
    expected_uppercase_transformations[L'ὼ'] = L'Ὼ';
    expected_uppercase_transformations[L'ώ'] = L'Ώ';
    expected_uppercase_transformations[L'ᾰ'] = L'ᾰ' + 8;
    expected_uppercase_transformations[L'ᾱ'] = L'ᾱ' + 8;
    expected_uppercase_transformations[L'ῐ'] = L'ῐ' + 8;
    expected_uppercase_transformations[L'ῑ'] = L'ῑ' + 8;
    expected_uppercase_transformations[L'ῠ'] = L'ῠ' + 8;
    expected_uppercase_transformations[L'ῡ'] = L'ῡ' + 8;
    expected_uppercase_transformations[L'ῥ'] = L'ῥ' + 7;

    // Handle Roman Numerals
    for (WCHAR c = L'ⅰ' ; c <= L'ⅿ'; c++) {
        expected_uppercase_transformations[c] = c - (L'ⅰ' - L'Ⅰ');
    }

    // Handle Enclosed Alphanumerics Circle-Letter
    for (WCHAR c = L'ⓐ' ; c <= L'ⓩ'; c++) {
        expected_uppercase_transformations[c] = c - (L'ⓐ' - L'Ⓐ');
    }

    // Handle Fullwidth Anomaly
    for (WCHAR c = L'ａ'; c <= L'ｚ'; c++) {
        expected_uppercase_transformations[c] = c - (L'ａ' - L'Ａ');
    }

    // ================================
    // 2. POPULATE DOWNCASE TABLE RULES
    // ================================
    // Handle Standard ASCII
    for (WCHAR c = L'A'; c <= L'Z'; c++) {
        expected_lowercase_transformations[c] = c + (L'a' - L'A');
    }

    // Handle Extended Latin
    for (WCHAR c = L'À'; c <= L'Ö'; c++) {
        expected_lowercase_transformations[c] = c + (L'à' - L'À');
    }
    for (WCHAR c = L'Ø'; c <= L'Þ'; c++) {
        expected_lowercase_transformations[c] = c + (L'ø' - L'Ø');
    }
    expected_lowercase_transformations[L'Ÿ'] = L'ÿ';

    // Handle Latin Extended-A
    for (WCHAR c = L'Ā'; c <= L'Į'; c++) {
        if (c % 2 == 0) {
            expected_lowercase_transformations[c] = c + 1;
        }
    }
    for (WCHAR c = L'Ĳ'; c <= L'Ķ'; c++) {
        if (c % 2 == 0) {
            expected_lowercase_transformations[c] = c + 1;
        }
    }
    for (WCHAR c = L'Ĺ'; c <= L'Ň'; c++) {
        if (c % 2 == 1) {
            expected_lowercase_transformations[c] = c + 1;
        }
    }
    for (WCHAR c = L'Ŋ'; c <= L'Ŷ'; c++) {
        if (c % 2 == 0) {
            expected_lowercase_transformations[c] = c + 1;
        }
    }
    for (WCHAR c = L'Ź'; c <= L'Ž'; c++) {
        if (c % 2 == 1) {
            expected_lowercase_transformations[c] = c + 1;
        }
    }

    // Handle Latin Extended-B
    for (WCHAR c = L'Ƃ'; c <= L'Ƅ'; c++) {
        if (c % 2 == 0) {
            expected_lowercase_transformations[c] = c + 1;
        }
    }
    expected_lowercase_transformations[L'Ƈ'] = L'Ƈ' + 1;
    expected_lowercase_transformations[L'Ƌ'] = L'Ƌ' + 1;
    expected_lowercase_transformations[L'Ƒ'] = L'Ƒ' + 1;
    expected_lowercase_transformations[L'Ƙ'] = L'Ƙ' + 1;
    for (WCHAR c = L'Ơ'; c <= L'Ƥ'; c++) {
        if (c % 2 == 0) {
            expected_lowercase_transformations[c] = c + 1;
        }
    }
    expected_lowercase_transformations[L'Ƨ'] = L'Ƨ' + 1;
    expected_lowercase_transformations[L'Ƭ'] = L'Ƭ' + 1;
    expected_lowercase_transformations[L'Ư'] = L'Ư' + 1;
    expected_lowercase_transformations[L'Ƴ'] = L'Ƴ' + 1;
    expected_lowercase_transformations[L'Ƶ'] = L'Ƶ' + 1;
    expected_lowercase_transformations[L'Ƹ'] = L'Ƹ' + 1;
    expected_lowercase_transformations[L'Ƽ'] = L'Ƽ' + 1;
    expected_lowercase_transformations[L'Ǆ'] = L'Ǆ' + 2;
    expected_lowercase_transformations[L'Ǉ'] = L'Ǉ' + 2;
    expected_lowercase_transformations[L'Ǌ'] = L'Ǌ' + 2;
    for (WCHAR c = L'Ǎ'; c <= L'Ǜ'; c++) {
        if (c % 2 == 1) {
            expected_lowercase_transformations[c] = c + 1;
        }
    }
    expected_lowercase_transformations[L'Ǝ'] = L'Ǝ' + (L'ǝ' - L'Ǝ');
    for (WCHAR c = L'Ǟ'; c <= L'Ǯ'; c++) {
        if (c % 2 == 0) {
            expected_lowercase_transformations[c] = c + 1;
        }
    }
    expected_lowercase_transformations[L'Ǳ'] = L'Ǳ' + 2;
    expected_lowercase_transformations[L'Ǵ'] = L'Ǵ' + 1;
    for (WCHAR c = L'Ǻ'; c <= L'Ȗ'; c++) {
        if (c % 2 == 0) {
            expected_lowercase_transformations[c] = c + 1;
        }
    }
    expected_lowercase_transformations[L'Ɓ'] = L'ɓ';
    expected_lowercase_transformations[L'Ɔ'] = L'ɔ';
    expected_lowercase_transformations[L'Ɖ'] = L'ɖ';
    expected_lowercase_transformations[L'Ɗ'] = L'ɗ';
    expected_lowercase_transformations[L'Ə'] = L'ə';
    expected_lowercase_transformations[L'Ɛ'] = L'ɛ';
    expected_lowercase_transformations[L'Ɠ'] = L'ɠ';
    expected_lowercase_transformations[L'Ɣ'] = L'ɣ';
    expected_lowercase_transformations[L'Ɨ'] = L'ɨ';
    expected_lowercase_transformations[L'Ɩ'] = L'ɩ';
    expected_lowercase_transformations[L'Ɯ'] = L'ɯ';
    expected_lowercase_transformations[L'Ɲ'] = L'ɲ';
    expected_lowercase_transformations[L'Ɵ'] = L'ɵ';
    expected_lowercase_transformations[L'Ʃ'] = L'ʃ';
    expected_lowercase_transformations[L'Ʈ'] = L'ʈ';
    expected_lowercase_transformations[L'Ʊ'] = L'ʊ';
    expected_lowercase_transformations[L'Ʋ'] = L'ʋ';
    expected_lowercase_transformations[L'Ʒ'] = L'ʒ';
    
    // Handle Greek Alpha-Toxiko
    expected_lowercase_transformations[L'Ά'] = L'ά';
    for (WCHAR c = L'Έ'; c <= L'Ί'; c++) {
        expected_lowercase_transformations[c] = c + (L'έ' - L'Έ');
    }

    // Handle Greek Standard Spectrum
    for (WCHAR c = L'Α'; c <= L'Ρ'; c++) {
        expected_lowercase_transformations[c] = c + (L'α' - L'Α');
    }
    for (WCHAR c = L'Σ'; c <= L'Ϋ'; c++) {
        expected_lowercase_transformations[c] = c + (L'σ' - L'Σ');
    }
    expected_lowercase_transformations[L'Ό'] = L'ό';
    expected_lowercase_transformations[L'Ύ'] = L'ύ';
    expected_lowercase_transformations[L'Ώ'] = L'ώ';
    
    // Handle Coptic
    for (WCHAR c = L'Ϣ'; c <= L'Ϯ'; c++) {
        if (c % 2 == 0) {
            expected_lowercase_transformations[c] = c + 1;
        }
    }

    // Handle Cyrillic Main Alphabet
    for (WCHAR c = L'А'; c <= L'Я'; c++) {
        expected_lowercase_transformations[c] = c + (L'а' - L'А');
    }

    // Handle Cyrillic Extension Alphabet
    for (WCHAR c = L'Ё'; c <= L'Ќ'; c++) {
        expected_lowercase_transformations[c] = c + (L'ё' - L'Ё');
    }
    expected_lowercase_transformations[L'Ў'] = L'ў';
    expected_lowercase_transformations[L'Џ'] = L'џ';
    
    // Handle Cyrillic Historic / OCS
    for (WCHAR c = L'Ѡ'; c <= L'Ҁ'; c++) {
        if (c % 2 == 0) {
            expected_lowercase_transformations[c] = c + 1;
        }
    }
    
    // Handle Cyrillic Extension
    for (WCHAR c = L'Ґ'; c <= L'Ҿ'; c++) {
        if (c % 2 == 0) {
            expected_lowercase_transformations[c] = c + 1;
        }
    }

    // Handle Cyrillic Extended
    for (WCHAR c = L'Ӂ'; c <= L'Ӄ'; c++) {
        if (c % 2 == 1) {
            expected_lowercase_transformations[c] = c + 1;
        }
    }
    expected_lowercase_transformations[L'Ӈ'] = L'Ӈ' + 1;
    expected_lowercase_transformations[L'Ӌ'] = L'Ӌ' + 1;
    for (WCHAR c = L'Ӑ'; c <= L'Ӫ'; c++) {
        if (c % 2 == 0) {
            expected_lowercase_transformations[c] = c + 1;
        }
    }
    for (WCHAR c = L'Ӯ'; c <= L'Ӵ'; c++) {
        if (c % 2 == 0) {
            expected_lowercase_transformations[c] = c + 1;
        }
    }
    expected_lowercase_transformations[L'Ӹ'] = L'Ӹ' + 1;

    // Handle Armenian
    for (WCHAR c = L'Ա'; c <= L'Ֆ'; c++) {
        expected_lowercase_transformations[c] = c + (L'ա' - L'Ա');
    }

    // Handle Georgian (NOTE: lowercase only)
    for (WCHAR c = L'Ⴀ'; c <= L'Ⴥ'; c++) {
        expected_lowercase_transformations[c] = c + (L'ა' - L'Ⴀ');
    }

    // Handle Latin Extended Additional
    for (WCHAR c = L'Ḁ'; c <= L'Ẕ'; c++) {
        if (c % 2 == 0) {
            expected_lowercase_transformations[c] = c + 1;
        }
    }
    for (WCHAR c = L'Ạ'; c <= L'Ỹ'; c++) {
        if (c % 2 == 0) {
            expected_lowercase_transformations[c] = c + 1;
        }
    }

    // Handle Greek Extended
    for (WCHAR c = L'Ἀ'; c <= L'Ἇ'; c++) {
        expected_lowercase_transformations[c] = c - 8;
    }
    for (WCHAR c = L'Ἐ'; c <= L'Ἕ'; c++) {
        expected_lowercase_transformations[c] = c - 8;
    }
    for (WCHAR c = L'Ἠ'; c <= L'Ἧ'; c++) {
        expected_lowercase_transformations[c] = c - 8;
    }
    for (WCHAR c = L'Ἰ'; c <= L'Ἷ'; c++) {
        expected_lowercase_transformations[c] = c - 8;
    }
    for (WCHAR c = L'Ὀ'; c <= L'Ὅ'; c++) {
        expected_lowercase_transformations[c] = c - 8;
    }
    for (WCHAR c = L'Ὑ'; c <= L'Ὗ'; c++) {
        if (c % 2 == 1) {
            expected_lowercase_transformations[c] = c - 8;
        }
    }
    for (WCHAR c = L'Ὠ'; c <= L'Ὧ'; c++) {
        expected_lowercase_transformations[c] = c - 8;
    }
    expected_lowercase_transformations[L'Ὰ'] = L'ὰ';
    expected_lowercase_transformations[L'Ά'] = L'ά';
    for (WCHAR c = L'Ὲ' ; c <= L'Ή'; c++) {
        expected_lowercase_transformations[c] = c - (L'Ὲ' - L'ὲ');
    }
    expected_lowercase_transformations[L'Ὶ'] = L'ὶ';
    expected_lowercase_transformations[L'Ί'] = L'ί';
    expected_lowercase_transformations[L'Ὸ'] = L'ὸ';
    expected_lowercase_transformations[L'Ό'] = L'ό';
    expected_lowercase_transformations[L'Ὺ'] = L'ὺ';
    expected_lowercase_transformations[L'Ύ'] = L'ύ';
    expected_lowercase_transformations[L'Ὼ'] = L'ὼ';
    expected_lowercase_transformations[L'Ώ'] = L'ώ';
    expected_lowercase_transformations[L'Ᾰ'] = L'Ᾰ' - 8;
    expected_lowercase_transformations[L'Ᾱ'] = L'Ᾱ' - 8;
    expected_lowercase_transformations[L'Ῐ'] = L'Ῐ' - 8;
    expected_lowercase_transformations[L'Ῑ'] = L'Ῑ' - 8;
    expected_lowercase_transformations[L'Ῠ'] = L'Ῠ' - 8;
    expected_lowercase_transformations[L'Ῡ'] = L'Ῡ' - 8;
    expected_lowercase_transformations[L'Ῥ'] = L'Ῥ' - 7;

    // Handle Roman Numerals
    for (WCHAR c = L'Ⅰ' ; c <= L'Ⅿ'; c++) {
        expected_lowercase_transformations[c] = c + (L'ⅰ' - L'Ⅰ');
    }

    // Handle Enclosed Alphanumerics Circle-Letter
    for (WCHAR c = L'Ⓐ' ; c <= L'Ⓩ'; c++) {
        expected_lowercase_transformations[c] = c + (L'ⓐ' - L'Ⓐ');
    }

    // Handle Fullwidth Anomaly
    for (WCHAR c = L'Ａ'; c <= L'Ｚ'; c++) {
        expected_lowercase_transformations[c] = c + (L'ａ' - L'Ａ');
    }

    tables_initialized = true;
}
