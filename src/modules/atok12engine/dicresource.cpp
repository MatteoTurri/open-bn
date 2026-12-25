/*
 * What a new dictionary file begins with, and the names of the parts of speech, from the resources of the engine.
 */

#include "constatok.h"
#include "constdic.h"
#include "dicresource.h"
#include "memutil.h"
#include "system.h"

CDicResource::CDicResource()
{}

CDicResource::~CDicResource()
{}

/* style: gets the HINSI_KOSU parts of speech with their names. */
int CDicResource::GetRegWordStyle(tagHINSTR *style)
{
	void *module;
	void *resource;
	const unsigned char *p;
	unsigned long i;

	error = 0;
	module = dGetModuleHandle(DIC_RESOURCE_NAME);
	if (!module)
		return 0;
	resource = dLoadResource(module, "RESDICHINSISTRING");
	if (!resource)
		return 0;
	p = (const unsigned char *)dLockResource(resource);
	if (!p)
		return 0;
	for (i = 0; i < HINSI_KOSU; i++) {
		style[i].no = i + 1;
		dCopyMemory(style[i].name, p, sizeof(style[i].name));
		p += sizeof(style[i].name);
	}
	return 1;
}

/* Returns the codes of the characters for the tries, as they are in the file (CDicCode). */
const unsigned char *CDicResource::GetCodeData()
{
	void *module;
	void *resource;
	const unsigned char *p;

	module = dGetModuleHandle(DIC_RESOURCE_NAME);
	if (module) {
		resource = dLoadResource(module, "RESDOUBLE");
		if (resource) {
			p = (const unsigned char *)dLockResource(resource);
			if (p)
				return p;
		}
	}
	error = 0;
	return 0;
}

/* Returns the indexes of the first blocks, DIC_BLOCKINDEX_SIZE bytes each; an empty one ends them. */
const unsigned char *CDicResource::GetIndexData()
{
	void *module;
	void *resource;
	const unsigned char *p;

	module = dGetModuleHandle(DIC_RESOURCE_NAME);
	if (module) {
		resource = dLoadResource(module, "RESBLOCKINFO");
		if (resource) {
			p = (const unsigned char *)dLockResource(resource);
			if (p)
				return p;
		}
	}
	error = 0;
	return 0;
}

/* Returns the CMNHEADER_SIZE bytes that begin a file. */
const unsigned char *CDicResource::GetCmnHeader()
{
	void *module;
	void *resource;
	const unsigned char *p;

	module = dGetModuleHandle(DIC_RESOURCE_NAME);
	if (module) {
		resource = dLoadResource(module, "RESCMNHEADER");
		if (resource) {
			p = (const unsigned char *)dLockResource(resource);
			if (p)
				return p;
		}
	}
	error = 0;
	return 0;
}
