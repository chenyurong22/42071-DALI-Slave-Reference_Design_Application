/**
 * \file
 *
 * \brief HAL(Hardware abstract layer)
 *
 * Copyright (c) 2012 Atmel Corporation. All rights reserved.
 *
 * \asf_license_start
 *
 * \page License
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 *
 * 3. The name of Atmel may not be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 * 4. This software may only be redistributed and used in connection with an
 *    Atmel microcontroller product.
 *
 * THIS SOFTWARE IS PROVIDED BY ATMEL "AS IS" AND ANY EXPRESS OR IMPLIED
 * WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NON-INFRINGEMENT ARE
 * EXPRESSLY AND SPECIFICALLY DISCLAIMED. IN NO EVENT SHALL ATMEL BE LIABLE FOR
 * ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT,
 * STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN
 * ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 *
 * \asf_license_stop
 *
 */

#ifndef __HARDWARE_ABSTRACT_LAYER__H__
#define __HARDWARE_ABSTRACT_LAYER__H__
#include "dali_tc.h"
#include "dali_bit.h"
#include "tc.h"

/* must be 0x0FFF */
#define DALI_PWM_TC_TOP TC1_TOP
/* 244 Hz */
#define DALI_PWM_CLOCK_HZ ((TC_CLOCK_SOURCE_HZ / \
	(DALI_PWM_TC_TOP + 1)) / TC1_PRESCALER)
/* 416uS */
#define DALI_FRAME_DECODE_TICK NOR_TE_CNT

/* used for srand function */
#define SEED TCNT1
/**
 * \brief Enable the forward frame decode
 */
void dali_hal_forward_decode_enable(void);

/**
 * \brief Disable the forward frame decode
 */
void dali_hal_forward_decode_disable(void);

/**
 * \brief Enable the led output driver chip
 */
void dali_hal_enable_led_driver(void);

/**
 * \brief Disable the interrupt that fading LED
 */
void dali_hal_disable_fading_interrupt(void);

/**
 * \brief Enable the interrupt that fading LED
 */
void dali_hal_enable_fading_interrupt(void);

/**
 * \brief Process the slave fading interrupt
 *  the frequency should be DALI_PWM_CLOCK_HZ
 */
void dali_hal_fading_interrupt_callback(tc_callback_t callback);

#endif
