/*
 * TIM2 pictures as textures of the texture manager (readtim2.cpp).
 */

#ifndef BN_ASAP_READTIM2_H
#define BN_ASAP_READTIM2_H

/* Tim2_LoadFile and Tim2_GetTexID return a texture handle, 0 on error. bn_asap uses only the second. */
int Tim2_LoadFile(const char *path);
int Tim2_GetTexID(void *data);
void Tim2_ReleaseTexID(int texture);

#endif
