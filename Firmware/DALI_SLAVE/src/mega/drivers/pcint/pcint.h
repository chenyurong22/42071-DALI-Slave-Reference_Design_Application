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
#ifndef PCINT_H
#define PCINT_H

typedef void (*pcint_callback_t)(void);

/* Pin change port */
enum pcint_module_t {
	PCINT_PIN_7_0 = 0,
	PCINT_PIN_14_8 = 1,
	PCINT_PIN_23_16 = 2,
};

/* Pin change interrupt enable bit */
enum pcint_pcie_t {
	PCINT_PCIE_PIN_7_0 = PCIE0,
	PCINT_PCIE_PIN_14_8 = PCIE1,
	PCINT_PCIE_PIN_23_16 = PCIE2,
};

/* Pin change interrupt set */
enum pcint_set_t {
	PCINT_DISABLE = 0,
	PCINT_ENABLE = 1,
};

/**
 * \brief Set the PCINT change pin
 *
 * \param pcmsk Pin change port
 * \param pin Change pin
 * \param set Set or clear 
 */
void pcint_set_pin_change(enum pcint_module_t pcmsk, uint8_t pin,
		enum pcint_set_t set);
		
/**
 * \brief Set the PCINT interrupt
 *
 * \param pcie PCINT interrupt enable bit
 * \param set Set or clear 
 */
void pcint_set_interrupt(enum pcint_pcie_t pcie, enum pcint_set_t set);

/**
 * \brief Set PCINT interrupt callback function
 *
 * This function allows the caller to set and change the interrupt callback
 * function. Without setting a callback function the interrupt handler in the
 * driver will only clear the interrupt flags.
 *
 * \param pcint  Pin change port
 * \param callback Reference to a callback function
 */
void pcint_interrupt_callback(enum pcint_module_t pcint,
		pcint_callback_t callback);

#endif /* PCINT_H */
