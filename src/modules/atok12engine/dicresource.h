/*
 * CDicResource: the resources that the dictionaries need.
 */

#ifndef ATOK12ENGINE_DICRESOURCE_H
#define ATOK12ENGINE_DICRESOURCE_H

/* A part of speech with its name. */
struct tagHINSTR {
	unsigned long no;
	unsigned char name[12];
};

class CDicResource {
public:
	CDicResource();
	~CDicResource();
	/* All these return 0 if there is no such resource. */
	int GetRegWordStyle(tagHINSTR *style);
	const unsigned char *GetCodeData();
	const unsigned char *GetIndexData();
	const unsigned char *GetCmnHeader();
	unsigned long GetLastError() { return error; }

private:
	unsigned long error;
};

#endif
