/*
 * TIM2 pictures as textures of the texture manager: the first picture of a file, with its CLUT.
 */

#include <fcntl.h>
#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "gfx/tim2.h"
#include "programs/bn_asap/gfx/tm.h"
#include "programs/bn_asap/bn_asap.h"
#include "programs/bn_asap/readtim2.h"

/* The picture headers are aligned to one of the two, see TIM2_FILE_HEAD.formatId. */
#define TIM2_HEADER_SIZE 16
#define TIM2_HEADER_SIZE_ALIGNED 128

static TIM2_FORMAT formats[] = {
	{ PS2_GS_PSMCT16, 2, 1 },
	{ PS2_GS_PSMCT24, 3, 1 },
	{ PS2_GS_PSMCT32, 4, 1 },
	{ PS2_GS_PSMT4, 1, 2 },
	{ PS2_GS_PSMT8, 1, 1 },
	{ -1, 0, 0 },
};

static int CreateTexture(TIM2_FILE_HEAD *file, TIM2_PIC_HEAD *pic)
{
	char *image = (char *)pic + pic->headerSize;
	int psm = formats[pic->imageType - 1].psm;
	int width = pic->width;
	int height = pic->height;
	char *clutData;
	int flags;
	int texture;
	int clut;

	if (pic->imageType != TIM2_IDTEX4 && pic->imageType != TIM2_IDTEX8)
		clutData = NULL;
	else
		clutData = image + pic->imageSize;
	flags = psm | (pic->mipMapTextures - 1) << 24;
	texture = tmCreateTexture(texman, width, height, flags);
	if (texture > 0) {
		tmUpdateTexture(texture, width, height, flags, image);
		if (psm == PS2_GS_PSMT8 || psm == PS2_GS_PSMT4) {
			clut = tmCreateClut(texman, psm, 0);
			if (clut) {
				tmUpdateClut(clut, 0, clutData);
				tmSetClut(texture, clut);
				tmRelease(clut);
			}
		}
	}
	return texture;
}

/* Returns the texture handle, -1 on error. */
static inline int ReadTim2(void *data)
{
	TIM2_FILE_HEAD *file = (TIM2_FILE_HEAD *)data;
	TIM2_PIC_HEAD *pic;
	int texture;

	if (file->fileId != TIM2_MAGIC) {
		printf("readtim2: TIM2 eyecatch error.\n");
		return -1;
	}
	if (file->formatVersion > 4 || file->formatId > 1) {
		printf("readtim2: TIM2 version error (%d %d)\n", file->formatVersion, file->formatId);
		return -1;
	}
	pic = (TIM2_PIC_HEAD *)((char *)data + TIM2_HEADER_SIZE);
	if (file->formatId == 1)
		pic = (TIM2_PIC_HEAD *)((char *)data + TIM2_HEADER_SIZE_ALIGNED);
	switch (pic->imageType) {
	case TIM2_RGB16:
	case TIM2_RGB24:
	case TIM2_RGB32:
	case TIM2_IDTEX4:
	case TIM2_IDTEX8:
		texture = CreateTexture(file, pic);
		if (texture < 0) {
			printf("readtim2: texmanager create error.\n");
			return -1;
		}
		return texture;
	default:
		printf("readtim2: unknown TIM2 ID\n");
		return -1;
	}
}

int Tim2_LoadFile(const char *path)
{
	int fd;
	int size;
	void *data;
	int texture;

	fd = open(path, O_RDONLY);
	if (fd < 0) {
		printf("texture file open error (%s)\n", path);
		return 0;
	}
	size = lseek(fd, 0, SEEK_END);
	lseek(fd, 0, SEEK_SET);
	if (size <= 0) {
		/* NOTE: bug: the file is left open, also below. */
		printf("texture file lseek error (%s)\n", path);
		return 0;
	}
	data = memalign(16, size);
	if (data == NULL) {
		printf("texture file memalign() error (%s:%d)\n", path, size);
		return 0;
	}
	if (read(fd, data, size) < size) {
		close(fd);
		free(data);
		return 0;
	}
	close(fd);
	texture = ReadTim2(data);
	free(data);
	if (texture >= 0)
		return texture;
	return 0;
}

int Tim2_GetTexID(void *data)
{
	int texture = ReadTim2(data);

	if (texture >= 0)
		return texture;
	return 0;
}

void Tim2_ReleaseTexID(int texture)
{
	tmRelease(texture);
}
