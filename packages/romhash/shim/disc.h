/* The tracks of a disc, for rcheevos. The path of the disc is the `userdata` of the iterator. */
#ifndef GN_DISC_H
#define GN_DISC_H
#include "rcheevos/include/rc_hash.h"

void disc_reader(rc_hash_cdreader_t *reader);
#endif
