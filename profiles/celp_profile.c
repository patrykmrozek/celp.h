#define CELP_IMPLEMENTATION
#include "../celp.h"

extern int celp_profile_malloc(const celp_usize iterations,
                               const celp_u8 block_size);
extern int celp_profile_arena(const celp_usize iterations,
                              const celp_u8 block_size);
extern int celp_profile_da(const celp_usize iterations);
extern int celp_profile_ll(const celp_usize iterations);



#define ITERATIONS 10000000
#define BLOCK_SIZE 64

int main()
{
    CELP_INFO("PROFILE ALLOC:");
    celp_profile_malloc(ITERATIONS, BLOCK_SIZE);
    celp_profile_arena(ITERATIONS, BLOCK_SIZE);

    CELP_INFO("PROFILE APPEND:");
    celp_profile_da(ITERATIONS);
    celp_profile_ll(ITERATIONS);

    return 0;
}
