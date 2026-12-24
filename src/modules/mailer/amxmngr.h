/*
 * CAmxMngr: the arguments of a native called by a script, checked before they are read.
 */

#ifndef MAILER_AMXMNGR_H
#define MAILER_AMXMNGR_H

#include "amx.h"
#include "bool.h"

/* The result of the public functions: 0, an AMX_ERR_* value of the abstract machine or one of these. */
enum eAMX_ERROR_TYPE {
	AMX_ERROR_NONE = 0,
	AMX_ERROR_NOT_INIT = 100, /* there is no machine or no arguments */
	AMX_ERROR_NULL_POINTER = 101, /* a pointer passed to the class is NULL */
	AMX_ERROR_OUT_OF_RANGE = 102, /* the native was called with fewer arguments */
	AMX_ERROR_STRING_TOO_LONG = 103 /* the string does not fit in the buffer */
};

class CAmxMngr {
public:
	CAmxMngr();
	CAmxMngr(AMX *amx, cell *params);
	virtual ~CAmxMngr();

	/* The arguments are numbered from 0. */
	eAMX_ERROR_TYPE Init(AMX *amx, cell *params);
	BOOL Delete();
	BOOL IsInit() const;
	eAMX_ERROR_TYPE GetArgParamNumber(int *number);
	eAMX_ERROR_TYPE GetArgParam(int index, cell *value);
	eAMX_ERROR_TYPE GetAddress(int index, cell **address);
	eAMX_ERROR_TYPE GetRefValue(int index, cell *values, int count);
	eAMX_ERROR_TYPE GetRefString(int index, char *string, int size);

private:
	/* These return whether they succeeded, and leave the error in m_error. */
	BOOL Intr_Init(AMX *amx, cell *params);
	BOOL Intr_Delete();
	BOOL Intr_IsInit() const;
	BOOL Intr_AccessAmx(AMX **amx);
	BOOL Intr_AccessArg(cell **params);
	BOOL Intr_GetArgParamNumber(int *number);
	BOOL Intr_GetArgParam(int index, cell *value);
	BOOL Intr_GetAddress(int index, cell **address);
	BOOL Intr_GetRefValue(int index, cell *values, int count);
	BOOL Intr_GetRefString(int index, char *string, int size);
	BOOL Intr_SetAmxErrorType(eAMX_ERROR_TYPE error);
	BOOL Intr_GetAmxErrorType(eAMX_ERROR_TYPE *error);

	/* 0x00 */ AMX *m_amx;
	/* 0x04 */ cell *m_params; /* the size of the arguments in bytes, then the arguments */
	/* 0x08 */ eAMX_ERROR_TYPE m_error;
}; /* size = 0x10, with the pointer to the virtual functions at 0x0C */

#endif
