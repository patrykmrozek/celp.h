#define CELP_ERRORS
#define CELP_TEST
#include "../celp.h"

#define STACK_SIZE 256
celp_stack(int, STACK_SIZE);
celp_stack_t(int) s;
static celp_err_t err = CELP_ERR_OK;

CELP_TEST_SETUP(stack_setup)
{
    err = CELP_ERR_OK;
    celp_stack_init(&s);
    CELP_INFO(celp_stack_fmt, celp_stack_arg(&s));
}

CELP_TESTCASE(stack_push)
{
    err = CELP_ERR_OK;
    for (int i = 0; i < STACK_SIZE-1; i++)
        celp_stack_push(&s, i, &err);

    CELP_EXPECT(CELP_OK(err));
    CELP_DEBUG(0, "sp: %d", s.sp);
    CELP_EXPECT_EQ(s.sp, STACK_SIZE-1);
}

CELP_TESTCASE(stack_push_too_much)
{
    celp_stack_push(&s, 999, &err);
    CELP_DEBUG(0, "sp: %d", s.sp);
    CELP_EXPECT(CELP_NOK(err));
}

CELP_TESTCASE(stack_pop)
{
    err = CELP_ERR_OK;
    for (int i = 0; i < STACK_SIZE-1; i++)
        (void)celp_stack_pop(&s, &err);

    CELP_EXPECT(CELP_OK(err));
    CELP_EXPECT_EQ(s.sp, 0);
}

CELP_TESTCASE(stack_pop_too_much)
{
    err = CELP_ERR_OK;
    celp_stack_pop(&s, &err);
    CELP_EXPECT(CELP_NOK(err));
}

CELP_TEST_SUITE_START(stack);
{
    CELP_TEST_SUITE_ADD_SETUP(stack_setup);

    CELP_TEST_SUITE_ADD_TEST(stack_push);
    CELP_TEST_SUITE_ADD_TEST(stack_push_too_much);
    CELP_TEST_SUITE_ADD_TEST(stack_pop);
    CELP_TEST_SUITE_ADD_TEST(stack_pop_too_much);
}
CELP_TEST_SUITE_END(stack);

void test_celp_stack()
{
    CELP_TEST_SUITE_RUN(stack);
    CELP_TEST_SUITE_REPORT(stack);
    CELP_TEST_SUITE_DESTROY(stack);
}
