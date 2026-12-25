/*
 * CAtokList: the exceptions (CAtokDicExcept), rules on where a reading (yomi) must be cut into phrases, and those that
 * the user has cancelled. A trie finds the readings of the rules in a text. A state of the trie is a cell; the next
 * states of a cell are consecutive, in the order of their label, and a cell knows the state to go on from when no next
 * one fits (failure).
 *
 * In except_data every number has its high byte first: the version (1 byte), the size and the number of the items of
 * index (1 byte each), then of cells and of data (1 byte and 2), and the three tables.
 */

#ifndef ATOK12ENGINE_ATOKLIST_H
#define ATOK12ENGINE_ATOKLIST_H

/* Nothing uses the first two; the third is the size of the ring of the cancelled rules. */
const unsigned int CANCEL_ALLOC_SIZE = 0x400;
const unsigned int CANCEL_HEAD_SIZE = 8;
const unsigned int CANCEL_SIZE = 0x3FC;

/* The state of no reading. */
const short EXCEPT_ROOT = 0;

const unsigned char EXCEPT_VERSION = 1;
/* CAtokData::attr: the modes in which the rule holds (EXCFIRE_*), only at the start of a phrase, no cut. */
const unsigned char EXCEPT_FIRE_MASK = 0x3F;
const unsigned char EXCEPT_HEAD = 0x80;
const unsigned char EXCEPT_NO_KUGIRI = 0x40;
/* What tagEXCGET::attr has for EXCEPT_HEAD. */
const unsigned char EXCEPT_ATTR_HEAD = 1;

/* The longest reading that can be cancelled. */
#define CANCEL_LEN_MAX 64U

/* The first byte of a cancelled rule in the ring: its size, itself included, and whether it is no longer valid. */
#define CANCEL_ITEM_SIZE 0x7F
#define CANCEL_ITEM_OFF 0x80

/* Added to a character of a reading, in one byte, to make its label: the kana 0xA1 is 1. */
#define LABEL_BASE 0x60

class CAtokCell {
public:
	void Load(const unsigned char *data);

	unsigned char Label() { return label; }
	short Next() { return next; }
	unsigned char Cnt() { return cnt; }
	short Failure() { return failure; }
	unsigned short DataEnable() { return data; }

private:
	unsigned char label;
	unsigned char cnt; /* the next states */
	short next; /* the first of them */
	short failure;
	unsigned short data; /* the number of the rule that ends here, 0 if there is none */
};

/* A rule. */
class CAtokData {
public:
	unsigned char FireMode() { return attr & EXCEPT_FIRE_MASK; }
	unsigned char HeadAttr() { return (attr & EXCEPT_HEAD) ? EXCEPT_ATTR_HEAD : 0; }
	unsigned short CntKugiri()
	{
		if (attr & EXCEPT_NO_KUGIRI)
			return 0;
		else
			return kugiri[1] ? 2 : 1;
	}
	unsigned char Kugiri(unsigned short i) { return kugiri[i]; }
	unsigned char LenEnable() { return len; }
	void Load(const unsigned char *p)
	{
		attr = *p++;
		kugiri[0] = *p++;
		kugiri[1] = *p++;
		len = *p;
	}

private:
	unsigned char attr;
	unsigned char kugiri[2]; /* the length of the first phrase, and of the next one if there is a second cut */
	unsigned char len; /* of the reading of the rule */
};

class CAtokList {
public:
	CAtokList()
	{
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
	~CAtokList() { Clear(); }

	void Clear();
	short Length(short state);
	short Search(short state, unsigned char c);
	short Adjust(short state);
	short Goto(short state, unsigned char c);
	short SearchCancel(short from, short to, unsigned char *str, short len);
	short AppendCancel(unsigned char *str, short len);

	unsigned short DataEnable(short state) { return cells[state].DataEnable(); }
	int Validity(short no)
	{
		if (!index)
			return 0;
		if (no >= 0 && no < data_num)
			return 1;
		else
			return 0;
	}
	unsigned short CntKugiri(short no) { return data[no].CntKugiri(); }
	unsigned char Kugiri(short no, unsigned short i) { return data[no].Kugiri(i); }
	unsigned char FireMode(short no) { return data[no].FireMode(); }
	unsigned char HeadAttr(short no) { return data[no].HeadAttr(); }
	unsigned char LenEnable(short no) { return data[no].LenEnable(); }
	int GetCancel(short no, unsigned char *str, unsigned short len)
	{
		unsigned char buf[CANCEL_LEN_MAX];

		if (len > CANCEL_LEN_MAX)
			return 0;
		for (unsigned short i = 0; i < len; i++)
			buf[i] = (str[i] + LABEL_BASE) ^ 0xFF;
		if (cancel_write < cancel_read) {
			if (SearchCancel(cancel_read, CANCEL_SIZE, buf, len) != -1
			    || SearchCancel(0, cancel_write, buf, len) != -1)
				return 1;
		} else if (cancel_read < cancel_write) {
			if (SearchCancel(cancel_read, cancel_write, buf, len) != -1)
				return 1;
		}
		return 0;
	}
	int SetCancel(short no, int set, unsigned char *str, unsigned short len)
	{
		unsigned char buf[CANCEL_LEN_MAX];

		if (len > CANCEL_LEN_MAX)
			return 0;
		for (unsigned short i = 0; i < len; i++)
			buf[i] = (str[i] + LABEL_BASE) ^ 0xFF;
		if (set) {
			AppendCancel(buf, len);
			return 1;
		} else {
			short pos;

			if (cancel_write < cancel_read) {
				if ((pos = SearchCancel(cancel_read, CANCEL_SIZE, buf, len)) != -1
				    || (pos = SearchCancel(0, cancel_write, buf, len)) != -1) {
					cancel[pos] |= CANCEL_ITEM_OFF;
					return 1;
				}
			} else if (cancel_read < cancel_write) {
				if ((pos = SearchCancel(cancel_read, cancel_write, buf, len)) != -1) {
					cancel[pos] |= CANCEL_ITEM_OFF;
					return 1;
				}
			}
		}
		return 0;
	}
	void LoadIndex(const unsigned char *p, unsigned short size, unsigned short num)
	{
		if (index)
			delete index;
		index = new unsigned short[num];
		if (!index) {
			Clear();
			return;
		}
		index_num = num;
		for (unsigned short i = 0; i < num; i++) {
			index[i] = ((p[0] << 8) & 0xFF00) + p[1];
			p += 2;
		}
	}
	void LoadCell(const unsigned char *p, unsigned short size, unsigned short num)
	{
		if (cells)
			delete cells;
		if (!index || !(cells = new CAtokCell[num])) {
			Clear();
			return;
		}
		cell_num = num;
		for (unsigned short i = 0; i < num; i++) {
			cells[i].Load(p);
			p += size;
		}
	}
	void LoadData(const unsigned char *p, unsigned short size, unsigned short num)
	{
		if (data)
			delete data;
		if (!index || !(data = new CAtokData[num])) {
			Clear();
			return;
		}
		data_num = num;
		for (unsigned short i = 0; i < num; i++) {
			data[i].Load(p);
			p += size;
		}
	}
	void LoadCancel(const unsigned char *p)
	{
		if (!cancel)
			cancel = new unsigned char[CANCEL_SIZE + 1];
		if (!index || !cancel) {
			Clear();
			return;
		}
		cancel_read = ((p[0] << 8) & 0xFF00) + p[1];
		p += 2;
		cancel_write = ((p[0] << 8) & 0xFF00) + p[1];
		p += 2;
		for (unsigned short i = 0; i < CANCEL_SIZE; i++)
			cancel[i] = *p++;
	}
	void SaveCancel(unsigned char *p)
	{
		*p++ = (cancel_read >> 8) & 0xFF;
		*p++ = cancel_read & 0xFF;
		*p++ = (cancel_write >> 8) & 0xFF;
		*p++ = cancel_write & 0xFF;
		for (unsigned short i = 0; i < CANCEL_SIZE; i++)
			*p++ = cancel[i];
	}
	short Failure(short state) { return cells[state].Failure(); }

private:
	/* The last state for the readings of 0, 1, 2 ... characters: they are in the order of their length. */
	unsigned short *index;
	unsigned short index_num;
	CAtokCell *cells;
	short cell_num;
	CAtokData *data;
	short data_num;
	/*
	 * A ring of the readings of the cancelled rules: a byte with CANCEL_ITEM_*, then the characters, + LABEL_BASE
	 * and inverted.
	 */
	unsigned char *cancel;
	short cancel_read;
	short cancel_write;
};

#endif
