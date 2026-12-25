/*
 * CDecision: moves between the records of the history of decisions, which is a ring buffer.
 */

#include "consthin.h"
#include "cdecision.h"

CDecision::CDecision()
{
	data = 0;
	pos = 0;
}

CDecision::~CDecision()
{}

int CDecision::Init(tag_DecData *data)
{
	if (!data)
		return 0;
	if (data->version != DECDATA_VERSION)
		return 0;
	this->data = data;
	return 1;
}

int CDecision::SetCurrentPosition(unsigned long cmd)
{
	unsigned long next;

	if (!data)
		return 0;
	if (!data->end)
		return 0;
	switch (cmd) {
	case DECISION_LAST:
		pos = data->end;
		break;
	case DECISION_PREVIOUS:
		next = PreviousPos();
		if (!next)
			return 0;
		pos = next;
		break;
	case DECISION_NEXT:
		next = NextPos();
		if (!next)
			return 0;
		pos = next;
		break;
	default:
		return 0;
	}
	return 1;
}

/* Whether the area from `from` to `to`, which may wrap around, contains the end of the history. */
int CDecision::PositionCheck(unsigned long from, unsigned long to)
{
	unsigned long end = data->end;

	if (from < to) {
		if (from <= end && end < to)
			return 1;
	} else if (from > to) {
		if (from <= end || end < to)
			return 1;
	} else {
		return 1;
	}
	return 0;
}

/* Returns where the record after the current one ends, 0 if there is none. */
unsigned long CDecision::NextPos()
{
	unsigned long len;
	unsigned long next;

	if (!pos)
		return 0;
	if (pos == data->end)
		return 0;
	if (data->flags & DECDATA_RING) {
		len = DECREC_FIXED_SIZE;
		if (pos >= data->size)
			len += data->buf[pos - data->size];
		else
			len += data->buf[pos];
		if (pos + 1 >= data->size)
			len += data->buf[pos + 1 - data->size] * 2;
		else
			len += data->buf[pos + 1] * 2;
		if (pos + len > data->size)
			next = pos + len - data->size;
		else
			next = pos + len;
		if (PositionCheck(pos, next))
			return 0;
	} else {
		len = DECREC_FIXED_SIZE;
		len += data->buf[pos];
		len += data->buf[pos + 1] * 2;
		if (!len /* redundant as written */ || pos + len > data->size)
			return 0;
		next = pos + len;
	}
	return next;
}

/* Returns where the record before the current one ends, 0 if there is none. */
unsigned long CDecision::PreviousPos()
{
	unsigned long len;
	unsigned long prev;

	if (!pos)
		return 0;
	if (data->flags & DECDATA_RING) {
		len = data->buf[pos - 1];
		if (pos == 1)
			len += data->buf[data->size - 1] << 8;
		else
			len += data->buf[pos - 2] << 8;
		if (len < pos)
			prev = pos - len;
		else
			prev = data->size + pos - len;
		if (PositionCheck(prev, pos))
			return 0;
		if (!prev)
			prev = data->size;

		/* The previous record too must be whole: the newer ones can have been written over its beginning. */
		len = data->buf[prev - 1];
		if (prev == 1)
			len += data->buf[data->size - 1] << 8;
		else
			len += data->buf[prev - 2] << 8;
		if (len < prev) {
			if (PositionCheck(prev - len, prev))
				return 0;
		} else {
			if (PositionCheck(data->size + prev - len, prev))
				return 0;
		}
	} else {
		len = data->buf[pos - 1];
		len += data->buf[pos - 2] << 8;
		if (!len || pos < len)
			return 0;
		prev = pos - len;
	}
	return prev;
}
