/* esc_control.h - may trang thai, vong ho V/f, bao ve */
#ifndef ESC_CONTROL_H
#define ESC_CONTROL_H
#include <stdint.h>

typedef enum {
    ST_BOOT = 0,   /* cho V_BUS on dinh, do ADC_ZERO */
    ST_DISARMED,   /* cho ga o muc thap 1 s */
    ST_READY,      /* cho tang ga */
    ST_PRECHARGE,  /* nap tu bootstrap */
    ST_ALIGN,      /* giong rotor */
    ST_RUN,        /* dang chay (vong ho / buoc tinh / PWM bu) */
    ST_COAST,      /* tat FET, cho rotor dung */
    ST_FAULT
} esc_state_t;

typedef enum {
    FLT_NONE = 0,
    FLT_OCP = 1,       /* qua dong */
    FLT_OVP = 2,       /* qua ap */
    FLT_UVP = 3,       /* thap ap */
    FLT_FAILSAFE = 4,  /* mat tin hieu ga */
    FLT_ISENSE = 5     /* cam bien dong doc sai luc nghi */
} esc_fault_t;

/* Them bien "esc" vao cua so Live Expressions cua CubeIDE de xem khi dang chay */
typedef struct {
    esc_state_t state;
    esc_fault_t fault;       /* loi gan nhat, giu lai de xem */
    uint32_t t_ms;
    float    vbus_mv;
    float    ibus_ma;        /* da tru ADC_ZERO */
    float    ipha_ma;        /* uoc luong I_BUS / D */
    float    ibus_peak_ma;   /* lon nhat tu luc bat dau chay */
    float    isense_cnt;     /* so doc tho trung binh 1 s, dung de hieu chuan */
    float    adc_zero;
    uint16_t rc_us;          /* 0 = khong co tin hieu ga */
    float    duty;
    uint16_t ccr;
    float    rpm_cmd;        /* toc do dat; vong ho KHONG biet toc do that */
    uint32_t t60_us;
    uint8_t  step;
    uint8_t  static_step;    /* STATIC_STEP: sua 0..5 ngay trong Live Expressions */
    uint16_t fb_cnt[3];      /* FBA, FBB, FBC */
    uint16_t fbcom_cnt;
    uint16_t coast_bemf;
    float    rpm_before;     /* toc do dat ngay truoc khi ha ga */
    float    rpm_coast;      /* toc do THAT do tu BEMF pha A ngay sau khi ha ga.
                                Xap xi rpm_before = motor dong bo va khoi BEMF tot */
} esc_t;

extern volatile esc_t esc;

void esc_init(void);
void esc_tick_1ms(void);                         /* TIM3 */
void esc_step_timer(void);                       /* TIM2 CC1 */
void esc_adc_sample(uint16_t fb, uint16_t fbcom, /* ADC1_2, moi chu ky PWM */
                    uint16_t isense, uint16_t vsense);
#endif
