/* Start and end of the library */

#ifndef __SCEMAIL_H__
#define __SCEMAIL_H__

#include "slib.h"

#ifdef __cplusplus
extern "C" {
#endif

extern gchar *prog_version;
extern gboolean debug_mode;

gint scemail_init		(void);
void scemail_will_exit		(void);

#ifdef __cplusplus
}
#endif

#endif /* __SCEMAIL_H__ */
