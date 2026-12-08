#define CELP_PROFILE
#include "../celp.h"

celp_ll(celp_i32);
typedef celp_ll_t(celp_i32) ll_t;

int celp_profile_ll(const celp_usize iterations)
{
    CELP_PROFILE_CREATE(ll, NULL);
    CELP_PROFILE_CREATE(ll_add, CELP_PROFILE_PARENT(ll));
    CELP_PROFILE_CREATE(ll_free, CELP_PROFILE_PARENT(ll));

    ll_t ll;
    celp_ll_init(&ll);
    celp_u32 i = 0;
    CELP_PROFILE_START(ll);
    {
        CELP_PROFILE_START(ll_add);
        {
            while (i < iterations) {
                celp_ll_add(&ll, i);
                i++;
            }
        }
        CELP_PROFILE_END(ll_add);
        CELP_PROFILE_TIME_SET(ll_add, elapsed,
                              CELP_TIME_TO_S(CELP_PROFILE_ELAPSED(ll_add)),
                              CELP_PROFILE_TIME_S);

        CELP_PROFILE_START(ll_free);
        {
            celp_ll_free(&ll);
        }
        CELP_PROFILE_END(ll_free);
        CELP_PROFILE_TIME_SET(ll_free, elapsed,
                              CELP_TIME_TO_S(CELP_PROFILE_ELAPSED(ll_free)),
                              CELP_PROFILE_TIME_S);
    }
    CELP_PROFILE_END(ll);

    CELP_PROFILE_TIME_SET(ll, elapsed,
                          CELP_TIME_TO_S(CELP_PROFILE_ELAPSED(ll)),
                          CELP_PROFILE_TIME_S);

    CELP_PROFILE_REPORT(ll);

    CELP_PROFILE_FREE(ll);
    return 0;
}
