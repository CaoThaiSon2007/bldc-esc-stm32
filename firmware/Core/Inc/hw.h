/* hw.h - lop phan cung. esc_control.c chi goi cac ham nay, khong dung thanh ghi.
 * Ban that: hw_f103.c. Ban mo phong: sim/sim_main.c */
#ifndef HW_H
#define HW_H
#include <stdint.h>

void     hw_init(void);
void     hw_start(void);              /* bat ngat, goi sau esc_init() */

/* Tang cong suat */
void     hw_power_enable(void);       /* /SD = LOW, MOE = 1, 6 FET van tat */
void     hw_power_kill(void);         /* MOE = 0, /SD = HIGH. Goi luc nao cung an toan */
void     hw_all_off(void);            /* tha noi ca 3 pha */
void     hw_low_on(uint8_t phase);    /* chi bat FET thap cua 1 pha (nap bootstrap) */
void     hw_apply_step(uint8_t step); /* buoc 0..5 theo bang 3.1c */
void     hw_complementary(void);      /* 3 pha PWM bu co dead-time */
void     hw_set_ccr(uint16_t ccr);    /* do rong xung 0..3600 va thoi diem lay mau ADC */

/* Hen gio 1 us (TIM2) -> goi esc_step_timer() */
void     hw_timer_start(uint32_t us);
void     hw_timer_next(uint32_t us);  /* tinh tu moc hen truoc, khong troi */
void     hw_timer_stop(void);
uint16_t hw_time_us(void);

void     hw_adc_phase(uint8_t phase); /* pha se do o lan lay mau ke tiep */
int      hw_rc_read(uint16_t *ton_us);/* 1 = vua co xung ga moi */
void     hw_led(int on);
uint32_t hw_lock(void);
void     hw_unlock(uint32_t key);

#endif
