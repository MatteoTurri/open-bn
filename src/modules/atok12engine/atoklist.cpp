/*
 * The exceptions, on where a reading is cut into phrases: the search in the rules, which are data of the engine, and
 * the ring with the readings for which the user does not want them.
 */

#include "constatok.h"
#include "constdic.h"
#include "atoklist.h"
#include "atokdicexcept.h"

static const unsigned char except_data[] = {
#include "../../../assets/modules/atok12engine/except_data.inc"
};

void CAtokCell::Load(const unsigned char *data)
{
	const unsigned char *p = data;

	label = *p++;
	cnt = *p++;
	next = p[0] << 8 | p[1];
	p += 2;
	failure = p[0] << 8 | p[1];
	p += 2;
	this->data = p[0] << 8 | p[1];
}

void CAtokList::Clear()
{
	if (index)
		delete[] index;
	if (cells)
		delete[] cells;
	if (data)
		delete[] data;
	if (cancel)
		delete[] cancel;
	index_num = 0;
	cell_num = 0;
	data_num = 0;
	cancel_read = 0;
	cancel_write = 0;
	index = 0;
	cells = 0;
	data = 0;
	cancel = 0;
}

/* Returns the length of the reading that a state stands for. */
short CAtokList::Length(short state)
{
	short low = 0;
	short high = index_num - 1;
	short mid;
	short last;

	while (low <= high) {
		mid = (low + high) / 2;
		last = index[mid];
		if (state == last) {
			low = mid;
			break;
		} else if (state < last) {
			high = mid - 1;
		} else {
			low = mid + 1;
		}
	}
	return low;
}

/* Returns the state after c, from state or from the first of its failures that has one; EXCEPT_ROOT if none has. */
short CAtokList::Search(short state, unsigned char c)
{
	short cur;
	short next;

	cur = state;
	if (cur < 0 || cell_num <= cur)
		cur = EXCEPT_ROOT;
	next = Goto(cur, c);
	while (next == 0 && cur != EXCEPT_ROOT) {
		cur = Failure(cur);
		next = Goto(cur, c);
	}
	return next;
}

/* Returns the state itself or the first of its failures from which a search can go on. */
short CAtokList::Adjust(short state)
{
	short cur;

	cur = state;
	while (cur != EXCEPT_ROOT && cells[cur].Cnt() == 0)
		cur = Failure(cur);
	return cur;
}

/* Returns the next state for c, 0 if there is none. */
short CAtokList::Goto(short state, unsigned char c)
{
	short low;
	short high;
	short mid;
	short found = 0;
	unsigned char key = c + LABEL_BASE;
	unsigned char label;

	low = cells[state].Next();
	high = low + cells[state].Cnt() - 1;
	while (low <= high) {
		mid = (low + high) / 2;
		label = cells[mid].Label();
		if (label == key) {
			found = mid;
			break;
		} else if (label < key) {
			low = mid + 1;
		} else {
			high = mid - 1;
		}
	}
	return found;
}

/* Returns where str is in the ring between from and to, -1 if it is not there or no longer valid. */
short CAtokList::SearchCancel(short from, short to, unsigned char *str, short len)
{
	short pos;
	short i;
	unsigned char size;
	short found = -1;

	pos = from;
	while (pos < to) {
		size = cancel[pos];
		if ((size & CANCEL_ITEM_OFF) || (size & CANCEL_ITEM_SIZE) - 1 != len) {
			pos += size & CANCEL_ITEM_SIZE;
		} else {
			if (to < pos + 1 + len) {
				break;
			} else {
				found = pos;
				for (i = 0; i < len; i++) {
					if (cancel[pos + i + 1] != str[i]) {
						found = -1;
						break;
					}
				}
				if (found != -1)
					break;
				pos += size;
			}
		}
	}
	return found;
}

/* Writes str in the ring, over the oldest ones if there is no room. Always returns -1. */
short CAtokList::AppendCancel(unsigned char *str, short len)
{
	short pos;
	short i;
	short ret = -1;

	if (len > CANCEL_LEN_MAX)
		return -1;
	if (cancel_write < cancel_read) {
		while (cancel_read <= cancel_write + len) {
			cancel_read += cancel[cancel_read] & CANCEL_ITEM_SIZE;
			if (cancel_read >= CANCEL_SIZE) {
				cancel_read = 0;
				break;
			}
		}
	}
	if (cancel_read <= cancel_write && cancel_write + len + 1 > CANCEL_SIZE) {
		/* It does not fit before the end of the ring: the rest is skipped. */
		cancel[cancel_write] = (CANCEL_SIZE - cancel_write) | CANCEL_ITEM_OFF;
		if (cancel_read == 0)
			cancel_read += cancel[cancel_read] & CANCEL_ITEM_SIZE;
		cancel_write = 0;
		while (cancel_read <= cancel_write + len)
			cancel_read += cancel[cancel_read] & CANCEL_ITEM_SIZE;
	}
	pos = cancel_write;
	cancel[pos] = len + 1;
	for (i = 0; i < len; i++)
		cancel[pos + i + 1] = str[i];
	cancel_write += len + 1;
	return ret;
}

/* Goes on with the character get->c; returns 1 if a rule ends there. */
int CAtokDicExcept::Search(tagEXCGET *get)
{
	int ret;
	short state;
	short cell;
	short data;

	if (!list.Validity(0))
		return 0;
	state = list.Search(get->state, get->c);
	get->state = cell = list.Adjust(state);
	get->len = list.Length(cell);
	data = list.DataEnable(state);
	if (data != 0) {
		get->data = data;
		get->fire = list.FireMode(data);
		get->len_enable = list.LenEnable(data);
		ret = 1;
	} else {
		ret = 0;
	}
	return ret;
}

/* Gives the cuts of the rule get->data. */
int CAtokDicExcept::Get(tagEXCGET *get)
{
	int ret;
	short data = get->data;

	if (list.Validity(data)) {
		get->kugiri_num = list.CntKugiri(data);
		for (int i = 0; i < get->kugiri_num; i++)
			get->kugiri[i] = list.Kugiri(data, i);
		get->attr = 0;
		get->attr |= list.HeadAttr(data);
		ret = 1;
	} else {
		ret = 0;
	}
	return ret;
}

/* Sets get->cancel; in this one and in the next get->str is the reading, of get->len_enable characters. */
int CAtokDicExcept::GetCancel(tagEXCGET *get)
{
	int ret;
	short data = get->data;

	if (list.Validity(data)) {
		get->cancel = list.GetCancel(data, get->str, get->len_enable);
		ret = 1;
	} else {
		ret = 0;
	}
	return ret;
}

int CAtokDicExcept::SetCancel(tagEXCGET *get)
{
	int ret;
	short data = get->data;

	if (list.Validity(data)) {
		list.SetCancel(data, get->cancel, get->str, get->len_enable);
		ret = 1;
	} else {
		ret = 0;
	}
	return ret;
}

/* Only the first call loads them. */
void CAtokDicExcept::LoadExceptData()
{
	if (loaded)
		return;

	const unsigned char *p = except_data;
	unsigned char version = *p++;

	if (version != EXCEPT_VERSION)
		return;

	unsigned short index_size = *p++;
	unsigned short index_num = *p++;
	unsigned short cell_size = *p++;
	unsigned short cell_num = *p++;
	cell_num = ((cell_num * 0x100) & 0xFF00) + *p++;
	unsigned short data_size = *p++;
	unsigned short data_num = *p++;
	data_num = ((data_num * 0x100) & 0xFF00) + *p++;

	list.LoadIndex(p, index_size, index_num);
	p += index_size * index_num;
	list.LoadCell(p, cell_size, cell_num);
	p += cell_size * cell_num;
	list.LoadData(p, data_size, data_num);
	loaded = 1;
}
