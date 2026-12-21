/* main.c - khoi tao, vong lap chinh chi nuoi watchdog va xuat log */
#include "esc_config.h"
#include "esc_control.h"
#include "hw.h"

void hw_putc(char c);
void hw_watchdog_start(void);
void hw_watchdog_feed(void);

static void put_int(int32_t v)
{
    char b[12]; int i = 0;
    if (v < 0) { hw_putc('-'); v = -v; }
    do { b[i++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (i) hw_putc(b[--i]);
}
static void put_str(const char *s) { while (*s) hw_putc(*s++); }

static void log_line(void)
{
    const int32_t v[] = {
        (int32_t)esc.t_ms, (int32_t)esc.state, (int32_t)esc.fault, (int32_t)esc.vbus_mv,
        (int32_t)esc.ibus_ma, (int32_t)(esc.isense_cnt * 10.0f), esc.rc_us,
        (int32_t)(esc.duty * 1000.0f), (int32_t)esc.rpm_cmd, (int32_t)esc.rpm_coast,
        esc.fb_cnt[0], esc.fb_cnt[1], esc.fb_cnt[2], esc.fbcom_cnt };
    for (unsigned i = 0; i < sizeof v / sizeof v[0]; i++) {
        if (i) hw_putc(',');
        put_int(v[i]);
        hw_watchdog_feed();
    }
    put_str("\r\n");
}

int main(void)
{
    hw_init();
    esc_init();
    hw_start();
    hw_watchdog_start();
    put_str("t_ms,state,fault,vbus_mV,ibus_mA,isense_cnt_x10,rc_us,duty_pm,rpm_cmd,rpm_coast,fba,fbb,fbc,fbcom\r\n");

    uint32_t next = 100;
    while (1) {
        hw_watchdog_feed();
        if ((int32_t)(esc.t_ms - next) >= 0) { next += 100u; log_line(); }
    }
}
