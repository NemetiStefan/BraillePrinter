#include "avr/io.h"

void init_timer_1() {
    TCCR1B |= (1 << WGM12);
    TCCR1B |= (1 << CS01); 
    OCR1A = 60000;
    TIMSK1 |= (1 << OCIE1A);
}

void stop_timer_1() {
    TIMSK1 &= ~(1 << OCIE1A);
    TCCR1B &= ~((1 << CS11) | (1 << CS10));
    TCCR1B &= ~(1 << WGM12);
    OCR1A = 0;
}


/*
@ Functie care forteaza resetarea microcontroller-ului folosind watchdog-ul
*/
void force_reset() {
    asm volatile ("wdr");
    WDTCSR |= (1 << WDCE) | (1 << WDE);
    WDTCSR = (1 << WDE) | (1 << WDP2) | (1 << WDP1) | (1 << WDP0);
    while(1);
}

/*
@ Functie care dezactiveaza watchdog-ul pentru a preveni resetarea nedorita a microcontroller-ului
*/
void stop_watchdog() {
    MCUSR &= ~(1 << WDRF); //stergerea flag reset
    WDTCSR |= (1 << WDCE) | (1 << WDE);
    WDTCSR = 0x00;
}