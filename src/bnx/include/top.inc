// The natives of top.so: the ISP files of the Top Menu and their key=value pairs

#pragma library "top"
native topInit(); // lists the files; enables the navigation menu
native topIspGetCount();
native topIspSync(); // always 0
native topIspOpen(index); // adds the pairs of a file
native topIspClose(); // forgets all the pairs
native topIspGetValue(const key[], value[], maxlength); // 1 if there is one
#pragma library

// The keys of an ISP file, for get_isp_value
const ISP_VER = 1;
const ISP_CATEGORY = 2;
const ISP_ID = 3;
const ISP_PRIORITY = 5;
const ISP_NAME = 6;
const ISP_APPLICATION = 7;
const ISP_TYPE = 8;
const ISP_URL = 9;
const ISP_OPTION = 10;
const ISP_CONTENTS = 12;
