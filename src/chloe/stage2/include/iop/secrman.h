/* SECRMAN, the module of the IOP's ROM for the encrypted programs. */

#ifndef IOP_SECRMAN_H
#define IOP_SECRMAN_H

/* Decrypts a program in place; returns the address of its contents, or NULL */
void *SecrDiskBootFile(void *buffer);

#endif /* IOP_SECRMAN_H */
