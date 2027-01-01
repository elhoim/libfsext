/*
 * Tools mount FUSE functions test program
 *
 * Copyright (C) 2010-2026, Joachim Metz <joachim.metz@gmail.com>
 *
 * Refer to AUTHORS for acknowledgements.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include <common.h>
#include <file_stream.h>
#include <memory.h>
#include <narrow_string.h>
#include <system_string.h>
#include <types.h>

#if defined( HAVE_ERRNO_H )
#include <errno.h>
#endif

#if defined( HAVE_FCNTL_H ) || defined( WINAPI )
#include <fcntl.h>
#endif

#if defined( HAVE_STDIO_H )
#include <stdio.h>
#endif

#if defined( HAVE_STDLIB_H ) || defined( WINAPI )
#include <stdlib.h>
#endif

#include "fsext_test_libcerror.h"
#include "fsext_test_libfsext.h"
#include "fsext_test_macros.h"
#include "fsext_test_memory.h"
#include "fsext_test_rwlock.h"
#include "fsext_test_tools_image.h"
#include "fsext_test_unused.h"

#include "../libfsext/libfsext_file_entry.h"
#include "../fsexttools/mount_fuse.h"
#include "../fsexttools/mount_handle.h"

/* The FUSE functions are only tested with libfuse on platforms with POSIX stat values
 */
#if ( defined( HAVE_LIBFUSE ) || defined( HAVE_LIBFUSE3 ) ) && !defined( __APPLE__ ) && !defined( __CYGWIN__ ) && !defined( WINAPI )
#define HAVE_FSEXT_TEST_MOUNT_FUSE	1
#endif

#if !defined( ENODATA )
#define ENODATA ENOATTR
#endif

#define FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME	"fsext_test_tools_mount_fuse.tmp"

/* The mount handle used by the FUSE functions
 */
mount_handle_t *fsextmount_mount_handle = NULL;

#if defined( HAVE_FSEXT_TEST_MOUNT_FUSE )

/* The number of entries passed to the filler function
 */
int fsext_test_tools_mount_fuse_number_of_entries = 0;

/* The number of entries the filler function accepts before it reports that the buffer is full
 */
int fsext_test_tools_mount_fuse_maximum_number_of_entries = 64;

/* The stat information of the last entry named file1
 */
mount_fuse_stat_t fsext_test_tools_mount_fuse_file1_stat_info;

/* Filler function for reading a directory
 * Returns 0 if successful or 1 if the buffer is full
 */
#if defined( HAVE_LIBFUSE3 )
int fsext_test_tools_mount_fuse_filler(
     void *buffer FSEXT_TEST_ATTRIBUTE_UNUSED,
     const char *name,
     const struct stat *stat_info,
     off_t offset FSEXT_TEST_ATTRIBUTE_UNUSED,
     enum fuse_fill_dir_flags flags FSEXT_TEST_ATTRIBUTE_UNUSED )
#else
int fsext_test_tools_mount_fuse_filler(
     void *buffer FSEXT_TEST_ATTRIBUTE_UNUSED,
     const char *name,
     const struct stat *stat_info,
     off_t offset FSEXT_TEST_ATTRIBUTE_UNUSED )
#endif
{
	FSEXT_TEST_UNREFERENCED_PARAMETER( buffer )
	FSEXT_TEST_UNREFERENCED_PARAMETER( offset )
#if defined( HAVE_LIBFUSE3 )
	FSEXT_TEST_UNREFERENCED_PARAMETER( flags )
#endif

	if( fsext_test_tools_mount_fuse_number_of_entries >= fsext_test_tools_mount_fuse_maximum_number_of_entries )
	{
		return( 1 );
	}
	fsext_test_tools_mount_fuse_number_of_entries++;

	if( ( narrow_string_length(
	       name ) == 5 )
	 && ( narrow_string_compare(
	       name,
	       "file1",
	       5 ) == 0 ) )
	{
		fsext_test_tools_mount_fuse_file1_stat_info = *stat_info;
	}
	return( 0 );
}

/* Writes the synthetic ext4 image to a file, with a creation time for every inode
 * Returns 1 if successful or -1 on error
 */
int fsext_test_tools_mount_fuse_write_image_file(
     const char *filename )
{
	FILE *file_stream   = NULL;
	uint8_t *image_data = NULL;
	size_t write_count  = 0;
	int inode_index     = 0;

	image_data = fsext_test_tools_generate_ext4_image();

	if( image_data == NULL )
	{
		return( -1 );
	}
	/* The inode table starts at block 3, an inode is 256 bytes of size
	 * and an extended inode size of 28 includes the creation time
	 */
	for( inode_index = 0;
	     inode_index < 16;
	     inode_index++ )
	{
		image_data[ ( 3 * 1024 ) + ( inode_index * 256 ) + 128 ] = 28;
	}
	file_stream = file_stream_open(
	               filename,
	               FILE_STREAM_BINARY_OPEN_WRITE );

	if( file_stream != NULL )
	{
		write_count = file_stream_write(
		               file_stream,
		               image_data,
		               FSEXT_TEST_TOOLS_IMAGE_SIZE );

		if( file_stream_close(
		     file_stream ) != 0 )
		{
			write_count = 0;
		}
	}
	memory_free(
	 image_data );

	if( write_count != FSEXT_TEST_TOOLS_IMAGE_SIZE )
	{
		return( -1 );
	}
	return( 1 );
}

/* Replaces the mount handle by a new one, so that no inodes are cached
 * Returns 1 if successful or -1 on error
 */
int fsext_test_tools_mount_fuse_reopen(
     libcerror_error_t **error )
{
	if( mount_handle_close(
	     fsextmount_mount_handle,
	     error ) != 0 )
	{
		return( -1 );
	}
	if( mount_handle_free(
	     &fsextmount_mount_handle,
	     error ) != 1 )
	{
		return( -1 );
	}
	if( mount_handle_initialize(
	     &fsextmount_mount_handle,
	     error ) != 1 )
	{
		return( -1 );
	}
	return( mount_handle_open(
	         fsextmount_mount_handle,
	         _SYSTEM_STRING( FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME ),
	         error ) );
}

/* Retrieves the stat information of a path
 * Returns the result of mount_fuse_getattr
 */
int fsext_test_tools_mount_fuse_get_stat_info(
     const char *path,
     mount_fuse_stat_t *stat_info )
{
#if defined( HAVE_LIBFUSE3 )
	return( mount_fuse_getattr(
	         path,
	         stat_info,
	         NULL ) );
#else
	return( mount_fuse_getattr(
	         path,
	         stat_info ) );
#endif
}

/* Reads a directory
 * Returns the result of mount_fuse_readdir
 */
int fsext_test_tools_mount_fuse_read_directory(
     const char *path,
     fuse_fill_dir_t filler,
     struct fuse_file_info *file_info )
{
#if defined( HAVE_LIBFUSE3 )
	return( mount_fuse_readdir(
	         path,
	         NULL,
	         filler,
	         0,
	         file_info,
	         0 ) );
#else
	return( mount_fuse_readdir(
	         path,
	         NULL,
	         filler,
	         0,
	         file_info ) );
#endif
}

/* Calls mount_fuse_open
 * Returns the result of the function
 */
int fsext_test_tools_mount_fuse_call_open(
     void )
{
	struct fuse_file_info file_info;

	int result = 0;

	if( memory_set(
	     &file_info,
	     0,
	     sizeof( struct fuse_file_info ) ) == NULL )
	{
		return( -1 );
	}
	result = mount_fuse_open(
	          "/file1",
	          &file_info );

	if( result == 0 )
	{
		result = mount_fuse_release(
		          "/file1",
		          &file_info );
	}
	return( result );
}

/* Calls mount_fuse_getattr
 * Returns the result of the function
 */
int fsext_test_tools_mount_fuse_call_getattr(
     void )
{
	mount_fuse_stat_t stat_info;

	return( fsext_test_tools_mount_fuse_get_stat_info(
	         "/file1",
	         &stat_info ) );
}

/* Calls mount_fuse_listxattr
 * Returns 0 if all names were listed or the result of the function otherwise
 */
int fsext_test_tools_mount_fuse_call_listxattr(
     void )
{
	char list[ 64 ];

	int result = 0;

	result = mount_fuse_listxattr(
	          "/file1",
	          list,
	          64 );

	/* The size of the names is returned on success
	 */
	if( result > 0 )
	{
		return( 0 );
	}
	return( result );
}

/* Calls mount_fuse_readlink
 * Returns the result of the function
 */
int fsext_test_tools_mount_fuse_call_readlink(
     void )
{
	char buffer[ 64 ];

	return( mount_fuse_readlink(
	         "/link1",
	         buffer,
	         64 ) );
}

/* Calls mount_fuse_readdir
 * Returns the result of the function
 */
int fsext_test_tools_mount_fuse_call_readdir(
     void )
{
	struct fuse_file_info file_info;

	int release_result = 0;
	int result         = 0;

	if( memory_set(
	     &file_info,
	     0,
	     sizeof( struct fuse_file_info ) ) == NULL )
	{
		return( -1 );
	}
	result = mount_fuse_opendir(
	          "/",
	          &file_info );

	if( result != 0 )
	{
		return( result );
	}
	fsext_test_tools_mount_fuse_number_of_entries = 0;

	result = fsext_test_tools_mount_fuse_read_directory(
	          "/",
	          &fsext_test_tools_mount_fuse_filler,
	          &file_info );
	release_result = mount_fuse_releasedir(
	                  "/",
	                  &file_info );

	if( release_result != 0 )
	{
		return( release_result );
	}
	return( result );
}

/* Tests the mount_fuse_getattr function
 * Returns 1 if successful or 0 if not
 */
int fsext_test_tools_mount_fuse_getattr(
     void )
{
	libcerror_error_t *error = NULL;
	mount_fuse_stat_t stat_info;

	int result = 0;

	/* Initialize test
	 */
	result = fsext_test_tools_mount_fuse_write_image_file(
	          FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = mount_handle_initialize(
	          &fsextmount_mount_handle,
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = mount_handle_open(
	          fsextmount_mount_handle,
	          _SYSTEM_STRING( FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME ),
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test regular cases
	 */
	result = fsext_test_tools_mount_fuse_get_stat_info(
	          "/file1",
	          &stat_info );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	FSEXT_TEST_ASSERT_EQUAL_INT64(
	 "stat_info.st_size",
	 (int64_t) stat_info.st_size,
	 (int64_t) 16 );

	FSEXT_TEST_ASSERT_EQUAL_INT64(
	 "stat_info.st_mode",
	 (int64_t) stat_info.st_mode,
	 (int64_t) 0x81ff );

	FSEXT_TEST_ASSERT_EQUAL_INT64(
	 "stat_info.st_nlink",
	 (int64_t) stat_info.st_nlink,
	 (int64_t) 1 );

	FSEXT_TEST_ASSERT_EQUAL_INT64(
	 "stat_info.st_atime",
	 (int64_t) stat_info.st_atime,
	 (int64_t) 1700000010 );

	FSEXT_TEST_ASSERT_EQUAL_INT64(
	 "stat_info.st_ctime",
	 (int64_t) stat_info.st_ctime,
	 (int64_t) 1700000020 );

	FSEXT_TEST_ASSERT_EQUAL_INT64(
	 "stat_info.st_mtime",
	 (int64_t) stat_info.st_mtime,
	 (int64_t) 1700000030 );

	result = fsext_test_tools_mount_fuse_get_stat_info(
	          "/dir1",
	          &stat_info );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	FSEXT_TEST_ASSERT_EQUAL_INT64(
	 "stat_info.st_nlink",
	 (int64_t) stat_info.st_nlink,
	 (int64_t) 2 );

	/* Test error cases
	 */
	result = fsext_test_tools_mount_fuse_get_stat_info(
	          NULL,
	          &stat_info );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EINVAL );

	result = fsext_test_tools_mount_fuse_get_stat_info(
	          "/file1",
	          NULL );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EINVAL );

	result = fsext_test_tools_mount_fuse_get_stat_info(
	          "/bogus",
	          &stat_info );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -ENOENT );

	/* Clean up
	 */
	result = mount_handle_close(
	          fsextmount_mount_handle,
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = mount_handle_free(
	          &fsextmount_mount_handle,
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	remove(
	 FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( fsextmount_mount_handle != NULL )
	{
		mount_handle_close(
		 fsextmount_mount_handle,
		 NULL );
		mount_handle_free(
		 &fsextmount_mount_handle,
		 NULL );
	}
	remove(
	 FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME );

	return( 0 );
}

/* Tests the mount_fuse_open, mount_fuse_read and mount_fuse_release functions
 * Returns 1 if successful or 0 if not
 */
int fsext_test_tools_mount_fuse_open_read_release(
     void )
{
	struct fuse_file_info file_info;

	char buffer[ 16 ];

	libcerror_error_t *error = NULL;
	int result               = 0;

	/* Initialize test
	 */
	FSEXT_TEST_ASSERT_IS_NOT_NULL(
	 "file_info",
	 memory_set(
	  &file_info,
	  0,
	  sizeof( struct fuse_file_info ) ) );

	result = fsext_test_tools_mount_fuse_write_image_file(
	          FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = mount_handle_initialize(
	          &fsextmount_mount_handle,
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = mount_handle_open(
	          fsextmount_mount_handle,
	          _SYSTEM_STRING( FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME ),
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test regular cases
	 */
	file_info.flags = O_RDONLY;

	result = mount_fuse_open(
	          "/file1",
	          &file_info );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = mount_fuse_read(
	          "/file1",
	          buffer,
	          5,
	          6,
	          &file_info );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 5 );

	result = memory_compare(
	          buffer,
	          "ext4 ",
	          5 );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* Test error cases
	 */
	result = mount_fuse_open(
	          "/file1",
	          &file_info );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EINVAL );

	result = mount_fuse_read(
	          NULL,
	          buffer,
	          5,
	          0,
	          &file_info );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EINVAL );

	result = mount_fuse_read(
	          "/file1",
	          buffer,
	          (size_t) INT_MAX + 1,
	          0,
	          &file_info );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EINVAL );

	result = mount_fuse_read(
	          "/file1",
	          buffer,
	          5,
	          0,
	          NULL );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EINVAL );

	result = mount_fuse_read(
	          "/file1",
	          buffer,
	          5,
	          -1,
	          &file_info );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EIO );

	result = mount_fuse_release(
	          NULL,
	          &file_info );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EINVAL );

	result = mount_fuse_release(
	          "/file1",
	          NULL );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EINVAL );

	result = mount_fuse_release(
	          "/file1",
	          &file_info );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	FSEXT_TEST_ASSERT_EQUAL_UINT64(
	 "file_info.fh",
	 (uint64_t) file_info.fh,
	 (uint64_t) 0 );

	result = mount_fuse_read(
	          "/file1",
	          buffer,
	          5,
	          0,
	          &file_info );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EINVAL );

	result = mount_fuse_open(
	          NULL,
	          &file_info );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EINVAL );

	result = mount_fuse_open(
	          "/file1",
	          NULL );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EINVAL );

	result = mount_fuse_open(
	          "/bogus",
	          &file_info );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -ENOENT );

	file_info.flags = O_WRONLY;

	result = mount_fuse_open(
	          "/file1",
	          &file_info );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EACCES );

	/* Clean up
	 */
	result = mount_handle_close(
	          fsextmount_mount_handle,
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = mount_handle_free(
	          &fsextmount_mount_handle,
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	remove(
	 FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file_info.fh != 0 )
	{
		mount_fuse_release(
		 "/file1",
		 &file_info );
	}
	if( fsextmount_mount_handle != NULL )
	{
		mount_handle_close(
		 fsextmount_mount_handle,
		 NULL );
		mount_handle_free(
		 &fsextmount_mount_handle,
		 NULL );
	}
	remove(
	 FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME );

	return( 0 );
}

/* Tests the mount_fuse_getxattr and mount_fuse_listxattr functions
 * Returns 1 if successful or 0 if not
 */
int fsext_test_tools_mount_fuse_extended_attributes(
     void )
{
	char list[ 64 ];
	char value[ 16 ];

	libcerror_error_t *error = NULL;
	int result               = 0;

	/* Initialize test
	 */
	result = fsext_test_tools_mount_fuse_write_image_file(
	          FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = mount_handle_initialize(
	          &fsextmount_mount_handle,
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = mount_handle_open(
	          fsextmount_mount_handle,
	          _SYSTEM_STRING( FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME ),
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test regular cases
	 */
	result = mount_fuse_getxattr(
	          "/file1",
	          "user.inl1",
	          value,
	          16 );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 6 );

	result = memory_compare(
	          value,
	          "val123",
	          6 );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = mount_fuse_getxattr(
	          "/file1",
	          "user.ext1",
	          value,
	          16 );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 6 );

	result = memory_compare(
	          value,
	          "extval",
	          6 );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = mount_fuse_getxattr(
	          "/file1",
	          "user.ext1",
	          NULL,
	          0 );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 6 );

	result = mount_fuse_getxattr(
	          "/file1",
	          "user.none",
	          value,
	          16 );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -ENODATA );

	/* Use a new mount handle so that no inodes are cached
	 */
	result = fsext_test_tools_mount_fuse_reopen(
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = mount_fuse_listxattr(
	          "/file1",
	          NULL,
	          0 );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 20 );

	/* Use a new mount handle so that no inodes are cached
	 */
	result = fsext_test_tools_mount_fuse_reopen(
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = mount_fuse_listxattr(
	          "/file1",
	          list,
	          64 );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 20 );

	result = memory_compare(
	          list,
	          "user.",
	          5 );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = memory_compare(
	          &( list[ 10 ] ),
	          "user.",
	          5 );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* Test error cases
	 */
	result = mount_fuse_getxattr(
	          NULL,
	          "user.inl1",
	          value,
	          16 );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EINVAL );

	result = mount_fuse_getxattr(
	          "/file1",
	          NULL,
	          value,
	          16 );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EINVAL );

	result = mount_fuse_getxattr(
	          "/file1",
	          "user.ext1",
	          value,
	          (size_t) INT_MAX + 1 );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EINVAL );

	result = mount_fuse_getxattr(
	          "/bogus",
	          "user.inl1",
	          value,
	          16 );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -ENOENT );

	result = mount_fuse_listxattr(
	          NULL,
	          list,
	          64 );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EINVAL );

	result = mount_fuse_listxattr(
	          "/file1",
	          NULL,
	          64 );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EINVAL );

	result = mount_fuse_listxattr(
	          "/file1",
	          list,
	          (size_t) INT_MAX + 1 );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EINVAL );

	result = mount_fuse_listxattr(
	          "/bogus",
	          list,
	          64 );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -ENOENT );

	/* Use a new mount handle so that no inodes are cached
	 */
	result = fsext_test_tools_mount_fuse_reopen(
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = mount_fuse_listxattr(
	          "/file1",
	          list,
	          10 );

	/* The list is too small to contain all the names
	 */
	FSEXT_TEST_ASSERT_LESS_THAN_INT(
	 "result",
	 result,
	 0 );

	/* Clean up
	 */
	result = mount_handle_close(
	          fsextmount_mount_handle,
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = mount_handle_free(
	          &fsextmount_mount_handle,
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	remove(
	 FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( fsextmount_mount_handle != NULL )
	{
		mount_handle_close(
		 fsextmount_mount_handle,
		 NULL );
		mount_handle_free(
		 &fsextmount_mount_handle,
		 NULL );
	}
	remove(
	 FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME );

	return( 0 );
}

/* Tests the mount_fuse_readlink function
 * Returns 1 if successful or 0 if not
 */
int fsext_test_tools_mount_fuse_readlink(
     void )
{
	char buffer[ 64 ];

	libcerror_error_t *error = NULL;
	int result               = 0;

	/* Initialize test
	 */
	result = fsext_test_tools_mount_fuse_write_image_file(
	          FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = mount_handle_initialize(
	          &fsextmount_mount_handle,
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = mount_handle_open(
	          fsextmount_mount_handle,
	          _SYSTEM_STRING( FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME ),
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test regular cases
	 */
	result = mount_fuse_readlink(
	          "/link1",
	          buffer,
	          64 );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = narrow_string_compare(
	          buffer,
	          "/file1",
	          7 );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* Test error cases
	 */
	result = mount_fuse_readlink(
	          NULL,
	          buffer,
	          64 );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EINVAL );

	result = mount_fuse_readlink(
	          "/link1",
	          NULL,
	          64 );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EIO );

	/* Test a buffer that is too small
	 */
	result = mount_fuse_readlink(
	          "/link1",
	          buffer,
	          3 );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EIO );

	result = mount_fuse_readlink(
	          "/bogus",
	          buffer,
	          64 );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -ENOENT );

	/* Clean up
	 */
	result = mount_handle_close(
	          fsextmount_mount_handle,
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = mount_handle_free(
	          &fsextmount_mount_handle,
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	remove(
	 FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( fsextmount_mount_handle != NULL )
	{
		mount_handle_close(
		 fsextmount_mount_handle,
		 NULL );
		mount_handle_free(
		 &fsextmount_mount_handle,
		 NULL );
	}
	remove(
	 FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME );

	return( 0 );
}

/* Tests the mount_fuse_opendir, mount_fuse_readdir and mount_fuse_releasedir functions
 * Returns 1 if successful or 0 if not
 */
int fsext_test_tools_mount_fuse_directory(
     void )
{
	struct fuse_file_info file_info;

	libcerror_error_t *error      = NULL;
	int maximum_number_of_entries = 0;
	int result                    = 0;

	/* Initialize test
	 */
	FSEXT_TEST_ASSERT_IS_NOT_NULL(
	 "file_info",
	 memory_set(
	  &file_info,
	  0,
	  sizeof( struct fuse_file_info ) ) );

	result = fsext_test_tools_mount_fuse_write_image_file(
	          FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = mount_handle_initialize(
	          &fsextmount_mount_handle,
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = mount_handle_open(
	          fsextmount_mount_handle,
	          _SYSTEM_STRING( FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME ),
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test regular cases
	 */
	file_info.flags = O_RDONLY;

	result = mount_fuse_opendir(
	          "/",
	          &file_info );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	fsext_test_tools_mount_fuse_number_of_entries = 0;

	result = fsext_test_tools_mount_fuse_read_directory(
	          "/",
	          &fsext_test_tools_mount_fuse_filler,
	          &file_info );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* The entries are ".", ".." and the 9 entries of the root directory
	 */
	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "number_of_entries",
	 fsext_test_tools_mount_fuse_number_of_entries,
	 11 );

	FSEXT_TEST_ASSERT_EQUAL_INT64(
	 "st_size",
	 (int64_t) fsext_test_tools_mount_fuse_file1_stat_info.st_size,
	 (int64_t) 16 );

	/* Test error cases
	 */
	result = mount_fuse_opendir(
	          "/",
	          &file_info );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EINVAL );

	result = fsext_test_tools_mount_fuse_read_directory(
	          NULL,
	          &fsext_test_tools_mount_fuse_filler,
	          &file_info );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EINVAL );

	result = fsext_test_tools_mount_fuse_read_directory(
	          "/",
	          &fsext_test_tools_mount_fuse_filler,
	          NULL );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EINVAL );

	result = fsext_test_tools_mount_fuse_read_directory(
	          "/",
	          NULL,
	          &file_info );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EIO );

	/* Test a filler that is full at ".", ".." and the first entry
	 */
	for( maximum_number_of_entries = 0;
	     maximum_number_of_entries < 3;
	     maximum_number_of_entries++ )
	{
		fsext_test_tools_mount_fuse_maximum_number_of_entries = maximum_number_of_entries;
		fsext_test_tools_mount_fuse_number_of_entries         = 0;

		result = fsext_test_tools_mount_fuse_read_directory(
		          "/",
		          &fsext_test_tools_mount_fuse_filler,
		          &file_info );

		FSEXT_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -EIO );

		FSEXT_TEST_ASSERT_EQUAL_INT(
		 "number_of_entries",
		 fsext_test_tools_mount_fuse_number_of_entries,
		 maximum_number_of_entries );
	}
	fsext_test_tools_mount_fuse_maximum_number_of_entries = 64;

	result = mount_fuse_releasedir(
	          NULL,
	          &file_info );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EINVAL );

	result = mount_fuse_releasedir(
	          "/",
	          NULL );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EINVAL );

	result = mount_fuse_releasedir(
	          "/",
	          &file_info );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = fsext_test_tools_mount_fuse_read_directory(
	          "/",
	          &fsext_test_tools_mount_fuse_filler,
	          &file_info );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EINVAL );

	result = mount_fuse_opendir(
	          NULL,
	          &file_info );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EINVAL );

	result = mount_fuse_opendir(
	          "/",
	          NULL );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EINVAL );

	result = mount_fuse_opendir(
	          "/bogus",
	          &file_info );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -ENOENT );

	/* Clean up
	 */
	result = mount_handle_close(
	          fsextmount_mount_handle,
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = mount_handle_free(
	          &fsextmount_mount_handle,
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	remove(
	 FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME );

	return( 1 );

on_error:
	fsext_test_tools_mount_fuse_maximum_number_of_entries = 64;

	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file_info.fh != 0 )
	{
		mount_fuse_releasedir(
		 "/",
		 &file_info );
	}
	if( fsextmount_mount_handle != NULL )
	{
		mount_handle_close(
		 fsextmount_mount_handle,
		 NULL );
		mount_handle_free(
		 &fsextmount_mount_handle,
		 NULL );
	}
	remove(
	 FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME );

	return( 0 );
}

/* Tests the mount_fuse_set_stat_info and mount_fuse_filldir functions with invalid arguments
 * Returns 1 if successful or 0 if not
 */
int fsext_test_tools_mount_fuse_stat_info(
     void )
{
	libcerror_error_t *error = NULL;
	mount_fuse_stat_t stat_info;

	int result = 0;

	/* Initialize test
	 */
	result = fsext_test_tools_mount_fuse_write_image_file(
	          FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = mount_handle_initialize(
	          &fsextmount_mount_handle,
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = mount_handle_open(
	          fsextmount_mount_handle,
	          _SYSTEM_STRING( FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME ),
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test error cases
	 */
	result = mount_fuse_set_stat_info(
	          NULL,
	          16,
	          0x81ff,
	          0,
	          0,
	          0,
	          0,
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	libcerror_error_free(
	 &error );

	result = mount_fuse_set_stat_info(
	          &stat_info,
	          (size64_t) UINT64_MAX,
	          0x81ff,
	          0,
	          0,
	          0,
	          0,
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	libcerror_error_free(
	 &error );

	result = mount_fuse_filldir(
	          NULL,
	          NULL,
	          ".",
	          &stat_info,
	          NULL,
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	libcerror_error_free(
	 &error );

	/* Clean up
	 */
	result = mount_handle_close(
	          fsextmount_mount_handle,
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = mount_handle_free(
	          &fsextmount_mount_handle,
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	remove(
	 FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( fsextmount_mount_handle != NULL )
	{
		mount_handle_close(
		 fsextmount_mount_handle,
		 NULL );
		mount_handle_free(
		 &fsextmount_mount_handle,
		 NULL );
	}
	remove(
	 FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME );

	return( 0 );
}

#if defined( HAVE_FSEXT_TEST_RWLOCK )

/* Tests the FUSE functions with a failing read/write lock
 * Returns 1 if successful or 0 if not
 */
int fsext_test_tools_mount_fuse_lock_failures(
     void )
{
	int (*functions[ 5 ])(void) = {
		&fsext_test_tools_mount_fuse_call_open,
		&fsext_test_tools_mount_fuse_call_getattr,
		&fsext_test_tools_mount_fuse_call_listxattr,
		&fsext_test_tools_mount_fuse_call_readlink,
		&fsext_test_tools_mount_fuse_call_readdir };

	int *attempts_before_fail[ 3 ] = {
		&fsext_test_pthread_rwlock_rdlock_attempts_before_fail,
		&fsext_test_pthread_rwlock_wrlock_attempts_before_fail,
		&fsext_test_pthread_rwlock_unlock_attempts_before_fail };

	libcerror_error_t *error = NULL;
	int function_index       = 0;
	int counter_index        = 0;
	int number_of_failures   = 0;
	int result               = 0;
	int test_number          = 0;

	/* Initialize test
	 */
	result = fsext_test_tools_mount_fuse_write_image_file(
	          FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = mount_handle_initialize(
	          &fsextmount_mount_handle,
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = mount_handle_open(
	          fsextmount_mount_handle,
	          _SYSTEM_STRING( FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME ),
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test error cases
	 */
	for( function_index = 0;
	     function_index < 5;
	     function_index++ )
	{
		number_of_failures = 0;

		for( counter_index = 0;
		     counter_index < 3;
		     counter_index++ )
		{
			for( test_number = 0;
			     test_number < 256;
			     test_number++ )
			{
				*( attempts_before_fail[ counter_index ] ) = test_number;

				result = functions[ function_index ]();

				if( *( attempts_before_fail[ counter_index ] ) != -1 )
				{
					*( attempts_before_fail[ counter_index ] ) = -1;

					FSEXT_TEST_ASSERT_EQUAL_INT(
					 "result",
					 result,
					 0 );

					break;
				}
				FSEXT_TEST_ASSERT_LESS_THAN_INT(
				 "result",
				 result,
				 0 );

				number_of_failures++;
			}
		}
		FSEXT_TEST_ASSERT_GREATER_THAN_INT(
		 "number_of_failures",
		 number_of_failures,
		 0 );
	}
	/* Clean up
	 */
	result = mount_handle_close(
	          fsextmount_mount_handle,
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = mount_handle_free(
	          &fsextmount_mount_handle,
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	remove(
	 FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME );

	return( 1 );

on_error:
	fsext_test_pthread_rwlock_rdlock_attempts_before_fail = -1;
	fsext_test_pthread_rwlock_wrlock_attempts_before_fail = -1;
	fsext_test_pthread_rwlock_unlock_attempts_before_fail = -1;

	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( fsextmount_mount_handle != NULL )
	{
		mount_handle_close(
		 fsextmount_mount_handle,
		 NULL );
		mount_handle_free(
		 &fsextmount_mount_handle,
		 NULL );
	}
	remove(
	 FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME );

	return( 0 );
}

#endif /* defined( HAVE_FSEXT_TEST_RWLOCK ) */

#if defined( HAVE_FSEXT_TEST_MEMORY )

/* Tests the FUSE functions with a failing malloc
 * Returns 1 if successful or 0 if not
 */
int fsext_test_tools_mount_fuse_malloc_failures(
     void )
{
	void *memory = NULL;
	int (*functions[ 5 ])(void) = {
		&fsext_test_tools_mount_fuse_call_open,
		&fsext_test_tools_mount_fuse_call_getattr,
		&fsext_test_tools_mount_fuse_call_listxattr,
		&fsext_test_tools_mount_fuse_call_readlink,
		&fsext_test_tools_mount_fuse_call_readdir };

	libcerror_error_t *error = NULL;
	int function_index       = 0;
	int number_of_failures   = 0;
	int result               = 0;
	int test_number          = 0;

	/* The failing memory functions are not available when run with for example valgrind
	 */
	fsext_test_malloc_attempts_before_fail = 0;

	memory = memory_allocate(
	          1 );

	if( fsext_test_malloc_attempts_before_fail != -1 )
	{
		fsext_test_malloc_attempts_before_fail = -1;

		memory_free(
		 memory );

		return( 1 );
	}
	memory_free(
	 memory );

	/* Initialize test
	 */
	result = fsext_test_tools_mount_fuse_write_image_file(
	          FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = mount_handle_initialize(
	          &fsextmount_mount_handle,
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = mount_handle_open(
	          fsextmount_mount_handle,
	          _SYSTEM_STRING( FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME ),
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test error cases
	 */
	for( function_index = 0;
	     function_index < 5;
	     function_index++ )
	{
		number_of_failures = 0;

		for( test_number = 0;
		     test_number < 256;
		     test_number++ )
		{
			/* A failing malloc sets errno
			 */
			errno = ENOMEM;

			fsext_test_malloc_attempts_before_fail = test_number;

			result = functions[ function_index ]();

			if( fsext_test_malloc_attempts_before_fail != -1 )
			{
				fsext_test_malloc_attempts_before_fail = -1;

				FSEXT_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 0 );

				break;
			}
			FSEXT_TEST_ASSERT_NOT_EQUAL_INT(
			 "result",
			 result,
			 0 );

			number_of_failures++;
		}
		FSEXT_TEST_ASSERT_GREATER_THAN_INT(
		 "number_of_failures",
		 number_of_failures,
		 0 );
	}
	/* Clean up
	 */
	result = mount_handle_close(
	          fsextmount_mount_handle,
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = mount_handle_free(
	          &fsextmount_mount_handle,
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	remove(
	 FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME );

	return( 1 );

on_error:
	fsext_test_malloc_attempts_before_fail = -1;

	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( fsextmount_mount_handle != NULL )
	{
		mount_handle_close(
		 fsextmount_mount_handle,
		 NULL );
		mount_handle_free(
		 &fsextmount_mount_handle,
		 NULL );
	}
	remove(
	 FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME );

	return( 0 );
}

#endif /* defined( HAVE_FSEXT_TEST_MEMORY ) */

/* Tests the mount_fuse_destroy function
 * Returns 1 if successful or 0 if not
 */
int fsext_test_tools_mount_fuse_destroy(
     void )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	/* Initialize test
	 */
	result = fsext_test_tools_mount_fuse_write_image_file(
	          FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = mount_handle_initialize(
	          &fsextmount_mount_handle,
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = mount_handle_open(
	          fsextmount_mount_handle,
	          _SYSTEM_STRING( FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME ),
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test regular cases
	 */
	mount_fuse_destroy(
	 NULL );

	FSEXT_TEST_ASSERT_IS_NULL(
	 "fsextmount_mount_handle",
	 fsextmount_mount_handle );

	/* Test without a mount handle
	 */
	mount_fuse_destroy(
	 NULL );

	remove(
	 FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( fsextmount_mount_handle != NULL )
	{
		mount_handle_close(
		 fsextmount_mount_handle,
		 NULL );
		mount_handle_free(
		 &fsextmount_mount_handle,
		 NULL );
	}
	remove(
	 FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME );

	return( 0 );
}

#endif /* defined( HAVE_FSEXT_TEST_MOUNT_FUSE ) */

#if defined( HAVE_FSEXT_TEST_MOUNT_FUSE ) && defined( HAVE_FSEXT_TEST_RWLOCK )

/* Calls mount_fuse_getxattr
 * Returns 0 if the value was read or the result of the function otherwise
 */
int fsext_test_tools_mount_fuse_call_getxattr(
     void )
{
	char value[ 16 ];

	int result = 0;

	result = mount_fuse_getxattr(
	          "/file1",
	          "user.ext1",
	          value,
	          16 );

	/* The size of the value is returned on success
	 */
	if( result > 0 )
	{
		return( 0 );
	}
	return( result );
}

#endif

#if defined( HAVE_FSEXT_TEST_MOUNT_FUSE ) && defined( HAVE_FSEXT_TEST_RWLOCK )

/* Tests the FUSE functions with a failing free of file entries and extended attributes
 * Returns 1 if successful or 0 if not
 */
int fsext_test_tools_mount_fuse_free_failures(
     void )
{
	int (*functions[ 6 ])(void) = {
		&fsext_test_tools_mount_fuse_call_open,
		&fsext_test_tools_mount_fuse_call_getattr,
		&fsext_test_tools_mount_fuse_call_getxattr,
		&fsext_test_tools_mount_fuse_call_listxattr,
		&fsext_test_tools_mount_fuse_call_readlink,
		&fsext_test_tools_mount_fuse_call_readdir };

	libcerror_error_t *error = NULL;
	int result               = 0;
	int function_index       = 0;
	int test_number          = 0;

	result = fsext_test_tools_mount_fuse_write_image_file(
	          FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = mount_handle_initialize(
	          &fsextmount_mount_handle,
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = mount_handle_open(
	          fsextmount_mount_handle,
	          _SYSTEM_STRING( FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME ),
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test every destruction of a read/write lock failing, which makes freeing
	 * a file entry or an extended attribute fail
	 */
	for( function_index = 0;
	     function_index < 6;
	     function_index++ )
	{
		for( test_number = 0;
		     test_number < 64;
		     test_number++ )
		{
			fsext_test_pthread_rwlock_destroy_attempts_before_fail = test_number;

			result = functions[ function_index ]();

			if( fsext_test_pthread_rwlock_destroy_attempts_before_fail != -1 )
			{
				fsext_test_pthread_rwlock_destroy_attempts_before_fail = -1;

				FSEXT_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 0 );

				break;
			}
			FSEXT_TEST_ASSERT_LESS_THAN_INT(
			 "result",
			 result,
			 0 );
		}
		FSEXT_TEST_ASSERT_GREATER_THAN_INT(
		 "test_number",
		 test_number,
		 0 );
	}
	/* Test retrieving an extended attribute with a failing lock of the volume
	 * and of the file entry
	 */
	fsext_test_pthread_rwlock_wrlock_attempts_before_fail = 0;

	result = fsext_test_tools_mount_fuse_call_getxattr();

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -ENOENT );

	fsext_test_pthread_rwlock_wrlock_attempts_before_fail = 1;

	result = fsext_test_tools_mount_fuse_call_getxattr();

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -EIO );

	/* Clean up
	 */
	result = mount_handle_close(
	          fsextmount_mount_handle,
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = mount_handle_free(
	          &fsextmount_mount_handle,
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	remove(
	 FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME );

	return( 1 );

on_error:
	fsext_test_pthread_rwlock_wrlock_attempts_before_fail  = -1;
	fsext_test_pthread_rwlock_destroy_attempts_before_fail = -1;

	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( fsextmount_mount_handle != NULL )
	{
		mount_handle_close(
		 fsextmount_mount_handle,
		 NULL );
		mount_handle_free(
		 &fsextmount_mount_handle,
		 NULL );
	}
	remove(
	 FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME );

	return( 0 );
}

#endif /* defined( HAVE_FSEXT_TEST_MOUNT_FUSE ) && defined( HAVE_FSEXT_TEST_RWLOCK ) */

#if defined( HAVE_FSEXT_TEST_MOUNT_FUSE ) && defined( HAVE_FSEXT_TEST_MEMORY ) && defined( OPTIMIZATION_DISABLED )

/* Tests the mount_fuse_getattr and mount_fuse_readdir functions with a failing memset
 * Returns 1 if successful or 0 if not
 */
int fsext_test_tools_mount_fuse_memset_failures(
     void )
{
	int (*functions[ 2 ])(void) = {
		&fsext_test_tools_mount_fuse_call_getattr,
		&fsext_test_tools_mount_fuse_call_readdir };

	libcerror_error_t *error = NULL;
	int function_index       = 0;
	int number_of_failures   = 0;
	int result               = 0;
	int test_number          = 0;

	result = fsext_test_tools_mount_fuse_write_image_file(
	          FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = mount_handle_initialize(
	          &fsextmount_mount_handle,
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = mount_handle_open(
	          fsextmount_mount_handle,
	          _SYSTEM_STRING( FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME ),
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test every memset of getattr and readdir failing
	 */
	for( function_index = 0;
	     function_index < 2;
	     function_index++ )
	{
		number_of_failures = 0;

		for( test_number = 0;
		     test_number < 64;
		     test_number++ )
		{
			/* A failing memset does not have to set errno
			 */
			errno = ENOMEM;

			fsext_test_memset_attempts_before_fail = test_number;

			result = functions[ function_index ]();

			if( fsext_test_memset_attempts_before_fail != -1 )
			{
				fsext_test_memset_attempts_before_fail = -1;

				FSEXT_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 0 );

				break;
			}
			FSEXT_TEST_ASSERT_NOT_EQUAL_INT(
			 "result",
			 result,
			 0 );

			number_of_failures++;
		}
		FSEXT_TEST_ASSERT_GREATER_THAN_INT(
		 "number_of_failures",
		 number_of_failures,
		 0 );
	}
	result = mount_handle_close(
	          fsextmount_mount_handle,
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = mount_handle_free(
	          &fsextmount_mount_handle,
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	remove(
	 FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME );

	return( 1 );

on_error:
	fsext_test_memset_attempts_before_fail = -1;

	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( fsextmount_mount_handle != NULL )
	{
		mount_handle_close(
		 fsextmount_mount_handle,
		 NULL );
		mount_handle_free(
		 &fsextmount_mount_handle,
		 NULL );
	}
	remove(
	 FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME );

	return( 0 );
}

#endif /* defined( HAVE_FSEXT_TEST_MOUNT_FUSE ) && defined( HAVE_FSEXT_TEST_MEMORY ) && defined( OPTIMIZATION_DISABLED ) */

#if defined( HAVE_FSEXT_TEST_MOUNT_FUSE ) && defined( __GNUC__ ) && !defined( LIBFSEXT_DLL_IMPORT )

/* Tests the mount_fuse_filldir function with a file size that exceeds the maximum offset
 * Returns 1 if successful or 0 if not
 */
int fsext_test_tools_mount_fuse_size_out_of_bounds(
     void )
{
	mount_fuse_stat_t stat_info;

	libcerror_error_t *error                            = NULL;
	libfsext_internal_file_entry_t *internal_file_entry = NULL;
	mount_file_entry_t *file_entry                      = NULL;
	int result                                          = 0;

	result = fsext_test_tools_mount_fuse_write_image_file(
	          FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = mount_handle_initialize(
	          &fsextmount_mount_handle,
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = mount_handle_open(
	          fsextmount_mount_handle,
	          _SYSTEM_STRING( FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME ),
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = mount_handle_get_file_entry_by_path(
	          fsextmount_mount_handle,
	          "/file1",
	          &file_entry,
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test a file entry with a size that exceeds the maximum offset
	 */
	internal_file_entry            = (libfsext_internal_file_entry_t *) file_entry->fsext_file_entry;
	internal_file_entry->data_size = (size64_t) UINT64_MAX;

	result = mount_fuse_filldir(
	          NULL,
	          &fsext_test_tools_mount_fuse_filler,
	          "file1",
	          &stat_info,
	          file_entry,
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	FSEXT_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = mount_file_entry_free(
	          &file_entry,
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = mount_handle_close(
	          fsextmount_mount_handle,
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = mount_handle_free(
	          &fsextmount_mount_handle,
	          &error );

	FSEXT_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	remove(
	 FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file_entry != NULL )
	{
		mount_file_entry_free(
		 &file_entry,
		 NULL );
	}
	if( fsextmount_mount_handle != NULL )
	{
		mount_handle_close(
		 fsextmount_mount_handle,
		 NULL );
		mount_handle_free(
		 &fsextmount_mount_handle,
		 NULL );
	}
	remove(
	 FSEXT_TEST_TOOLS_MOUNT_FUSE_FILENAME );

	return( 0 );
}

#endif /* defined( HAVE_FSEXT_TEST_MOUNT_FUSE ) && defined( __GNUC__ ) && !defined( LIBFSEXT_DLL_IMPORT ) */

/* The main program
 */
#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
int wmain(
     int argc FSEXT_TEST_ATTRIBUTE_UNUSED,
     wchar_t * const argv[] FSEXT_TEST_ATTRIBUTE_UNUSED )
#else
int main(
     int argc FSEXT_TEST_ATTRIBUTE_UNUSED,
     char * const argv[] FSEXT_TEST_ATTRIBUTE_UNUSED )
#endif
{
	FSEXT_TEST_UNREFERENCED_PARAMETER( argc )
	FSEXT_TEST_UNREFERENCED_PARAMETER( argv )

#if defined( HAVE_FSEXT_TEST_MOUNT_FUSE )

	FSEXT_TEST_RUN(
	 "mount_fuse_getattr",
	 fsext_test_tools_mount_fuse_getattr );

	FSEXT_TEST_RUN(
	 "mount_fuse_open_read_release",
	 fsext_test_tools_mount_fuse_open_read_release );

	FSEXT_TEST_RUN(
	 "mount_fuse_extended_attributes",
	 fsext_test_tools_mount_fuse_extended_attributes );

	FSEXT_TEST_RUN(
	 "mount_fuse_readlink",
	 fsext_test_tools_mount_fuse_readlink );

	FSEXT_TEST_RUN(
	 "mount_fuse_directory",
	 fsext_test_tools_mount_fuse_directory );

	FSEXT_TEST_RUN(
	 "mount_fuse_stat_info",
	 fsext_test_tools_mount_fuse_stat_info );

#if defined( HAVE_FSEXT_TEST_RWLOCK )

	FSEXT_TEST_RUN(
	 "mount_fuse_lock_failures",
	 fsext_test_tools_mount_fuse_lock_failures );

#endif

#if defined( HAVE_FSEXT_TEST_MEMORY )

	FSEXT_TEST_RUN(
	 "mount_fuse_malloc_failures",
	 fsext_test_tools_mount_fuse_malloc_failures );

#endif

	FSEXT_TEST_RUN(
	 "mount_fuse_destroy",
	 fsext_test_tools_mount_fuse_destroy );

#endif /* defined( HAVE_FSEXT_TEST_MOUNT_FUSE ) */

#if defined( HAVE_FSEXT_TEST_MOUNT_FUSE ) && defined( HAVE_FSEXT_TEST_RWLOCK )

	FSEXT_TEST_RUN(
	 "mount_fuse_free_failures",
	 fsext_test_tools_mount_fuse_free_failures );

#endif

#if defined( HAVE_FSEXT_TEST_MOUNT_FUSE ) && defined( HAVE_FSEXT_TEST_MEMORY ) && defined( OPTIMIZATION_DISABLED )

	FSEXT_TEST_RUN(
	 "mount_fuse_memset_failures",
	 fsext_test_tools_mount_fuse_memset_failures );

#endif

#if defined( HAVE_FSEXT_TEST_MOUNT_FUSE ) && defined( __GNUC__ ) && !defined( LIBFSEXT_DLL_IMPORT )

	FSEXT_TEST_RUN(
	 "mount_fuse_size_out_of_bounds",
	 fsext_test_tools_mount_fuse_size_out_of_bounds );

#endif

	return( EXIT_SUCCESS );

#if defined( HAVE_FSEXT_TEST_MOUNT_FUSE )

on_error:
	return( EXIT_FAILURE );

#endif /* defined( HAVE_FSEXT_TEST_MOUNT_FUSE ) */
}

