#ifndef DOPUS_REMEMBER_POOL_H
#define DOPUS_REMEMBER_POOL_H

#include <exec/types.h>

/* A remember key owns one pool for each set of allocation flags in use. */
struct RememberPool
{
	struct RememberPool *next;
	APTR handle;
	ULONG flags;
};

struct RememberEntry
{
	struct RememberPool *pool;
	ULONG size;
};

#endif
