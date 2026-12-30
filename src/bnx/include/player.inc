// The native of player.so, with a command and its arguments, which go by address

// The units of the player
const PLAYER_UNIT_CD = 0;
const PLAYER_UNIT_HDD = 1;

// States of a unit
const PLAYER_STATE_IDLE = 0;
const PLAYER_STATE_STOPPED = 2;

// The commands; up to PLAYER_REWIND the first argument is the unit
const PLAYER_RESUME = 0;             // ends the forward or the rewind
const PLAYER_PLAY = 1;               // track, from 1
const PLAYER_STOP = 2;
const PLAYER_PAUSE = 5;
const PLAYER_FORWARD = 6;
const PLAYER_REWIND = 7;
const PLAYER_RIP_START = 10;         // &result: 0 or RIP_START_*
const PLAYER_RIP_CANCEL = 11;
const PLAYER_RIP_GET_STATE = 12;     // &state (1, 2 running, 0 done, -1 failed), &track_percent, &percent
const PLAYER_PD_CHECKOUT = 20;       // 0, track: from the hard disk to the device
const PLAYER_PD_CHECKIN = 21;        // 0, track: back from the device, or 0 for all
const PLAYER_CANCEL = 22;
const PLAYER_PD_GET_PROGRESS = 23;   // &percent, &progress of the check-out
const PLAYER_PD_GET_TRACKS = 24;
const PLAYER_SET_QUALITY = 25;
const PLAYER_GET_QUALITY = 26;
const PLAYER_PD_CHECK = 27;          // mode: 0 with the names of the tracks, 1 without, 2 names later
const PLAYER_PD_GET_INFO = 28;       // &tracks, &type, &write_disabled
const PLAYER_READ_TRACK_INFO = 29;   // 0, track: for PLAYER_GET_TRACK_INFO
const PLAYER_GET_TRACK_INFO = 30;    // &checkout_times, &bitrate, &size
const PLAYER_PD_GET_RESULT = 31;     // &result: 1 running, 0 done, 2 cancelled, below 0 an error
const PLAYER_GET_STATUS = 32;        // &status: below 0 while a request runs
const PLAYER_SET_ALBUM_PATH = 33;    // path[], padded with spaces
const PLAYER_HDD_DELETE = 34;        // 0, track, or below 0 for the album
const PLAYER_PD_DELETE = 35;         // 0, track
const PLAYER_PD_DELETE_ALL = 36;
const PLAYER_GET_LEVEL = 100;        // scale (0 decibel, 1 linear), &left, &right
const PLAYER_CD_GET_TOC = 101;       // &tracks, &audio_tracks: -1 not known yet
const PLAYER_CD_GET_TRACK = 102;
const PLAYER_CD_GET_TIME = 103;      // &minutes, &seconds, &frames in BCD
const PLAYER_CD_GET_STATE = 104;     // &state, &info
const PLAYER_CD_GET_PERCENT = 105;   // &percent of the track
const PLAYER_HDD_GET_TRACK = 107;    // as the ones of the CD, to PLAYER_HDD_GET_PERCENT
const PLAYER_HDD_GET_TIME = 108;
const PLAYER_HDD_GET_STATE = 109;
const PLAYER_HDD_GET_PERCENT = 110;
const PLAYER_SET_REPEAT_MODE = 111;  // 0 off, 1 one track, 2 all: not REPEAT_*
const PLAYER_SET_PLAY_MODE = 112;
const PLAYER_SET_FAVORITE = 113;     // the number of the album, from 1
const PLAYER_SET_DIN_THRU = 115;     // the digital input of the CD goes through
const PLAYER_CD_READ_TOC = 116;      // again, for PLAYER_CD_GET_TOC
const PLAYER_GET_AREA_STATE = 117;   // &state: not 0 without a recording area
const PLAYER_MAKE_AREA = 118;
const PLAYER_GET_PREFS = 120;        // &quality, &repeat, &shuffle
const PLAYER_SET_PREFS = 121;        // quality, repeat, shuffle: saves them too
const PLAYER_RESET = 122;
const PLAYER_GET_WAVE = 126;         // left[], right[]: 128 bytes each
const PLAYER_CD_GET_TOC_TIME = 127;  // track from 0 (past the last: the whole CD), &minutes, &seconds, &frames
const PLAYER_GET_INIT = 128;         // &status: -1 starting, 1 started, 0 failed
const PLAYER_SET_DISPLAY_MODE = 129;
const PLAYER_GET_DISPLAY_MODE = 130;
const PLAYER_HOLD_COMPRESSION = 131; // &hold: -1 stops the compression, 0 goes on; then 1 is done
const PLAYER_PD_GET_BUSY = 133;
const PLAYER_GET_UNIT_STATE = 134;   // unit, &state

// Results of PLAYER_RIP_START
const RIP_START_NO_SPACE = 1;
const RIP_START_NO_AREA = 2;

// Numbers of tracks below 0, besides -1, no device
const PD_NO_MEDIA = -4;
const PD_READ_ERROR = -8;

// Errors of a check-in or a check-out
const PD_ERR_NO_INFO = -101;     // no content information
const PD_ERR_COUNT_LIMIT = -200; // the check-outs are used up, to the next
const PD_ERR_COUNT_LIMIT_LAST = -299;
const PD_ERR_PROHIBITED = -301;
const PD_ERR_NO_SPACE = -403;
const PD_ERR_WRITE_PROTECTED = -407;

#pragma library "player"
native playerExecCommand(...);
#pragma library
