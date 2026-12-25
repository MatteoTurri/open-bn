/*
 * The candidates (koho) of a reading in the order in which they are offered: first the words that the user has
 * registered or used, then the others. The equal words stand side by side and are one candidate for the engine.
 */

#include "constatok.h"
#include "constdic.h"
#include "atokerror.h"
#include "dicset.h"

CLineupKoho::CLineupKoho()
{
	key[0] = 0;
	infoCtr = 0;
}

CLineupKoho::~CLineupKoho()
{}

int CLineupKoho::Init()
{
	infoCtr = 0;
	key[0] = 0;
	return 1;
}

/* Copies nothing; no code calls it. */
int CLineupKoho::Copy(const CLineupKoho &src)
{
	return 1;
}

unsigned short CLineupKoho::Get(unsigned long n)
{
	if (infoCtr < n) /* the number after the last candidate is let through */
		return 0xFFFF;
	return info[n];
}

int CLineupKoho::Add(unsigned short koho)
{
	if (infoCtr + 1 > sizeof(info) / sizeof(info[0]))
		return 0;
	info[infoCtr] = koho;
	infoCtr++;
	return 1;
}

int CLineupKoho::Insert(unsigned long n, unsigned short koho)
{
	if (infoCtr < n)
		return 0;
	/* The last candidate is lost if there is no more room. */
	if (infoCtr + 1 > sizeof(info) / sizeof(info[0]))
		infoCtr--;
	dMoveMemory(&info[n + 1], &info[n], (infoCtr - n) * sizeof(unsigned short));
	info[n] = koho;
	infoCtr++;
	return 1;
}

int CLineupKoho::Move(unsigned long n, unsigned short koho)
{
	unsigned long i;
	unsigned long len;
	unsigned short *buf = 0;

	for (i = 0; i < infoCtr; i++) {
		if ((info[i] & KOHO_NO_MASK) == koho) {
			if (i > n) {
				if (info[i] & KOHO_SAME_NEXT) {
					/* The equal words move together. */
					for (len = 1;; len++) {
						if (!(info[i + len] & KOHO_SAME_NEXT)) {
							if (!(buf = new unsigned short[len + 1])) {
								error = ATOKERR_NO_MEMORY;
								return 0;
							}
							dCopyMemory(buf, &info[i], (len + 1) * sizeof(unsigned short));
							break;
						}
					}
					dMoveMemory(&info[n + len + 1], &info[n], (i - n) * sizeof(unsigned short));
					dCopyMemory(&info[n], buf, (len + 1) * sizeof(unsigned short));
					delete[] buf;
				} else {
					dMoveMemory(&info[n + 1], &info[n], (i - n) * sizeof(unsigned short));
					info[n] = koho;
				}
			} else if (n > i) { /* towards the end only the candidate moves */
				dMoveMemory(&info[i], &info[i + 1], (n - i) * sizeof(unsigned short));
				info[n] = koho;
			}
			return 1;
		}
	}
	return 0;
}

unsigned long CLineupKoho::GetIndex(unsigned short koho)
{
	unsigned long i;

	for (i = 0; i < infoCtr; i++) {
		if ((info[i] & KOHO_NO_MASK) == koho)
			return i;
	}
	return -1;
}

unsigned long CLineupKoho::GetNextIndex(unsigned long n)
{
	unsigned long i;

	if (info[n] & KOHO_SAME_NEXT) {
		for (i = n + 1; i < infoCtr; i++) {
			if (!(info[i] & KOHO_SAME_NEXT))
				return i + 1;
		}
	} else {
		return n + 1;
	}
	return -1;
}

/* Goes back to the first of the equal words, the place of those of the user. */
unsigned short CLineupKoho::GetLrnTgt(unsigned short koho)
{
	unsigned short prev;
	unsigned long n = GetIndex(koho);

	for (; n != 0; n--) {
		prev = Get(n - 1);
		if (prev & KOHO_SAME_NEXT) {
			if (KOHO_DIC(prev) != DICSET_USER) {
				continue;
			} else {
				if (n != 1 && (Get(n - 2) & KOHO_SAME_NEXT))
					continue;
				return prev;
			}
		} else {
			break;
		}
	}
	return Get(n);
}

int CLineupKoho::AddUserTango(unsigned short koho, unsigned short same)
{
	unsigned short next;
	unsigned long n = GetIndex(same);

	for (; n < infoCtr; n++) {
		if (n + 1 < infoCtr) {
			next = Get(n + 1);
			if (KOHO_DIC(next) == DICSET_USER)
				continue; /* NOTE: bug: also past a word that is not equal */
		}
		if (Get(n) & KOHO_SAME_NEXT)
			koho |= KOHO_SAME_NEXT;
		else
			Chain(n);
		Insert(n + 1, koho);
		return 1;
	}
	return 0;
}
