#pragma once
#include <avr/io.h>
#include <util/delay.h>

#define RIGHT 1
#define LEFT  0

#define MAX_HEAD 510 // cu full step, capul ajunge intr 0 parte in alta
#define COLUMN_SPACE_BETWEEN 10
#define PAPER_FEED_DIRECTION RIGHT
#define PAPER_ROW_SPACE 40
#define PAPER_FEED_STEPS 140
#define PAPER_LENGHTH_IN_STEPS 820
#define TAB_SPACE 40



/*
@ biblioteca pentru folosirea stepper ului
@
@ stepper ul este neidentificat, e dintr-o iprimanta veche, totce stiu e ca e bipolar si
@ probabil merge la 12 v (presupunere validata)
@
@ driver ul folosit este un a4988, la 12 volti. vezi circuitul electriic pentru mai multe detalii de functionare
@
@
@ pini de control care ies din arduino:
@
@ 1. ~ enable
@ 2. ms1, ms2, ms3, - microsteping
@
@ _________________________________
@ |  MS1  |  MS2  |  MS3  |  pas  |
@ |-------------------------------|
@ |   0   |   0   |   0   |   1   |
@ |   1   |   0   |   0   |  1/2  |
@ |   0   |   1   |   0   |  1/4  |
@ |   1   |   1   |   0   |  1/8  |
@ |   1   |   1   |   1   |  1/16 |
@ |_______________________________|
@
@ 3. ~ reset
@
@ 4. ~ sleep
@
@ 5. step
@
@ 6. dir
@
@
@
@ !! conventie pentru simplitate. 
@    -toti pinii de step si dir o sa fie pe portul D
@    -pinii de ms1, ms2, ms3 o sa fie pe portul B
@    -pinii de enable, reset, sleep o sa fie pe portul C ~~~~ pentru acest proiect nu e nevoie de ei
@    -pe portul C se vor afla pinii de control pentru solenoide
@    -
*/

class Stepper {
    uint8_t stepPin;
    uint8_t dirPin;
    uint8_t ms1Pin;
    uint8_t ms2Pin;
    uint8_t ms3Pin;

public:

    int current_position = 0;


    Stepper(uint8_t stp, uint8_t dr,
            uint8_t m1 = 255, uint8_t m2 = 255, uint8_t m3 = 255)
        : stepPin(stp), dirPin(dr), ms1Pin(m1), ms2Pin(m2), ms3Pin(m3)
    {
        // Seteaza step si dir ca OUTPUT de la bun inceput
        DDRD |= (1 << stepPin) | (1 << dirPin);

        // Seteaza ms1, ms2, ms3 ca OUTPUT doar daca sunt folositi
        if (ms1Pin != 255) DDRB |= (1 << ms1Pin);
        if (ms2Pin != 255) DDRB |= (1 << ms2Pin);
        if (ms3Pin != 255) DDRB |= (1 << ms3Pin);

        // Porneste in full-step implicit
        set_microstepping(1);
    }

    /*
     * Executa `steps` pasi in directia `direction`.
     * step_delay_ms = durata jumatate de puls (implicit 2ms => 4ms/pas => ~250 pas/s)
     */
    void step(int steps, uint8_t direction, uint8_t step_delay_ms = 2) {
        // Seteaza directia
        if (direction == RIGHT) {
            PORTD |=  (1 << dirPin);
        } else {
            PORTD &= ~(1 << dirPin);
        }

        _delay_ms(1); // setup time pentru A4988 (minim 200ns, 1ms e safe)

        for (int i = 0; i < steps; i++) {
            PORTD |=  (1 << stepPin);
            _delay_ms(step_delay_ms);
            PORTD &= ~(1 << stepPin);
            _delay_ms(step_delay_ms);
        }

        current_position +=  steps; // cam neortodox, dar si tamburul si capul de citire vor merge amandoi in o singura directie
    }

    /*
     * Seteaza microstepping pe A4988.
     * Valori valide: 1, 2, 4, 8, 16
     */
    void set_microstepping(uint8_t microstep) {
        if (ms1Pin == 255) return; // pini neconfigurati, skip

        // Reseteaza ms1, ms2, ms3
        PORTB &= ~((1 << ms1Pin) | (1 << ms2Pin) | (1 << ms3Pin));

        switch (microstep) {
            case 1:  // 000
                break;
            case 2:  // 100
                PORTB |= (1 << ms1Pin);
                break;
            case 4:  // 010
                PORTB |= (1 << ms2Pin);
                break;
            case 8:  // 110
                PORTB |= (1 << ms1Pin) | (1 << ms2Pin);
                break;
            case 16: // 111
                PORTB |= (1 << ms1Pin) | (1 << ms2Pin) | (1 << ms3Pin);
                break;
            default:
                break; // valoare invalida, ramane full-step
        }
    }
};