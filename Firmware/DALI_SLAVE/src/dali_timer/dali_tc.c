/**
 * \file
 *
 * \brief configure dali slave TC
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
#include "compiler.h"
#include "dali_bit.h"
#include "tc.h"

void dali_tc_init(void)
{
	/* Timer0 clock no prescaling */
	tc_write_clock_source(TC0, TC_CLKSEL_DIV1_gc);
	/* Enable overflow interrupt */
	tc_set_interrupt(TC0, TC_INT_OVERFLOW, TC_INT_ENABLE);
	tc_set_overflow_interrupt_callback(TC0, dali_bit_timer_interrupt);

	/* Timer1 clock with 8 prescaling */
	tc_write_clock_source(TC1, TC_CLKSEL_DIV8_gc);
	/* OC1B in Compare Match, PB2 output, non-inverting, Fast PWM,
	 * ICR1 is top*/
	TCCR1A = (0 << COM1A1) | (0 << COM1A0) | (1 << COM1B1) |
			(0 << COM1B0) | (1 << WGM11) | (0 << WGM10);
	TCCR1B |= (1 << WGM13) | (1 << WGM12);

	/* Used as top value for PWM, 0x0fff makes this a 12-bit PWM */
	ICR1 = TC1_TOP;
	/* Clear counter */
	TCNT1 = 0;
	/* Enable Timer/Counter1 overflow interrupt */
	tc_set_interrupt(TC1, TC_INT_OVERFLOW, TC_INT_ENABLE);
}
