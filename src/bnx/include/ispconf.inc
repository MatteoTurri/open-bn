// The natives of ispconf.so: the installation of the settings of an ISP

// Results of ispConfSync
const ISPCONF_ABORTED = -1011;       // the download was aborted
const ISPCONF_DNAS_ABORTED = -20601; // any DNAS error is its code - 20000

#pragma library "ispconf"
native ispConfSync(&progress); // 1 while it runs, then progress is its result
native ispConfInstall(const path[]); // from the file path, which it deletes
native ispConfCancel();
#pragma library
