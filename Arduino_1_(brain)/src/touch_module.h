#ifndef TOUCH_H
#define TOUCH_H
#include <avr/io.h>
#include <util/delay.h>

#define MASK 0b00000111

/*
@ Structura pentru a stoca coordonatele și starea atingerii
*/
struct TouchPoint {
    int16_t x, y;
    bool pressed;
};

class Touch {
public:
    /*
    @ ADEN - Porneste adc
    @ ADPS - Prescalar 128
    @ REFS0 - Referinta AVcc
    */
    void init() {
        ADCSRA |= (1 << ADEN);
        ADCSRA |= (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0);
        ADMUX = (1 << REFS0);
    }

    /*
    @ Citeste coordonatele atingerii și starea de apăsare
    @ XM -> x minus -> PC2 (LCD_RS)
    @ XP -> x plus  -> PB0 (LCD_D0)
    @ YM -> y minus -> PB1 (LCD_D1)
    @ YP -> y plus  -> PC3 (LCD_CS)
    */
    TouchPoint readTouch() {
        TouchPoint p = {0, 0, false};

        // --- DETECTIE APASARE (YP si YM ca input, XP=LOW, XM=LOW) ---
        DDRB |=  (1 << PB0);  PORTB &= ~(1 << PB0);
        DDRB |=  (1 << PB1);  PORTB &= ~(1 << PB1);
        DDRC &= ~(1 << PC3);  PORTC &= ~(1 << PC3);
        DDRC &= ~(1 << PC2);  PORTC &= ~(1 << PC2);
        _delay_us(10);

        bool touched = !(PINC & (1 << PC3));
        if (!touched) {
            restoreLCD();
            p.pressed = false;
            return p;
        }
        _delay_ms(50);

        // --- CITIRE X (XP=PB0 HIGH, XM=PC2 LOW, citire pe YP=PC3=A3) ---
        DDRB |=  (1 << PB0);  PORTB |=  (1 << PB0);
        DDRC |=  (1 << PC2);  PORTC &= ~(1 << PC2);
        DDRC &= ~(1 << PC3);  PORTC &= ~(1 << PC3);
        DDRB &= ~(1 << PB1);  PORTB &= ~(1 << PB1);
        _delay_us(500);
        p.x = readADC(3);

        // --- CITIRE Y (YP=PC3 HIGH, YM=PB1 LOW, citire pe XM=PC2=A2) ---
        DDRC |=  (1 << PC3);  PORTC |=  (1 << PC3);
        DDRB |=  (1 << PB1);  PORTB &= ~(1 << PB1);
        DDRC &= ~(1 << PC2);  PORTC &= ~(1 << PC2);
        DDRB &= ~(1 << PB0);  PORTB &= ~(1 << PB0);
        _delay_us(500);
        p.y = readADC(2);

        restoreLCD();

        // --- FILTRARE ZGOMOT  ---
        if (p.x > 60 && p.x < 950 && p.y > 60 && p.y < 950) {
            p.pressed = true;
        } else {
            p.pressed = false;
        }

        return p;
    }

    int8_t read_arrows() {
        // --- citim o singura data si verificam daca e stabila ---
        TouchPoint first = readTouch();
        if (!first.pressed) return 0;

        _delay_ms(20);

        TouchPoint second = readTouch();
        if (!second.pressed) return 0;

        Serial.print("Read touch: x="); Serial.print(first.x);
        Serial.print(", y="); Serial.print(first.y);
        Serial.print(" | x="); Serial.print(second.x);
        Serial.print(", y="); Serial.println(second.y);


        // --- verificam daca cele doua citiri sunt consistente ---
        if (abs(first.x - second.x) > 50 || abs(first.y - second.y) > 50) return 0;

        // --- folosim media celor doua citiri ---
        int16_t x = (first.x + second.x) / 2;
        int16_t y = (first.y + second.y) / 2;


        if (x > 350 && x < 560 && y > 130 && y < 280) {
            Serial.println("x: " + String(x) + " y: " + String(y));
            return -1;
        } else if (x > 120 && x < 330 && y > 130 && y < 290) {
            Serial.println("x: " + String(x) + " y: " + String(y));
            return 1;
        } else if (x > 350 && x < 560 && y > 300 && y < 940) {
            Serial.println("x: " + String(x) + " y: " + String(y));
            return 2;
        }

        return 0;
    }

private:
    /*
    @ Restaureaza toti pinii LCD dupa citirea touch
    @ RD(PC0)=1, WR(PC1)=1, RS(PC2)=1, CS(PC3)=0, RST(PC4)=1
    */
    void restoreLCD() {
        DDRB &= ~((1 << PB0) | (1 << PB1));
        PORTB &= ~((1 << PB0) | (1 << PB1));
        DDRC  |=  (1 << PC0) | (1 << PC1) | (1 << PC2) | (1 << PC3) | (1 << PC4);
        PORTC |=  (1 << PC0) | (1 << PC1) | (1 << PC4);
        PORTC &= ~(1 << PC3);
        DDRD  |=  0b11111100;
        DDRB  |=  (1 << PB0) | (1 << PB1);
    }

    /*
    @ Citeste valoarea de pe canalul specificat cu oversampling
    */
    uint16_t readADC(uint8_t channel) {
        ADMUX = (1 << REFS0) | (channel & MASK);

        // prima citire ignorata (canal tocmai schimbat)
        ADCSRA |= (1 << ADSC);
        while (ADCSRA & (1 << ADSC));

        // oversampling pe 4 citiri
        uint32_t sum = 0;
        for (uint8_t i = 0; i < 4; i++) {
            ADCSRA |= (1 << ADSC);
            while (ADCSRA & (1 << ADSC));
            sum += ADC;
        }

        return (uint16_t)(sum / 4);
    }
};

#endif
