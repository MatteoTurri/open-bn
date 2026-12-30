/*
 * The natives of the player library (/opt0/bn/modules/player.so, installed by the language pack): one variadic native
 * that takes a command number and its arguments. The arguments go by address, so a command can write its results into
 * them.
 */

/* The units of the player. */
const PLAYER_UNIT_CD = 0;
const PLAYER_UNIT_HDD = 1;

/* The states of a unit (PLAYER_CD_GET_STATE, PLAYER_GET_UNIT_STATE). */
const PLAYER_STATE_IDLE = 0;
const PLAYER_STATE_STOPPED = 2;

/* The commands, by the arguments they take. */
const PLAYER_RESUME = 0;             /* unit: back to normal play after PLAYER_FORWARD or PLAYER_REWIND */
const PLAYER_PLAY = 1;               /* unit, track: plays from track, counted from 1 */
const PLAYER_STOP = 2;               /* unit */
const PLAYER_PAUSE = 5;              /* unit: pauses, or goes on with a paused track */
const PLAYER_FORWARD = 6;            /* unit */
const PLAYER_REWIND = 7;             /* unit */
const PLAYER_RIP_START = 10;         /* &result: starts ripping the CD to the hard disk; 0 or RIP_START_* */
const PLAYER_RIP_CANCEL = 11;
const PLAYER_RIP_GET_STATE = 12;     /* &state, &track_percent, &percent: state 1, 2 while ripping, 0 done, -1 failed */
const PLAYER_PD_CHECKOUT = 20;       /* 0, track: copies a track of the hard disk to the portable device */
const PLAYER_PD_CHECKIN = 21;        /* 0, track: checks a track of the portable device back in, 0 all of them */
const PLAYER_CANCEL = 22;            /* ends the request that runs (PLAYER_GET_STATUS) */
const PLAYER_PD_GET_PROGRESS = 23;   /* &percent, &progress: of the check-out that runs */
const PLAYER_PD_GET_TRACKS = 24;     /* &tracks: the tracks of the portable device */
const PLAYER_SET_QUALITY = 25;       /* quality: sets and saves the recording quality */
const PLAYER_GET_QUALITY = 26;       /* &quality */
/*
 * mode: starts reading the portable device, for PLAYER_PD_GET_INFO: 0 with the names of the tracks, 1 without, 2 with
 * the names, but PLAYER_GET_STATUS is done before them.
 */
const PLAYER_PD_CHECK = 27;
const PLAYER_PD_GET_INFO = 28;       /* &tracks, &type, &write_disabled: what PLAYER_PD_CHECK read */
const PLAYER_READ_TRACK_INFO = 29;   /* 0, track: starts reading the values of PLAYER_GET_TRACK_INFO of a track */
/* &checkout_times, &bitrate, &size: what PLAYER_READ_TRACK_INFO read; -1, -1 and 0 without. */
const PLAYER_GET_TRACK_INFO = 30;
/*
 * &result: of the last command of the portable device or PLAYER_MAKE_AREA: 1 while it runs, 0 done, 2 cancelled, below
 * 0 an error.
 */
const PLAYER_PD_GET_RESULT = 31;
const PLAYER_GET_STATUS = 32;        /* &status: below 0 while the last request runs */
const PLAYER_SET_ALBUM_PATH = 33;    /* path[]: the album of the hard disk to play, padded with spaces */
const PLAYER_HDD_DELETE = 34;        /* 0, track: deletes a track of the hard disk, or its album if track is below 0 */
const PLAYER_PD_DELETE = 35;         /* 0, track: deletes a track of the portable device */
const PLAYER_PD_DELETE_ALL = 36;
const PLAYER_GET_LEVEL = 100;        /* scale (0 decibel, 1 linear), &left, &right: the levels, 0 to 100 */
const PLAYER_CD_GET_TOC = 101;       /* &tracks, &audio_tracks: of the CD, -1 until they are known */
const PLAYER_CD_GET_TRACK = 102;     /* &track */
const PLAYER_CD_GET_TIME = 103;      /* &minutes, &seconds, &frames: the time in the track, in BCD */
const PLAYER_CD_GET_STATE = 104;     /* &state, &info: PLAYER_STATE_* */
const PLAYER_CD_GET_PERCENT = 105;   /* &percent: of the current track */
const PLAYER_HDD_GET_TRACK = 107;    /* &track */
const PLAYER_HDD_GET_TIME = 108;     /* &minutes, &seconds, &frames: the time in the track, in BCD */
const PLAYER_HDD_GET_STATE = 109;    /* &state, &info */
const PLAYER_HDD_GET_PERCENT = 110;  /* &percent: of the current track */
const PLAYER_SET_REPEAT_MODE = 111;  /* mode: 0 off, 1 one track, 2 all; not the REPEAT_* of musicdb.inc */
const PLAYER_SET_PLAY_MODE = 112;    /* mode */
const PLAYER_SET_FAVORITE = 113;     /* favorite: the favorite album to play, counted from 1 */
const PLAYER_SET_DIN_THRU = 115;     /* on: passes the digital input of the CD through */
const PLAYER_CD_READ_TOC = 116;      /* x (not used): reads the TOC of the CD again, for PLAYER_CD_GET_TOC */
const PLAYER_GET_AREA_STATE = 117;   /* &state: not 0 while the hard disk has no recording area */
const PLAYER_MAKE_AREA = 118;        /* creates the recording area, for PLAYER_GET_AREA_STATE */
const PLAYER_GET_PREFS = 120;        /* &quality, &repeat, &shuffle */
const PLAYER_SET_PREFS = 121;        /* quality, repeat, shuffle: sets and saves them */
const PLAYER_RESET = 122;            /* once, at the start of the player */
const PLAYER_GET_WAVE = 126;         /* left[], right[]: 128 bytes of the wave of each channel */
/* track, &minutes, &seconds, &frames: the length of a track, counted from 0 (past the last one, of the whole CD). */
const PLAYER_CD_GET_TOC_TIME = 127;
const PLAYER_GET_INIT = 128;         /* &status: -1 while the player starts, 1 once it has started, 0 if it cannot */
const PLAYER_SET_DISPLAY_MODE = 129; /* mode */
const PLAYER_GET_DISPLAY_MODE = 130; /* &mode */
/* &hold: -1 stops compressing the ripped tracks and waits for it, 0 goes on; hold is 1 when it is done. */
const PLAYER_HOLD_COMPRESSION = 131;
const PLAYER_PD_GET_BUSY = 133;      /* &busy: not 0 while the player reads the portable device */
const PLAYER_GET_UNIT_STATE = 134;   /* unit, &state: PLAYER_STATE_* */

/* Results of PLAYER_RIP_START. */
const RIP_START_NO_SPACE = 1;
const RIP_START_NO_AREA = 2; /* the recording area could not be made */

/* The numbers of tracks below 0 of PLAYER_PD_GET_INFO, besides -1 (no device). */
const PD_NO_MEDIA = -4;   /* the device has no media in it */
const PD_READ_ERROR = -8; /* the disc or the tracks of the device cannot be read */

/* Results of PLAYER_PD_GET_RESULT for a check-in or a check-out that failed. */
const PD_ERR_NO_INFO = -101;          /* check-in: a track has no content information */
const PD_ERR_COUNT_LIMIT = -200;      /* to PD_ERR_COUNT_LIMIT_LAST: a track may be checked out no more times */
const PD_ERR_COUNT_LIMIT_LAST = -299;
const PD_ERR_PROHIBITED = -301;       /* a track may not be checked out */
const PD_ERR_NO_SPACE = -403;         /* the media of the device is full */
const PD_ERR_WRITE_PROTECTED = -407;

#pragma library "player"
native playerExecCommand(...);
#pragma library
