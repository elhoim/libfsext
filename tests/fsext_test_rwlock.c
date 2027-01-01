/*
 * Read/write lock functions for testing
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
#include <types.h>

#include "fsext_test_rwlock.h"

#if defined( HAVE_FSEXT_TEST_RWLOCK )

#if !defined( __USE_GNU )
#define __USE_GNU
#define FSEXT_TEST_DEFINITION_GNU
#endif

#include <dlfcn.h>

#if defined( FSEXT_TEST_DEFINITION_GNU )
#undef __USE_GNU
#undef FSEXT_TEST_DEFINITION_GNU
#endif

#include <errno.h>
#include <pthread.h>

static int (*fsext_test_real_pthread_rwlock_init)(pthread_rwlock_t *, const pthread_rwlockattr_t *) = NULL;
int fsext_test_pthread_rwlock_init_attempts_before_fail = -1;

/* Custom pthread_rwlock_init for testing function error cases
 * Returns 0 on success or an error code on error
 */
int pthread_rwlock_init(
     pthread_rwlock_t *read_write_lock,
     const pthread_rwlockattr_t *attributes )
{
	if( fsext_test_real_pthread_rwlock_init == NULL )
	{
		fsext_test_real_pthread_rwlock_init = dlsym(
		                                            RTLD_NEXT,
		                                            "pthread_rwlock_init" );

		if( fsext_test_real_pthread_rwlock_init == NULL )
		{
			return( EINVAL );
		}
	}
	if( fsext_test_pthread_rwlock_init_attempts_before_fail == 0 )
	{
		fsext_test_pthread_rwlock_init_attempts_before_fail = -1;

		return( EBUSY );
	}
	else if( fsext_test_pthread_rwlock_init_attempts_before_fail > 0 )
	{
		fsext_test_pthread_rwlock_init_attempts_before_fail--;
	}
	return( fsext_test_real_pthread_rwlock_init(
	         read_write_lock,
	         attributes ) );
}

static int (*fsext_test_real_pthread_rwlock_destroy)(pthread_rwlock_t *) = NULL;
int fsext_test_pthread_rwlock_destroy_attempts_before_fail = -1;

/* Custom pthread_rwlock_destroy for testing function error cases
 * Returns 0 on success or an error code on error
 */
int pthread_rwlock_destroy(
     pthread_rwlock_t *read_write_lock )
{
	if( fsext_test_real_pthread_rwlock_destroy == NULL )
	{
		fsext_test_real_pthread_rwlock_destroy = dlsym(
		                                               RTLD_NEXT,
		                                               "pthread_rwlock_destroy" );

		if( fsext_test_real_pthread_rwlock_destroy == NULL )
		{
			return( EINVAL );
		}
	}
	if( fsext_test_pthread_rwlock_destroy_attempts_before_fail == 0 )
	{
		fsext_test_pthread_rwlock_destroy_attempts_before_fail = -1;

		return( EBUSY );
	}
	else if( fsext_test_pthread_rwlock_destroy_attempts_before_fail > 0 )
	{
		fsext_test_pthread_rwlock_destroy_attempts_before_fail--;
	}
	return( fsext_test_real_pthread_rwlock_destroy(
	         read_write_lock ) );
}

static int (*fsext_test_real_pthread_rwlock_rdlock)(pthread_rwlock_t *) = NULL;
int fsext_test_pthread_rwlock_rdlock_attempts_before_fail = -1;

/* Custom pthread_rwlock_rdlock for testing function error cases
 * Returns 0 on success or an error code on error
 */
int pthread_rwlock_rdlock(
     pthread_rwlock_t *read_write_lock )
{
	if( fsext_test_real_pthread_rwlock_rdlock == NULL )
	{
		fsext_test_real_pthread_rwlock_rdlock = dlsym(
		                                              RTLD_NEXT,
		                                              "pthread_rwlock_rdlock" );

		if( fsext_test_real_pthread_rwlock_rdlock == NULL )
		{
			return( EINVAL );
		}
	}
	if( fsext_test_pthread_rwlock_rdlock_attempts_before_fail == 0 )
	{
		fsext_test_pthread_rwlock_rdlock_attempts_before_fail = -1;

		return( EBUSY );
	}
	else if( fsext_test_pthread_rwlock_rdlock_attempts_before_fail > 0 )
	{
		fsext_test_pthread_rwlock_rdlock_attempts_before_fail--;
	}
	return( fsext_test_real_pthread_rwlock_rdlock(
	         read_write_lock ) );
}

static int (*fsext_test_real_pthread_rwlock_wrlock)(pthread_rwlock_t *) = NULL;
int fsext_test_pthread_rwlock_wrlock_attempts_before_fail = -1;

/* Custom pthread_rwlock_wrlock for testing function error cases
 * Returns 0 on success or an error code on error
 */
int pthread_rwlock_wrlock(
     pthread_rwlock_t *read_write_lock )
{
	if( fsext_test_real_pthread_rwlock_wrlock == NULL )
	{
		fsext_test_real_pthread_rwlock_wrlock = dlsym(
		                                              RTLD_NEXT,
		                                              "pthread_rwlock_wrlock" );

		if( fsext_test_real_pthread_rwlock_wrlock == NULL )
		{
			return( EINVAL );
		}
	}
	if( fsext_test_pthread_rwlock_wrlock_attempts_before_fail == 0 )
	{
		fsext_test_pthread_rwlock_wrlock_attempts_before_fail = -1;

		return( EBUSY );
	}
	else if( fsext_test_pthread_rwlock_wrlock_attempts_before_fail > 0 )
	{
		fsext_test_pthread_rwlock_wrlock_attempts_before_fail--;
	}
	return( fsext_test_real_pthread_rwlock_wrlock(
	         read_write_lock ) );
}

static int (*fsext_test_real_pthread_rwlock_unlock)(pthread_rwlock_t *) = NULL;
int fsext_test_pthread_rwlock_unlock_attempts_before_fail = -1;

/* Custom pthread_rwlock_unlock for testing function error cases
 * Returns 0 on success or an error code on error
 */
int pthread_rwlock_unlock(
     pthread_rwlock_t *read_write_lock )
{
	if( fsext_test_real_pthread_rwlock_unlock == NULL )
	{
		fsext_test_real_pthread_rwlock_unlock = dlsym(
		                                              RTLD_NEXT,
		                                              "pthread_rwlock_unlock" );

		if( fsext_test_real_pthread_rwlock_unlock == NULL )
		{
			return( EINVAL );
		}
	}
	if( fsext_test_pthread_rwlock_unlock_attempts_before_fail == 0 )
	{
		fsext_test_pthread_rwlock_unlock_attempts_before_fail = -1;

		/* Release the lock so that it can be used again
		 */
		fsext_test_real_pthread_rwlock_unlock(
		 read_write_lock );

		return( EBUSY );
	}
	else if( fsext_test_pthread_rwlock_unlock_attempts_before_fail > 0 )
	{
		fsext_test_pthread_rwlock_unlock_attempts_before_fail--;
	}
	return( fsext_test_real_pthread_rwlock_unlock(
	         read_write_lock ) );
}

#endif /* defined( HAVE_FSEXT_TEST_RWLOCK ) */

