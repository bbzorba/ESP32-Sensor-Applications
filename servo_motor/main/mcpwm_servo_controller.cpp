#include <stdio.h>
#include <inttypes.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_attr.h"
#include "driver/mcpwm.h"
#include "soc/mcpwm_periph.h"

#define SERVO_MIN_PULSEWIDTH 500 //Minimum pulse width in microsecond
#define SERVO_MAX_PULSEWIDTH 2500 //Maximum pulse width in microsecond
#define SERVO_MAX_DEGREE 180 //Maximum angle in degree upto which servo can rotate

class Servo {
public:
    // Constructor to initialize the servo parameters
    Servo(mcpwm_unit_t mcpwm_num = MCPWM_UNIT_0,
          mcpwm_timer_t timer_num = MCPWM_TIMER_0,
          mcpwm_operator_t operator_num = MCPWM_OPR_A,
          uint32_t min_pulsewidth = SERVO_MIN_PULSEWIDTH,
          uint32_t max_pulsewidth = SERVO_MAX_PULSEWIDTH,
          uint32_t max_degree = SERVO_MAX_DEGREE)
        : mcpwm_num_(mcpwm_num), timer_num_(timer_num), operator_num_(operator_num),
          min_pulsewidth_(min_pulsewidth), max_pulsewidth_(max_pulsewidth), max_degree_(max_degree) {}

    // Initialize the MCPWM for servo control
    void init() {
        // Initialize GPIO for MCPWM
        mcpwm_gpio_init(mcpwm_num_, operator_num_ == MCPWM_OPR_A ? MCPWM0A : MCPWM0B, 13); // GPIO 13

        // Configure MCPWM
        mcpwm_config_t pwm_config;
        pwm_config.frequency = 50;    // Frequency = 50Hz (20ms period)
        pwm_config.cmpr_a = 0;        // Duty cycle of PWMxA = 0
        pwm_config.cmpr_b = 0;        // Duty cycle of PWMxB = 0
        pwm_config.counter_mode = MCPWM_UP_COUNTER;
        pwm_config.duty_mode = MCPWM_DUTY_MODE_0;
        mcpwm_init(mcpwm_num_, timer_num_, &pwm_config);
    }

    // Set servo angle in degrees
    void set_angle(uint32_t degree) {
        if (degree > max_degree_) {
            degree = max_degree_;
        }
        uint32_t pulsewidth = min_pulsewidth_ + ((max_pulsewidth_ - min_pulsewidth_) * degree) / max_degree_;
        mcpwm_set_duty_in_us(mcpwm_num_, timer_num_, operator_num_, pulsewidth);
    }

private:
    mcpwm_unit_t mcpwm_num_;
    mcpwm_timer_t timer_num_;
    mcpwm_operator_t operator_num_;
    uint32_t min_pulsewidth_;
    uint32_t max_pulsewidth_;
    uint32_t max_degree_;
};
extern "C" void app_main(void)
{
    Servo servo;
    servo.init();

    while (1) {
        for (uint32_t angle = 0; angle <= SERVO_MAX_DEGREE; angle++) {
            printf("Setting angle to %" PRIu32 " degrees\n", (uint32_t)angle);
            servo.set_angle(angle);
            vTaskDelay(pdMS_TO_TICKS(100)); // Delay to allow servo to reach position
        }
        for (int32_t angle = SERVO_MAX_DEGREE; angle >= 0; angle--) {
            printf("Setting angle to %" PRIu32 " degrees\n", (uint32_t)angle);
            servo.set_angle(angle);
            vTaskDelay(pdMS_TO_TICKS(100)); // Delay to allow servo to reach position
        }
    }
}