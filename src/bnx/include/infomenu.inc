// What follows a push in the information menu, its side and its mode

const INFOMENU_STAY = 0;
const INFOMENU_REOPEN = 1;
const INFOMENU_RETITLE = 2; // titled as the menu it returns to
const INFOMENU_SUBMENU = 3; // the subgroup of the item
const INFOMENU_BACK = 4;    // the menu of retgroup and retid
const INFOMENU_CLOSE = 5;   // below it the menu opens again
const INFOMENU_RENAMED = 6; // closed, the title has changed
const INFOMENU_ERROR = 7;
const INFOMENU_USB_REMOVED = 9;

// The side of pop_info_menu; 2 is the left too
const INFOMENU_SIDE_LEFT = 0;
const INFOMENU_SIDE_RIGHT = 1;

const INFOMENU_MODE_GROUP = 0; // the TEXT elements of its group
