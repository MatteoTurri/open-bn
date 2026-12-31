/*
 * libgcc: the constructors and destructors of a program without crtbegin.o. This is the code of
 * libgcc2.c (L__main and L__CTOR_LIST__) with the options of this library: no exception frames to
 * register and no atexit() to run the destructors.
 *
 * Copyright (C) 1989-1999 Free Software Foundation, Inc. GPL version 2 or later, with the exception
 * for the programs linked with libgcc.
 */

typedef void (*func_ptr)(void);

/* gbl-ctors.h */
#define DO_GLOBAL_CTORS_BODY						\
do {									\
  unsigned long nptrs = (unsigned long) __CTOR_LIST__[0];		\
  unsigned i;								\
  if (nptrs == (unsigned long)-1)				        \
    for (nptrs = 0; __CTOR_LIST__[nptrs + 1] != 0; nptrs++);		\
  for (i = nptrs; i >= 1; i--)						\
    __CTOR_LIST__[i] ();						\
} while (0)

/* the count or -1, then the functions, then 0: no constructor and no destructor here */
func_ptr __CTOR_LIST__[2];
func_ptr __DTOR_LIST__[2];

/* Runs the destructors. */
void __do_global_dtors(void)
{
	static func_ptr *p = __DTOR_LIST__ + 1;

	while (*p) {
		p++;
		(*(p - 1))();
	}
}

/* Runs the constructors, the last of the list first. */
void __do_global_ctors(void)
{
	DO_GLOBAL_CTORS_BODY;
}

/* Called at the start of main(): runs the constructors once. */
void __main(void)
{
	static int initialized;

	if (!initialized) {
		initialized = 1;
		__do_global_ctors();
	}
}
