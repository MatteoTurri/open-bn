/*
 * CAmxMngr: each public function calls the Intr_ function of the same name and returns its error.
 */

#include "amxmngr.h"
#include <string.h>

CAmxMngr::CAmxMngr()
{
	m_amx = NULL;
	m_params = NULL;
	m_error = AMX_ERROR_NOT_INIT;
}

CAmxMngr::CAmxMngr(AMX *amx, cell *params)
{
	m_amx = NULL;
	m_params = NULL;
	m_error = AMX_ERROR_NOT_INIT;
	Init(amx, params);
}

CAmxMngr::~CAmxMngr()
{
	Delete();
}

BOOL CAmxMngr::Intr_Init(AMX *amx, cell *params)
{
	Intr_Delete();
	if (amx == NULL || params == NULL)
		return Intr_SetAmxErrorType(AMX_ERROR_NULL_POINTER);
	m_amx = amx;
	m_params = params;
	return Intr_SetAmxErrorType(AMX_ERROR_NONE);
}

BOOL CAmxMngr::Intr_Delete()
{
	m_amx = NULL;
	m_params = NULL;
	return Intr_SetAmxErrorType(AMX_ERROR_NOT_INIT);
}

BOOL CAmxMngr::Intr_IsInit() const
{
	if (m_amx == NULL || m_params == NULL)
		return FALSE;
	return TRUE;
}

eAMX_ERROR_TYPE CAmxMngr::Init(AMX *amx, cell *params)
{
	eAMX_ERROR_TYPE error = AMX_ERROR_NONE;

	if (Intr_Init(amx, params) != TRUE)
		Intr_GetAmxErrorType(&error);
	return error;
}

BOOL CAmxMngr::Delete()
{
	return Intr_Delete();
}

BOOL CAmxMngr::IsInit() const
{
	return Intr_IsInit();
}

/* Checks the pointer only: *amx is not set. */
BOOL CAmxMngr::Intr_AccessAmx(AMX **amx)
{
	if (amx == NULL)
		return Intr_SetAmxErrorType(AMX_ERROR_NULL_POINTER);
	return Intr_SetAmxErrorType(AMX_ERROR_NONE);
}

/* Checks the pointer only: *params is not set. */
BOOL CAmxMngr::Intr_AccessArg(cell **params)
{
	if (params == NULL)
		return Intr_SetAmxErrorType(AMX_ERROR_NULL_POINTER);
	return Intr_SetAmxErrorType(AMX_ERROR_NONE);
}

BOOL CAmxMngr::Intr_GetArgParamNumber(int *number)
{
	if (number == NULL)
		return Intr_SetAmxErrorType(AMX_ERROR_NULL_POINTER);
	if (Intr_IsInit() != TRUE) {
		*number = -1;
		return Intr_SetAmxErrorType(AMX_ERROR_NOT_INIT);
	}
	*number = m_params[0] / sizeof(cell);
	return Intr_SetAmxErrorType(AMX_ERROR_NONE);
}

BOOL CAmxMngr::Intr_GetArgParam(int index, cell *value)
{
	int number;

	if (value == NULL)
		return Intr_SetAmxErrorType(AMX_ERROR_NULL_POINTER);
	if (Intr_GetArgParamNumber(&number) != TRUE)
		return FALSE;
	if (index < 0 || index >= number)
		return Intr_SetAmxErrorType(AMX_ERROR_OUT_OF_RANGE);
	*value = m_params[index + 1];
	return Intr_SetAmxErrorType(AMX_ERROR_NONE);
}

BOOL CAmxMngr::Intr_GetAddress(int index, cell **address)
{
	cell param;

	if (address == NULL)
		return Intr_SetAmxErrorType(AMX_ERROR_NULL_POINTER);
	if (Intr_GetArgParam(index, &param) != TRUE)
		return FALSE;
	return Intr_SetAmxErrorType((eAMX_ERROR_TYPE)amx_GetAddr(m_amx, param, address));
}

BOOL CAmxMngr::Intr_GetRefValue(int index, cell *values, int count)
{
	cell *address;

	if (values == NULL)
		return Intr_SetAmxErrorType(AMX_ERROR_NULL_POINTER);
	if (Intr_GetAddress(index, &address) != TRUE)
		return FALSE;
	memcpy(values, address, count * sizeof(cell));
	return Intr_SetAmxErrorType(AMX_ERROR_NONE);
}

BOOL CAmxMngr::Intr_GetRefString(int index, char *string, int size)
{
	cell *address;
	int length;
	int error;

	if (string == NULL)
		return Intr_SetAmxErrorType(AMX_ERROR_NULL_POINTER);
	if (Intr_GetAddress(index, &address) != TRUE)
		return FALSE;
	error = amx_StrLen(address, &length);
	if (error != AMX_ERR_NONE)
		return Intr_SetAmxErrorType((eAMX_ERROR_TYPE)error);
	if (length >= size)
		return Intr_SetAmxErrorType(AMX_ERROR_STRING_TOO_LONG);
	return Intr_SetAmxErrorType((eAMX_ERROR_TYPE)amx_GetString(string, address));
}

eAMX_ERROR_TYPE CAmxMngr::GetArgParamNumber(int *number)
{
	eAMX_ERROR_TYPE error = AMX_ERROR_NONE;

	if (Intr_GetArgParamNumber(number) != TRUE)
		Intr_GetAmxErrorType(&error);
	return error;
}

eAMX_ERROR_TYPE CAmxMngr::GetArgParam(int index, cell *value)
{
	eAMX_ERROR_TYPE error = AMX_ERROR_NONE;

	if (Intr_GetArgParam(index, value) != TRUE)
		Intr_GetAmxErrorType(&error);
	return error;
}

eAMX_ERROR_TYPE CAmxMngr::GetAddress(int index, cell **address)
{
	eAMX_ERROR_TYPE error = AMX_ERROR_NONE;

	if (Intr_GetAddress(index, address) != TRUE)
		Intr_GetAmxErrorType(&error);
	return error;
}

eAMX_ERROR_TYPE CAmxMngr::GetRefValue(int index, cell *values, int count)
{
	eAMX_ERROR_TYPE error = AMX_ERROR_NONE;

	if (Intr_GetRefValue(index, values, count) != TRUE)
		Intr_GetAmxErrorType(&error);
	return error;
}

eAMX_ERROR_TYPE CAmxMngr::GetRefString(int index, char *string, int size)
{
	eAMX_ERROR_TYPE error = AMX_ERROR_NONE;

	if (Intr_GetRefString(index, string, size) != TRUE)
		Intr_GetAmxErrorType(&error);
	return error;
}

BOOL CAmxMngr::Intr_SetAmxErrorType(eAMX_ERROR_TYPE error)
{
	m_error = error;
	return error == AMX_ERROR_NONE;
}

BOOL CAmxMngr::Intr_GetAmxErrorType(eAMX_ERROR_TYPE *error)
{
	if (error == NULL)
		return FALSE;
	*error = m_error;
	return TRUE;
}
