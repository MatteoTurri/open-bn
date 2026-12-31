/* modload: loading and starting the modules of the IOP. */

#ifndef IOP_MODLOAD_H
#define IOP_MODLOAD_H

/* These return the id of the module, or an error. */
int StartModule(int modid, const char *name, int arglen, const char *args, int *result);
int LoadModuleBuffer(void *buffer);

#endif /* IOP_MODLOAD_H */
