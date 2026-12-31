/* The standard types and macros of the EE programs. */

#ifndef _STDDEF_H
#define _STDDEF_H

typedef unsigned int size_t;

#ifndef NULL
#define NULL ((void *)0)
#endif

#define offsetof(type, member) ((size_t)&((type *)0)->member)

#endif /* _STDDEF_H */
