/*
 * CRingShort: the number of an element in a ring of CRingBunsetuBuf, from 0 to m_sMod - 1.
 */

#ifndef ATOK12ENGINE_RINGSHORT_H
#define ATOK12ENGINE_RINGSHORT_H

class CRingShort {
public:
	CRingShort() {}
	CRingShort(short n) { value = n % m_sMod; }
	void operator+=(short n) { value = (value + n) % m_sMod; }
	void operator-=(short n)
	{
		n %= m_sMod;
		value = (m_sMod + value - n) % m_sMod;
	}
	CRingShort operator+(short n) const
	{
		CRingShort result = *this;

		result += n;
		return result;
	}
	CRingShort operator-(short n) const
	{
		CRingShort result = *this;

		result -= n;
		return result;
	}
	/* How many elements there are from the other one to this. */
	short operator-(const CRingShort &other) const { return (m_sMod + value - other.value) % m_sMod; }
	int operator==(const CRingShort &other) const { return value == other.value; }
	int operator!=(const CRingShort &other) const { return value != other.value; }
	short Get() const { return value; }

private:
	static short m_sMod;

	short value;
};

#endif
