/* MD5 message digest (RFC 1321) */

#ifndef __MD5_H__
#define __MD5_H__

#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned int	uint32;

typedef struct
{
	uint32 buf[4];
	uint32 bits[2];
	unsigned char in[64];
} MD5Context;

void MD5Init		(MD5Context	*ctx);
void MD5Update		(MD5Context	*ctx,
			 const unsigned char *buf,
			 unsigned	 len);
void MD5Final		(unsigned char	*digest,
			 MD5Context	*ctx);
void MD5Transform	(uint32		*buf,
			 uint32		*in);

void md5_hex_digest	(char		*hexdigest,
			 const unsigned char *s);

#ifdef __cplusplus
}
#endif

#endif /* __MD5_H__ */
