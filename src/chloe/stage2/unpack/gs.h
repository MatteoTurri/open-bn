/* Transfers of images to and from the memory of the GS. */

#ifndef GS_H
#define GS_H

#include <eetypes.h>

void gs_reset_path(void);
int gs_sync_path(void);
int gs_load_image(int dbp, int dbw, int dpsm, int dsax, int dsay, int rrw, int rrh, void *src);
int gs_store_image(int sbp, int sbw, int spsm, int ssax, int ssay, int rrw, int rrh, u_long128 *dst);

#endif /* GS_H */
