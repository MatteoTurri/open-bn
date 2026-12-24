/*
 * The address book: a file of records with a name and a mail address, the newest first.
 */

#ifndef MAILER_ADDRBOOK_H
#define MAILER_ADDRBOOK_H

#include "bool.h"

/* Size of the buffers of AddrGetAddr, and of a name or an address in the file. */
#define ADDR_FIELD_SIZE 128

extern "C" {
int AddrCountAddr();
BOOL AddrSetAddr(int index, char *name, char *addr);
BOOL AddrGetAddr(int index, char *name, char *addr);
int AddrCheckAddr(int skip, char *addr);
}

#endif
