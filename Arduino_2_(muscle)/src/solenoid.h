#include <avr/io.h>
#include <util/delay.h>

#define SOLENOID_0_PIN PC0
#define SOLENOID_1_PIN PC1
#define SOLENOID_2_PIN PC2


/*
@ functii pentru actionarea solenoidelor de punctare
@ comanda este facuta prin tranzistori
@ ne uitam la capul de punctare top-down
@
@
@
@ ==============================================
@ 
@
@                  ••     PIN 0
@                  ••
@
@
@                  ••     PIN 1
@                  ••
@
@
@                  ••     PIN 2
@                  ••
@
@ ============================================
*/


class Solenoid {
    public:
    Solenoid() {
        DDRC |= (1 << SOLENOID_0_PIN) | (1 << SOLENOID_1_PIN) | (1 << SOLENOID_2_PIN);
    }

    void push_pin_0() {
        PORTC |= (1 << SOLENOID_0_PIN);
        _delay_ms(300);
        PORTC &= ~(1 << SOLENOID_0_PIN);
    }

    void push_pin_1() {
        PORTC |= (1 << SOLENOID_1_PIN);
        _delay_ms(300);
        PORTC &= ~(1 << SOLENOID_1_PIN);
    }

    void push_pin_2() {
        PORTC |= (1 << SOLENOID_2_PIN);
        _delay_ms(300);
        PORTC &= ~(1 << SOLENOID_2_PIN);
    }

    void push(uint8_t code) {

        if (code & 0b000001) {
            _delay_ms(300); // delay pentru a asigura curent de actionare (2A)
            push_pin_2();
        }


        if (code & 0b000010) {
            _delay_ms(100); // delay pentru a asigura curent de actionare (2A)
            push_pin_1();
        }


        if (code & 0b000100) {
            _delay_ms(100); // delay pentru a asigura curent de actionare (2A)
            push_pin_0();
        }
        _delay_ms(100); // delay pentru a asigura finalizarea punctarii de pe o coloana
    }

};