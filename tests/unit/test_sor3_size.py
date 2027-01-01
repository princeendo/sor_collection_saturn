"""What sor3_size.sh asks the link for: no tagged routine may be left out."""

from tools.saturn.sor3_size import led_to, roots, uses

SOURCES = {
    "one": """
/* @routine $001000
 * As sor3_alone() does. */
void sor3_top(void) { sor3_part(); }
/* @routine $001010 */
void sor3_part(void) { help(); }
/* @routine $001020 */
void sor3_alone(uint32_t n) {
    if (n != 0u) sor3_alone(n - 1u);
}
""",
    "two": """
static void help(void) { }
static void (*const k_state[])(void) = { sor3_ping, NULL };
/* @routine $002000 */
void sor3_ping(void) { sor3_pong(); }
/* @routine $002010 */
void sor3_pong(void) { k_state[0](); }
""",
}


def test_a_comment_a_call_of_itself_and_a_circle() -> None:
    # sor3_part is part of sor3_top; one of the circle brings the other along.
    assert roots(SOURCES) == ["sor3_alone", "sor3_top", "sor3_ping"]
    used = uses(SOURCES)
    assert led_to(used, ["sor3_top", "memcpy"]) == {"sor3_top", "sor3_part"}
    assert led_to(used, ["sor3_pong"]) == {"sor3_pong", "two:k_state", "sor3_ping"}
