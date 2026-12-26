#include "mouse.h"

#define MOUSE_FILTER_ALPHA      0.25f   /* Low-pass coefficient per sample */
#define MOUSE_GAIN_PER_G        10.0f   /* Counts per g */
#define MOUSE_DEADZONE          2       /* |counts| < 2 are forced to 0 */
#define MOUSE_LIMIT             127     /* HID logical range is -127..+127 */

static float   mouse_filt_x;
static float   mouse_filt_y;
static uint8_t mouse_btn_last;
static uint8_t mouse_btn_stable;

void Mouse_Init(void)
{
    mouse_filt_x     = 0.0f;
    mouse_filt_y     = 0.0f;
    mouse_btn_last   = 0U;
    mouse_btn_stable = 0U;
}

static int32_t mouse_shape(float filtered)
{
    /* |filtered| <= ~16 g (sensor range) so the product cannot overflow int32 */
    int32_t v = (int32_t)(filtered * MOUSE_GAIN_PER_G);   /* Truncates toward 0 */

    if ((v > -MOUSE_DEADZONE) && (v < MOUSE_DEADZONE))
    {
        v = 0;
    }
    if (v > MOUSE_LIMIT)
    {
        v = MOUSE_LIMIT;
    }
    if (v < -MOUSE_LIMIT)
    {
        v = -MOUSE_LIMIT;
    }
    return v;
}

void Mouse_Process(const Adxl345_Accel *accel, Mouse_Motion *motion)
{
    mouse_filt_x += (accel->x_g - mouse_filt_x) * MOUSE_FILTER_ALPHA;
    mouse_filt_y += (accel->y_g - mouse_filt_y) * MOUSE_FILTER_ALPHA;

    /* Axis swap is intentional: it matches the board orientation */
    motion->dx = (int8_t)mouse_shape(mouse_filt_y);
    motion->dy = (int8_t)mouse_shape(mouse_filt_x);
}

uint8_t Mouse_DebounceButtons(uint8_t raw_buttons)
{
    if (raw_buttons == mouse_btn_last)
    {
        mouse_btn_stable = raw_buttons;   /* Unchanged for two samples */
    }
    mouse_btn_last = raw_buttons;
    return mouse_btn_stable;
}
