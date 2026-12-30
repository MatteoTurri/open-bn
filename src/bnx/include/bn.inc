// The natives of bn that the scripts call, and the constants of their arguments

// The buttons of PadState
const PAD_SELECT = 0x0001;
const PAD_L3 = 0x0002;
const PAD_R3 = 0x0004;
const PAD_START = 0x0008;
const PAD_UP = 0x0010;
const PAD_RIGHT = 0x0020;
const PAD_DOWN = 0x0040;
const PAD_LEFT = 0x0080;
const PAD_L2 = 0x0100;
const PAD_R2 = 0x0200;
const PAD_L1 = 0x0400;
const PAD_R1 = 0x0800;
const PAD_TRIANGLE = 0x1000;
const PAD_CIRCLE = 0x2000;
const PAD_CROSS = 0x4000;
const PAD_SQUARE = 0x8000;

// Curves of the Anim* natives; duration and delay are in ms
const ANIM_FUNC_LINEAR = 1;
const ANIM_FUNC_SLOWER = 2;      // fast start, slow end
const ANIM_FUNC_FASTER = 3;      // slow start, fast end
const ANIM_FUNC_INTERPOLATE = 4; // cubic Hermite
const ANIM_FUNC_ANGULER = 5;     // slow at both ends
const ANIM_FUNC_EXPONENT = 6;

// The animations of an object
const ANIM_MOVE = 0;   // AnimMoveLine, AnimMoveHermite
const ANIM_ROTATE = 1; // AnimRotate, AnimQuat
const ANIM_SCALE = 2;
const ANIM_COLOR = 3;
const ANIM_TIMER = 4;  // AnimTimerManager

// Results of AnimGetState
const ANIM_DONE = 0;
const ANIM_DELAY = 1;
const ANIM_RUN = 2;

// Values of "HALN", the first three, and "VALN", the others and the center
const ALIGN_LEFT = 0;
const ALIGN_CENTER = 1;
const ALIGN_RIGHT = 2;
const ALIGN_BASELINE = 3;
const ALIGN_TOP = 4;
const ALIGN_BOTTOM = 5;

// The windows of the wnd* natives
const WND_SELF = 0;
const WND_MAIN = 1;
const WND_BG = 2;

// Where xmlLoadStart opens a page
const XMLLOAD_MAIN = 0;
const XMLLOAD_BG = 1;
const XMLLOAD_MODAL = 2; // not for a page from the network

// Ids of GetSystemParam; a page from the network has the first six only
const SYS_SCREEN_WIDTH = 0;
const SYS_SCREEN_HEIGHT = 1;
const SYS_PADHELP = 500;
const SYS_FG_ALPHA = 503;
const SYS_FGBAR_ALPHA = 504;
const SYS_ENABLE_NAVIMENU = 602;

// Read only, up to SYS_NETWORK_UP
const SYS_BUSY = 100; // any of the five below
const SYS_NET_BUSY = 101;
const SYS_IMAGE_BUSY = 102;
const SYS_XML_BUSY = 103;
const SYS_DB_BUSY = 104;
const SYS_SCRIPT_BUSY = 105;
const SYS_BIFF_EXIST = 200;
const SYS_BIFF_SOUND = 201;
const SYS_MAIN_HTTPS = 210;
const SYS_HTTPS_BUSY = 211;
const SYS_CDVD_TYPE = 300;
const SYS_NETWORK_UP = 301;
const SYS_AUTH_SAVE = 400; // set only, as the next
const SYS_AUTH_OK = 401;
const SYS_PAGE_MAX = 501;
const SYS_PAGE_NO = 502;
const SYS_ENABLE_SE = 600;
const SYS_ENABLE_BGM = 601;
const SYS_ALERT_ILLEGAL_DISC = 603;

// The system settings, read only
const SYS_LANGUAGE = 700;
const SYS_KB_TYPE = 701;
const SYS_KB_REPEAT_WAIT = 702;
const SYS_KB_REPEAT_SPEED = 703;
const SYS_MOUSE_SPEED = 704;
const SYS_MOUSE_DCLICK = 705;
const SYS_MOUSE_CHANGE_LR = 706;
const SYS_ATOK_MODE = 707;
const SYS_ATOK_KEY_BIND = 708;
const SYS_SOFTKB_ON_OFF = 709;
const SYS_SOFTKB_QWERTY = 710;
const SYS_SPDIF = 711;
const SYS_ASPECT = 712;
const SYS_VIDEO = 713;
const SYS_TIME_ZONE = 714;
const SYS_TIME_ZONE_CITY = 715;
const SYS_SUMMER_TIME = 716;
const SYS_TIME_NOTATION = 717;
const SYS_DATE_NOTATION = 718;
const SYS_AUTO_DIAG = 719;

// Values of SYS_CDVD_TYPE
const CDVD_NO_DISC = 0;
const CDVD_DETECTING = 1;
const CDVD_DETECTING_CD = 2;
const CDVD_DETECTING_DVD = 3;
const CDVD_DETECTING_DVD_DL = 4;
const CDVD_UNKNOWN = 5; // no known disc, up to here
const CDVD_PS1_CD = 16;
const CDVD_PS1_CDDA = 17;
const CDVD_PS2_CD = 18;
const CDVD_PS2_CDDA = 19;
const CDVD_PS2_DVD = 20;
const CDVD_DVD_VR = 252;
const CDVD_CDDA = 253;
const CDVD_DVD_VIDEO = 254;
const CDVD_ILLEGAL = 255;

// Ids of GetSystemParamStr: the pad help of the four buttons
const SYS_STR_PADHELP_RR = 500;
const SYS_STR_PADHELP_RD = 501;
const SYS_STR_PADHELP_RU = 502;
const SYS_STR_PADHELP_RL = 503;

// Its defaults and the authentication cannot be read back
const SYS_STR_PADHELP_DEF_RL = 600;
const SYS_STR_PADHELP_DEF_RD = 601;
const SYS_STR_PADHELP_DEF_RR = 602;
const SYS_STR_PADHELP_DEF_RU = 603;
const SYS_STR_AUTH_ID = 400;
const SYS_STR_AUTH_PASS = 401;
const SYS_STR_VERSION = 900; // read only

// Messages of bn to the scripts of the pages
const MSG_NAVIMENU_OPENED = -100;
const MSG_MAIN_CREATED = -200; // not sent to the new window itself
const MSG_BG_CREATED = -201;
const MSG_MAIN_FADEOUT = -300;
const MSG_BG_FADEOUT = -301;

// Values of "ZSRT", the layer of an object
const ZSORT_NONE = 0; // that of its parent, as any other value
const ZSORT_OVERLAY = 3;
const ZSORT_BACKGROUND = 4;

// Options named with 64 ("W64 ", "LS64") are in 1/64 pixel, written as pixels * 64

// Results of err10026: what the partition boots
const BOOT2_NOT_FOUND = -1; // the partition cannot be opened
const BOOT2_CDROM = 0;
const BOOT2_PFS = 1;
const BOOT2_PATINFO = 2;
const BOOT2_NOBOOT = 3;

// Results of err10028; any other value is a step that runs
const IMPORT_DONE = 0;
const IMPORT_CANCELLED = 4;

// Results of imgDecSync and imgTrimSync
const IMG_BUSY = 0;
const IMG_DONE = 1;
const IMG_FAILED = -1;

const FILESYNC_DONE = 1;

// Options of xmlLoadSetOptionI
const XMLOPT_FADEOUT_TIME = 100;  // ms, 0 to 1000
const XMLOPT_DOCUMENT_ONLY = 200; // only reads it, for xmlLoadGetInfo
const XMLOPT_HIDE_BG = 10100;     // behind the new page; not from the network

// Results of ScriptState
const SCRIPT_NONE = 0;
const SCRIPT_RUNNING = 1;
const SCRIPT_FINISHED = 2;

// Sound effects of sndSePlay
const SE_ICON_MOVE = 0;
const SE_CURSOR = 5;
const SE_OPEN = 6;
const SE_DECIDE = 7;
const SE_CANCEL = 8;
const SE_WINDOW_OPEN = 15;
const SE_WINDOW_CLOSE = 16;
const SE_DIALOG_OPEN = 17;
const SE_SCROLL = 20;
const SE_ZOOM_OUT = 22;
const SE_ZOOM_IN = 23;
const SE_KEYBOARD_OPEN = 30;
const SE_MAIL_ARRIVED = 40; // when SYS_BIFF_SOUND is on

// Bits of SYS_PADHELP: the buttons shown
const PADHELP_CIRCLE = 1;
const PADHELP_CROSS = 2;
const PADHELP_TRIANGLE = 4;
const PADHELP_SQUARE = 8;
const PADHELP_L1 = 16;
const PADHELP_R1 = 32;

// Values of SYS_DATE_NOTATION: the order of year, month and day
const DATE_YYYYMMDD = 0;
const DATE_MMDDYYYY = 1;
const DATE_DDMMYYYY = 2;

// Values of "ALPH", the blend mode
const BLEND_COPY = 0;
const BLEND_ALPHA = 1;
const BLEND_ADD = 2;
const BLEND_SUB = 3;
const BLEND_KEEP = 4;           // draws no color
const BLEND_DARKEN = 6;         // color buffer * (1 - source alpha)
const BLEND_DEST_ALPHA = 0x100; // for the source alpha
const BLEND_FIX_ALPHA = 0x200;  // 1.0 for the source alpha

// The textures of imgGetResource, /opt0/bn/data/tex/<name>.tm2
const RES_HTTPS = 0;
const RES_DOT = 1;
const RES_GRID = 2;
const RES_SPIN = 5;
const RES_BTN_R = 6;
const RES_BTN_D = 7;
const RES_BTN_U = 8;
const RES_BTN_L = 9;
const RES_FOCUS = 10;
const RES_BAR1 = 11;
const RES_BAR2 = 12;
const RES_BAR3 = 13;
const RES_RADIO = 14;
const RES_EDITBOX = 16;
const RES_BUSY = 17;
const RES_BIFF = 18;
const RES_SCRBAR1 = 19;
const RES_SCRBAR2 = 20;
const RES_SCRBAR3 = 21;
const RES_WINDOW1 = 22;
const RES_CHECK0 = 23;
const RES_CHECK1 = 24;
const RES_BTN_L1 = 25;
const RES_BTN_R1 = 26;
const RES_PSBBLOGO = 27;
const RES_BUTTON0 = 28;
const RES_BUTTON1 = 29;

// Commands of SystemCommand; a page from the network has the first only
const SYSCMD_BUSY = 100;           // 1 busy, 0 not
const SYSCMD_HTTPS_BUSY = 10100;
const SYSCMD_CLEAR_BIFF = 10200;
const SYSCMD_HIDE_BG = 10300;
const SYSCMD_FADEOUT_MAIN = 10400; // in 500 ms, as the next
const SYSCMD_FADEOUT_BG = 10401;
const SYSCMD_WIPE_ON_FREE = 10500; // the memory of the script

native Abort(obj); // closes the script of obj
native AnimColor(obj, Float:r, Float:g, Float:b, Float:a, Float:duration, Float:delay, curve);
native Float:AnimDoTimer(obj, anim, Float:speed); // one frame on, times speed; returns the value
native AnimGetCurrTime(obj, anim); // 0.0 to 1.0, as the bits of a Float
native AnimGetState(obj, anim);

// AnimMod* give the animation a new target, or set the value if there is none
native AnimModColor(obj, Float:r, Float:g, Float:b, Float:a);
native AnimModMove(obj, Float:x, Float:y, Float:z);
native AnimModQuat(obj, Float:x, Float:y, Float:z, Float:w);
native AnimModRotate(obj, Float:x, Float:y, Float:z);
native AnimModScale(obj, Float:x, Float:y, Float:z);

// Starts at velocity_scale times the speed of the move that it replaces
native AnimMoveHermite(obj, Float:x, Float:y, Float:z, Float:duration, Float:delay, curve, Float:velocity_scale);
native AnimMoveLine(obj, Float:x, Float:y, Float:z, Float:duration, Float:delay, curve);
native AnimQuat(obj, Float:x, Float:y, Float:z, Float:w, Float:duration, Float:delay, curve);
native AnimRotate(obj, Float:x, Float:y, Float:z, Float:duration, Float:delay, curve, order);
native AnimScale(obj, Float:x, Float:y, Float:z, Float:duration, Float:delay, curve);
native AnimTimerManager(obj, Float:duration, Float:delay, curve); // no more than a timer
native Float:atof(const str[]);
native atoi(const str[]);

// Replaces the script of obj; without a file it is in the one of the caller
native AttachScript(obj, const func[] = "", const file[] = "", const arg[] = "");
native authGetStatus(&auth_result); // 0 while it runs, then 1 or -1
native authStart();

// The variables are shared by all the scripts; each is a list of values
native avalAdd(const name[], const value[]); // one more value
native avalDelete(const name[]);
native avalDeleteFile(); // does nothing
native avalGetNum(const name[]);
native avalGetValue(const name[], index, value[], maxlength);
native avalSet(const name[], const value[]);
native avalWriteFile(); // does nothing
native Camera(obj); // of the scene of obj
native cdlAbort();
native cdlCheckGetError();
native cdlCheckStart(index);
native cdlCheckSync();
native cdlExit();
native cdlGetStatus(&status, &content_length, &position);
native cdlInit();
native cdlQueAdd(tag, reserved); // queues the download that tag describes
native cdlQueGetData(index, field, value[], maxlength);
native cdlQueRemove(index);
native cdlStart();
native cdlSuspend(suspend);
native Float:cos(Float:angle);
native CreateCloud(parent);
native CreateCrystal(parent);
native CreateDefocus(parent);
native CreateEdit(parent, max_length);
native CreateEditML(parent);
native CreateEditML_P(parent); // for a password
native CreateHermite(parent);
native CreateIcon(parent);
native CreateLabel(parent);
native CreateLabelShadow(parent);
native CreateModel(parent);
native CreateNull(parent);
native CreatePlane(parent);
native CreatePlane3x3(parent);
native CreatePrim(parent);
native CreateSScope0(parent);
native CreateTextbox(parent);
native datClose();
native date(&date_year, &date_month, &date_day, utc); // local, or UTC when utc is 1

// In a file list, cond is a list of content types and table a folder
native datFind(const cond[], const table[]);
native datGetData(index, field, value[], maxlength);
native datGetNum();
native datOpen(type, const name[], order);

// Types of datOpen
const DAT_FILE_LIST = 0; // name is its URL
const DAT_DATABASE = 3;  // /opt1/database/sqlite/<name>.db

// Orders of a file list
const DAT_ORDER_CTIME_ASC = 0;
const DAT_ORDER_CTIME_DESC = 1;
const DAT_ORDER_MTIME_ASC = 2;
const DAT_ORDER_MTIME_DESC = 3; // the default
const DAT_ORDER_NAME_ASC = 4;
const DAT_ORDER_NAME_DESC = 5;
const DAT_ORDER_CTCOUNT_ASC = 6;
const DAT_ORDER_CTCOUNT_DESC = 7;
const DAT_ORDER_MTCOUNT_ASC = 8;
const DAT_ORDER_MTCOUNT_DESC = 9;
native datSQLExec(const sql[]);
native datSync();
native datUpdateData(index, field, const value[], maxlength);
native Destroy(obj);
native Disp2D(obj); // of the scene of obj
native domAddTag(tag, const name[]);

// An element under tag by name and id, "" for any
native domFindTag(tag, const name[], const value[] = "", deep);
native domFirstChild(tag, const name[] = ""); // "" for any name, as the others
native domGetData(tag, const name[] = "", value[], maxlength); // the text if name is ""
native domGetTagName(tag, name[], maxlength);
native domInsertTag(tag, const name[]); // before tag
native domLastChild(tag, const name[]);
native domMoveTag(tag, ref, position); // 1 first child, 2 last child, 3 after, 4 before
native domNext(tag, const name[] = "");
native domPrev(tag, const name[] = "");
native domRemoveData(tag, const name[]); // the text if name is ""
native domRemoveTag(tag);
native domRoot();
native domSetData(tag, const name[], const value[]); // the text if name is ""
native err10002(boot_path[]); // gives the boot path of a PS1 disc
native err10003(boot_path[]); // the same from the BOOT2 of a PS2 disc
native err10004(boot_path[]); // the same at another drive speed
native err10019(const keys[]); // 16 new random bytes for the boot DES
native err10020(); // resets the chaining of the boot DES
native err10021(const src[], const dest[]); // src through the boot DES; returns its length
native err10022(index, const value[]); // argument index of the boot program
native err10023(count); // arms the reboot and ends the script
native err10024(const name[], dest[]); // a short form of name, 11 characters at most
native err10025(const str1[], const str2[]); // 0 if they are equal, else -3
native err10026(const partition[], path[], boot[]); // returns a BOOT2_* or an error below 0
native err10027(); // starts the import of the games
native err10028(); // the state of the import, IMPORT_*
native err10029(const name[]); // uninstalls the application name
native err10030(const partition[], message0[], message1[], message2[]); // the uninstall messages of its icon.sys

// Changes a date "YYYYMMDDhhmmss" to local time
native err10031(const date_str[], &date_year, &date_month, &date_day, &time_hour, &time_minute, &time_second);
native err10032(); // only returns 0
native err10033(); // cancels the import
native err10034(); // looks for the update file on the disc
native err10101(dest[], const src[], map, count); // permutes the 64 bits of src
native err11012(); // becomes root
native err11013(); // back to the user of before
native err20001(const path[], url[]); // "pfs:..." to "file://pfs:..."
native err20004(); // creates the table of the movies
native err20005(const dir[], const path[], num, dest[]); // the name of path in dir, numbered if num > 0
native err20006(const path[], dir[]); // the folder of path
native err20007(); // empties the list of the album names
native err20008(const name[]); // adds name to that list
native err20009(const name[]); // -1 if the list has name, else 0

// The copies, the moves, the deletions and fileRename are jobs, polled with fileSync
native fileCopy(const src[], const dest[]);
native fileDelete(const url[]);
native fileDeleteUSB(const url[]);
native fileGetFreeSize(const url[], &kb);
native fileLstat(const url[], &st_mode, &file_size);
native fileMkdir(const url[]);
native fileMove(const src[], const dest[]);
native fileRename(const url[], const name[]);
native fileSync(&percent, &status); // 0 while it runs, -1 without a job
native FindMessage(msg, &{Float,_}:a=0, &{Float,_}:b=0, &c=0, &d=0); // takes the first message msg
native FindMessageStr(msg, str[], maxlength);
native FontID(font);
native FrameRate();
native Float:FrameRateF();
native GetArg(const name[], value[], maxlength); // an argument of the script; 1 if there is one
native GetColor(obj, &Float:r=0.0, &Float:g=0.0, &Float:b=0.0, &Float:a);
native GetLocalScale(obj, &Float:x, &Float:y, &Float:z);
native GetOffPos(obj, &Float:x, &Float:y, &Float:z, Float:off_x, Float:off_y, Float:off_z, ref);
native GetOptionF(obj, option, &Float:value);
native GetOptionI(obj, option, &value);
native GetOptionP(obj, option, const data[], cells);
native GetPos(obj, &Float:x=0.0, &Float:y=0.0, &Float:z=0.0, ref);
native GetPosHermite(obj, &Float:x, &Float:y, &Float:z, Float:t, count); // the point at t, 0.0 to 1.0
native GetPubVar(obj, const name[]);
native GetQuat(obj, &Float:x, &Float:y, &Float:z, &Float:w, ref);
native GetRot(obj, &Float:x, &Float:y, &Float:z, ref, order); // order 0: Y, X, Z; order 1: Z, Y, X
native GetScale(obj, &Float:x=0.0, &Float:y=0.0, &Float:z=0.0);
native GetScreen(obj, &Float:screen_width, &Float:screen_height, &Float:screen_depth);
native getstring(const str[], maxlength);
native GetSystemParam(id);
native GetSystemParamStr(id, value[], maxlength);
native Hide(obj);
native HideChildren(obj);
native hisClear();
native iconCancel(handle);

// The icons of a save, each when its flag is 1, into cache file index
native iconLoad(index, const url[], &handle, load_normal, load_copy, load_delete);
native iconSync(handle, &status, &damaged, title1[], title2[], size1, size2);

// Flags: 1 keeps the pixels for imgTrimStart, 2 the aspect ratio, 4 skips the cache
native imgDecStart(const url[], req_width, req_height, image_mode, priority, flags);
native imgDecStringStart(const str[], char_size, half_width, full_width, width_limit); // draws str into a texture
native imgDecSync();
native imgGetResource(id);
native imgHeight();
native imgKeepTex(texture);
native imgOrgHeight();
native imgOrgWidth();
native imgReleaseTex(texture);
native imgTexHeight();
native imgTexID();
native imgTexOrgHeight();
native imgTexOrgWidth();
native imgTexWidth();
native imgTrimStart(x, y, w, h);
native imgTrimSync();
native imgWidth();
native InitNodeArray(obj, count, loop);
native instGetStatus(&status, &inst_result, &total, &done, &trailer_total, &trailer_done);
native instStart();
native IsValidObject(obj);
native listAddLast(value);
native listGetAt(index);
native listGetLast();
native listInsert(index, value);
native listRemoveAll();
native listRemoveAt(index);
native listRemoveLast();
native listSize();

// Turns obj to a point of target, its top to one of up_obj
native LookAt(obj, target, Float:at_x, Float:at_y, Float:at_z, up_obj, Float:up_x, Float:up_y, Float:up_z);
native modelGetInfo(what, value[], maxlength); // what is 0: the handle of the model
native modelLoadStart(const url[], option);
native modelLoadSync();

// Types of msgboxStart
const MSGBOX_INFO = 0;
const MSGBOX_ERROR = 1;
const MSGBOX_YESNO = 2;
native msgboxStart(type, const message[], const yes[], const no[], flag); // sleeps until the answer
native msgboxSync(); // the answer, 0 if there is none

// Sticks from -100 to 100, buttons from 0 to 256; port -1 is both pads
native PadAnalog(&left_y, &left_x, &right_y=0, &right_x=0, &press_right=0, &press_left=0, &press_up=0, &press_down=0,
		&press_circle=0, &press_square=0, &press_triangle=0, &press_cross=0, &press_l1=0, &press_l2=0, &press_r1=0,
		&press_r2=0, port);
native PadState(&held=0, &pressed=0, &released=0, &repeated=0, port); // bits PAD_*; port -1 is the active pad
native Parent(obj); // 0 is the object of the caller
native PeekMessage(&msg, &a, &{Float,_}:b, &c, &d=0);
native play(url, resume); // only a .ram or a .rm: ends the script
native printf(const format[], {Float,_}:...);
native QuatInterp(&Float:x, &Float:y, &Float:z, &Float:w, Float:ax, Float:ay, Float:az, Float:aw, Float:bx, Float:by,
		Float:bz, Float:bw, Float:t);
native QuatMultiply(&Float:x, &Float:y, &Float:z, &Float:w, Float:ax, Float:ay, Float:az, Float:aw, Float:bx, Float:by,
		Float:bz, Float:bw);
native RecvMessage(&msg, &{Float,_}:a=0, &{Float,_}:b=0, &{Float,_}:c=0, &{Float,_}:d=0);
native RecvMessageStr(&msg, str[], maxlength);
native Scene(obj);
native scnfCheckDate(&ok); // whether the year is 2000 to 2030
native scnfDBConvCheck(); // whether dbconvert has run
native scnfGetAspect();
native scnfGetATOKBind();
native scnfGetATOKMode();
native scnfGetAutoDiag();

// Up to five words of /proc/cmdline
native scnfGetCmdline(const word1[], const word2[], const word3[], const word4[], const word5[], size1, size2, size3,
		size4, size5);
native scnfGetDateNotation();
native scnfGetDVDProg();
native scnfGetIniMode();
native scnfGetKBRepeatS();
native scnfGetKBRepeatW();
native scnfGetKBType();
native scnfGetLang();
native scnfGetMSDblclk();
native scnfGetMSLr();
native scnfGetMSSpeed();
native scnfGetRmGA();
native scnfGetRmMenuCMD();
native scnfGetRmSupport();
native scnfGetRmSysMenu();
native scnfGetSpdif();
native scnfGetSummerTime();
native scnfGetTimeNotation();
native scnfGetTimeZoneCity();
native scnfGetVideo();
native scnfRead(); // 1 if the console is not set up yet, below 0 on an error
native scnfSetAspect(aspect);
native scnfSetATOKBind(key_bind);
native scnfSetATOKMode(atok_mode);
native scnfSetAutoDiag(enable);
native scnfSetDateNotation(notation);
native scnfSetDateTime(date_year, date_month, date_day, time_hour, time_minute, time_second, is_dst);
native scnfSetDVDProg(enable);
native scnfSetIniMode(init_mode);
native scnfSetKBRepeatS(speed);
native scnfSetKBRepeatW(wait);
native scnfSetKBType(type);
native scnfSetLang(lang);
native scnfSetMSDblclk(speed);
native scnfSetMSLr(swap);
native scnfSetMSSpeed(speed);
native scnfSetRmGA(enable);
native scnfSetSpdif(enable);
native scnfSetSummerTime(enable);
native scnfSetSystemOption(); // applies the settings; polled with scnfSync
native scnfSetTimeNotation(notation);
native scnfSetTZCityAndVal(city);
native scnfSetVideo(video);
native scnfSync();
native scnfWrite();
native scnfwriteDVDProgBit();
native ScriptState(obj);
native Self();
native SendMessage(obj, msg, {Float,_}:a, {Float,_}:b, {Float,_}:c, {Float,_}:d);
native SendMessageStr(obj, msg, const str[]);
native SetAmbient(obj, Float:r, Float:g, Float:b, a);
native SetClipRange(obj, Float:near, Float:far);
native SetColor(obj, Float:r, Float:g, Float:b, Float:a);
native SetItemOptionF(obj, item, option, Float:value, ...);
native SetItemOptionI(obj, item, option, value);
native SetItemOptionP(obj, item, option, const Float:data[], cells);
native SetLightColor(obj, light, Float:r, Float:g, Float:b, a);
native SetLightVector(obj, light, Float:x, Float:y, Float:z);
native SetLocalScale(obj, Float:x, Float:y, Float:z);
native SetModel(obj, model);
native SetNodePos(obj, Float:x, Float:y, Float:z, node);
native SetOptionF(obj, option, Float:value, {Float,_}:...);
native SetOptionI(obj, option, {Float,_}:value, {Float,_}:...);
native SetOptionP(obj, option, const {Float,_}:data[], cells);
native SetOptionS(obj, option, const str[]);
native SetPos(obj, Float:x, Float:y, Float:z, ref);
native SetPubVar(obj, const name[], {Float,_}:value);
native SetQuat(obj, Float:x, Float:y, Float:z, Float:w, ref);
native SetRot(obj, Float:x, Float:y, Float:z, ref, order);
native SetScale(obj, Float:x, Float:y, Float:z);
native SetSystemParam(id, value);
native SetSystemParamStr(id, const value[]);
native SetTexture(obj, {Float,_}:texture, option, tex_mode);
native shortcutDel(page, const url[], const args[]);
native shortcutGet(page, index, field, value[], maxlength); // field: 0 label, 1 url, 2 args
native shortcutNum(page);
native shortcutSet(page, const label[], const url[], const args[]); // in front, 4 at most
native Show(obj);
native ShowChildren(obj);
native Float:sin(Float:angle);
native skbGetString(str[], maxlength); // "" if it was cancelled

// With allow_only 1 only chars can be typed, with 0 all but them
native skbStart(obj, kind, input_mode, flags, length_unit, max_length, const chars[] = "", allow_only);

// Kinds of skbStart: the first keyboard
const SKB_KEYBOARD_DEFAULT = 0; // hiragana, if not locked
const SKB_KEYBOARD_HIRAGANA = 1;
const SKB_KEYBOARD_KATAKANA = 2;
const SKB_KEYBOARD_ABC = 3;     // or QWERTY, as the settings say
const SKB_KEYBOARD_QWERTY = 4;  // or ABC, the same
const SKB_KEYBOARD_NUMBERS = 5;
const SKB_KEYBOARD_SYMBOLS = 6;
const SKB_KEYBOARD_ALPHANUMERIC = 7;

// Input modes of skbStart: the conversion of ATOK
const SKB_INPUT_DEFAULT = 0;        // left as it is
const SKB_INPUT_DIRECT = 1;
const SKB_INPUT_HIRAGANA = 2;
const SKB_INPUT_KATAKANA = 3;
const SKB_INPUT_HALF_KATAKANA = 4;
const SKB_INPUT_ALNUM = 5;
const SKB_INPUT_HALF_ALNUM = 6;
const SKB_INPUT_HIRAGANA_FIXED = 7; // the same five without kanji
const SKB_INPUT_KATAKANA_FIXED = 8;
const SKB_INPUT_HALF_KATAKANA_FIXED = 9;
const SKB_INPUT_ALNUM_FIXED = 10;
const SKB_INPUT_HALF_ALNUM_FIXED = 11;

// Flags of skbStart
const SKB_LOCK_KEYBOARD = 0x01; // the user cannot change it, as the next
const SKB_LOCK_INPUT_MODE = 0x02;
const SKB_SHOW_KEYBOARD = 0x04;
const SKB_KANA_LOCK = 0x08;     // on, for a USB keyboard
const SKB_KANA_LOCK_FIXED = 0x10;
const SKB_FIXED_INPUT = 0x20;   // no kanji conversion, no F6 to F10
const SKB_HALF_WIDTH = 0x40;    // the width key is disabled, as the next
const SKB_FULL_WIDTH = 0x80;

// Units of max_length
const SKB_LENGTH_BYTES = 0;
const SKB_LENGTH_CHARS = 1;
native skbSync(); // 0 while it is open, then 1, or -1 if cancelled

// The sounds of the system (snd*) and the banks that a page loads (sound*)
native sndBgmPlay(bgm);
native sndBgmStop(bgm);
native sndSePlay(se);
native snprintf(dest[], maxlength, const format[], {Float,_}:...);
native soundBgmLoadStart(const bd[], const hd[], const sq[]);
native soundBgmLoadSync();
native soundBgmPlay();
native soundBgmSeek(position);
native soundBgmStop();

// What soundGetInfo reads: the path of a bank, or the state
const SNDINFO_BGM_BD = 0;
const SNDINFO_BGM_HD = 1;
const SNDINFO_BGM_SQ = 2;
const SNDINFO_SE_BD = 3;
const SNDINFO_SE_HD = 4;
const SNDINFO_BGM_STATE = 5; // 0 when it is idle
native soundGetInfo(what, value[], maxlength);
native soundSeLoadStart(const bd[], const hd[]);
native soundSeLoadSync();
native soundSePlay(se, volume);
native sprintf(dest[], const format[], {Float,_}:...);
native Float:sqrt(Float:value);
native strcmp(const str1[], const str2[]);
native strncmp(const str1[], const str2[], count);
native svdatAddFolder(const name[], const url[]);
native svdatChkFolderName(const name[]); // 0 or a NAME_* error

// The natives with a &job start one, polled with svdatSync
native svdatCopy(const src[], const dest[], overwrite, &job);
native svdatCopyFolder(const src[], const dest[], overwrite, &job);
native svdatCountData(const path[], const skip_folder[], &job);
native svdatDelete(const path[], &job);
native svdatFolderClear();
native svdatGetFolder(index, name[], url[], name_size, url_size);
native svdatGetFreeSize(dev_mode, port, slot, const path[], &free_kb);

// The result of svdatInformation
native svdatGetInfoData(job, name[], dir, &file_size, title1[], title2[], &save_kind, &no_copy, &date_year, &date_month,
		&date_day, &time_hour, &time_minute, &time_second, &damaged, name_size, dir_size, title1_size, title2_size);
native svdatGetMCInfo(port, slot, &card_type, &free_blocks, &formatted, &status);
native svdatGetName(const path[], name[], maxlength);
native svdatInformation(const path[], &job);
native svdatMCFormat(port, slot, &job);
native svdatMCInfo(port, slot, &job);
native svdatMkdir(const path[], &job);
native svdatMove(const src[], const dest[], overwrite, &job);
native svdatStringCutByte(max_bytes, const src[], dest[], maxlength); // never cuts a UTF-8 character in two
native svdatStrTrmSpc(const src[], dest[], maxlength);
native svdatSync(&percent, &status, job);
native sverGetDVDVer(version[]);
native sverGetMACAddr(address[]);
native sverGetModelName(name[]);
native sverGetPS1DrvVer(version[]);
native sysGetBNVersion(index, version[]); // 0 installed, 1 and 2 those of sysInitBNVersion
native sysInitBNVersion(const file[]);
native System(const command[]); // "name;key=value;key=value..."
native SystemCommand(command, {Float,_}:...);

// Changes path, a list of versions, into the value of the installed one
native sysUpdateChkBnVer(path[]);
native sysUpdateDlStart(const user[], const password[], const url[], const dest[]);
native sysUpdateDlStop();
native sysUpdateDlSync(&dl_progress);
native sysUpdateEnd();
native sysUpdateExit();
native sysUpdateGetEura(const file[], buf[], maxlength); // a file of hdd0:__contents
native sysUpdateGetStat(&status, &sysup_result, &total_steps, &step);
native sysUpdateGetUrl(user[], password[], url[]); // the update server and its account
native sysUpdateInit();
native sysUpdateMkBntmp(); // formats /bntmp again
native sysUpdateSetup(); // turns the navigation menu off
native sysUpdateStart();
native sysUpdateTMFinish(); // saves the update information, if it changed
native sysUpdateTMPath(path[], const prefix[], const name[]); // path: prefix and the file name of name
native sysUpdateTMStart(const url[], const file[], info); // a package, or with info the update information
native sysUpdateTMStop();
native sysUpdateTMSync(&tm_result); // 0 when it is over
native sysUpdateTMUrl(index, url[]); // 1 if there is nothing new
native tickcount();
native time(&time_hour, &time_minute, &time_second, utc); // local, or UTC when utc is 1
native TimerDie(obj, frames);
native topInitStart(); // the rest of the startup, and turns the navigation menu on
native topInitSync();
native wndGetName(window, name[], maxlength);
native wndGetScene(window);
native wndGetScreen(window, &screen_width, &screen_height, &screen_depth);
native xmlGetURI(uri[], maxlength);
native xmlLoadAbortAll();
native xmlLoadGetInfo(what, value[], maxlength); // what is 100: the tag of the document
native xmlLoadSetOptionI(option, value);
native xmlLoadSetPost(source, const data[], byte_count); // source: 0 a string, 1 a form, 2 bytes
native xmlLoadStart(const url[], const name[] = "", const arg[] = "", target);
native xmlLoadSync();
native xmlMakeFullPath(path[], maxlength); // from the path of the window
