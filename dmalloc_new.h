#if !defined(CONFIG_DMALLOC_H)

/* (scottm): This is pretty handy for doing dmalloc debugging, since
 * you get the line number and file too! */

#if defined(WITH_DMALLOC)
#include <dmalloc.h>

#ifdef __cplusplus
#include <new>

void * operator new (std::size_t, const char *file, int line) throw(std::bad_alloc);
void * operator new[] (std::size_t, const char * file, int line) throw(std::bad_alloc);

void operator delete (void *, const char *file, const int line) throw();
void operator delete[] (void *, const char *file, const int line) throw();
void operator delete (void *, const std::nothrow_t&, const char *file, const int line) throw();
void operator delete[] (void *, const std::nothrow_t&, const char *file, const int line) throw();

// Regrettably, we need this because #defining new() causes all kinds of
// problems with header files.
#if defined(_NEW)
#undef _NEW
#endif

#define _NEW new(__FILE__,__LINE__)

/* free() preprocessor stuff conflicts with Packet::free() from the
 * dmalloc header. */
#undef free
#endif
#else
#define _NEW ::new
#endif

#define CONFIG_DMALLOC_H
#endif
