// The albums of the game page and the database of the games, sce_game

// Albums, in the order of the radio buttons
const ALBUM_HDD = 0;  // the installed games
const ALBUM_DISC = 1; // the disc in the drive

// Values of content_subtype
const SUBTYPE_PS2 = 0;
const SUBTYPE_PS1 = 1;

// Values of content_attr
const ATTR_SETTINGS = 256; // the row with the sort order

// Sort orders, kept in the content_type of ATTR_SETTINGS
const SORT_NEWEST = 0; // by install_date
const SORT_OLDEST = 1;

// Fields of a row of sce_game
const COL_INST_SIZE = 3;      // in megabytes
const COL_TITLE = 4;
const COL_TITLE_ID = 5;
const COL_PUBLISHER_ID = 9;
const COL_INSTALL_DATE = 12;
const COL_URI = 15;           // the partition of the game
const COL_RESOURCE_PATH = 16; // the folder of the icon, jackets and manual
const COL_IMAGE_COUNT = 19;   // of the jackets
const COL_COPYRIGHT_IMGCOUNT = 22;
const COL_VIOLENCE_FLAG = 28;
const COL_CONTENT_TYPE = 29;
const COL_CONTENT_SUBTYPE = 30;
