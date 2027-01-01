#define CELP_ERRORS
#define CELP_TEST
#include "../celp.h"

celp_da(int);
celp_da_t(int) n = {};
static celp_err_t err = CELP_ERR_OK;

CELP_TEST_SETUP(da_setup)
{
    celp_da_init(&n);
    CELP_INFO(celp_da_fmt, celp_da_arg(&n));
}

CELP_TEST_TEARDOWN(da_teardown)
{
    celp_da_free(&n, &err);
}

CELP_TESTCASE(da_append)
{
    int num_append = 5;
    for (uint32_t i = 0; i < num_append; i++) {
        err = CELP_ERR_OK;
        celp_da_append(&n, i, &err);
        CELP_EXPECT_EQ(err, CELP_ERR_OK);
    }
    CELP_EXPECT_EQ(n.count, num_append);
}

CELP_TESTCASE(da_append_n)
{
    err = CELP_ERR_OK;
    celp_usize old_count = n.count;
    const int size = 5;
    int nums[size] = {1, 2, 3, 4, 5};
    celp_da_append_n(&n, nums, size, &err);
    CELP_EXPECT_EQ(err, CELP_ERR_OK);
    CELP_EXPECT_EQ(old_count+size, n.count);
}

CELP_TESTCASE(da_last)
{
    err = CELP_ERR_OK;
    int last = celp_da_last(&n, &err);
    CELP_EXPECT_EQ(err, CELP_ERR_OK);
    CELP_EXPECT_EQ(n.items[n.count-1], last);
}

CELP_TESTCASE(da_pop)
{
    err = CELP_ERR_OK;
    int old_count = n.count;
    int last_val = n.items[n.count-1];
    int popped_val = celp_da_pop(&n, &err);
    CELP_EXPECT_EQ(err, CELP_ERR_OK);
    CELP_EXPECT_EQ(last_val, popped_val);
    CELP_EXPECT_EQ(n.count, old_count-1);
}

CELP_TESTCASE(da_remove)
{
    err = CELP_ERR_OK;
    int old_count = n.count;
    int first = n.items[0];
    int removed = celp_da_remove(&n, 0, &err);
    CELP_EXPECT_EQ(err, CELP_ERR_OK);
    CELP_EXPECT_EQ(first, removed);
    CELP_EXPECT_EQ(n.count, old_count-1);
}

CELP_TESTCASE(da_remove_invalid)
{
    err = CELP_ERR_OK;
    int invalid_idx = 999;
    int removed = celp_da_remove(&n, invalid_idx, &err);
    CELP_EXPECT_EQ(err, CELP_ERR_ARG);
}

CELP_TESTCASE(da_foreach)
{
    int arr[n.count];
    for (int i = 0; i < n.count; i++) {
        arr[i] = n.items[i]+1;
    }
    celp_da_foreach(&n, iter) {
        *iter+=1;
    }
    for (int i = 0; i < n.count; i++) {
        CELP_EXPECT_EQ(arr[i], n.items[i]);
    }
}

CELP_TESTCASE(da_reserve)
{
    int old_cap = n.capacity;
    for (int i = 0; i < 300; i++) {
        err = CELP_ERR_OK;
        celp_da_append(&n, i, &err);
        CELP_EXPECT_EQ(err, CELP_ERR_OK);
    }
    CELP_EXPECT(n.capacity == 2*old_cap);
}

CELP_TESTCASE(da_clear)
{
    celp_da_clear(&n);
    CELP_EXPECT(n.count==0);
}

CELP_TESTCASE(da_is_empty)
{
    CELP_EXPECT_EQ(celp_da_is_empty(&n), n.count==0);
}

CELP_TESTCASE(da_last_invalid)
{
    err = CELP_ERR_OK;
    int last = celp_da_last(&n, &err);
    CELP_EXPECT_EQ(err, CELP_ERR_EMPTY);
}

CELP_TESTCASE(da_pop_invalid)
{
    err = CELP_ERR_OK;
    int popped_val = celp_da_pop(&n, &err);
    CELP_EXPECT_EQ(err, CELP_ERR_EMPTY);
}


CELP_TEST_SUITE_START(dynamic_array);
{
    CELP_TEST_SUITE_ADD_SETUP(da_setup);
    CELP_TEST_SUITE_ADD_TEARDOWN(da_teardown);

    CELP_TEST_SUITE_ADD_TEST(da_append);
    CELP_TEST_SUITE_ADD_TEST(da_append_n);
    CELP_TEST_SUITE_ADD_TEST(da_pop);
    CELP_TEST_SUITE_ADD_TEST(da_last);
    CELP_TEST_SUITE_ADD_TEST(da_remove);
    CELP_TEST_SUITE_ADD_TEST(da_foreach);
    CELP_TEST_SUITE_ADD_TEST(da_reserve);
    CELP_TEST_SUITE_ADD_TEST(da_clear);
    CELP_TEST_SUITE_ADD_TEST(da_is_empty);
    CELP_TEST_SUITE_ADD_TEST(da_last_invalid);
    CELP_TEST_SUITE_ADD_TEST(da_pop_invalid);
}
CELP_TEST_SUITE_END(dynamic_array);

/*
CELP_TEST_SUITE_START(duplicate);
{
    CELP_TEST_SUITE_ADD_SETUP(da_setup);
    CELP_TEST_SUITE_ADD_TEARDOWN(da_teardown);

    CELP_TEST_SUITE_ADD_TEST(da_append);
    CELP_TEST_SUITE_ADD_TEST(da_append_n);
    CELP_TEST_SUITE_ADD_TEST(da_pop);
    CELP_TEST_SUITE_ADD_TEST(da_last);
    CELP_TEST_SUITE_ADD_TEST(da_remove);
    CELP_TEST_SUITE_ADD_TEST(da_foreach);
    CELP_TEST_SUITE_ADD_TEST(da_reserve);
    CELP_TEST_SUITE_ADD_TEST(da_clear);
    CELP_TEST_SUITE_ADD_TEST(da_is_empty);
    CELP_TEST_SUITE_ADD_TEST(da_last_invalid);
    CELP_TEST_SUITE_ADD_TEST(da_pop_invalid);
}
CELP_TEST_SUITE_END(duplicate);
*/

void test_celp_da()
{
    CELP_TEST_SUITE_RUN(dynamic_array);
    CELP_TEST_SUITE_REPORT(dynamic_array);
    CELP_TEST_SUITE_DESTROY(dynamic_array);

   /* 
    CELP_TEST_SUITE_RUN(duplicate);
    CELP_TEST_SUITE_REPORT(duplicate);
    CELP_TEST_SUITE_DESTROY(duplicate);
    */
}
