// How an item of a list on a curve moves, and the messages it follows

// The modes of the scroll
const SCROLL_ALONG_CURVE = 0; // driven by a timer
const SCROLL_LINE = 1;
const SCROLL_HERMITE = 2;

// Bits of g_update_mask; a blank item has none
const UPDATE_FADE = 1;   // "FADE"
const UPDATE_SCROLL = 2; // "SCRL"
const UPDATE_FOCUS = 4;  // "FOCS"
