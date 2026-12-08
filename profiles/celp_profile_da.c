#define CELP_PROFILE
#include "../celp.h"

celp_da(celp_i32);
typedef celp_da_t(celp_i32) da_t;

int celp_profile_da(const celp_usize iterations)
{
    CELP_PROFILE_CREATE(da, NULL);
    CELP_PROFILE_CREATE(da_append, CELP_PROFILE_PARENT(da));
    CELP_PROFILE_CREATE(da_free, CELP_PROFILE_PARENT(da));

    da_t da;
    celp_da_init(&da);
    celp_u32 i = 0;
    CELP_PROFILE_START(da);
    {
        CELP_PROFILE_START(da_append);
        {
            while (i < iterations) {
                celp_da_append(&da, i);
                i++;
            }
        }
        CELP_PROFILE_END(da_append);
        CELP_PROFILE_TIME_SET(da_append,
                              elapsed,
                              CELP_TIME_TO_S(CELP_PROFILE_ELAPSED(da_append)),
                              CELP_PROFILE_TIME_S);

        CELP_PROFILE_START(da_free);
        {
            celp_da_free(&da);
        }
        CELP_PROFILE_END(da_free);
        CELP_PROFILE_TIME_SET(da_free,
                              elapsed,
                              CELP_TIME_TO_S(CELP_PROFILE_ELAPSED(da_free)),
                              CELP_PROFILE_TIME_S);
    }
    CELP_PROFILE_END(da);

    CELP_PROFILE_TIME_SET(da,
                          elapsed,
                          CELP_TIME_TO_S(CELP_PROFILE_ELAPSED(da)),
                          CELP_PROFILE_TIME_S);

    CELP_PROFILE_REPORT(da);

    CELP_PROFILE_FREE(da);
    return 0;
}
