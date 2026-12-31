// The clock

native tickcount();
#if KIT < 9
native date(&date_year, &date_month, &date_day);
native time(&time_hour, &time_minute, &time_second);
#else
// utc 1: UTC, 0: local
native date(&date_year, &date_month, &date_day, utc);
native time(&time_hour, &time_minute, &time_second, utc);
#endif
