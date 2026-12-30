// The natives of netconf.so: the network settings, on the hard disk and on a memory card

// Items of the settings
const NETCONF_DEVICE = 0;     // only set: the network adaptor
const NETCONF_DHCP = 1;       // 1 for an automatic address
const NETCONF_PPPOE = 2;
const NETCONF_AUTO_DNS = 3;
const NETCONF_IP_ADDRESS = 4; // first byte in the lowest, as the next four
const NETCONF_NETMASK = 5;
const NETCONF_GATEWAY = 6;
const NETCONF_DNS1 = 7;
const NETCONF_DNS2 = 8;
const NETCONF_USER_ID = 9;    // a string, as the next: for PPPoE
const NETCONF_PASSWORD = 10;

// Results of an operation, besides 0 and -1
const NETCONF_NOT_CONNECTED = -2;
const NETCONF_BAD_SETTINGS = -3;   // the file of the settings is not valid
const NETCONF_HOST_NOT_FOUND = -4; // the server of the test, as in the next three
const NETCONF_UNREACHABLE = -5;
const NETCONF_REFUSED = -6;
const NETCONF_TIMED_OUT = -7;
const NETCONF_CARD_FULL = -8;
const NETCONF_UNFORMATTED = -9;    // with format 0
const NETCONF_NO_CARD = -10;
const NETCONF_BACKUP_EXISTS = -11;
const NETCONF_NO_SERVER = -12;     // no address for the server of the test
const NETCONF_NOT_FOUND = -13;
const NETCONF_CANCELED = -14;

const NETCONF_CARD_PS2 = 2; // of netConfDetect, in the low bits of each port

#pragma library "netconf"
native netConfInit(); // counts the saved settings
native netConfCancel(); // no operation can start after it
native netConfSync(&progress); // 1 while an operation runs, then progress is its result
native netConfTest(index); // connects to the server of the system update
native netConfDetect(); // port 0 in bits 4-7, port 1 in bits 0-3; 4 is formatted
native netConfOpen(index); // reads the settings, or below 0 empty ones
native netConfClose(); // saves them
native netConfDefault(index); // brings the network up
native netConfBackup(index, port, overwrite, format);
native netConfRestore(index, port);
native netConfGetInfo(); // the address and the DNS servers in use
native netConfGetCount(); // 0 or 1
native netConfGetDesc(index, buf[]); // writes nothing
native netConfGetDevCount(); // always 1
native netConfGetDevDesc(index, buf[]); // the name of the network adaptor
native netConfGetValue(item);
native netConfSetValue(item, value);
native netConfGetString(item, const buf[], maxlength); // maxlength is not used
native netConfSetString(item, const value[]);
#pragma library
