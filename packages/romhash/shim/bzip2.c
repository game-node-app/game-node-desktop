/* bzip2 without its use of stdio needs this function: it is called after a mistake inside the library. */
#include <stdlib.h>
void bz_internal_error(int code);
void bz_internal_error(int code) { (void)code; abort(); }
