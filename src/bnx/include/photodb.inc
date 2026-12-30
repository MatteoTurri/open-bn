// The albums, the database and the slide show of the photo pages

// Values of decstate, the photo under the cursor
const DECSTATE_BROKEN = -1; // cannot be decoded
const DECSTATE_PENDING = 0;
const DECSTATE_SHOWN = 1;

// Values of slide_mode
const SLIDE_PAUSED = 0;
const SLIDE_STEP = 1; // one photo more, then pause
const SLIDE_PLAY = 2;

// The buttons of the slide show
const BUTTON_BACK = 0;
const BUTTON_NEXT = 1;
const BUTTON_START = 2;
const BUTTON_PAUSE = 3;
const BUTTON_STOP = 4;

// Values of "albummode": the albums, or from PHOTOS_LIBRARY on the photos of one
const ALBUM_LIBRARY = 0;
const ALBUM_FAVORITE = 1;
const ALBUM_DISC = 2;
const ALBUM_USB = 3; // a USB storage device
const PHOTOS_LIBRARY = 4;
const PHOTOS_FAVORITE = 5;
const PHOTOS_DISC = 6;
const PHOTOS_USB = 7;

const MAX_ITEMS = 999; // albums, and photos of an album

// Fields of get_photo_field
const FIELD_URL = 0;
const FIELD_ALBUM_NAME = 1;
const FIELD_TITLE = 2;
const FIELD_ALBUM_URI = 3; // the id of the album
const FIELD_DATE = 4;
const FIELD_OID = 5;

// States of the album and photo databases
const DB_READY = 0; // opened and queried
const DB_KEEP = 1;  // the rows are still selected
const DB_OPEN = 2;
const DB_CLOSED = 3;

// Fields of a row of sce_photo, then of a file on USB
const COL_TITLE = 3;
const COL_ALBUM_NAME = 4;
const COL_CONTENT_URI = 5;
const COL_ALBUM_URI = 6;
const COL_CREATE_DATE = 7;
const COL_OID = 11;
const USB_COL_NAME = 1;
const USB_COL_PATH = 2;
