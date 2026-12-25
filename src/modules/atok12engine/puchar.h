/*
 * CPUChar: a piece of a string that belongs to someone else, with its length in bytes. The string can be a reading
 * (8-bit characters) or a written form (UCS-2).
 */

#ifndef ATOK12ENGINE_PUCHAR_H
#define ATOK12ENGINE_PUCHAR_H

class CConvertEngine;

class CPUChar {
public:
	void CopyToPsz(unsigned char *dst) const;
	void CopyToPwz(unsigned short *dst) const;
	void CopyToMem(unsigned char *dst) const;
	void Set(unsigned char *str, short size);
	/* The string number `no` of those that are in str, from pos[no] to pos[no + 1]. */
	void SetFromTable(unsigned char *str, const short *pos, short no);
	void SetFromPsz(unsigned char *str);
	void SetFromPwz(unsigned short *str);
	int operator==(const CPUChar &other) const;
	/* The other string ends with this one (setubi = tail). */
	int IsSetubiOf(const CPUChar &other) const;
	/* The string is in a buffer of sizeMax bytes. They return 0 if there is no room. */
	int Append(const CPUChar &other, short sizeMax);
	int AppendPwz(unsigned short *str, short sizeMax);
	/* From a reading to a written form. */
	int AppendConverted(const CPUChar &other, CConvertEngine *engine, short sizeMax);

	CPUChar() {}
	CPUChar(unsigned char *str) { SetFromPsz(str); }
	CPUChar(unsigned short *str) { SetFromPwz(str); }
	CPUChar(unsigned char *str, short size) { Set(str, size); }
	operator unsigned char *() const { return p; }
	operator unsigned short *() const { return (unsigned short *)p; }
	short GetLen() const { return len; }
	unsigned char GetUChar(short no) const { return p[no]; }
	unsigned short GetWChar(short no) const { return ((unsigned short *)p)[no]; }
	CPUChar LeftOf(short size) const { return CPUChar(p, size); }
	CPUChar RightOf(short size) const { return CPUChar(p + len - size, size); }
	CPUChar LeftWithout(short size) const { return LeftOf(len - size); }
	int operator!=(const CPUChar &other) const { return !(*this == other); }

private:
	unsigned char *p;
	short len;
};

#endif
