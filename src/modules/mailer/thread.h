/*
 * The threads of the mailer: one sends mail, one receives it, one works on the folders. Each runs the MainLoop of its
 * object, one of the classes derived from CThreadBase.
 */

#ifndef MAILER_THREAD_H
#define MAILER_THREAD_H

#include "threadbase.h"

extern "C" {
BOOL ThreadCreate();
BOOL ThreadDestroy();
CThreadBase *GetThreadClass(int type);
CThreadBase *GetThreadSelfClass();
}

#endif
