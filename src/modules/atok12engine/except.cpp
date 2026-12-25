/*
 * The exceptions: the dictionaries have rules that say where some readings are to be cut into phrases, against what the
 * analysis would do. EXCEPT finds them while the reading is typed and gives their cuts one at a time; EXC_GAK learns
 * from the decided phrases which rules the user does not want.
 */

#include "constatok.h"
#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constlim.h"
#include "except.h"
#include "cconvertengine.h"
#include "kana.h"
#include "mstrlen.h"

/* The character of what is not kana. */
#define EXCCHAR_OTHER 0xA0
#define IS_JIS_KANA(c) ((c) >= KANA_WO && (c) < KANA_WI)

/* The differences between a rule and the phrases of the user. */
#define EXCDIFF_CUT 0x01
#define EXCDIFF_USER 0x02 /* it is he who made the phrases */

void EXCEPT::init(short pos, const CConvertEngine *engine, CAtokDic *dic)
{
	this->engine = engine;
	this->dic = dic;
	limit = pos;
	searched = pos;
	base = pos;
	cut = pos;
	first = 0;
	last = 0;
	kugiriNum = 0;
	kugiriNo = 0;
	state = EXCSTATE_NONE;
	width = 0;
	lastCut = -1;
	InitExc(&get);
}

void EXCEPT::hosei(unsigned short len)
{
	limit -= len;
	searched -= len;
	base -= len;
	if (len <= cut)
		cut -= len;
	if (lastCut > 0 && len < lastCut)
		lastCut -= len;
}

void EXCEPT::komagireHosei(unsigned short len)
{
	limit -= len;
	searched -= len;
	base -= len;
	if (len <= cut)
		cut -= len;
	if (lastCut > 0 && len < lastCut)
		lastCut -= len;
}

/* start is where the reading ends now; len = 1 if nothing more will be typed, and rules can end there. */
unsigned short EXCEPT::search(unsigned char *yomi, unsigned short start, unsigned short len)
{
	short pos, i;
	unsigned short next, from;
	tagEXCGET ex;
	unsigned char str[64];
	unsigned short old;

	old = searched;
	for (pos = searched; pos < start + len; pos++) {
		if (pos == start) {
			get.c = EXCCHAR_OTHER;
		} else {
			get.c = yomi[pos];
			if (!IS_JIS_KANA(get.c))
				get.c = EXCCHAR_OTHER;
		}
		if (SearchExc(&get) && (hen_mode(engine) & get.fire)) {
			copynum(get.len_enable, &yomi[pos + 1 - get.len_enable], str);
			str[get.len_enable - 1] = get.c;
			ex.data = get.data;
			ex.str = str;
			ex.len_enable = get.len_enable;
			if (GetExcCancel(&ex) && !ex.cancel) {
				/* It replaces the rules that do not begin before it; it is lost if the ring is full. */
				from = base;
				for (i = first; i != last; i = LoopHosei(i + 1, EXCEPT_RULE_MAX)) {
					if (from + dists[i] >= 1 + pos - get.len_enable) {
						last = i;
						break;
					}
					from += dists[i];
				}
				next = LoopHosei(last + 1, EXCEPT_RULE_MAX);
				if (next != first) {
					rules[last] = get.data;
					lens[last] = get.len_enable;
					dists[last] = pos + 1 - get.len_enable - from;
					last = next;
				}
			}
		}
	}
	/* The last characters may be the beginning of a rule. */
	if (len)
		limit = start;
	else
		limit = start - get.len;
	searched = start;
	if (state == EXCSTATE_NONE)
		load_rule(0);
	return searched - old;
}

void EXCEPT::skip(unsigned char *yomi, unsigned short pos)
{
	searched = pos;
	cut = base = limit = pos;
	width = 0;
}

void EXCEPT::success()
{
	if (state != EXCSTATE_NONE) {
		lastCut = cut;
		kugiriNo++;
		if (kugiriNo >= kugiriNum) {
			load_rule(1);
		} else {
			state = EXCSTATE_NEXT_CUT;
			width = kugiri[kugiriNo];
			cut += width;
		}
	}
}

void EXCEPT::cancel()
{
	load_rule(1);
}

/*
 * Takes the first rule of the ring that can still hold, and the state and the cut for it; next = 1: the present one
 * goes away. If there is none the analysis can go up to `limit`.
 */
void EXCEPT::load_rule(short next)
{
	short i;
	unsigned short oldCut;

	if (next != 0)
		first = LoopHosei(first + 1, EXCEPT_RULE_MAX);
	while (1) {
		if (first == last || limit <= base) {
			state = EXCSTATE_NONE;
			cut = base = limit;
			width = 0;
			return;
		}
		oldCut = cut;
		base += dists[first];
		dists[first] = 0;
		get.data = rules[first];
		if (!GetExc(&get))
			get.kugiri_num = 0;
		kugiriNum = get.kugiri_num;
		if (kugiriNum == 0) {
			first = LoopHosei(first + 1, EXCEPT_RULE_MAX);
			continue;
		}
		for (i = 0; i < kugiriNum; i++)
			kugiri[i] = get.kugiri[i];
		cut = base + kugiri[0];
		if (cut < oldCut) { /* the phrases before are made already */
			first = LoopHosei(first + 1, EXCEPT_RULE_MAX);
			continue;
		}
		width = kugiri[0];
		kugiriNo = 0;
		state = EXCSTATE_FIRST_CUT;
		/* The first cut is 0 if a phrase must begin where the rule does: at 0 one always does. */
		if (get.attr & EXCATTR_HEAD) {
			if (base == 0) {
				state = EXCSTATE_NEXT_CUT;
			} else {
				state = EXCSTATE_WAIT_HEAD;
				kugiriNo = -1;
				cut = base;
				width = 0;
			}
		} else if (kugiri[0] == 0 && base == 0 && kugiriNum >= 2) {
			kugiriNo = 1;
			cut = base + kugiri[1];
			width = kugiri[1];
			state = EXCSTATE_NEXT_CUT;
		} else if (base == 0) {
			first = LoopHosei(first + 1, EXCEPT_RULE_MAX);
			continue;
		}
		return;
	}
}

void EXC_GAK::InitExcGak(CConvertEngine *engine, CAtokDic *dic, EXCEPT *except)
{
	this->engine = engine;
	this->dic = dic;
	this->except = except;
}

void EXC_GAK::Init()
{
	tail = 0;
	head = 0;
	pos = 0;
}

void EXC_GAK::Hosei(unsigned short len)
{
	pos -= len;
}

int EXC_GAK::GakuParagraph(unsigned char *yomi, unsigned short yomiLen, unsigned short len, int user, int learn,
    unsigned short rest, int joined)
{
	unsigned short i, k, num, at, diff;
	int atHead;
	unsigned short oldState, last;
	tagEXCGET ex;
	unsigned char str[64];
	int result;

	/*
	 * The characters go one by one to the ring and to the search. When a rule ends with one, its cuts are compared
	 * with the ends of the phrases that are in the ring.
	 */
	last = 0;
	result = 1;
	if (!except->available)
		return 0;
	for (i = 0; i < len + rest; i++) {
		if (i != len) {
			flags[head] = 0;
			widths[head] = len - i;
			if (i == 0 && !joined)
				flags[head] |= EXCGAK_HEAD;
			if (user)
				flags[head] |= EXCGAK_USER;
			head = LoopHosei(head + 1, EXCGAK_MAX);
			if (head == tail)
				tail = LoopHosei(tail + 1, EXCGAK_MAX);
			get.c = yomi[pos + i];
			if (!IS_JIS_KANA(get.c))
				get.c = EXCCHAR_OTHER;
		} else {
			/* The end of the phrase may be the end of the rule too. */
			last = 1;
			oldState = get.state;
			get.c = EXCCHAR_OTHER;
		}
		if (tail <= head)
			num = head - tail;
		else
			num = EXCGAK_MAX + head - tail;
		if (except->SearchExc(&get) && (hen_mode(engine) & get.fire)) {
			/* NOTE: bug: at the end mark this and the two below leave get.state after the mark. */
			if (get.len_enable - last > num) /* it begins before the ring */
				continue;
			if (!except->GetExc(&get))
				get.kugiri_num = 0;
			at = LoopHosei(head - get.len_enable + last, EXCGAK_MAX); /* where it begins */
			diff = 0;
			k = 0;
			atHead = 0;
			if (get.kugiri_num == 0)
				continue;
			if (get.attr & EXCATTR_HEAD) {
				if ((flags[at] & EXCGAK_HEAD) == 0)
					continue;
				atHead = 1;
			} else {
				if (get.kugiri[0] == 0) {
					if ((flags[at] & EXCGAK_HEAD) == 0 && (user || learn))
						diff |= EXCDIFF_CUT | EXCDIFF_USER;
					k = 1;
				} else {
					if (flags[at] & EXCGAK_HEAD)
						diff |= EXCDIFF_CUT;
				}
				if (flags[at] & EXCGAK_USER)
					diff |= EXCDIFF_USER;
			}
			while (k < get.kugiri_num && (diff & EXCDIFF_CUT) == 0) {
				if (get.kugiri[k] != widths[at])
					diff |= EXCDIFF_CUT;
				at = LoopHosei(widths[at] + at, EXCGAK_MAX);
				if (flags[at] & EXCGAK_USER)
					diff |= EXCDIFF_USER;
				k++;
			}
			if (1 + (pos + i) - get.len_enable >= 0) {
				copynum(get.len_enable, &yomi[pos + i + 1 - get.len_enable], str);
				str[get.len_enable - 1] = get.c;
				ex.data = get.data;
				ex.str = str;
				ex.len_enable = get.len_enable;
				if (!except->GetExcCancel(&ex))
					ex.cancel = 0;
				/* A cancelled rule that was followed holds again; one that was not is cancelled. */
				/* !(diff & EXCDIFF_USER): redundant as written; the same below */
				if (((diff & EXCDIFF_USER) || (!(diff & EXCDIFF_USER) && learn)) && ex.cancel
				    && (diff & EXCDIFF_CUT) == 0) {
					ex.cancel = 0;
					if (!except->SetExcCancel(&ex))
						result = 0;
				} else if (((diff & EXCDIFF_USER) || (!(diff & EXCDIFF_USER) && atHead && learn))
				    && !ex.cancel && (diff & EXCDIFF_CUT)) {
					ex.cancel = 1;
					if (!except->SetExcCancel(&ex))
						result = 0;
				}
			}
		}
		/* The search goes on without the end mark; the ring keeps what a rule can still need. */
		if (i == len)
			get.state = oldState;
		else if (get.len < num)
			tail = LoopHosei(head - get.len, EXCGAK_MAX);
	}
	pos += len;
	return result;
}

short LoopHosei(short n, short size)
{
	if (n < 0)
		return n + size;
	else if (size <= n)
		return n - size;
	else
		return n;
}

unsigned char hen_mode(const CConvertEngine *engine)
{
	unsigned char mode;

	mode = 0;
	if (engine->henkanMode == HENKANMODE_FUKUGO) {
		if (engine->fukugoKind == FUKUGO_JINMEI)
			mode |= EXCFIRE_JINMEI;
		else if (engine->fukugoKind == FUKUGO_CHIMEI)
			mode |= EXCFIRE_CHIMEI;
		else if (engine->fukugoKind == FUKUGO_ALL)
			mode |= EXCFIRE_JINMEI | EXCFIRE_CHIMEI | EXCFIRE_FUKUGO_ALL;
	} else if (engine->kougoMode == 1) {
		mode |= EXCFIRE_KOUGO;
	}
	if (!mode)
		mode = EXCFIRE_NORMAL;
	return mode;
}

int EXCEPT::InitExc(tagEXCGET *get)
{
	pac.data = get;

	const int result = dic->CallDicAnl(DICANL_INIT_EXC, &pac);

	if (result)
		available = 1;
	return result;
}

int EXCEPT::SearchExc(tagEXCGET *get)
{
	if (!available)
		return 0;
	pac.data = get;
	return dic->CallDicAnl(DICANL_SEARCH_EXC, &pac);
}

int EXCEPT::GetExc(tagEXCGET *get)
{
	if (!available)
		return 0;
	pac.data = get;
	return dic->CallDicAnl(DICANL_GET_EXC, &pac);
}

int EXCEPT::GetExcCancel(tagEXCGET *get)
{
	if (!available)
		return 0;
	pac.data = get;
	return dic->CallDicAnl(DICANL_GET_EXC_CANCEL, &pac);
}

int EXCEPT::SetExcCancel(tagEXCGET *get)
{
	if (!available)
		return 0;
	pac.data = get;

	const int result = dic->CallDicAnl(DICANL_SET_EXC_CANCEL, &pac);

	return result;
}
