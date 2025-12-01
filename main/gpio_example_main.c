/*
 * SPDX-FileCopyrightText: 2020-2024 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <inttypes.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "driver/gpio.h"

/**
 * Brief:
 * This test code shows how to configure gpio and how to use gpio interrupt.
 *
 * GPIO status:
 * GPIO12: output
 * GPIO35: output
 * GPIO39: input, pulled up, interrupt from falling edge
 *
 * Test:
 * 
 */

#define GPIO_OUTPUT_IO_0    35
#define GPIO_OUTPUT_IO_1    12
#define GPIO_OUTPUT_PIN_SEL  ((1ULL<<GPIO_OUTPUT_IO_0) | (1ULL<<GPIO_OUTPUT_IO_1))
/*
 * Let's say, GPIO_OUTPUT_IO_0=18, GPIO_OUTPUT_IO_1=19
 * In binary representation,
 * 1ULL<<GPIO_OUTPUT_IO_0 is equal to 0000000000000000000001000000000000000000 and
 * 1ULL<<GPIO_OUTPUT_IO_1 is equal to 0000000000000000000010000000000000000000
 * GPIO_OUTPUT_PIN_SEL                0000000000000000000011000000000000000000
 * */
#define GPIO_INPUT_IO_0     39

#define ESP_INTR_FLAG_DEFAULT 0

static QueueHandle_t gpio_evt_queue = NULL;

static void IRAM_ATTR gpio_isr_handler(void* arg)
{
    uint32_t gpio_num = (uint32_t) arg;
    xQueueSendFromISR(gpio_evt_queue, &gpio_num, NULL);
}

void gpio_task_example(void* data)
{
    bool cnt = *(bool *) data;
    uint32_t io_num;
    for (;;) {
        if (xQueueReceive(gpio_evt_queue, &io_num, portMAX_DELAY)) {
            printf("GPIO[%"PRIu32"] intr, val: %d\n", io_num, gpio_get_level(io_num));
            gpio_set_level(GPIO_OUTPUT_IO_0, cnt);
            data = !cnt;
        }
    }
}

void app_main(void)
{
    bool cnt = true;

    //zero-initialize the config structure.
    gpio_config_t io_conf = {};

    //configure outputs:
    io_conf.intr_type = GPIO_INTR_DISABLE;          //disable interrupt

    io_conf.mode = GPIO_MODE_OUTPUT;                //set as output mode
    
    io_conf.pin_bit_mask = GPIO_OUTPUT_PIN_SEL;     //bit mask of the pins that you want to set,e.g.GPIO18/19
    
    io_conf.pull_down_en = 0;                       //disable pull-down mode
    
    io_conf.pull_up_en = 0;                         //disable pull-up mode
    
    gpio_config(&io_conf);                          //configure GPIO with the given settings

    //configure inputs:
    io_conf.intr_type = GPIO_INTR_POSEDGE;          //interrupt of rising edge
    
    io_conf.pin_bit_mask = GPIO_INPUT_IO_0;         //bit mask of the pins, use GPIO4/5 here
    
    io_conf.mode = GPIO_MODE_INPUT;                 //set as input mode
    
    io_conf.pull_up_en = 1;                         //enable pull-up mode

    gpio_config(&io_conf);

    //change gpio interrupt type for one pin
    //gpio_set_intr_type(GPIO_INPUT_IO_0, GPIO_INTR_ANYEDGE);

    //create a queue to handle gpio event from isr (interrupt service routine)
    gpio_evt_queue = xQueueCreate(10, sizeof(uint32_t));
    //start gpio task
    xTaskCreate(&gpio_task_example, "gpio_task_example", 2048, &cnt, 10, NULL);

    //install gpio isr service
    gpio_install_isr_service(ESP_INTR_FLAG_DEFAULT);
    //hook isr handler for specific gpio pin
    gpio_isr_handler_add(GPIO_INPUT_IO_0, gpio_isr_handler, (void*) GPIO_INPUT_IO_0);

    //remove isr handler for gpio number.
    gpio_isr_handler_remove(GPIO_INPUT_IO_0);
    //hook isr handler for specific gpio pin again
    gpio_isr_handler_add(GPIO_INPUT_IO_0, gpio_isr_handler, (void*) GPIO_INPUT_IO_0);

    printf("Minimum free heap size: %"PRIu32" bytes\n", esp_get_minimum_free_heap_size());

    //initialization
    gpio_set_level(GPIO_OUTPUT_IO_0, cnt);

    while (1) {
    }
}
