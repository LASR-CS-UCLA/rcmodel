//------------------------------------------------------------------------
// dmalloc_new.cxx
//------------------------------------------------------------------------

/*!
  \file src/dmalloc_new.cxx
  \ingroup core_func
  \brief Specialized allocator for the dmalloc package
  \author Scott Michel (The Aerospace Corporation)

This file contains the specialized implementations of operator new[], a
variant of the placement new() operator, so that the dmalloc debugging
malloc package can correctly annotate file and line number where new() was
called. This is used pairwise with the _NEW macro.
*/

#if defined(HAVE_CONFIG_H)
#include "config.h"
#endif

#if defined(WITH_DMALLOC)
#include <stdlib.h>
#include <dmalloc.h>
#include <new>

//! Regular operator new with dmalloc support
/*!
  \param size Number of bytes to allocate
  \param file The file where allocation was made
  \param line Line number where allocation was made
*/
void *
operator new(std::size_t size, const char *file, int line)
  throw(std::bad_alloc)
{
  void	       *ptr = _malloc_leap(file, line, size);

  if (ptr != NULL)
    return ptr;

  throw std::bad_alloc();
  abort();
  /*NOTREACHED*/
}

//! Array operator new with dmalloc support
/*!
  \param size Number of bytes to allocate
  \param file The file where allocation was made
  \param line Line number where allocation was made
*/
void *
operator new[](std::size_t size, const char *file, int line)
  throw(std::bad_alloc)
{
  void	       *ptr = _malloc_leap(file, line, size);

  if (ptr != NULL)
    return ptr;

  throw std::bad_alloc();
  abort();
  /*NOTREACHED*/
}

//! Default operator delete with hook to dmalloc library
/*!
  \param pnt Pointer to free

Note that this version of operator delete() ends up printing the file and
line number of this file and not where the deallocation should have been
done.
 */
void
operator delete (void *pnt)
  throw()
{
  if (pnt != NULL)
    _free_leap(__FILE__, __LINE__, pnt);
}


//! Default array operator delete with hook to dmalloc library
/*!
  \param pnt Pointer to free

Note that this version of operator delete() ends up printing the file and
line number of this file and not where the deallocation should have been
done.
 */
void
operator delete[] (void *pnt)
  throw()
{
  if (pnt != NULL)
    _free_leap(__FILE__, __LINE__, pnt);
}

//! Regular operator delete() with dmalloc library support.
/*!
  \param pnt Pointer to free
  \param file File where delete was called
  \param line Line number where delete was called
*/
void
operator delete (void *pnt, const char *file, const int line)
  throw()
{
  if (pnt != NULL)
    _free_leap(file, line, pnt);
}

//! Array operator delete() with dmalloc library support.
/*!
  \param pnt Pointer to free
  \param file File where delete was called
  \param line Line number where delete was called
*/
void
operator delete[] (void *pnt, const char *file, const int line)
  throw()
{
  if (pnt != NULL)
    _free_leap(file, line, pnt);
}

#endif
