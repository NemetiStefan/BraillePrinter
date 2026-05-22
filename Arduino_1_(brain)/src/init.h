// #include <avr/io.h>
#include <avr/interrupt.h>

/*
@ 1. Functie de initializare de care are nevoie mcufriend pentru a functiona corect
@    Este o reimplementre bare metal
@    Configuram timer0 la Fast PWM, cu prescaler 64, pentru a avea un timer de baza pentru delay-uri si alte operatiuni
@
@ 2. Configuram si ADC-ul pentru vca ecranul are touchscreen
*/

void init_timer_adc_for_lcd() {
    cli();

    //timer0
    TCCR0A = (1 << WGM01) | (1 << WGM00);    
    TCCR0B = (1 << CS01) | (1 << CS00);
    TIMSK0 = (1 << TOIE0);

    //ADC
    ADCSRA = (1 << ADEN) | (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0);

    sei();
}
