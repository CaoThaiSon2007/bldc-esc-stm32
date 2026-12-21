/* esc_config.h - MOI THONG SO CAN CHINH NAM O DAY
 * Mach: ESC BLDC De 8, PCB ban 1 (03/12/2026), Blue Pill STM32F103C8T6 */
#ifndef ESC_CONFIG_H
#define ESC_CONFIG_H

/* ------------------------------------------------------------------ */
/* 1. CHE DO CHAY - lam dung thu tu 4 -> 1 -> 2 -> 3, xem README.md    */
/* ------------------------------------------------------------------ */
#define TEST_MODE_NONE            0  /* vong kin BEMF: CHUA VIET                     */
#define TEST_MODE_COMPLEMENTARY   1  /* PWM bu 50 % ca 3 pha, do dead-time, KHONG motor */
#define TEST_MODE_STATIC_STEP     2  /* giu 1 buoc, duty theo ga, dung tai gia, KHONG motor */
#define TEST_MODE_OPEN_LOOP_ONLY  3  /* quay motor vong ho theo ga, KHONG canh quat  */
#define TEST_MODE_SENSOR          4  /* chi doc cam bien, khong bao gio bat MOSFET   */

#ifndef ESC_TEST_MODE
#define ESC_TEST_MODE  TEST_MODE_SENSOR
#endif

/* ------------------------------------------------------------------ */
/* 2. SO DO THUC TE TREN MACH CUA BAN                                  */
/* ------------------------------------------------------------------ */
/* Do dong: RS1 10 mohm + U7 INA169 (chip tu module GY-169) */
#define ISENSE_RS_OHM      0.010f
#define ISENSE_RL_OHM      20000.0f  /* tro tren pad C30: NHAP SO DO BANG VOM */
#define ISENSE_RG_OHM      1022.0f   /* tro noi INA169 1k + R29 22 ohm */
#define ISENSE_MA_PER_CNT  (3300.0f / 4095.0f * ISENSE_RG_OHM / (ISENSE_RS_OHM * ISENSE_RL_OHM)) /* 4,118 */
#define ISENSE_OFS_MA      0.0f      /* lay tu hieu chuan 2 diem */
#define ISENSE_ZERO_MAX    100u      /* count, ~0,4 A: lon hon thi bao FAULT_ISENSE */

/* Do ap bus: R23 10k / R24 1k. Lech so voi VOM thi sua he so nay */
#define VBUS_MV_PER_CNT    (3300.0f / 4095.0f * 11.0f)   /* 8,864 mV */

/* Dong co XXD A2212-1400KV */
#define MOTOR_KV           1400.0f   /* RPM/V */
#define MOTOR_POLE_PAIRS   7u
#define R_LOOP_OHM         0.15f     /* R day-day do duoc + 2 x Rds(on) + day noi */

/* Sut ap diode than FET thap luc PWM-OFF (H-PWM/L-ON khong dong bo).
 * Phai bu vao duty, neu khong dong khoi dong gan bang 0. */
#define DIODE_VF_V         0.75f

/* ------------------------------------------------------------------ */
/* 3. VONG HO                                                          */
/* ------------------------------------------------------------------ */
#define I_ALIGN_A          2.0f      /* dong pha muc tieu luc giong rotor */
#define ALIGN1_MS          80u       /* giong buoc phu, tranh diem chet */
#define ALIGN2_MS          150u      /* giong buoc 0 */
#define ALIGN_RAMP_MS      40u       /* tang ap tu 0 */
#define RPM_OL_START       95.0f     /* T60 = 15 ms */
#define RPM_OL_MIN         714.0f    /* ga nho nhat khi dang chay */
#define RPM_OL_MAX         2000.0f   /* ga lon nhat; chay on moi nang dan len 3000 */
#define RPM_OL_ACCEL       1000.0f   /* RPM/s */
#define RPM_OL_DECEL       1000.0f   /* RPM/s */
/* Ap vong ho: V = KVF * RPM / KV + I_BOOST * R_LOOP.
 * Hai so nay chon bang mo phong (sim/): 0,5 va 3 A giu dong bo 400/400 truong hop;
 * KVF tu 0,9 tro len lam dong pha vot toi ~15 A va hay ngat OCP/UVP.
 * Motor giat roi dung -> tang I_BOOST truoc (toi da 5), dung tang KVF */
#define KVF                0.50f
#define I_BOOST_A          3.0f

/* ------------------------------------------------------------------ */
/* 4. BAO VE (muc thap cho lan chay dau, khong canh quat)              */
/* ------------------------------------------------------------------ */
#define OCP_TRIP_MA        3000.0f   /* ban hoan chinh: 5500 (4500 neu cau chi T4A) */
#define OCP_PHA_TRIP_MA    10000.0f  /* I_pha = I_BUS / max(D; 0,08) */
#define OCP_TRIP_MS        3u
#define D_EST_MIN          0.08f
#define UVP_MV             11000.0f
#define UVP_MS             50u
#define OVP_MV             26500.0f
#define VMOTOR_MAX_MV      12600.0f  /* motor 3S: D_max = 12,6 V / V_BUS */
#define DUTY_MAX           0.95f
#define STATIC_DUTY_MAX    0.50f
#define STATIC_STEP_INDEX  0u        /* buoc 0..5 mac dinh cua che do STATIC_STEP */

/* ------------------------------------------------------------------ */
/* 5. GA RC PWM (J3, mach test servo STV2.3) - don vi us               */
/* ------------------------------------------------------------------ */
#define RC_VALID_MIN       800u
#define RC_VALID_MAX       2200u
#define RC_ARM_MIN         950u
#define RC_STOP            1080u
#define RC_START           1100u
#define RC_FULL            1950u
#define RC_ARM_MS          1000u
#define RC_TIMEOUT_MS      200u

/* ------------------------------------------------------------------ */
/* 6. PWM / ADC - khong can dong vao                                   */
/* ------------------------------------------------------------------ */
#define PWM_PERIOD         3600u     /* 72 MHz / 3600 = 20 kHz */
#define PWM_DTG            72u       /* dead-time 1,00 us */
#define CCR_MIN            36u       /* xung hep nhat 0,5 us */
#define CCR_SETTLE         144u      /* 2,0 us cho het nhieu dong cat */
#define CCR_SAMPLE         45u       /* 0,625 us lay mau */
#define PRECHARGE_ON_US    25u
#define PRECHARGE_OFF_US   50u
#define PRECHARGE_LOOPS    3u
#define COAST_STOP_CNT     8         /* BEMF nho hon muc nay coi nhu da dung */
#define COAST_STOP_MS      250u
#define COAST_MAX_MS       5000u
#define COAST_RPM_MS       200u      /* cua so do toc do that luc tha troi */

#if ESC_TEST_MODE == TEST_MODE_NONE
#error "Vong kin BEMF chua viet. Chon TEST_MODE khac trong esc_config.h"
#endif

#endif
