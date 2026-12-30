// The interface of the general_menu part, for its "MODE" message

// Menu types
const MENU_TYPE_PAGE = 0;  // the focus can leave it, see EXIT_*
const MENU_TYPE_POPUP = 1; // circle and cross end it

// The exit mask: the edges that the focus leaves by
const EXIT_UP = 1;
const EXIT_DOWN = 2;
const EXIT_LEFT = 4;
const EXIT_RIGHT = 8;
