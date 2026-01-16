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

#ifndef TU_BUFFER_H
#define TU_BUFFER_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define TCBUFFER_TYPE  (0x0530)

/**
 * @brief Definitions for buffer structures for multimedia handling.
 */
#define MAX_PLANES (3)

/**
 * @brief Enumerates the different buffer formats supported.
 *
 * This enumeration defines the various types of pixel formats that can be used in buffers.
 * Each format describes how pixels are laid out in the buffer and how many bytes are used per pixel,
 * which affects how images are processed and displayed.
 *
 * @var TC_BUFFER_FMT_UNKNOWN
 * Unknown format.
 *
 * @var TC_BUFFER_FMT_YUV420
 * YUV420 format, which includes Y, U, and V components with subsampling. This format uses 1.5 bytes per pixel.
 *
 * @var TC_BUFFER_FMT_NV12
 * NV12 format, where the Y plane is followed by an interleaved U/V plane. This format uses 1.5 bytes per pixel.
 *
 * @var TC_BUFFER_FMT_NV21
 * NV21 format, similar to NV12 but with V and U planes interleaved. This format uses 1.5 bytes per pixel.
 *
 * @var TC_BUFFER_FMT_YUV422
 * YUV422 format, which includes Y, U, and V components with no subsampling. This format uses 2 bytes per pixel.
 *
 * @var TC_BUFFER_FMT_YUYV
 * YUYV format, a packed YUV format with 2 bytes per pixel. YUYV order.
 *
 * @var TC_BUFFER_FMT_UYVY
 * UYVY format, a packed YUV format with 2 bytes per pixel. UYVY order.
 *
 * @var TC_BUFFER_FMT_RGB565
 * RGB565 format, where pixels are packed with 2 bytes per pixel. Uses 5 bits for red, 6 bits for green, and 5 bits for blue.
 *
 * @var TC_BUFFER_FMT_RGB24
 * RGB24 format, where pixels are packed with 3 bytes per pixel.
 *
 * @var TC_BUFFER_FMT_RGB32
 * RGB32 format, also known as RGBA, where pixels are packed with Red, Green, Blue, and Alpha transparency information using 4 bytes per pixel.
 */
enum tc_buffer_format
{
	TC_BUFFER_FMT_UNKNOWN,
	TC_BUFFER_FMT_YUV420,
	TC_BUFFER_FMT_NV12,
	TC_BUFFER_FMT_NV21,
	TC_BUFFER_FMT_YUV422,
	TC_BUFFER_FMT_YUYV,
	TC_BUFFER_FMT_UYVY,
	TC_BUFFER_FMT_RGB565,
	TC_BUFFER_FMT_RGB24,
	TC_BUFFER_FMT_RGB32,
};

/**
 * @brief Enumerates the types of memory management mechanisms supported.
 *
 * @var TC_MEMORY_MMAP Memory mapping.
 * @var TC_MEMORY_USERPTR User pointer based memory.
 * @var TC_MEMORY_DMABUF Direct Memory Access (DMA) buffer.
 */
enum tc_memory_type
{
	TC_BUFFER_MEMORY_MMAP = 1,
	TC_BUFFER_MEMORY_USERPTR = 2,
	TC_BUFFER_MEMORY_DMABUF = 3,
};

/**
 * @brief Structure to hold format details of a single buffer plane.
 *
 * @param width Width of the buffer in pixels.
 * @param height Height of the buffer in pixels.
 * @param line_stride Number of bytes per line, possibly including padding.
 * @param sizeimage Total size of the image buffer in bytes.
 */
typedef struct
{
	uint32_t width;
	uint32_t height;
	uint32_t line_stride;
	uint32_t sizeimage;
} TcBufferPlaneFormat;

/**
 * @brief Represents a single plane of a buffer, which includes data pointers and metadata for buffer management.
 *
 * @param fmt Format of the buffer plane, specifying dimensions and pixel details.
 * @param data Pointer to the data of the buffer plane.
 * @param physical_address The physical address of the buffer in memory.
 * @param bytesused The amount of memory actually used by the buffer data.
 * @param fd File descriptor associated with the buffer, if any.
 * @param mem_offset Offset in memory where the buffer data starts, relevant for memory mapped buffers.
 * @param length Total length of the buffer data in bytes.
 */
typedef struct
{
	TcBufferPlaneFormat fmt;
	unsigned char *data;
	unsigned long physical_address;
	int fd;
	uint32_t bytesused;
	uint32_t mem_offset;
	size_t length;
} TcBufferPlane;

/**
 * @brief Structure to store additional metadata associated with a buffer.
 *
 * @param data Pointer to the metadata.
 * @param length Length of the metadata in bytes.
 */
typedef struct
{
	unsigned char *data;
	size_t length;
} TcMetaData;

/**
 * @brief Top-level structure representing a multimedia buffer, which might consist of multiple planes and associated metadata.
 *
 * @param mem_type Type of memory allocation used.
 * @param index Index or identifier of the buffer.
 * @param n_planes Number of data planes in the buffer.
 * @param planes Array of data planes.
 * @param meta Metadata associated with the buffer.
 */
typedef struct
{
	uint32_t type;
	enum tc_memory_type mem_type;
	enum tc_buffer_format color_fmt;
	uint32_t index;
	uint32_t n_planes;
	TcBufferPlane planes[MAX_PLANES];
	TcMetaData meta;
	void* private;
} TcBuffer;

/**
 * @brief Casts an object to a _TcBuffer pointer.
 *
 * This macro casts a generic object pointer to a _TcBuffer pointer,
 * allowing access to the _TcBuffer structure's members.
 *
 * @param obj The object to cast.
 * @return A pointer to _TcBuffer.
 */
#define TCBUFFER_OBJECT_CAST(obj) ((TcBuffer*)(obj))

/**
 * @brief Checks if the given object is a valid TcBuffer.
 *
 * This macro verifies if the provided object is a valid TcBuffer by
 * comparing its type field to the predefined TCBUFFER_TYPE.
 *
 * @param obj The object to check.
 * @return true if the object is a valid TcBuffer, false otherwise.
 */
#define TCBUFFER_IS_BUFFER(obj) (TCBUFFER_OBJECT_CAST(obj)->type == TCBUFFER_TYPE)

/**
 * @brief Creates a new buffer with specified parameters.
 *
 * This function allocates and initializes a TcBuffer according to the specified memory type,
 * color format, and dimensions. It is responsible for setting up all required fields and
 * allocating any necessary memory for the buffer's internal data, based on the memory management
 * mechanism indicated by the mem_type.
 *
 * @param[in] mem_type The type of memory allocation used, such as USERPTR, MMAP, or DMABUF.
 * @param[in] color_format The color format of the buffer, which affects how the data is structured.
 * @param[in] width The width of the buffer in pixels.
 * @param[in] height The height of the buffer in pixels.
 *
 * @return A pointer to the newly created TcBuffer if successful, NULL if allocation fails.
 */
TcBuffer* tcbuffer_new(enum tc_memory_type mem_type, enum tc_buffer_format color_format, uint32_t width, uint32_t height);

/**
 * @brief Creates a buffer for generic data storage.
 *
 * This function allocates memory for a buffer intended to hold any type of data,
 * such as binary data, structured data, or any non-pixel-specific data. It is useful
 * in situations where a simple byte buffer is required for data storage or transfer.
 *
 * @param[in] size The size in bytes to allocate for the buffer. This specifies how much
 *             memory will be allocated for storing the data.
 *
 * @return A pointer to the newly created TcBuffer if successful. This buffer is generic and
 *         does not adhere to any specific pixel format. Returns NULL if memory allocation fails.
 */
TcBuffer* tcbuffer_new_generic(size_t size);

/**
 * @brief Increases the reference count of the buffer.
 *
 * @param[in] buf Pointer to the TcBuffer whose reference count is to be increased.
 *
 * @return Returns the updated reference count or -1 if an error occurred.
 */
int tcbuffer_ref(const TcBuffer* buf);

/**
 * @brief Decreases the reference count of the buffer and frees it if the count reaches zero.
 *
 * @param[in] buf Pointer to the TcBuffer whose reference count is to be decreased.
 *
 * @return Returns the updated reference count or -1 if an error occurred.
 */
int tcbuffer_unref(TcBuffer* buf);

/**
 * @brief Maps the buffer's memory to the application's address space.
 *
 * This function uses the mmap system call to map the device buffer
 * associated with the TcBuffer to the application's virtual address space,
 * allowing direct access to the buffer's data.
 *
 * @param[in] buf A pointer to the TcBuffer which contains the information needed for mapping,
 *            including the file descriptor and memory offset.
 * @return Returns 0 if successful, or -1 if an error occurred.
 */
int tcbuffer_mmap(TcBuffer* buf);

/**
 * @brief Unmaps the previously mapped buffer from the application's address space.
 *
 * This function unmaps the memory that was mapped by tcbuffer_mmap(). It should be called
 * when the application is done with the buffer to release the mapped memory and prevent memory leaks.
 *
 * @param[in] buf A pointer to the TcBuffer which contains the mapped memory to be unmapped.
 *            The buffer should have been previously mapped with tcbuffer_mmap().
 * @note It is the responsibility of the caller to ensure that this function is called
 *       after the buffer is no longer needed, and that the buffer was previously mapped.
 *       Failing to unmap a mapped buffer can lead to memory leaks.
 * @return Returns 0 if successful, or -1 if an error occurred.
 */
int tcbuffer_unmap(const TcBuffer* buf);

/**
 * @brief Locks the buffer for exclusive access.
 *
 * This function attempts to lock a buffer to prevent concurrent access to its contents.
 * It is useful in multi-threaded scenarios where thread safety is a concern. The lock operation
 * ensures that only one thread can access the buffer's contents at a time.
 *
 * @param[in] buf A pointer to the TcBuffer that needs to be locked.
 *
 * @return Returns 0 if the lock was successful, or a negative error code on failure.
 */
int tcbuffer_lock(const TcBuffer* buf);

/**
 * @brief Unlocks the buffer, allowing other processes or threads to access the buffer.
 *
 * This function releases a previously acquired lock on a buffer, enabling other threads to
 * lock and modify the buffer. It is crucial to call this function after finishing any operations
 * that required exclusive access to the buffer to prevent deadlocks or resource starvation in
 * a multi-threaded environment.
 *
 * @param[in] buf A pointer to the TcBuffer to be unlocked.
 *
 * @return Returns 0 if the unlock was successful, or a negative error code on failure.
 */
int tcbuffer_unlock(const TcBuffer* buf);

/**
 * @brief Prints detailed information about a TcBuffer.
 *
 * This function outputs all relevant details about the specified TcBuffer,
 * including its memory type, dimensions, format, and metadata. Each plane's
 * data such as width, height, stride, sizeimage, and physical address are also
 * displayed. This can be useful for debugging purposes or verifying buffer
 * configurations.
 *
 * @param buf A pointer to the TcBuffer to be inspected.
 */
void tcbuffer_print_info(const TcBuffer* buf);

#ifdef __cplusplus
}
#endif

#endif