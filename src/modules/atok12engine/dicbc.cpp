/*
 * The readings of one block of a dictionary, as a trie in a double array: how one is looked for and added, and how the
 * trie is read and written.
 */

#include "constatok.h"
#include "constdic.h"
#include "dicbc.h"
#include "atokerror.h"
#include "diccode.h"
#include "memutil.h"

CDicBc::CDicBc()
{
	node = 0;
	nodeMax = 0;
}

CDicBc::~CDicBc()
{}

int CDicBc::Init()
{
	unsigned long i;

	if (!AllocData(0x1000))
		return 0;
	node = (short (*)[2])data;
	for (i = 0; i * 2 < size; i++)
		node[0][i] = 0;
	node[0][BC_BASE] = 2;
	nodeMax = 2;
	node[0][BC_CHECK] = 1;
	node[1][BC_BASE] = 1;
	return 1;
}

/* Makes an empty trie with room for len bytes; returns 0 if a block cannot have so many. */
int CDicBc::Init(unsigned short len)
{
	unsigned long i;

	if (len > DIC_BC_SIZE_MAX)
		return 0;
	if (!AllocData(len))
		return 0;
	node = (short (*)[2])data;
	for (i = 0; i * 2 < size; i++)
		node[0][i] = 0;
	node[0][BC_BASE] = 2;
	nodeMax = 2;
	node[0][BC_CHECK] = 1;
	node[1][BC_BASE] = 1;
	return 1;
}

/* Returns the bytes that the trie takes in the file: the nodes up to the last one in use. */
unsigned short CDicBc::GetBcSize()
{
	if (node)
		return (node[0][BC_BASE] + 1) * DICBC_NODE_SIZE;
	else
		return 0;
}

int CDicBc::Read(CAtokFile &file, unsigned long pos, unsigned long len)
{
	unsigned long max = DIC_BC_SIZE_MAX;

	/* The trie can grow: the memory is always that of the largest one. */
	if (!AllocData(max))
		return 0;
	if (!CDicData::Read(file, pos, len))
		return 0;
	SetData(len);
	return 1;
}

int CDicBc::Write(CAtokFile &file, unsigned long pos, unsigned long len)
{
	int ret;

	if (!file.Seek(pos)) {
		error = file.GetLastError();
		return 0;
	}
	/* GetData() changes the trie itself into the form of the file, SetData() changes it back. */
	ret = file.Write(GetData(len), len);
	SetData(len);
	if (ret)
		changed = 0;
	else
		error = file.GetLastError();
	return ret;
}

/* Returns 1 also if the reading exists; the node of a new one has no record yet, the caller writes its number. */
int CDicBc::Insert(const unsigned char *yomi, CDicCode &code, short *no)
{
	short cur;
	short next;
	short base;
	short check;
	unsigned char c;
	int i;

	if (nodeMax >= DICBC_NODE_LIMIT) {
		*no = BC_ERR_FULL;
		return 0;
	}
	i = 0;
	base = node[1][BC_BASE];
	cur = 1;
	while (yomi[i]) {
		c = yomi[i];
		next = code.GetDicCode(c) + base;
		check = node[next][BC_CHECK];
		if (check == 0 || node[next][BC_BASE] == 0) {
			/* The place is free: the rest of the reading starts here. */
			return InsertString(code, cur, next, yomi + i, no);
		} else if (check != cur) {
			/* The place is taken by a child of another node. */
			cur = BcInsert(code, cur, check, c);
			if (cur == 0)
				break;
			next = code.GetDicCode(c) + node[cur][BC_BASE];
			return InsertString(code, cur, next, yomi + i, no);
		}
		if ((base = node[next][BC_BASE]) < 0) {
			*no = base; /* the end mark: the reading exists */
			return 1;
		}
		cur = next;
		i++;
	}
	*no = BC_ERR_NO_BASE;
	return 0;
}

/* Writes node 0: the last node in use and the number of records. */
void CDicBc::InsertEnd(unsigned short recordKosu)
{
	node[0][BC_BASE] = nodeMax;
	node[0][BC_CHECK] = recordKosu;
}

/* Adds a node for each character of str, the first at next, under cur. no: the node of the end mark, or BC_ERR_*. */
int CDicBc::InsertString(CDicCode &code, short cur, short next, const unsigned char *str, short *no)
{
	unsigned char list[2];
	short base;

	list[1] = 0;
	for (; *str;) {
		WriteCheck(next, cur);
		if (*str == DIC_YOMI_END) {
			*no = next;
			return 1;
		}
		cur = next;
		str++;
		list[0] = *str;
		base = NodeChgCheck(code, list);
		if (base == 0) {
			*no = BC_ERR_NO_BASE;
			return 0;
		}
		WriteBase(cur, base);
		next = code.GetDicCode(*str) + base;
	}
	return 0;
}

/* Makes room for the child c of cur, whose place has a child of other; returns where cur is then, 0 on failure. */
int CDicBc::BcInsert(CDicCode &code, short cur, short other, unsigned char c)
{
	unsigned char curList[DICBC_CHAR_KOSU + 1];
	unsigned char otherList[DICBC_CHAR_KOSU + 1];
	short curKosu;
	short otherKosu;
	unsigned char last;
	unsigned char *list;
	short target;

	curKosu = SetList(code, cur, curList) + 1;
	otherKosu = SetList(code, other, otherList);
	/* The node that has fewer children moves them; for cur the new one counts too. */
	if (node[other][BC_BASE] < 0 || curKosu < otherKosu) {
		last = c;
		target = cur;
		list = curList;
		list[curKosu - 1] = last; /* it needs a place too, but there is nothing to move */
		list[curKosu] = 0;
	} else {
		last = 0;
		target = other;
		list = otherList;
	}
	return ModifyNode(code, cur, target, last, list);
}

short CDicBc::SetList(CDicCode &code, short n, unsigned char *list)
{
	short next;
	short check;
	short i;
	short kosu;

	kosu = 0;
	for (i = 0; i < DICBC_CHAR_KOSU; i++) {
		if (code.GetDicCode(i) == 0)
			continue;
		next = code.GetDicCode(i) + node[n][BC_BASE];
		if (next > node[0][BC_BASE])
			continue;
		check = node[next][BC_CHECK];
		if (check == n && n <= node[0][BC_BASE] && node[next][BC_BASE] != 0) {
			list[kosu] = i;
			kosu++;
		}
	}
	list[kosu] = 0;
	return kosu;
}

int CDicBc::ModifyNode(CDicCode &code, short cur, short target, unsigned char c, unsigned char *list)
{
	short oldBase;
	short newBase;
	unsigned char d;
	short from;
	short to;
	short check;
	unsigned long i;

	oldBase = node[target][BC_BASE];
	newBase = NodeChgCheck(code, list);
	if (newBase == 0)
		return 0;
	WriteBase(target, newBase);
	while (*list != c) {
		d = *list;
		from = code.GetDicCode(d) + oldBase;
		to = code.GetDicCode(d) + newBase;
		WriteBase(to, node[from][BC_BASE]);
		WriteCheck(to, node[from][BC_CHECK]);
		/* The children of the node that has moved point to its new place. */
		if (node[to][BC_BASE] > 0) {
			for (i = node[to][BC_BASE] + 1; i - node[to][BC_BASE] < DICBC_CHAR_KOSU; i++) {
				check = node[i][BC_CHECK];
				if (check == from)
					WriteCheck(i, to);
			}
		}
		WriteBase(from, 0);
		WriteCheck(from, 0);
		if (cur != target && from == cur)
			cur = to; /* cur is a child of target */
		list++;
	}
	return cur;
}

int CDicBc::NodeChgCheck(CDicCode &code, unsigned char *list)
{
	short next;
	short base;
	int i;
	unsigned char c;

	base = 1;
retry:
	c = list[0];
	i = 0;
	while (c) {
		next = code.GetDicCode(c) + base;
		if ((next + 1) * DICBC_NODE_SIZE > size)
			return 0;
		if (node[next][BC_CHECK] != 0) {
			base++;
			goto retry;
		}
		i++;
		c = list[i];
	}
	return base;
}

void CDicBc::WriteBase(short n, short base)
{
	MaxNodeCheck(n);
	node[n][BC_BASE] = base;
}

void CDicBc::WriteCheck(short n, short check)
{
	MaxNodeCheck(n);
	node[n][BC_CHECK] = check;
}

/* Makes n the last node if it is beyond it; the nodes in between are free. */
void CDicBc::MaxNodeCheck(short n)
{
	unsigned long i;

	if (n > nodeMax) {
		for (i = (nodeMax + 1) * 2; i < (n + 1) * 2; i++)
			node[0][i] = 0;
		nodeMax = n;
	}
}

int CDicBc::Search(const unsigned char *yomi, CDicCode &code, short *no)
{
	short cur;
	short next;
	short base;
	short check;
	unsigned char c;
	int i;

	i = 0;
	base = node[1][BC_BASE];
	cur = 1;
	while (yomi[i]) {
		c = yomi[i];
		next = code.GetDicCode(c) + base;
		if (nodeMax < (unsigned short)next) {
			*no = 0;
			return 0;
		}
		check = node[next][BC_CHECK];
		if (check != cur || node[next][BC_BASE] == 0) {
			if (c == DIC_YOMI_END)
				*no = 2; /* all the characters are there: longer readings begin with them */
			else
				*no = 0;
			return 0;
		}
		if ((base = node[next][BC_BASE]) < 0) {
			*no = base * -1;
			return 1;
		}
		cur = next;
		i++;
	}
	*no = 0;
	return 0;
}

/* Changes the trie into the form of the file, the high byte first, in the same memory. */
unsigned char *CDicBc::GetData(unsigned long len)
{
	unsigned char *p = data;
	unsigned short w;
	unsigned long i;

	for (i = 0; i * 2 < len; i++) {
		w = node[0][i];
		p[i * 2] = w >> 8;
		p[i * 2 + 1] = w;
	}
	return data;
}

/* Changes the form of the file back into numbers, in the same memory. */
void CDicBc::SetData(unsigned long len)
{
	unsigned char *p;
	unsigned short w;
	unsigned long i;

	node = (short (*)[2])data;
	p = data;
	for (i = 0; i * 2 < len; i++) {
		w = p[i * 2];
		node[0][i] = (w << 8 & 0xFF00) + p[i * 2 + 1];
	}
	nodeMax = node[0][BC_BASE];
}
