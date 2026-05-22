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

void usart_print_string(const char* str) {
    while (*str) usart_transmit((unsigned char)(*str++));
}

/* ================================================================
   PROTOCOL - Arduino 1 conduce ritmul

   HANDSHAKE
     1 -> 2 : SYN (repetat pana primeste SYN inapoi)
     2 -> 1 : SYN  (acest arduino raspunde)

   DATE
     1 -> 2 : <caracter>
     2 -> 1 : ACK  (acest arduino confirma)

   FINALIZARE
     1 -> 2 : EOT
     2 -> 1 : ACK  (acest arduino confirma)
   ================================================================ */


/*
@ HANDSHAKE - Arduino 2 asteapta SYN de la Arduino 1, raspunde cu SYN
@ Blocant, ignora orice altceva pana primeste SYN
*/
void usart_protocol_send_syn() {
    while (1) {
        unsigned char b = usart_receive();
        if (b == SYN) {
            usart_transmit(SYN);
            // dam timp lui Arduino 1 sa fie gata sa trimita date
            _delay_ms(10);
            return;
        }
    }
}


/*
@ DATE/FINALIZARE - Arduino 2 asteapta un caracter sau EOT de la Arduino 1
@ Daca primeste un caracter normal, trimite ACK si returneaza caracterul
@ Daca primeste EOT, trimite ACK, opreste USART si returneaza EOT
*/
unsigned char usart_protocol_send_ack() {
    unsigned char b = usart_receive();
    _delay_ms(10);
    usart_transmit(ACK);
    if (b == EOT) {
        _delay_ms(100);
        usart_stop();
    }
    return b;
}