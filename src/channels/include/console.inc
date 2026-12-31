// The texts

#if KIT < 7 // Small 1.8.4 has no {Float,_}
native printf(const format[], ...);
native sprintf(dest[], const format[], ...);
native snprintf(dest[], maxlength, const format[], ...);
#else
native printf(const format[], {Float,_}:...);
native sprintf(dest[], const format[], {Float,_}:...);
native snprintf(dest[], maxlength, const format[], {Float,_}:...);
#endif
