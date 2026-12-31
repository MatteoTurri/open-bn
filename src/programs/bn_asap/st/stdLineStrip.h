/*
 * Packets of runs of pixels drawn as horizontal lines.
 *
 * The functions that build a packet write at *p and move it; with a NULL p they write nothing. All return the
 * number of quadwords, so that a first pass gives the size of the packet.
 */

#ifndef STDLINESTRIP_H
#define STDLINESTRIP_H

/* The p argument for a packet, or for NULL to count only. */
#define STD_LINE_STRIP_POINTER(packet) ((packet) ? &(packet) : NULL)

int stdLineStrip__Start(void **p);
int stdLineStrip__Begin(void **p, int r, int g, int b, int a, int x, int y);
int stdLineStrip__LineTo(void **p, int r, int g, int b, int a, int x, int y);
int stdLineStrip__End(void **p, int y);
int stdLineStrip__Stop(void **p, int qwc); /* qwc is the size of the packet */
void stdLineStrip__MakeDmaTag(void *packet, int qwc); /* does nothing */
void stdLineStrip__InitXYOffsetPacket(void *packet);

#endif
