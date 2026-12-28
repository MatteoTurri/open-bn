/*
 * The OCMs built into libocm.so: the encrypted code modules of the OpenMG DRM. player.so asks for them by number and
 * runs them in its SAL (modules/player/sal/sal/sal.c).
 */
#include <stddef.h>

#include "modules/player/tcore/tc_ocmloader.h"

#define OCM_COUNT 6

typedef struct {
	u_char *img;
	size_t size;
} ocm_t;

static u_char drm_ocm_img[] __attribute__((aligned(128))) = {
#include "../../../assets/modules/libocm/drm_ocm_img.inc"
};

static u_char drm_reg_ocm_img[] __attribute__((aligned(128))) = {
#include "../../../assets/modules/libocm/drm_reg_ocm_img.inc"
};

static u_char pdlcm_ocm_img[] __attribute__((aligned(128))) = {
#include "../../../assets/modules/libocm/pdlcm_ocm_img.inc"
};

static u_char renderer_ocm_img[] __attribute__((aligned(128))) = {
#include "../../../assets/modules/libocm/renderer_ocm_img.inc"
};

static u_char ripper_ocm_img[] __attribute__((aligned(128))) = {
#include "../../../assets/modules/libocm/ripper_ocm_img.inc"
};

static u_char drm_icv_ocm_img[] __attribute__((aligned(128))) = {
#include "../../../assets/modules/libocm/drm_icv_ocm_img.inc"
};

/* The OCMs by number, and a last entry of zeros. */
ocm_t ocm_table[OCM_COUNT + 1] = {
	{ drm_ocm_img, sizeof(drm_ocm_img) },
	{ drm_reg_ocm_img, sizeof(drm_reg_ocm_img) },
	{ pdlcm_ocm_img, sizeof(pdlcm_ocm_img) },
	{ renderer_ocm_img, sizeof(renderer_ocm_img) },
	{ ripper_ocm_img, sizeof(ripper_ocm_img) },
	{ drm_icv_ocm_img, sizeof(drm_icv_ocm_img) },
	{ NULL, 0 },
};

/* Sets *ocm_p and *ocm_size_p to the OCM ocm_id and its size. Returns 1, or -1 if there is no such OCM. */
int get_ocm_info(int ocm_id, u_char **ocm_p, size_t *ocm_size_p)
{
	if (ocm_id < 0 || ocm_id >= OCM_COUNT) {
		return -1;
	}
	*ocm_p = ocm_table[ocm_id].img;
	*ocm_size_p = ocm_table[ocm_id].size;
	return 1;
}
