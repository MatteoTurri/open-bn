// The natives of edclient.so, the client of the server of the payments

#pragma library "edclient"
native edsClientInit(const host[], port); // https
native edsClientExit();
native edsClientGetParam(field, buf[], maxlength); // maxlength is not used
native edsClientSetStr(field, const value[]);
native edsClientSetInt(field, value);
native edsClientRequest(request); // EDS_REQ_*; its result comes from edsClientSync
native edsClientFormat(device); // a memory card only
native edsClientRemove(device);
native edsClientPoll(); // the two memory cards, as is_device_ready reads them
native edsClientLoad(device); // sets EDS_FIELD_AUTH_ID and EDS_FIELD_AUTH_PASSWD
native edsClientSave(device); // with EDS_SAVE_REPLACE over the ID that is there
native edsClientSync(&eds_result); // not 0 while an operation runs
native edsClientCancel();
native edsClientEnter(index); // an entry of a list, until edsClientLeave
native edsClientLeave();
native edsClientGetStr(field, const buf[], maxlength); // returns 0, or -1 without the field
native edsClientGetInt(field); // -1 without the field
#pragma library
