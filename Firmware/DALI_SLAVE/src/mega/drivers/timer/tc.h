/**
 * \file
 *
 * \brief TC Driver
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
#ifndef TC_H
#define TC_H
#include "compiler.h"

/**
 * \brief Interrupt event callback function type
 *
 * The interrupt handler can be configured to do a function callback,
 * the callback function must match the tc_callback_t type.
 *
 */
typedef void (*tc_callback_t)(void);

#define  TC_CLKSEL_gm 0x07

enum tc_module_t {
	TC0,
	TC1,
	TC2
};

/* Clock Selection */
enum tc_clkset_t {
	TC_CLKSEL_OFF_gc = (0x00 << 0), /* Timer Off */
	TC_CLKSEL_DIV1_gc = (0x01 << 0), /* I/O Clock */
	TC_CLKSEL_DIV8_gc = (0x02 << 0), /* I/O Clock / 8 */
	TC_CLKSEL_DIV64_gc = (0x03 << 0), /* I/O Clock / 64 */
	TC_CLKSEL_DIV256_gc = (0x04 << 0), /* I/O Clock / 256 */
	TC_CLKSEL_DIV1024_gc = (0x05 << 0), /* I/O Clock / 1024 */
	TC_CLKSEL_EXTERNAL_T0_FALLING_EDGE_gc = (0x06 << 0), /* Clock source on
	                                                      * T0 pin */
	TC_CLKSEL_EXTERNAL_T0_RISING_EDGE_gc = (0x07 << 0), /* Clock source on
	                                                     * T0 pin */
};

/* Timer1 Counter Waveform Generator mode */
enum tc1_wg_mode_t {
	TC1_WG_NORMAL = 0,
	TC1_WG_PWM_PHASE_CORRECT_8_BIT = 1,
	TC1_WG_PWM_PHASE_CORRECT_9_BIT = 2,
	TC1_WG_PWM_PHASE_CORRECT_10_BIT = 3,
	TC1_WG_CTC_OCRA = 4,
	TC1_WG_FAST_PWM_8_BIT = 5,
	TC1_WG_FAST_PWM_9_BIT = 6,
	TC1_WG_FAST_PWM_10_BIT = 7,
	TC1_WG_PWM_PHASE_AND_FREQUENCY_CORRECT_ICR = 8,
	TC1_WG_PWM_PHASE_AND_FREQUENCY_CORRECT_OCRA = 9,
	TC1_WG_PWM_PHASE_CORRECT_ICR = 10,
	TC1_WG_PWM_PHASE_CORRECT_OCRA = 11,
	TC1_WG_CTC_ICR = 12,
	TC1_WG_FAST_PWM_ICR = 13,
	TC1_WG_FAST_PWM_OCRA = 14,
};

/* Timer interrupt source */
enum tc_interrupt_t {
	TC_INT_OVERFLOW = TOIE0,
	TC_INT_COMPARE_A = OCIE0A,
	TC_INT_COMPARE_B = OCIE0B,
	TC_INT_CAPTURE = ICIE1,
};

/* Timer interrupt set */
enum tc_int_set_t {
	TC_INT_DISABLE = 0,
	TC_INT_ENABLE = 1,
};

/**
 * \brief Configure Timer Clock Source
 *
 * \param tc TC module
 * \param cklsel Clock source selection
 */
void tc_write_clock_source(enum tc_module_t tc, enum tc_clkset_t cklsel);

/**
 * \brief Write the Counter value of the Timer
 *
 * \param tc TC module 
 * \param cnt_low Counter value low byte
 * \param cnt_high Counter value high byte
 */
void tc_write_count(enum tc_module_t tc, uint8_t cnt_low, uint8_t cnt_high);

/**
 * \brief Read the Counter value of the Timer
 *
 * \param tc TC module
 * \note Output the Counter value CNT
 */
uint16_t tc_read_count(enum tc_module_t tc);

/**
 * \brief Set Timer1 waveform generation mode
 *
 * \param wgm TC1 wg mode.
 */
void tc1_set_wgm(enum tc1_wg_mode_t wgm);

/**
 * \brief Set the TC interrupt
 *
 * \param tc TC module.
 * \param interrupt Interrupt source
 * \param set Set or clear 
 */
void tc_set_interrupt(enum tc_module_t tc, enum tc_interrupt_t interrupt,
		enum tc_int_set_t set);

/**
 * \brief Set TC overflow interrupt callback function
 *
 * This function allows the caller to set and change the interrupt callback
 * function. Without setting a callback function the interrupt handler in the
 * driver will only clear the interrupt flags.
 *
 * \param tc TC module.
 * \param callback Reference to a callback function
 */
void tc_set_overflow_interrupt_callback(enum tc_module_t tc,
		tc_callback_t callback);

#endif /* TC_H */
