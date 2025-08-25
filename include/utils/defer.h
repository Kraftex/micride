#ifndef __DEFER_H__
#define __DEFER_H__

#include "utils/macro_tricks.h"

// Idea from:
// - https://www.youtube.com/watch?v=QpAhX-gsHMs
// - https://www.reddit.com/r/C_Programming/comments/kczidx/comment/gfu1j6t/

#define defer(starting, ending)                 \
for ( int CONCAT(_,__LINE__) = (starting, 0);   \
!CONCAT(_,__LINE__);                            \
(CONCAT(_,__LINE__) = 1), ending )

#define defer_t(starting, ending)               \
int CONCAT(_,__LINE__) = 0;                     \
for ( starting;                                 \
!CONCAT(_,__LINE__);                            \
(CONCAT(_,__LINE__) = 1), ending )

#define scope(ending)                   \
for ( int CONCAT(_,__LINE__) = 0;       \
!CONCAT(_,__LINE__);                    \
(CONCAT(_,__LINE__) = 1), ending )

#endif/*__DEFER_H__*/
