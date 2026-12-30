// The natives of photo.so: a list of photos and text conversions

#pragma library "photo"
native photoListClear();
native photoListAdd(const path[]);
native photoListNum();
native photoListGet(index, const buf[], maxlength);

// From the UTC of the database to local time, written in the two notations
native photoDateGetFromDB(const date_str[], maxlength, date_notation, time_notation);
native photoSJIStoUTF8(const dest[], const src[]);
native photoUTF8toSJIS(const dest[], const src[]);
#pragma library
