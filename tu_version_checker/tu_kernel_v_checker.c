/*******************************************************************************

*   Copyright (c) Telechips Inc.
*   TCC Version 1.0

This source code contains confidential information of Telechips.

Any unauthorized use without a written permission of Telechips including not
limited to re-distribution in source or binary form is strictly prohibited.

This source code is provided "AS IS" and nothing contained in this source code
shall constitute any express or implied warranty of any kind, including without
limitation, any warranty of merchantability, fitness for a particular purpose
or non-infringement of any patent, copyright or other third party intellectual
property right.
No warranty is made, express or implied, regarding the information's accuracy,
completeness, or performance.

In no event shall Telechips be liable for any claim, damages or other
liability arising from, out of or in connection with this source code or
the use in the source code.

This source code is provided subject to the terms of a Mutual Non-Disclosure
Agreement between Telechips and Company.
*
*******************************************************************************/

#include <sys/utsname.h>
#include <errno.h>
#include <stdlib.h>
#include <stdint.h>
#include <limits.h>
#include <glib.h>
#include <glib/gprintf.h>

#include "tu_kernel_v_checker.h"

#define MAX_DOT_CNT 3u

static unsigned int SF_atoui(const char *buff);

void tu_check_kernel_version(TU_Kernel_Version *version)
{
	struct utsname buffer;
	unsigned int dot_cnt = 0u;
	unsigned int major_cnt = 0u;
	unsigned int minor_cnt = 0u;
	unsigned int patch_cnt = 0u;
	char major_v[4] = {0,};
	char minor_v[4] = {0,};
	char patch_v[4] = {0,};
	size_t version_string_size = 0u;
	unsigned int i;

	(void)memset(version, 0x0, sizeof(TU_Kernel_Version));

	if(uname(&buffer) < 0)
	{
		(void)g_printf("[E][%s:%d] Failed to uname()\n", __func__, __LINE__);
	}
	else
	{
		version_string_size = sizeof(buffer.release);

		for(i = 0u; i < version_string_size; i++)
		{
			if((buffer.release[i] > (char)47) && (buffer.release[i] < (char)58))
			{
				switch(dot_cnt)
				{
					case 0u:
					{
						if(major_cnt <= MAX_DOT_CNT)
						{
							major_v[major_cnt] = buffer.release[i];
							major_cnt++;
						}
						break;
					}
					case 1u:
					{
						if(minor_cnt <= MAX_DOT_CNT)
						{
							minor_v[minor_cnt] = buffer.release[i];
							minor_cnt++;
						}
						break;
					}
					case 2u:
					{
						if(patch_cnt <= MAX_DOT_CNT)
						{
							patch_v[patch_cnt] = buffer.release[i];
							patch_cnt++;
						}
						break;
					}
					default:
					{
						// Do nothing
						break;
					}
				}
			}
			else if(buffer.release[i] == '.')
			{
				if(dot_cnt <= MAX_DOT_CNT)
				{
					dot_cnt++;
				}
			}
			else
			{
				continue;
			}
		}
		version->major = SF_atoui(major_v);
		version->minor = SF_atoui(minor_v);
		version->patch = SF_atoui(patch_v);
	}
}

static unsigned int SF_atoui(const char *buff)
{
	char *end;
	unsigned int ret = 0u;

	errno = 0;
	const unsigned long ul = strtoul(buff, &end, 10);
	if ((ul != 0u) && (errno == EINVAL)) {
		(void)g_printf("%s: failed to strtoul %lu\n", __func__, ul);
		ret = UINT32_MAX;
	} else if ((ul == UINT64_MAX) && (errno == ERANGE)) {
		(void)g_printf("%s: failed to strtoul (outside of range) %lu\n", __func__, ul);
		ret = UINT32_MAX;
	} else if (errno != 0) {
		(void)g_printf("%s: failed to strtoul %lu\n", __func__, ul);
		ret = UINT32_MAX;
	} else if (*end != '\0') {
		(void)g_printf("%s: failed to strtoul %lu\n", __func__, ul);
		ret = UINT32_MAX;
	} else if (end == buff) {
		(void)g_printf("%s: failed to strtoul %lu\n", __func__, ul);
		ret = UINT32_MAX;
	} else {
		// none
	}

	if (ret == 0u) {
		if (ul > UINT32_MAX) {
			(void)g_printf("%s: outside of range for unsigned integer type\n", __func__);
		} else {
			ret = (unsigned int)ul;
		}
	}

	return ret;
}