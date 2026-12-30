// The albums of the movie pages and the database of the movies, sce_movie

// Albums, in the order of the radio buttons
const ALBUM_COLLECTION = 0; // the albums of the hard disk
const ALBUM_DISC = 1;
const ALBUM_FAVORITE = 2;

// Values of content_attr
const ATTR_MOVIE = 0;
const ATTR_FAV_MOVIE = 1;  // in a favorite album
const ATTR_ALBUM = 128;    // a folder of movies
const ATTR_FAV_ALBUM = 129;
const ATTR_SETTINGS = 256; // the row with the sort order

// Values of content_type
const CONTENT_REAL = 259; // RealMedia
const CONTENT_PSS = 260;  // .pss or .psm

// Fields of a row of sce_movie
const COL_TITLE = 1;
const COL_ALBUM_NAME = 2;
const COL_CREATE_DATE = 3;
const COL_URI = 4;
const COL_ALBUM_ID = 5;
const COL_CONTENT_TYPE = 6;
const COL_CONTENT_SUBTYPE = 7;
const COL_CONTENT_ATTR = 8;

const MAX_ITEMS = 999; // albums of a kind, and movies of an album

// Errors of add_album
const ADD_ALBUM_FAILED = -1;
const ADD_ALBUM_NO_NAME = -2;
const ADD_ALBUM_FULL = -3;

// Sort orders, kept in the content_type of ATTR_SETTINGS
const SORT_NEWEST = 0; // by create_date
const SORT_OLDEST = 1;
