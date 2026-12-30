// What top, top_list and top_camera share

// The discs that the page takes, the mediadetect of a MENUGROUP
const DETECT_GAME = 1;
const DETECT_MUSIC = 2;
const DETECT_MOVIE = 4;
const DETECT_PHOTO = 8; // takes no disc
const DETECT_ALL = 15;

// Bits of init_status
const INIT_ISP_FAILED = 1; // no ISP list; never set
const INIT_NO_ITEM = 255;  // the menu is empty

// Views of the icon menu, for "DIST"
const VIEW_CLOSE = 0; // in front of an icon
const VIEW_WIDE = 1;  // farther away; never sent
