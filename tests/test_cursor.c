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

START_TEST(test_scaled_outputs_use_logical_cursor_coordinates)
{
    const compositor_ops_t ops = { .get_cursor_position = get_cursor_position };
    compositor_adapter_t compositor = { .ops = &ops };
    monitor_instance_t right = { .width = 1920, .height = 1080, .scale = 2 };
    monitor_instance_t left = {
        .global_x = -2400, .width = 2560, .height = 1440, .scale = 2,
        .fractional_scale = 128.0 / 120.0, .next = &right,
    };
    monitor_list_t monitors = { .head = &left, .primary = &left, .count = 2 };
    hyprlax_context_t ctx = {
        .compositor = &compositor, .monitors = &monitors, .cursor_event_fd = -1,
    };
    config_set_defaults(&ctx.config);
    ctx.config.cursor_ema_alpha = 1.0f;

    // The fractional output has a logical size of 2400 x 1350.
    cursor_x = -1200;
    cursor_y = 675;
    hyprlax_cursor_tick(&ctx);
    ck_assert_float_eq(ctx.cursor_norm_x, 0.0f);
    ck_assert_float_eq(ctx.cursor_norm_y, 0.0f);

    // Using the first output's physical width would claim this point as well.
    cursor_x = 120;
    cursor_y = 270;
    ck_assert(hyprlax_cursor_tick(&ctx));
    ck_assert_float_eq(ctx.cursor_norm_x, -0.75f);
    ck_assert_float_eq(ctx.cursor_norm_y, 0.0f);
}
END_TEST

int main(void) {
    Suite *suite = suite_create("Cursor");
    TCase *tc = tcase_create("Motion");
    tcase_add_loop_test(tc, test_easing_finishes_after_pointer_stops, 0, 2);
    tcase_add_test(tc, test_scaled_outputs_use_logical_cursor_coordinates);
    suite_add_tcase(suite, tc);
    SRunner *runner = srunner_create(suite);
    srunner_run_all(runner, CK_NORMAL);
    int failed = srunner_ntests_failed(runner);
    srunner_free(runner);
    return failed ? EXIT_FAILURE : EXIT_SUCCESS;
}
