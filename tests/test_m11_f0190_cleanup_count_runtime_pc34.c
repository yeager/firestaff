/* Narrow actual-public-M11 projectile regression; synthetic dungeon fixture.
 * Reuse existing fixture without running unrelated/media-dependent cases. */
#define main prior_action_stamina_fixture_main
#include "test_m11_action_stamina_runtime_pc34_compat.c"
#undef main
int main(void) {
    test_projectile_creature_killed_some_drops_fixed_possessions();
    printf("M11 F0190 cleanup count: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail != 0;
}
