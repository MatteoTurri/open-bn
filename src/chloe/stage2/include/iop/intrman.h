/* intrman: the interrupts of the IOP. */

#ifndef IOP_INTRMAN_H
#define IOP_INTRMAN_H

int CpuSuspendIntr(int *oldstat);
int CpuResumeIntr(int oldstat);

#endif /* IOP_INTRMAN_H */
