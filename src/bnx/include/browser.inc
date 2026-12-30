// The interface of the scripts of the file browser

// The device of the album, "BRDEVMODE"
const DEVMODE_HDD = 0;
const DEVMODE_MC = 1;
const DEVMODE_VMC = 2;

// Fields of a save for datGetData
const SAVE_STATE = 0; // STATE_*, of the browser
const SAVE_NAME = 1;
const SAVE_URL = 2;
const SAVE_TYPE = 4;
const SAVE_ATTR = 7;

const ATTR_NO_COPY = 0x8; // of SAVE_ATTR: must not be copied

// Values of SAVE_TYPE
const TYPE_PS2_SAVE = 3;
const TYPE_PS1_SAVE = 4;
const TYPE_PDA_SAVE = 5; // of a PocketStation

const MAX_FOLDERS = 256;       // in pfs:/__common
const MAX_FOLDER_SAVES = 1022; // in a folder of the hard disk

// Errors of svdatChkFolderName
const NAME_TOO_LONG = -1; // or not UTF-8
const NAME_BAD_CHAR = -2;
const NAME_DOTS = -3;     // "." or ".."

// Kinds of a save; from 3 on, by its icon.sys
const KIND_PS2_SAVE = 0;
const KIND_PS1_SAVE = 1;
const KIND_PDA_SAVE = 2; // of a PocketStation
const KIND_PS2_SOFTWARE = 3;
const KIND_UNKNOWN = 4;
const KIND_PDA = 5;      // shown as KIND_PDA_SAVE
const KIND_SETTING = 6;
const KIND_SYSTEM_DRIVER = 7;

// Values of SAVE_STATE, and "BRDAMAGED"
const STATE_UNCHECKED = 0;
const STATE_SOUND = 1;
const STATE_DAMAGED = 2; // or of a kind without an icon

// Status of a save job; below 0 it is an errno
const SVDAT_EXISTS = 1;
const SVDAT_NO_SPACE = 2;
const SVDAT_SKIPPED = 3; // done, without the protected or damaged saves
const DISK_ERROR = 101;  // -EIO, of iconSync too
const SVDAT_EIO = -5;    // of datOpen, datSync and svdatInformation

// "TYPE" of a loaded icon, 0 before
const ICON_TYPE_PS1 = 1;
const ICON_TYPE_PS2 = 2;

const ICON_CARD_ERROR = 1; // of iconSync: taken out, changed or not formatted
