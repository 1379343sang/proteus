#include <reg52.h>

typedef unsigned char uchar;
typedef unsigned int uint;

#define EW 0
#define NS 1
#define GREEN 0
#define YELLOW 1
#define YELLOW_SECONDS 10
#define CROSSING_SECONDS 10
/* Red countdown includes the full yellow interval and must fit two digits. */
#define MAX_GREEN (99 - YELLOW_SECONDS)
#define TICKS_PER_SECOND 400
#define HALF_SECOND 200
#define DEBOUNCE_TICKS 8
#define EDIT_SETTLE_TICKS 60
#define EDIT_KEYS (KEY_PLUS | KEY_MINUS)
#define DISPLAY_SCAN 0
#define DISPLAY_ZERO 1
#define DISPLAY_OFF 2

#define KEY_STATE 0x01
#define KEY_PLUS 0x02
#define KEY_MINUS 0x04
#define KEY_DIRECTION 0x08
#define KEY_NIGHT 0x10
#define KEY_EMERGENCY 0x20
#define KEY_PAUSE 0x40
#define KEY_STOP 0x80

#define RED_EW 0x08
#define RED_NS 0x40
#define ALL_RED (RED_EW | RED_NS)
#define GREEN_EW 0x03
#define GREEN_NS 0x90
#define YELLOW_EW 0x04
#define YELLOW_NS 0x20

/* The button captions in the revised drawing define the functions. */
sbit key_state = P3^2;       /* SWITCH */
sbit key_plus = P3^4;        /* QUEREN */
sbit key_minus = P3^7;       /* QEIHUAN */
sbit key_direction = P3^5;   /* ADD */
sbit key_night = P3^6;       /* DEC */
sbit key_emergency = P1^5;   /* NIGHT net on the emergency button */
sbit key_pause = P1^4;
sbit key_stop = P1^6;

uchar code table[] = {0x3f, 0x06, 0x5b, 0x4f, 0x66, 0x6d,
                      0x7d, 0x07, 0x7f, 0x6f};
uchar code digit_select[] = {0xfe, 0xfd, 0xfb, 0xf7};

uchar data green_time[2] = {30, 60};
uchar data selected_direction = NS;
uchar data active_direction;
uchar data phase;
uchar data seconds_left;
uint data phase_ticks;
bit running;
bit paused;
bit stopped;
bit emergency;
bit night;
uint data night_ticks;
uint data crossing_ticks;
uchar data emergency_direction;
uint data changeover_ticks;
uchar data stable_keys;
uchar data key_counts[8];
uchar data edit_settle_ticks;
uint data night_key_ticks;
bit night_key_held;

uchar data digits[4];
uchar data digit_index;
uchar data enabled_digits;
uchar data display_mode;
uchar data driven_mode;
uchar data displayed_seconds[2];
uchar data paused_seconds[2];
uchar data paused_display_mode;
uchar data paused_lights;
uchar data current_lights = 0xff;

static void set_phase(uchar next_phase, uchar seconds)
{
    phase = next_phase;
    seconds_left = seconds;
    phase_ticks = 0;
}

static void prepare_digit_slot(void)
{
    if (display_mode != DISPLAY_SCAN && display_mode == driven_mode)
        return;

    /* Keep every common disabled for the whole segment-settling interval. */
    P1 = 0xff;
    if (display_mode == DISPLAY_ZERO)
        P0 = table[0];
    else if (display_mode == DISPLAY_OFF)
        P0 = 0;
    else
        P0 = (enabled_digits & (1u << digit_index)) ? digits[digit_index] : 0;
}

static void enable_digit_slot(void)
{
    if (display_mode != DISPLAY_SCAN)
    {
        if (display_mode == DISPLAY_ZERO && driven_mode != DISPLAY_ZERO)
            P1 = 0xf0;         /* Enable W0-W3 and keep the P1 keys released. */
        driven_mode = display_mode;
        return;
    }
    driven_mode = DISPLAY_SCAN;
    if (enabled_digits & (1u << digit_index))
        P1 = digit_select[digit_index];
    digit_index = (digit_index + 1) & 3;
}

static void show_pair(uchar direction, uchar seconds)
{
    uchar first;

    displayed_seconds[direction] = seconds;
    /* W0/W1 drive east-west and W2/W3 drive north-south. */
    first = (direction == EW) ? 0 : 2;
    digits[first] = table[seconds / 10];
    digits[first + 1] = table[seconds % 10];
}

static void show_lights(uchar lights)
{
    uchar extra_green;

    if (lights == current_lights)
        return;

    /* P3.0 is the third NS green and P3.1 is the third EW green.
       Drop both before changing P2, then enable the corresponding output. */
    extra_green = 0;
    if (lights & GREEN_NS)
        extra_green |= 0x01;
    if (lights & GREEN_EW)
        extra_green |= 0x02;
    P3 = 0xfc;
    P2 = lights;
    P3 = 0xfc | extra_green;
    current_lights = lights;
}

static void render(void)
{
    uchar lights;

    if (stopped)
    {
        display_mode = DISPLAY_OFF;
        show_lights(0);
        return;
    }
    if (paused && !emergency)
    {
        display_mode = paused_display_mode;
        enabled_digits = 0x0f;
        if (display_mode == DISPLAY_SCAN)
        {
            show_pair(NS, paused_seconds[NS]);
            show_pair(EW, paused_seconds[EW]);
        }
        show_lights(paused_lights);
        return;
    }
    lights = ALL_RED;
    display_mode = (emergency || changeover_ticks || night) ? DISPLAY_ZERO : DISPLAY_SCAN;
    enabled_digits = 0x0f;
    if (display_mode == DISPLAY_ZERO)
    {
        if (changeover_ticks == 0)
        {
            if (emergency)
                lights = emergency_direction == NS ? RED_EW | GREEN_NS : RED_NS | GREEN_EW;
            else if (!paused && !crossing_ticks)
                lights = night_ticks < HALF_SECOND ? YELLOW_EW | YELLOW_NS : 0;
        }
    }
    else if (!running)
    {
        show_pair(EW, green_time[EW]);
        show_pair(NS, green_time[NS]);
        if ((stable_keys & EDIT_KEYS) || edit_settle_ticks)
        {
            /* During a held adjustment, only scan the pair being edited.
               Its segment bus cannot then carry the other pair's digits. */
            enabled_digits = selected_direction == NS ? 0x0c : 0x03;
        }
        else if (phase_ticks >= HALF_SECOND)
            enabled_digits = selected_direction == NS ? 0x03 : 0x0c;
    }
    else
    {
        lights = active_direction == EW ? RED_NS : RED_EW;
        if (phase == GREEN)
        {
            lights |= active_direction == EW ? GREEN_EW : GREEN_NS;
            show_pair(active_direction, seconds_left);
            show_pair(active_direction ^ 1, seconds_left + YELLOW_SECONDS);
        }
        else
        {
            if (seconds_left > 5 || phase_ticks < HALF_SECOND)
                lights |= active_direction == EW ? YELLOW_EW : YELLOW_NS;
            show_pair(active_direction, seconds_left);
            show_pair(active_direction ^ 1, seconds_left);
        }
    }
    show_lights(lights);
}

static void advance_clock(void)
{
    if (edit_settle_ticks)
        --edit_settle_ticks;
    if (stopped || (paused && !emergency))
        return;
    if (changeover_ticks)
    {
        --changeover_ticks;
        return;
    }
    if (emergency)
        return;
    if (night)
    {
        if (crossing_ticks)
            --crossing_ticks;
        else if (++night_ticks == TICKS_PER_SECOND)
            night_ticks = 0;
        return;
    }
    /* Publish both directions on the same frame as the countdown changes. */
    if (++phase_ticks < TICKS_PER_SECOND || (running && digit_index != 0))
        return;

    phase_ticks -= TICKS_PER_SECOND;
    if (!running || --seconds_left != 0)
        return;
    if (phase == GREEN)
        set_phase(YELLOW, YELLOW_SECONDS);
    else
    {
        active_direction ^= 1;
        set_phase(GREEN, green_time[active_direction]);
    }
}

static uchar read_keys(void)
{
    uchar pressed;

    pressed = 0;
    if (!key_state) pressed |= KEY_STATE;
    if (!key_plus) pressed |= KEY_PLUS;
    if (!key_minus) pressed |= KEY_MINUS;
    if (!key_direction) pressed |= KEY_DIRECTION;
    if (!key_night) pressed |= KEY_NIGHT;
    if (!key_emergency) pressed |= KEY_EMERGENCY;
    if (!key_pause) pressed |= KEY_PAUSE;
    if (!key_stop) pressed |= KEY_STOP;
    return pressed;
}

static uchar debounce_keys(void)
{
    uchar raw, changed, mask, i;

    raw = read_keys();
    changed = 0;
    mask = 1;
    for (i = 0; i < sizeof(key_counts); ++i)
    {
        if ((raw & mask) == (stable_keys & mask))
            key_counts[i] = 0;
        else if (++key_counts[i] == DEBOUNCE_TICKS)
        {
            stable_keys ^= mask;
            changed |= mask;
            key_counts[i] = 0;
        }
        mask <<= 1;
    }
    return changed;
}

static void handle_keys(void)
{
    uchar changed, pressed;

    changed = debounce_keys();
    pressed = changed & stable_keys;
    if (pressed & KEY_STOP)
    {
        stopped = !stopped;
        paused = 0;
        emergency = 0;
        night = 0;
        crossing_ticks = 0;
        night_key_held = 1;
        running = !stopped;
        changeover_ticks = stopped ? 0 : TICKS_PER_SECOND;
        active_direction = NS;
        set_phase(GREEN, green_time[NS]);
        return;
    }
    if (stopped)
        return;
    if (pressed & KEY_NIGHT)
    {
        night_key_ticks = 0;
        night_key_held = 0;
    }
    if (pressed & KEY_EMERGENCY)
    {
        emergency_direction = emergency ? emergency_direction ^ 1 : NS;
        emergency = 1;
        changeover_ticks = TICKS_PER_SECOND;
        night_key_held = 1;
        return;
    }
    if (emergency)
    {
        if (pressed & KEY_STATE)
        {
            emergency = 0;
            changeover_ticks = (running || night) ? TICKS_PER_SECOND : 0;
            night_key_held = 1;
        }
        return;
    }
    if ((pressed & KEY_PAUSE) && (running || night))
    {
        if (!paused)
        {
            /* Snapshot the two published numbers before advancing the clock. */
            paused_display_mode = display_mode;
            paused_lights = current_lights;
            paused_seconds[NS] = displayed_seconds[NS];
            paused_seconds[EW] = displayed_seconds[EW];
        }
        paused = !paused;
        night_key_held = 1;
        return;
    }
    if (paused)
        return;
    if (pressed & KEY_STATE)
    {
        night_key_held = 1;
        if (night)
        {
            night = 0;
            crossing_ticks = 0;
            changeover_ticks = running ? TICKS_PER_SECOND : 0;
        }
        else
        {
            running = !running;
            active_direction = NS;
            set_phase(GREEN, green_time[NS]);
        }
        return;
    }
    if (changeover_ticks)
        return;

    if (!night_key_held && (stable_keys & KEY_NIGHT) &&
        ++night_key_ticks == TICKS_PER_SECOND)
    {
        night_key_held = 1;
        if (night)
        {
            crossing_ticks = CROSSING_SECONDS * TICKS_PER_SECOND;
            night_ticks = 0;
        }
    }
    if ((changed & KEY_NIGHT) && !(stable_keys & KEY_NIGHT) && !night_key_held)
    {
        night = !night;
        night_ticks = 0;
        crossing_ticks = 0;
        changeover_ticks = (running || night) ? TICKS_PER_SECOND : 0;
        return;
    }

    if (running || night)
        return;
    if (pressed & KEY_DIRECTION)
        selected_direction ^= 1;
    if ((pressed & KEY_PLUS) && green_time[selected_direction] < MAX_GREEN)
        ++green_time[selected_direction];
    if ((pressed & KEY_MINUS) && green_time[selected_direction] > 1)
        --green_time[selected_direction];
    if (changed & EDIT_KEYS)
        edit_settle_ticks = EDIT_SETTLE_TICKS;
    if ((pressed & KEY_DIRECTION) || (changed & EDIT_KEYS))
        phase_ticks = 0;
}

static void wait_half_slot(void)
{
    while (!TF2)
        ;
    TF2 = 0;
}

void main(void)
{
    P3 = 0xfc;
    P2 = ALL_RED;
    P1 = 0xff;
    P0 = 0;
    render();

    /* Timer 2: 1152 machine cycles per half-slot at 11.0592 MHz.
       1.25 ms blank + 1.25 ms lit keeps the clock tick and scan rate unchanged. */
    T2CON = 0;
    RCAP2H = TH2 = 0xfb;
    RCAP2L = TL2 = 0x80;
    TR2 = 1;

    for (;;)
    {
        wait_half_slot();
        handle_keys();
        advance_clock();
        if (digit_index == 0)
            render();
        prepare_digit_slot();
        wait_half_slot();
        enable_digit_slot();
    }
}
