#pragma once

#include <avr/io.h>
#include <util/delay.h>

#define BAUD 9600
#define F_CPU 16000000UL
#define MYUBRR ((F_CPU / (BAUD * 16UL)) - 1)

#define SYN 0x16
#define ACK 0x06
#define EOT 0x04

void usart_init() {
    UBRR0H = (unsigned char)(MYUBRR >> 8);
    UBRR0L = (unsigned char)(MYUBRR);
    UCSR0B = (1 << RXEN0) | (1 << TXEN0);
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);
    UCSR0A &= ~(1 << U2X0);
}

void usart_transmit(unsigned char data) {
    while (!(UCSR0A & (1 << UDRE0)));
    UDR0 = data;
}

unsigned char usart_receive() {
    while (!(UCSR0A & (1 << RXC0)));
    return UDR0;
}

void usart_stop() {
    UCSR0B = 0;
}

void usart_print_char(char c) {
    usart_transmit((unsigned char)c);
}

/* ================================================================
   PROTOCOL - Arduino 1 conduce ritmul

   HANDSHAKE
     1 -> 2 : SYN (repetat pana primeste SYN inapoi)
     2 -> 1 : SYN

   DATE
     1 -> 2 : <caracter>
     2 -> 1 : ACK

   FINALIZARE
     1 -> 2 : EOT
     2 -> 1 : ACK
   ================================================================ */


/*
@ HANDSHAKE - Arduino 1 trimite SYN in bucla pana primeste SYN inapoi
@ Returneaza 1 daca handshake-ul a reusit
*/
uint8_t usart_protocol_wait_for_syn() {

    while (1) {
        usart_transmit(SYN);
        _delay_ms(10);

        if (UCSR0A & (1 << RXC0)) {
            unsigned char b = UDR0;
            if (b == SYN) {
                // dam timp lui Arduino 2 sa fie gata sa primeasca date
                _delay_ms(50);
                return 1;
            }
        }
    }

}


/*
@ DATE - Arduino 1 trimite caracterul si asteapta ACK
@ Returneaza 1 daca a primit ACK, 0 altfel
*/
uint8_t usart_protocol_wait_for_ack(char character) {
    usart_transmit((unsigned char)character);
    unsigned char b = usart_receive();
    if (b == ACK) return 1;
    return 0;
}


/*
@ FINALIZARE - Arduino 1 trimite EOT si asteapta ACK
@ Returneaza 1 daca a primit ACK, 0 altfel
*/
uint8_t usart_protocol_wait_for_eot() {
    usart_transmit(EOT);
    unsigned char b = usart_receive();
    if (b == ACK) {
        usart_stop();
        return 1;
    }
    return 0;
}