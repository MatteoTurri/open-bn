// The albums of the music pages, the variables they share and the database of the music

// Values of MusicAlbumMode
const MUSIC_ALBUM_FAVORITE = 0;
const MUSIC_ALBUM_COLLECTION = 1; // the albums of the hard disk
const MUSIC_ALBUM_CD = 2;
const MUSIC_ALBUM_PD = 3;

const MAX_ITEMS = 999; // albums, and tracks of a favorite album

// MusicAlbumNo of the albums that are not in the database
const ALBUM_NO_CD = -1;
const ALBUM_NO_PD = -2;

// Values of MusicChannelMode
const CHANNEL_ALBUM = 0;
const CHANNEL_TRACK = 1;

// Fields of an album for datGetData
const ALBUM_COL_NAME = 1;
const ALBUM_COL_URL = 2;  // the folder of its tracks
const ALBUM_COL_TRACKS = 3;
const ALBUM_COL_ARTIST = 4;
const ALBUM_COL_LENGTH = 5;
const ALBUM_COL_SIZE = 6; // in kilobytes

// Fields of a track; the last two of a favorite album only
const TRACK_COL_NAME = 1;
const TRACK_COL_ARTIST = 2;
const TRACK_COL_LENGTH = 4;
const TRACK_COL_SIZE = 5; // in kilobytes
const TRACK_COL_FORMAT = 6;
const TRACK_COL_URL = 7;
const TRACK_COL_ALBUM = 8;
const TRACK_COL_ENTRY_DATE = 9;

// MusicPrefQuality, the recording quality
const QUALITY_HIGH = 0;
const QUALITY_NORMAL = 1;
const QUALITY_LOW = 2;

// Values of MusicRepeatMode
const REPEAT_OFF = 0;
const REPEAT_ALL = 1;
const REPEAT_ONE = 2;

// Bitrates of the compressed tracks
const BITRATE_132K = 5; // QUALITY_HIGH
const BITRATE_105K = 4; // QUALITY_NORMAL
const BITRATE_66K = 2;  // QUALITY_LOW
