// What follows a push in the option menu, its side, its backdrop and its mode

const MENU_REDRAW = 1;  // the same menu again
const MENU_REOPEN = 2;  // with the title, group and id it sends
const MENU_RETURN = 3;  // on the same group and id
const MENU_SUBMENU = 4; // the subgroup of the item
const MENU_BACK = 5;    // the menu of retgroup and retitem
const MENU_CANCEL = 6;  // with cross; from here on the menu ends
const MENU_CLOSED = 7;
const MENU_ITEM = 8;    // plus the index of the item chosen

// Flags of pop_std_menu: the side; 2 is the left too
const MENU_SIDE_LEFT = 0;
const MENU_SIDE_RIGHT = 1;

const MENU_BACKDROP_FADED = 0x200; // in 0x300: a dark backdrop, with a fading edge

const MENU_MODE_GROUP = 0; // the items of its MENUGROUP
