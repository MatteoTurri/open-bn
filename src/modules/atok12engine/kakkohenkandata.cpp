/*
 * The written forms of the brackets (kakko) and of the signs (kigou), as they are before the user chooses any.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "kakkocnv.h"
#include "kana.h"

const unsigned short swzOpenKakkoHyoki[] = { UCS_KAGI_OPEN, 0x300E, 0x3010, /* corner, double corner, black */
	UCS_LEFT_QUOTE, UCS_LEFT_DQUOTE, /* single and double quotes */
	UCS_ZEN('['), /* square */
	UCS_ZEN('{'), 0x3008, 0x300A, /* curly, angle, double angle */
	UCS_ZEN('('), 0x3014, /* round, shell */
	UCS_HAN_KAGI_OPEN, '[', '{', '(', '\\', '"', '\'', 0 /* half-width */ };
const unsigned short swzCloseKakkoHyoki[] = { UCS_KAGI_CLOSE, 0x300F, 0x3011, /* corner, double corner, black */
	UCS_RIGHT_QUOTE, UCS_RIGHT_DQUOTE, /* single and double quotes */
	UCS_ZEN(']'), /* square */
	UCS_ZEN('}'), 0x3009, 0x300B, /* curly, angle, double angle */
	UCS_ZEN(')'), 0x3015, /* round, shell */
	UCS_HAN_KAGI_CLOSE, ']', '}', ')', '\\', '"', '\'', 0 /* half-width */ };

/* Each list begins with the full-width form of the character that is typed. */
static const KAKKO_CNV kagiKakko = { KANA_KAGI_OPEN, KANA_KAGI_CLOSE,
	{ UCS_KAGI_OPEN, 0x300E, 0x3010, /* corner, double corner, black */
	    UCS_LEFT_QUOTE, UCS_LEFT_DQUOTE, /* single and double quotes */
	    UCS_ZEN('['), /* square */
	    UCS_ZEN('{'), 0x3008, 0x300A, /* curly, angle, double angle */
	    UCS_ZEN('('), 0x3014, /* round, shell */
	    UCS_HAN_KAGI_OPEN, '[', '{', '(', '"', '\'', 0 /* half-width */ },
	{ UCS_KAGI_CLOSE, 0x300F, 0x3011, /* corner, double corner, black */
	    UCS_RIGHT_QUOTE, UCS_RIGHT_DQUOTE, /* single and double quotes */
	    UCS_ZEN(']'), /* square */
	    UCS_ZEN('}'), 0x3009, 0x300B, /* curly, angle, double angle */
	    UCS_ZEN(')'), 0x3015, /* round, shell */
	    UCS_HAN_KAGI_CLOSE, ']', '}', ')', '"', '\'', 0 /* half-width */ } };
static const KAKKO_CNV daiKakko = { '[', ']',
	{ UCS_ZEN('['), /* square */
	    UCS_KAGI_OPEN, 0x300E, 0x3010, /* corner, double corner, black */
	    UCS_LEFT_QUOTE, UCS_LEFT_DQUOTE, /* single and double quotes */
	    UCS_ZEN('{'), 0x3008, 0x300A, /* curly, angle, double angle */
	    UCS_ZEN('('), 0x3014, /* round, shell */
	    '[', UCS_HAN_KAGI_OPEN, '{', '(', '"', '\'', 0 /* half-width */ },
	{ UCS_ZEN(']'), /* square */
	    UCS_KAGI_CLOSE, 0x300F, 0x3011, /* corner, double corner, black */
	    UCS_RIGHT_QUOTE, UCS_RIGHT_DQUOTE, /* single and double quotes */
	    UCS_ZEN('}'), 0x3009, 0x300B, /* curly, angle, double angle */
	    UCS_ZEN(')'), 0x3015, /* round, shell */
	    ']', UCS_HAN_KAGI_CLOSE, '}', ')', '"', '\'', 0 /* half-width */ } };
static const KAKKO_CNV syouKakko = { '(', ')',
	{ UCS_ZEN('('), 0x3014, /* round, shell */
	    UCS_ZEN('{'), 0x3008, 0x300A, /* curly, angle, double angle */
	    UCS_KAGI_OPEN, 0x300E, 0x3010, /* corner, double corner, black */
	    UCS_LEFT_QUOTE, UCS_LEFT_DQUOTE, /* single and double quotes */
	    UCS_ZEN('['), /* square */
	    '(', '{', UCS_HAN_KAGI_OPEN, '[', '"', '\'', 0 /* half-width */ },
	{ UCS_ZEN(')'), 0x3015, /* round, shell */
	    UCS_ZEN('}'), 0x3009, 0x300B, /* curly, angle, double angle */
	    UCS_KAGI_CLOSE, 0x300F, 0x3011, /* corner, double corner, black */
	    UCS_RIGHT_QUOTE, UCS_RIGHT_DQUOTE, /* single and double quotes */
	    UCS_ZEN(']'), /* square */
	    ')', '}', UCS_HAN_KAGI_CLOSE, ']', '"', '\'', 0 /* half-width */ } };
static const KAKKO_CNV tyuuKakko = { '{', '}',
	{ UCS_ZEN('{'), 0x3008, 0x300A, /* curly, angle, double angle */
	    UCS_KAGI_OPEN, 0x300E, 0x3010, /* corner, double corner, black */
	    UCS_LEFT_QUOTE, UCS_LEFT_DQUOTE, /* single and double quotes */
	    UCS_ZEN('['), /* square */
	    UCS_ZEN('('), 0x3014, /* round, shell */
	    '{', UCS_HAN_KAGI_OPEN, '[', '(', '"', '\'', 0 /* half-width */ },
	{ UCS_ZEN('}'), 0x3009, 0x300B, /* curly, angle, double angle */
	    UCS_KAGI_CLOSE, 0x300F, 0x3011, /* corner, double corner, black */
	    UCS_RIGHT_QUOTE, UCS_RIGHT_DQUOTE, /* single and double quotes */
	    UCS_ZEN(']'), /* square */
	    UCS_ZEN(')'), 0x3015, /* round, shell */
	    '}', UCS_HAN_KAGI_CLOSE, ']', ')', '"', '\'', 0 /* half-width */ } };

const KAKKO_CNV *pKakkoHenkanDataCns[KAKKO_KOSU] = { &kagiKakko, &daiKakko, &syouKakko, &tyuuKakko };

/*
 * The full-width form of the character that is typed is the first one. Those without a name are: 0x2026 and 0x2025
 * three and two dots; 0x00B1 plus or minus; 0x00D7 multiplied by; 0x00F7 divided by; 0x2266 and 0x2267 less and greater
 * than or equal to; 0x226A and 0x226B much less and much greater than; 0x2260 not equal to; 0x2261 identical to; 0x2252
 * nearly equal to.
 */
unsigned short wzDblQuote[] = { UCS_RIGHT_DQUOTE, UCS_LEFT_DQUOTE, UCS_RIGHT_QUOTE, UCS_LEFT_QUOTE, '"', '\'', 0 };
unsigned short wzTouten[] = { UCS_TOUTEN, UCS_ZEN(','), UCS_HAN_TOUTEN, ',', 0 };
unsigned short wzKuten[] = { UCS_KUTEN, UCS_ZEN('.'), UCS_ZEN('?'), UCS_ZEN('!'), 0x2026, 0x2025, UCS_HAN_KUTEN, '.',
	'?', '!', 0 };
unsigned short wzComma[] = { UCS_ZEN(','), UCS_TOUTEN, ',', UCS_HAN_TOUTEN, 0 };
unsigned short wzPeriod[] = { UCS_ZEN('.'), UCS_KUTEN, UCS_ZEN('?'), UCS_ZEN('!'), 0x2026, 0x2025, '.', UCS_HAN_KUTEN,
	'?', '!', 0 };
unsigned short wzChoon[] = { UCS_CHOON, UCS_ZEN('-'), UCS_ZEN('~'), 0x00B1, UCS_HAN_CHOON, '-', 0 };
unsigned short wzMinus[] = { UCS_ZEN('-'), UCS_CHOON, UCS_ZEN('~'), 0x00B1, '-', UCS_HAN_CHOON, 0 };
unsigned short wzSnglQuote[] = { UCS_RIGHT_QUOTE, UCS_LEFT_QUOTE, UCS_RIGHT_DQUOTE, UCS_LEFT_DQUOTE, '\'', '"', 0 };
unsigned short wzBackQuote[] = { UCS_ZEN('`'), UCS_LEFT_QUOTE, '`', 0 };
unsigned short wzAsterisk[] = { UCS_ZEN('*'), 0x00D7, UCS_KOME, '*', 0 };
unsigned short wzPlus[] = { UCS_ZEN('+'), 0x00B1, '+', 0 };
unsigned short wzSlash[] = { UCS_ZEN('/'), UCS_NAKATEN, UCS_ZEN('\\'), 0x00F7, '/', UCS_HAN_NAKATEN, 0 };
unsigned short wzLessThan[] = { UCS_ZEN('<'), 0x2266, 0x226A, '<', 0 };
unsigned short wzEqual[] = { UCS_ZEN('='), 0x2260, 0x2261, 0x2252, '=', 0 };
unsigned short wzGreaterThan[] = { UCS_ZEN('>'), 0x2267, 0x226B, '>', 0 };
unsigned short wzYen[] = { UCS_YEN, UCS_ZEN('\\'), '\\', 0 };
unsigned short wzTilde[] = { UCS_OVERLINE, UCS_ZEN('~'), '~', 0 };
unsigned short wzNakaten[] = { UCS_NAKATEN, UCS_ZEN('/'), UCS_ZEN('\\'), 0x00F7, UCS_HAN_NAKATEN, '/', 0 };

static const KIGOU_CNV dblQuote = { '"', wzDblQuote };
static const KIGOU_CNV touten = { KANA_TOUTEN, wzTouten };
static const KIGOU_CNV kuten = { KANA_KUTEN, wzKuten };
static const KIGOU_CNV comma = { ',', wzComma };
static const KIGOU_CNV period = { '.', wzPeriod };
static const KIGOU_CNV choon = { KANA_CHOON, wzChoon };
static const KIGOU_CNV minus = { '-', wzMinus };
static const KIGOU_CNV snglQuote = { '\'', wzSnglQuote };
static const KIGOU_CNV backQuote = { '`', wzBackQuote };
static const KIGOU_CNV asterisk = { '*', wzAsterisk };
static const KIGOU_CNV plus = { '+', wzPlus };
static const KIGOU_CNV slash = { '/', wzSlash };
static const KIGOU_CNV lessThan = { '<', wzLessThan };
static const KIGOU_CNV equal = { '=', wzEqual };
static const KIGOU_CNV greaterThan = { '>', wzGreaterThan };
static const KIGOU_CNV yen = { '\\', wzYen };
static const KIGOU_CNV tilde = { '~', wzTilde };
static const KIGOU_CNV nakaten = { KANA_NAKATEN, wzNakaten };

const KIGOU_CNV *pKigouHenkanDataCns[KIGOU_KOSU] = { &dblQuote, &touten, &kuten, &comma, &period, &choon, &minus,
	&snglQuote, &backQuote, &asterisk, &plus, &slash, &lessThan, &equal, &greaterThan, &yen, &tilde, &nakaten };
