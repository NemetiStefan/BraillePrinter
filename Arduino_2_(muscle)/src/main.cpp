#include <avr/io.h>
#include <util/delay.h>
#include <stdlib.h>

#include "usart.h"
#include "stepper.h"
#include "timer.h"
#include "solenoid.h"

#define ISOLATION_MASK_FIRST 0b00000111
#define ISOLATION_MASK_SECOND  0b00111000
#define UPPERCASE '^'
#define NUMBER_START '#'


uint8_t numbers_on = 0;

/*
@ SCHEMA DE DECLARARE A PUNCTELOR IN FUNCTIE DE NUMERE
@           0 - stanga sus              3 - dreapta sus
@           1 - stanga mijloc          4 - dreapta mijloc
@           2 - stanga jos            5 - dreapta jos
*/

// Array ordonat STRICT după tabela ASCII, începând de la caracterul Spațiu (ASCII 32)
const uint8_t braille_codification[] = {
    0b00000000, // 32: spațiu
    0b00010110, // 33: ! (Punctele 2, 3, 5)
    0b00110100, // 34: " (Punctele 3, 5, 6)
    0b00111100, // 35: # (Punctele 3, 4, 5, 6)
    0b00000000, // 36: $ (nealocat)
    0b00000000, // 37: % (nealocat)
    0b00101111, // 38: & (Punctele 1, 2, 3, 4, 6)
    0b00000000, // 39: ' (nealocat)
    0b00110110, // 40: ( (Punctele 2, 3, 5, 6)
    0b00110110, // 41: ) (Punctele 2, 3, 5, 6)
    0b00010100, // 42: * (Punctele 3, 5)
    0b00101100, // 43: + (Punctele 3, 4, 6 - corectat)
    0b00000010, // 44: , (Punctul 2)
    0b00010010, // 45: - (Punctele 2, 5)
    0b00110010, // 46: . (Punctele 2, 5, 6)
    0b00001100, // 47: / (Punctele 3, 4)
    0b00011010, // 48: 0 (Punctele 2, 4, 5)
    0b00000001, // 49: 1 (Punctul 1)
    0b00000011, // 50: 2 (Punctele 1, 2)
    0b00001001, // 51: 3 (Punctele 1, 4)
    0b00011001, // 52: 4 (Punctele 1, 4, 5)
    0b00010001, // 53: 5 (Punctele 1, 5)
    0b00001011, // 54: 6 (Punctele 1, 2, 4)
    0b00011011, // 55: 7 (Punctele 1, 2, 4, 5)
    0b00010011, // 56: 8 (Punctele 1, 2, 5)
    0b00001010, // 57: 9 (Punctele 2, 4)
    0b00010010, // 58: : (Punctele 2, 5)
    0b00000110, // 59: ; (Punctele 2, 3)
    0b00000000, // 60: < (nealocat)
    0b00000000, // 61: = (nealocat)
    0b00000000, // 62: > (nealocat)
    0b00100110, // 63: ? (Punctele 2, 3, 6)
    0b00111000, // 64: @ (Punctele 4, 5, 6 - corectat)
    0b00000001, // 65: A (Punctul 1)
    0b00000011, // 66: B (Punctele 1, 2)
    0b00001001, // 67: C (Punctele 1, 4)
    0b00011001, // 68: D (Punctele 1, 4, 5)
    0b00010001, // 69: E (Punctele 1, 5)
    0b00001011, // 70: F (Punctele 1, 2, 4)
    0b00011011, // 71: G (Punctele 1, 2, 4, 5)
    0b00010011, // 72: H (Punctele 1, 2, 5)
    0b00001010, // 73: I (Punctele 2, 4)
    0b00011010, // 74: J (Punctele 2, 4, 5)
    0b00000101, // 75: K (Punctele 1, 3)
    0b00000111, // 76: L (Punctele 1, 2, 3)
    0b00001101, // 77: M (Punctele 1, 3, 4)
    0b00011101, // 78: N (Punctele 1, 3, 4, 5)
    0b00010101, // 79: O (Punctele 1, 3, 5)
    0b00001111, // 80: P (Punctele 1, 2, 3, 4)
    0b00011111, // 81: Q (Punctele 1, 2, 3, 4, 5)
    0b00010111, // 82: R (Punctele 1, 2, 3, 5)
    0b00001110, // 83: S (Punctele 2, 3, 4)
    0b00011110, // 84: T (Punctele 2, 3, 4, 5)
    0b00100101, // 85: U (Punctele 1, 3, 6)
    0b00100111, // 86: V (Punctele 1, 2, 3, 6)
    0b00111010, // 87: W (Punctele 2, 4, 5, 6)
    0b00101101, // 88: X (Punctele 1, 3, 4, 6)
    0b00111101, // 89: Y (Punctele 1, 3, 4, 5, 6)
    0b00110101, // 90: Z (Punctele 1, 3, 5, 6)
    0b00000000, // 91: [ (nealocat)
    0b00000000, // 92: \ (nealocat)
    0b00000000, // 93: ] (nealocat)
    0b00100000, // 94: ^ (Punctul 6)
    0b00100100  // 95: _ (Punctele 3, 6)
};



void punch_character(Stepper& stepper, Stepper& tambur, Solenoid& solenoid, char c) {


    uint8_t code = braille_codification[c - 32];
    
    if(code == 0) {
        stepper.step(COLUMN_SPACE_BETWEEN, LEFT);
        stepper.step(COLUMN_SPACE_BETWEEN, LEFT);
        return;
    }

    solenoid.push(code & ISOLATION_MASK_FIRST);
    stepper.step(COLUMN_SPACE_BETWEEN, LEFT);
    solenoid.push((code & ISOLATION_MASK_SECOND) >> 3);

    stepper.step(COLUMN_SPACE_BETWEEN, LEFT);
    
}

void paper_feed_out(Stepper& tambur, Stepper& stepper) {
    stepper.step(MAX_HEAD - stepper.current_position, LEFT); // aduce capul inapoi in pozitia 0
    tambur.step(PAPER_LENGHTH_IN_STEPS - tambur.current_position, PAPER_FEED_DIRECTION);
    stepper.step(MAX_HEAD, RIGHT); // aduce capul inapoi in pozitia 0
}

void carry_return(Stepper& stepper, Stepper& tambur) {
    stepper.step(stepper.current_position, RIGHT);
    tambur.step(PAPER_ROW_SPACE, PAPER_FEED_DIRECTION);
    stepper.current_position = 0; // resetare pozitie cap
}


/* ================ FUNCTIA PRINCIPALA ================ */
void receive_and_print(Stepper& stepper, Stepper& tambur, Solenoid& solenoid) {
    tambur.step(PAPER_FEED_STEPS, PAPER_FEED_DIRECTION); 
    
    while (1) {
        unsigned char c = usart_protocol_send_ack();

        /* ================== CARACTERE SPECIALE ================== */
        if (c == EOT) break; 
        if (c == '\n') {carry_return(stepper, tambur); continue;}
        if (c == '\t') {stepper.step(TAB_SPACE, LEFT); continue;}
        if (c == '\r') continue; 

        // Resetăm modul "numere" dacă primim ORICE nu este cifră
        if (!(c >= '0' && c <= '9')) {
            numbers_on = 0; 
        }

        // 1. Caz Majusculă (înainte de a converti literele)
        if (c >= 'A' && c <= 'Z') {
            if (MAX_HEAD - stepper.current_position <  4 * COLUMN_SPACE_BETWEEN) {
                carry_return(stepper, tambur);
            }
            punch_character(stepper, tambur, solenoid, UPPERCASE);
            punch_character(stepper, tambur, solenoid, c);
            continue;
        } 

        // 2. IMPORTANT: Convertim literele mici în mari pentru a găsi codul în array
        if (c >= 'a' && c <= 'z') {
            c = c - 32; 
        }

        // 3. Caz Cifre
        if (c >= '0' && c <= '9') {
            if (!numbers_on) { // Prima cifră dintr-un grup
                numbers_on = 1;
                if (MAX_HEAD - stepper.current_position <  4 * COLUMN_SPACE_BETWEEN) {
                    carry_return(stepper, tambur);
                }
                punch_character(stepper, tambur, solenoid, NUMBER_START); 
            } else { // Cifrele următoare
                if (MAX_HEAD - stepper.current_position <  2 * COLUMN_SPACE_BETWEEN) {
                    carry_return(stepper, tambur);
                }
            }
            // Tipărim cifra INDIFERENT dacă am pus sau nu diez
            punch_character(stepper, tambur, solenoid, c);
            continue;
        }

        // 4. SAFETY CHECK: Evităm crash-ul dacă primim caractere ciudate
        if (c < 32 || c > 95) {
            continue; 
        }

        // 5. Caz Normal (spațiu, litere convertite, semne de punctuație)
        if (MAX_HEAD - stepper.current_position <  2 * COLUMN_SPACE_BETWEEN) {
            carry_return(stepper, tambur);
        }

        punch_character(stepper, tambur, solenoid, c);
    }

    paper_feed_out(tambur, stepper);
    _delay_ms(100);
    force_reset();
}

int main() {
    usart_init();

    stop_watchdog();

    Stepper stepper(PD3, PD2); 
    Stepper tambur(PD5, PD4); 
    Solenoid solenoid;

    usart_protocol_send_syn(); 

    receive_and_print(stepper, tambur, solenoid);

    return 0;
}