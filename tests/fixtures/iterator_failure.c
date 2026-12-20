/* GNU ld test seams: one ordinary iterator construction reports allocation
 * failure; subsequent calls go directly to the real bridge. */
#include "api.h"
static int fail_array, fail_object;
void fail_next_array(void) { fail_array = 1; }
void fail_next_object(void) { fail_object = 1; }
fj_error __real_fj_array_iter_new(fj_value, fj_array_iter*);
fj_error __real_fj_object_iter_new(fj_value, fj_object_iter*);
fj_error __wrap_fj_array_iter_new(fj_value v, fj_array_iter *it) {
    if (fail_array) { fail_array = 0; return FJ_ERROR_MEMALLOC; }
    return __real_fj_array_iter_new(v, it);
}
fj_error __wrap_fj_object_iter_new(fj_value v, fj_object_iter *it) {
    if (fail_object) { fail_object = 0; return FJ_ERROR_MEMALLOC; }
    return __real_fj_object_iter_new(v, it);
}
