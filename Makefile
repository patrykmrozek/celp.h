OUT_TEST = celp_test
#CFLAGS = -Wall -Wextra -g -O0
CFLAGS = -g -O0

$(OUT_TEST):
	gcc \
		-DCELP_LOG_MODE_ALL \
		-DCELP_PANIC_ON_ERR \
		tests/celp_test.c \
		tests/celp_stack.c \
		tests/celp_da.c \
		tests/celp_ll.c \
		tests/celp_ll_noerror.c \
		tests/celp_map.c \
		tests/celp_str.c \
		tests/celp_links.c \
		tests/celp_arena.c \
		tests/celp_math.c \
		$(CFLAGS) \
		-o $(OUT_TEST)

test: $(OUT_TEST)
	./$(OUT_TEST)

OUT_PROFILE = celp_profile
$(OUT_PROFILE):
	gcc \
		-DCELP_LOG_MODE_ALL \
		profiles/celp_profile_malloc.c \
		profiles/celp_profile_arena.c \
		profiles/celp_profile_da.c \
		profiles/celp_profile_ll.c \
		profiles/celp_profile.c \
		$(CFLAGS) \
		-o $(OUT_PROFILE)

profile: $(OUT_PROFILE)
	./$(OUT_PROFILE)
