/**
 * \file
 *
 * \brief PCINT Driver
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
#include "pcint.h"
static pcint_callback_t pcint0_callback;
static pcint_callback_t pcint1_callback;
static pcint_callback_t pcint2_callback;

void pcint_set_pin_change(enum pcint_module_t pcmsk, uint8_t pin, enum pcint_set_t set)
{
	if (pcmsk == PCINT_PIN_7_0) {
		if (set == PCINT_DISABLE) {
			PCMSK0 &= ~(1 << pin);
		} else {
			PCMSK0 |= (1 << pin);
		}
	} else if (pcmsk == PCINT_PIN_14_8) {
		if (set == PCINT_DISABLE) {
			PCMSK1 &= ~(1 << pin);
		} else {
			PCMSK1 |= (1 << pin);
		}
	} else if (pcmsk == PCINT_PIN_23_16) {
		if (set == PCINT_DISABLE) {
			PCMSK2 &= ~(1 << pin);
		} else {
			PCMSK2 |= (1 << pin);
		}
	}
}

void pcint_set_interrupt(enum pcint_pcie_t pcie, enum pcint_set_t set)
{
	if (set == PCINT_DISABLE) {
		PCICR &= ~(1 << pcie);
	} else {
		PCICR |= (1 << pcie);
	}
}

ISR(PCINT0_vect)
{
	if (pcint0_callback) {
		pcint0_callback();
	}
}

ISR(PCINT1_vect)
{
	if (pcint1_callback) {
		pcint1_callback();
	}
}

ISR(PCINT2_vect)
{
	if (pcint2_callback) {
		pcint2_callback();
	}
}

void pcint_interrupt_callback(enum pcint_module_t pcint,
		pcint_callback_t callback)
{
	if (pcint == PCINT_PIN_7_0) {
		pcint0_callback = callback;
	} else if (pcint == PCINT_PIN_14_8) {
		pcint1_callback = callback;
	} else if (pcint == PCINT_PIN_23_16) {
		pcint2_callback = callback;
	}
}