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

#include "tu_buffer.h"

#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <pthread.h>
#include <errno.h>
#include <string.h>
#include <stdatomic.h>
#include <glib.h>
#include <glib/gprintf.h>

#define MMAP_DEV ("/dev/mem")

typedef struct
{
	bool mapped;
	atomic_int ref_count;
	pthread_mutex_t lock;
} TcBufferCtx;

const char* get_memory_type_string(enum tc_memory_type type);
const char* get_buffer_format_string(enum tc_buffer_format format);

TcBuffer* tcbuffer_new(enum tc_memory_type mem_type, enum tc_buffer_format color_format, uint32_t width, uint32_t height)
{
	uint32_t i;
	uint32_t j;
	TcBufferCtx* ctx = NULL;
	TcBuffer* buffer = NULL;

	buffer = (TcBuffer*)g_malloc0(sizeof(TcBuffer));
	if(buffer == NULL)
	{
		(void)g_printf("[E][%s:%d] Failed to allocate memory\n", __func__, __LINE__);
	}
	else
	{
		ctx = (TcBufferCtx*)g_malloc0(sizeof(TcBufferCtx));
		if(ctx == NULL)
		{
			(void)g_printf("[E][%s:%d] Failed to allocate memory\n", __func__, __LINE__);
			g_free(buffer);
			buffer = NULL;
		}
		else
		{
			ctx->ref_count = ATOMIC_VAR_INIT(1);
			ctx->mapped = false;
			(void)pthread_mutex_init(&ctx->lock, NULL);

			buffer->type = TCBUFFER_TYPE;
			buffer->color_fmt = color_format;
			buffer->mem_type = mem_type;
			buffer->private = ctx;
			buffer->meta.data = NULL;
			buffer->meta.length = 0u;

			switch (color_format)
			{
			case TC_BUFFER_FMT_YUV420:
			case TC_BUFFER_FMT_NV21:
			case TC_BUFFER_FMT_NV12:
			case TC_BUFFER_FMT_YUV422:
			case TC_BUFFER_FMT_YUYV:
			case TC_BUFFER_FMT_UYVY:
				buffer->n_planes = (color_format == TC_BUFFER_FMT_NV12) ? 2u : 3u;
				break;
			case TC_BUFFER_FMT_RGB565:
			case TC_BUFFER_FMT_RGB24:
			case TC_BUFFER_FMT_RGB32:
				buffer->n_planes = 1u;
				break;
			default:
				buffer->n_planes = 0u;
				break;
			}

			for(i = 0u; i < buffer->n_planes; i++)
			{
				buffer->planes[i].fmt.width = width;
				buffer->planes[i].fmt.height = height;

				switch (color_format)
				{
				case TC_BUFFER_FMT_RGB565:
					buffer->planes[i].fmt.line_stride = width * 2u;
					buffer->planes[i].fmt.sizeimage = buffer->planes[i].fmt.line_stride * height;
					break;
				case TC_BUFFER_FMT_RGB24:
					buffer->planes[i].fmt.line_stride = width * 3u;
					buffer->planes[i].fmt.sizeimage = buffer->planes[i].fmt.line_stride * height;
					break;
				case TC_BUFFER_FMT_RGB32:
					buffer->planes[i].fmt.line_stride = width * 4u;
					buffer->planes[i].fmt.sizeimage = buffer->planes[i].fmt.line_stride * height;
					break;
				case TC_BUFFER_FMT_NV12:
				case TC_BUFFER_FMT_NV21:
					if(i == 0u)
					{
						// Y plane
						buffer->planes[i].fmt.line_stride = width;
						buffer->planes[i].fmt.sizeimage = width * height;
					}
					else
					{
						// UV plane
						buffer->planes[i].fmt.line_stride = width;
						buffer->planes[i].fmt.sizeimage = width * (height / 2u);
					}
					break;
				case TC_BUFFER_FMT_YUV420:
				case TC_BUFFER_FMT_YUV422:
				case TC_BUFFER_FMT_YUYV:
				case TC_BUFFER_FMT_UYVY:
					if(i == 0u)
					{
						buffer->planes[i].fmt.line_stride = width;
						buffer->planes[i].fmt.sizeimage = width * height;
					}
					else
					{
						uint32_t subWidth = (color_format == TC_BUFFER_FMT_YUV420) ? 2u : 1u;
						uint32_t subHeight = (color_format == TC_BUFFER_FMT_YUV420) ? 2u : 1u;
						buffer->planes[i].fmt.line_stride = width / subWidth;
						buffer->planes[i].fmt.sizeimage = (width / subWidth) * (height / subHeight);
					}
					break;
				default:
					{
						(void)g_printf("[E][%s:%d] Unsupoorted format =%d \n", __func__, __LINE__, color_format);
						buffer->planes[i].fmt.sizeimage = 0u;
					}
					break;
				}

				if(mem_type == TC_BUFFER_MEMORY_USERPTR)
				{
					buffer->planes[i].data = (unsigned char*)g_malloc0(buffer->planes[i].fmt.sizeimage);
					if(buffer->planes[i].data == NULL)
					{
						(void)g_printf("[E][%s:%d] Failed to allocate memory\n", __func__, __LINE__);
						break;
					}
				}
				else
				{
					buffer->planes[i].data = NULL;
				}
				buffer->planes[i].fd = -1;
			}

			if(i != buffer->n_planes)
			{
				for(j = 0u; j < i; j++)
				{
					g_free(buffer->planes[j].data);
					buffer->planes[j].data = NULL;
				}
				g_free(buffer);
				buffer = NULL;
			}
		}
	}
	return buffer;
}

TcBuffer* tcbuffer_new_generic(size_t size)
{
	TcBufferCtx* ctx = NULL;
	TcBuffer* buffer = NULL;

	buffer = (TcBuffer*)g_malloc0(sizeof(TcBuffer));
	if(buffer == NULL)
	{
		(void)g_printf("[E][%s:%d] Failed to allocate memory\n", __func__, __LINE__);
	}
	else
	{
		ctx = (TcBufferCtx*)g_malloc0(sizeof(TcBufferCtx));
		if(ctx == NULL)
		{
			(void)g_printf("[E][%s:%d] Failed to allocate memory\n", __func__, __LINE__);
			g_free(buffer);
			buffer = NULL;
		}
		else
		{
			buffer->mem_type = TC_BUFFER_MEMORY_USERPTR;
			buffer->planes[0].data = (unsigned char*)g_malloc0(size);
			if(buffer->planes[0].data == NULL)
			{
				(void)g_printf("[E][%s:%d] Failed to allocate memory\n", __func__, __LINE__);
				g_free(buffer);
				g_free(ctx);
				buffer = NULL;
			}
			else
			{
				buffer->planes[0].length = size;

				ctx->ref_count = ATOMIC_VAR_INIT(1);
				ctx->mapped = false;
				(void)pthread_mutex_init(&ctx->lock, NULL);

				buffer->private = ctx;
				buffer->meta.data = NULL;
				buffer->meta.length = 0u;
			}
		}
	}
	return buffer;
}

int tcbuffer_ref(const TcBuffer* buf)
{
	TcBufferCtx* ctx = NULL;
	int ret = -1;
	uint32_t old_count;

	if(buf == NULL)
	{
		(void)g_printf("[E][%s:%d] Failed. buf is null\n", __func__, __LINE__);
	}
	else
	{
		ctx = (TcBufferCtx*)buf->private;
		if(ctx == NULL)
		{
			(void)g_printf("[E][%s:%d] Failed. ctx is null\n", __func__, __LINE__);
		}
		else
		{
			old_count = atomic_fetch_add_explicit(&ctx->ref_count, 1u, memory_order_relaxed);
			if(old_count >= (unsigned int)INT32_MAX)
			{
				(void)g_printf("[E][%s:%d] Failed. count value overflows\n", __func__, __LINE__);
				ret = -1;
			}
			else
			{
				ret = (int32_t)old_count + 1;
			}
		}
	}
	return ret;
}

int tcbuffer_unref(TcBuffer* buf)
{
	uint32_t j;
	TcBufferCtx* ctx = NULL;
	uint32_t old_count;
	int ret = -1;

	if(buf == NULL)
	{
		(void)g_printf("[E][%s:%d] Failed. buf is null\n", __func__, __LINE__);
	}
	else
	{
		if(buf->private != NULL)
		{
			ctx = (TcBufferCtx*)buf->private;
			if(ctx == NULL)
			{
				(void)g_printf("[E][%s:%d] Failed. ctx is null\n", __func__, __LINE__);
			}
			else
			{
				old_count = atomic_fetch_sub_explicit(&ctx->ref_count, 1u, memory_order_relaxed);
				if(old_count == 1u)
				{
					(void)pthread_mutex_destroy(&ctx->lock);

					g_free(buf->private);
					buf->private = NULL;

					if(buf->mem_type == TC_BUFFER_MEMORY_USERPTR)
					{
						for(j = 0u; j < buf->n_planes; j++)
						{
							if(buf->planes[j].data != NULL)
							{
								g_free(buf->planes[j].data);
								buf->planes[j].data = NULL;
							}
						}
					}
					if(buf->meta.data != NULL)
					{
						g_free(buf->meta.data);
						buf->meta.data = NULL;
					}
					g_free(buf);
					buf = NULL;
				}
				if((old_count >= 1u) && (old_count <= (unsigned int)INT32_MAX))
				{
					ret = (int)old_count - 1;
				}
			}
		}
		else
		{
			(void)g_printf("[E][%s:%d] Failed. ctx is null\n", __func__, __LINE__);
		}
	}

	return ret;
}

int tcbuffer_mmap(TcBuffer* buf)
{
	uint32_t j;
	int ret = -1;
	int fd;
	TcBufferCtx* ctx = NULL;

	if(buf == NULL)
	{
		(void)g_printf("[E][%s:%d] Failed. buf is null\n", __func__, __LINE__);
	}
	else
	{
		ctx = (TcBufferCtx*)buf->private;
		if(ctx == NULL)
		{
			(void)g_printf("[E][%s:%d] Failed. ctx is null\n", __func__, __LINE__);
		}
		else
		{
			if(ctx->mapped == true)
			{
				(void)g_printf("[W][%s:%d] alreay mapped\n", __func__, __LINE__);
			}
			else
			{
				if(buf->mem_type != TC_BUFFER_MEMORY_MMAP)
				{
					(void)g_printf("[E][%s:%d] memory type is not MMAP\n", __func__, __LINE__);
				}
				else
				{
					int32_t flags;
					flags = (int32_t)((unsigned)O_RDWR | (unsigned)O_NDELAY);
					fd = open(MMAP_DEV, flags);

					if(fd < 0)
					{
						(void)g_printf("[E][%s:%d] Failed to open %s.\n", __func__, __LINE__, MMAP_DEV);
					}
					else
					{
						for(j = 0u; j < buf->n_planes; j++)
						{
							if(buf->planes[j].physical_address != 0u)
							{
								unsigned long offset_ul = 0u;
								int64_t offset;

								(void)__builtin_uaddl_overflow(buf->planes[j].physical_address, buf->planes[j].mem_offset, &offset_ul);
								offset = (offset_ul < (uint64_t)INT64_MAX) ? (int64_t)offset_ul : 0;

								void *mmaped_addr = mmap(NULL,
												buf->planes[j].length,
												(int)((unsigned int)PROT_READ | (unsigned int)PROT_WRITE),
												MAP_SHARED,
												fd,
												offset);
								if(mmaped_addr == MAP_FAILED)
								{
									(void)g_printf("[E][%s:%d] Could not map buffer %d, plane %d \n", __func__, __LINE__, buf->index, j);
									buf->planes[j].data = NULL;
									break;
								}
								else
								{
									buf->planes[j].data = (unsigned char*)mmaped_addr;
									(void)g_printf("[I][%s:%d] Mapped buffer %d, plane %d to %p \n", __func__, __LINE__, buf->index, j, buf->planes[j].data);
								}
							}
						}
						if(j == buf->n_planes)
						{
							ctx->mapped = true;
							ret = 0;
						}
						else
						{
							for(j = 0u; j < buf->n_planes; j++)
							{
								(void)munmap(buf->planes[j].data, buf->planes[j].length);
							}
						}
						(void)close(fd);
					}
				}
			}
		}
	}
	return ret;
}

int tcbuffer_unmap(const TcBuffer* buf)
{
	int ret = -1;
	uint32_t j;
	TcBufferCtx* ctx = NULL;

	if(buf == NULL)
	{
		(void)g_printf("[E][%s:%d] Failed. buf is null\n", __func__, __LINE__);
	}
	else
	{
		ctx = (TcBufferCtx*)buf->private;
		if(ctx == NULL)
		{
			(void)g_printf("[E][%s:%d] Failed. ctx is null\n", __func__, __LINE__);
		}
		else
		{
			for(j = 0u; j < buf->n_planes; j++)
			{
				if(munmap(buf->planes[j].data, buf->planes[j].length) == -1)
				{
					(void)g_printf("[E][%s:%d] Failed to unmap memory\n", __func__, __LINE__);
					break;
				}
			}
			if(j == buf->n_planes)
			{
				ctx->mapped = false;
				ret = 0;
			}
		}
	}
	return ret;
}

int tcbuffer_lock(const TcBuffer* buf)
{
	int ret = -1;
	int result = 0;
	TcBufferCtx* ctx = NULL;

	if(buf == NULL)
	{
		(void)g_printf("[E][%s:%d] Attempted to lock a NULL buffer\n", __func__, __LINE__);
	}
	else
	{
		ctx = (TcBufferCtx*)buf->private;
		if(ctx == NULL)
		{
			(void)g_printf("[E][%s:%d] Failed. ctx is null\n", __func__, __LINE__);
		}
		else
		{
			result = pthread_mutex_lock(&ctx->lock);
			if(result != 0)
			{
				(void)g_printf("[E][%s:%d] Failed to lock buffer: %d\n", __func__, __LINE__, result);
			}
			else
			{
				ret = 0;
			}
		}
	}

	return ret;
}

int tcbuffer_unlock(const TcBuffer* buf)
{
	int ret = -1;
	int result = 0;
	TcBufferCtx* ctx = NULL;

	if(buf == NULL)
	{
		(void)g_printf("[E][%s:%d] Attempted to lock a NULL buffer\n", __func__, __LINE__);
	}
	else
	{
		ctx = (TcBufferCtx*)buf->private;
		if(ctx == NULL)
		{
			(void)g_printf("[E][%s:%d] Failed. ctx is null\n", __func__, __LINE__);
		}
		else
		{
			result = pthread_mutex_unlock(&ctx->lock);
			if(result != 0)
			{
				(void)g_printf("[E][%s:%d] Failed to unlock buffer: %d\n", __func__, __LINE__, result);
			}
			else
			{
				ret = 0;
			}
		}
	}

	return ret;
}

void tcbuffer_print_info(const TcBuffer* buf)
{
	uint32_t i;

	if(buf == NULL)
	{
		(void)g_printf("[E][%s:%d] Failed. buf is null\n", __func__, __LINE__);
	}
	else
	{
		(void)g_printf("Buffer Information: %p \n", buf);
		(void)g_printf("  Memory Type: %s\n", get_memory_type_string(buf->mem_type));
		(void)g_printf("  Index: %u\n", buf->index);
		(void)g_printf("  Number of Planes: %u\n", buf->n_planes);

		for(i = 0u; i < buf->n_planes; i++)
		{
			const TcBufferPlane* plane = &buf->planes[i];
			(void)g_printf("  Plane %u:\n", i);
			(void)g_printf("    Format)\n");
			(void)g_printf("    - Width: %u, Height: %u\n", plane->fmt.width, plane->fmt.height);
			(void)g_printf("    - line_stride: %u, Size of Image: %u bytes\n", plane->fmt.line_stride, plane->fmt.sizeimage);
			(void)g_printf("    Memory)\n");
			(void)g_printf("    - Physical Address: 0x%lx\n", plane->physical_address);
			(void)g_printf("    - File Descriptor: %d\n", plane->fd);
			(void)g_printf("    - Bytes Used: %u\n", plane->bytesused);
			(void)g_printf("    - Memory Offset: %u\n", plane->mem_offset);
			(void)g_printf("    - Length: %lu bytes\n", plane->length);
			if(plane->data != NULL)
			{
				(void)g_printf("    Data Pointer: %p\n", plane->data);
			}
			else
			{
				(void)g_printf("    Data Pointer: NULL\n");
			}
		}

		if((buf->meta.data != NULL) && (buf->meta.length > 0u))
		{
			(void)g_printf("  Metadata: %lu bytes available\n", buf->meta.length);
		}
		else
		{
			(void)g_printf("  Metadata: None\n");
		}
	}
}

const char* get_memory_type_string(enum tc_memory_type type)
{
	const char* result;

	switch (type)
	{
		case TC_BUFFER_MEMORY_MMAP:
			result = "Memory Mapped (MMAP)";
			break;
		case TC_BUFFER_MEMORY_USERPTR:
			result = "User Pointer (USERPTR)";
			break;
		case TC_BUFFER_MEMORY_DMABUF:
			result = "Direct Memory Access Buffer (DMABUF)";
			break;
		default:
			result = "Unknown Memory Type";
			break;
	}

	return result;
}

const char* get_buffer_format_string(enum tc_buffer_format format)
{
	const char* result;

	switch (format)
	{
		case TC_BUFFER_FMT_YUV420:
			result = "YUV420";
			break;
		case TC_BUFFER_FMT_YUV422:
			result = "YUV422";
			break;
		case TC_BUFFER_FMT_RGB24:
			result = "RGB24";
			break;
		case TC_BUFFER_FMT_NV12:
			result = "NV12";
			break;
		case TC_BUFFER_FMT_RGB32:
			result = "RGB32";
			break;
		default:
			result = "Unknown Format";
			break;
	}

	return result;
}
