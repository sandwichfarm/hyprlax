// Exercise the redraw decision with the same cursor samples the event loop sees.
#include <check.h>
#include <stdlib.h>

#include "include/hyprlax.h"

static double cursor_x, cursor_y;

static int get_cursor_position(double *x, double *y) {
    *x = cursor_x;
    *y = cursor_y;
    return HYPRLAX_SUCCESS;
}

START_TEST(test_easing_finishes_after_pointer_stops)
{
    const compositor_ops_t ops = { .get_cursor_position = get_cursor_position };
    compositor_adapter_t compositor = { .ops = &ops };
    monitor_instance_t monitor = { .width = 1280, .height = 720 };
    monitor_list_t monitors = { .head = &monitor, .count = 1 };
    hyprlax_context_t ctx = {
        .compositor = &compositor, .monitors = &monitors, .cursor_event_fd = -1,
    };
    config_set_defaults(&ctx.config);
    ctx.config.cursor_ema_alpha = 1.0f;
    ctx.config.cursor_anim_duration = 2.0;
    ctx.config.cursor_easing = EASE_LINEAR;

    cursor_x = 640;
    cursor_y = 360;
    ck_assert(!hyprlax_cursor_tick(&ctx));

    // Move just one axis, then keep the pointer still for the entire animation.
    bool horizontal = _i == 0;
    if (horizontal) cursor_x = 1120;
    else cursor_y = 630;
    animation_state_t *animation = horizontal ? &ctx.cursor_anim_x : &ctx.cursor_anim_y;
    float *eased = horizontal ? &ctx.cursor_eased_x : &ctx.cursor_eased_y;
    ck_assert(hyprlax_cursor_tick(&ctx));
    *eased = animation_evaluate(animation, 1000);
    ck_assert_float_eq(*eased, 0.0f);
    ck_assert(hyprlax_cursor_tick(&ctx));
    *eased = animation_evaluate(animation, 2000);
    ck_assert_float_eq(*eased, 0.375f);
    ck_assert(hyprlax_cursor_tick(&ctx));
    *eased = animation_evaluate(animation, 3000);
    ck_assert_float_eq(*eased, 0.75f);
    ck_assert(!hyprlax_cursor_tick(&ctx));
}
END_TEST

int main(void) {
    Suite *suite = suite_create("Cursor");
    TCase *tc = tcase_create("Motion");
    tcase_add_loop_test(tc, test_easing_finishes_after_pointer_stops, 0, 2);
    suite_add_tcase(suite, tc);
    SRunner *runner = srunner_create(suite);
    srunner_run_all(runner, CK_NORMAL);
    int failed = srunner_ntests_failed(runner);
    srunner_free(runner);
    return failed ? EXIT_FAILURE : EXIT_SUCCESS;
}
