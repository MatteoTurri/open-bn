/*
 * The error codes of the engine, those of Windows and of its own.
 */

#ifndef ATOK12ENGINE_ATOKERROR_H
#define ATOK12ENGINE_ATOKERROR_H

/* There is no dictionary to write in. */
#define ATOKERR_NO_FILE 1
#define ATOKERR_WRITE_PROTECT 2
#define ATOKERR_FILE_NOT_FOUND 3
#define ATOKERR_FILE_EXISTS 4
/* The utilities have a dictionary open in the same way already. */
#define ATOKERR_HANDLE_IN_USE 5
/* The file is not a dictionary, or not of this version. */
#define ATOKERR_NOT_DIC 6
#define ATOKERR_BAD_VERSION 7
/* The file cannot be opened. */
#define ATOKERR_CANNOT_OPEN 8
#define ATOKERR_WORD_EXISTS 9
#define ATOKERR_WORD_NOT_FOUND 10
#define ATOKERR_DISK_FULL 11
/* There is no room for one more block. */
#define ATOKERR_BLOCK_FULL 12
#define ATOKERR_RECORD_FULL 15
/* A dictionary of the user in the place of another one, or the other way round. */
#define ATOKERR_WRONG_KIND 16
/* The same code: there is no such set of dictionaries. */
#define ATOKERR_NO_DICSET 16
/* A dictionary of a set has no name, or there is none. */
#define ATOKERR_NO_DIC_NAME 17
/* The library that reads the older dictionaries is missing. */
#define ATOKERR_NO_LIBRARY 18
#define ATOKERR_KEY_TOO_LONG 19
#define ATOKERR_KEY_BAD_CHAR 20
#define ATOKERR_KEY_BAD_START 21
#define ATOKERR_WORD_TOO_LONG 22
#define ATOKERR_WORD_BAD_CHAR 23
#define ATOKERR_NO_MEMORY 24
#define ATOKERR_DRIVE_NOT_READY 25
/* The comment is not in the dictionary of the user. */
#define ATOKERR_NOT_USER_CMNT 26
#define ATOKERR_CMNT_FULL 27
/* The file is already open. */
#define ATOKERR_OPEN 0xFFFFFFFF

#endif
