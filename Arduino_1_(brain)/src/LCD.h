#include <avr/io.h>
#include <Adafruit_GFX.h>
#include <MCUFRIEND_kbv.h>

/*
@ constante
*/
#define WIDTH tft.width()
#define HEIGHT tft.height()

#define Bun_Venit_size 4
#define Continua_size 3

#define Bun_venit_offset_y 3.5
#define Continua_offset_y 1.2

#define ARROW_SIZE 70



/*
@ SCHEMA DE DECLARARE A PUNCTELOR IN FUNCTIE DE NUMERE
@           0 - stanga sus              3 - dreapta sus
@           1 - stanga mijloc          4 - dreapta mijloc
@           2 - stanga jos            5 - dreapta jos
*/

const uint8_t braille_codification[] PROGMEM = {
    0b00000000, // 0
    0b00000001, // A (PUNCTUL 1)
    0b00000011, // B (PUNCTELE 1, 2)
    0b00001001, // C (PUNCTELE 1, 4)
    0b00011001, // D (PUNCTELE 1, 4, 5)
    0b00010001, // E (PUNCTELE 1, 5)
    0b00001011, // F (PUNCTELE 1, 2, 4)
    0b00011011, // G (PUNCTELE 1, 2, 4, 5)
    0b00010011, // H (PUNCTELE 1, 2, 5)
    0b00001010, // I (Punctele 2, 4)
    0b00011010, // J (Punctele 2, 4, 5)
    0b00000101, // K (Punctele 1, 3)
    0b00000111, // L (Punctele 1, 2, 3)
    0b00001101, // M (Punctele 1, 3, 4)
    0b00011101, // N (Punctele 1, 3, 4, 5)
    0b00010101, // O (Punctele 1, 3, 5)
    0b00001111, // P (Punctele 1, 2, 3, 4)
    0b00011111, // Q (Punctele 1, 2, 3, 4, 5)
    0b00010111, // R (Punctele 1, 2, 3, 5)
    0b00001110, // S (Punctele 2, 3, 4)
    0b00011110, // T (Punctele 2, 3, 4, 5)
    0b00100101, // U (Punctele 1, 3, 6)
    0b00100111, // V (Punctele 1, 2, 3, 6)
    0b00111010, // W (Punctele 2, 4, 6)
    0b00101101, // X (Punctele 1, 3, 4, 6)
    0b00111101, // Y (Punctele 1, 3, 4, 5, 6)
    0b00110101, // Z (Punctele 1, 3, 5, 6)
    0b00000000, // spațiu (fără puncte)
    0b00011010, // 0 (Punctele 2, 4, 5)
    0b00000001, // 1 (Punctul 1)
    0b00000011, // 2 (Punctele 1, 2)
    0b00001001, // 3 (Punctele 1, 4)
    0b00011001, // 4 (Punctele 1, 4, 5)
    0b00010001, // 5 (Punctele 1, 5)
    0b00001011, // 6 (Punctele 1, 2, 4)
    0b00011011, // 7 (Punctele 1, 2, 4, 5)
    0b00010011, // 8 (Punctele 1, 2, 5)
    0b00001010, // 9 (Punctele 2, 4)
    0b00100110, // ? (Punctele 2, 3, 6)
    0b00010110, // ! (Punctele 2, 3, 5)
    0b00101111, // & (Punctele 1, 2, 3, 4, 6)
    0b00000010, // , (Punctul 2)
    0b00100100, // _ (Punctele 3, 6)
    0b00110010, // . (Punctele 2, 5, 6)
    0b00111100, // # (Punctele 3, 4, 5, 6)
    0b00000110, // ; (Punctele 2, 3)
    0b00010010, // : sau - (Punctele 2, 5)
    0b00110100, // " (Punctele 3, 5, 6)
    0b00110110, // ()(Punctele 2, 3, 5, 6)
    0b00001100, // / (Punctele 3, 4)
    0b00101100, // @ (Punctele 4, 5, 6)
    0b00010110, // + (Punctele 2, 3, 5)
    0b00010100, // * (Punctele 3, 5)
 
};


/*
@ Functie de initializare a LCD-ului
@
@ 1. Configuram pinii de control ai LCD-ului ca output
@ 2. Initializam restul
@
@ return: ID-ul LCD-ului
*/
uint16_t init_lcd(MCUFRIEND_kbv &tft) {
    DDRC |= (1 <<PC0) | (1 << PC1) | (1 << PC2) | (1 << PC3) | (1 << PC4);

    DDRD |= (1 << DDD3);
    PORTD |= (1 << PD3);

    uint16_t id = tft.readID();
    tft.begin(id);
    tft.setRotation(3);
    tft.fillScreen(0x0000);
    return id;
}


/*
@ Meniul de start care are un buton "continua" animat
*/
void render_start_menu(MCUFRIEND_kbv &tft, float continue_pos_y) {
    tft.setTextSize(Bun_Venit_size);

    int16_t x_text, y1_text;
    uint16_t w, h;
    tft.getTextBounds("Bun venit!", 0, 0, &x_text, &y1_text, &w, &h);

    tft.setCursor((WIDTH - w) / 2, (HEIGHT - h) / Bun_venit_offset_y);
    tft.setTextColor(0xFFFF);
    tft.print("Bun venit!");


    tft.setTextSize(Continua_size);
    tft.getTextBounds("Continua", 0, 0, &x_text, &y1_text, &w, &h);
    tft.setCursor((WIDTH - w) / 2, (HEIGHT - h)/ Continua_offset_y + continue_pos_y);
    tft.setTextColor(0xFFFF);
    tft.print("Continua"); 
}

/*
@ Functie care deseneaza o sageata
@ se poate selecta orientarea (sus, jos)
*/
void drawStepArrow(int16_t x, int16_t y, int16_t size, uint16_t color,MCUFRIEND_kbv &tft,bool isDown) {
    tft.drawRect(x, y, size, size, color); // Rama
    
    int16_t midX = x + size / 2;
    int16_t p = size / 4;
    
    int16_t yTip = isDown ? (y + size - p) : (y + p);
    int16_t yBase = isDown ? (y + p) : (y + size - p);
    int16_t yWing = isDown ? (yTip - p) : (yTip + p);

    tft.drawLine(midX, yTip, midX, yBase, color);
    tft.fillTriangle(midX, yTip, midX - p/1.5, yWing, midX + p/1.5, yWing, color);
}


/*
@ Functie care randeaza doar numele unui fisier, mai usor pe procesor sa randam doar numele
*/
void drawFileName(const char* filename, MCUFRIEND_kbv &tft, bool isSelected) {
    tft.setTextSize(2);
    int16_t x_text, y1_text;
    uint16_t w, h;
    tft.getTextBounds(filename, 0, 0, &x_text, &y1_text, &w, &h);

    if (isSelected) {
        tft.setTextColor(0x0000); // Text negru pe fundal alb
        tft.setCursor((ARROW_SIZE + (WIDTH - ARROW_SIZE - w) / 2), HEIGHT - 2 * ARROW_SIZE + (ARROW_SIZE - h) / 2);
    } else {
        tft.setCursor((ARROW_SIZE + (WIDTH - ARROW_SIZE - w) / 2), HEIGHT - ARROW_SIZE + (ARROW_SIZE - h) / 2);
        tft.setTextColor(0xFFFF); // Text alb pe fundal negru
    }

    tft.print(filename);
}



/*
@ randeaza numele, doua butoate (sagetile) si p cutie alba unde vine textul "selectat"
*/
void render_file_selection_menu(MCUFRIEND_kbv &tft) {
    tft.setTextSize(2);

    int16_t x_text, y1_text;
    uint16_t w, h;

    tft.getTextBounds("Selectati fisierul:", 0, 0, &x_text, &y1_text, &w, &h);
    tft.setCursor((WIDTH - w) / 2, (HEIGHT - h) / 5);
    tft.setTextColor(0xFFFF);
    tft.print("Selectati fisierul:");

    drawStepArrow(0, HEIGHT - ARROW_SIZE, ARROW_SIZE, 0xFFFF, tft, true);
    drawStepArrow(0, HEIGHT - 2 *ARROW_SIZE, ARROW_SIZE, 0xFFFF, tft, false);

    tft.fillRect(ARROW_SIZE, HEIGHT - 2 * ARROW_SIZE , WIDTH - ARROW_SIZE, ARROW_SIZE, 0xFFFF);//patratul de selectat

}


/*
@ Functie care randeaza meniul de selectie a fisierului
@ curata spi!!
*/
void ui_render_selection(MCUFRIEND_kbv &tft,const char* name1, const char* name2) {

    if (name1[0] != '\0') {
        drawFileName((char*)name1, tft, true);
    }
    if (name2[0] != '\0') {
        drawFileName((char*)name2, tft, false);
    }

}

void ui_clear_selection(MCUFRIEND_kbv &tft) {
    tft.fillRect(ARROW_SIZE, HEIGHT - 2 * ARROW_SIZE , WIDTH - ARROW_SIZE, 2 * ARROW_SIZE, 0x0000);
    tft.fillRect(ARROW_SIZE, HEIGHT - 2 * ARROW_SIZE , WIDTH - ARROW_SIZE, ARROW_SIZE, 0xFFFF);
}


/*
@ Functie care afiseaza un mesaj de eroare in caz ca montarea cardului SD esueaza
*/
void mount_failed(MCUFRIEND_kbv &tft) {
    tft.fillScreen(0x0000);

    tft.setTextSize(2);
    int16_t x_text, y1_text;
    uint16_t w, h;
    tft.getTextBounds("Eroare la montare!", 0, 0, &x_text, &y1_text, &w, &h);
    tft.setCursor((WIDTH - w) / 2, (HEIGHT - h) / 2);

    tft.setTextColor(0xF800);
    tft.print("Eroare la montare!");

    _delay_ms(2000);
}

/*
@ eroare la deschiderea fiserului
*/
void open_file_failed(MCUFRIEND_kbv &tft) {
    tft.fillScreen(0x0000);

    tft.setTextSize(2);
    int16_t x_text, y1_text;
    uint16_t w, h;
    tft.getTextBounds("Eroare la deschiderea fisierului!", 0, 0, &x_text, &y1_text, &w, &h);
    tft.setCursor((WIDTH - w) / 2, (HEIGHT - h) / 2);

    tft.setTextColor(0xF800);
    tft.print("Eroare la deschiderea fisierului!");

    _delay_ms(2000);
}


/*
@ randeaza bara de progres
*/
void updateProgressBar(uint8_t percent, MCUFRIEND_kbv &tft) {
    int barWidth = 280; // Latimea totala a barei in pixeli
    int barHeight = 30;
    int x = 20;
    int y = 190; 

    int progressPx = (percent * barWidth) / 100;
    tft.drawRect(x, y, barWidth, barHeight, 0xFFFF); // Contur alb
    tft.fillRect(x, y, progressPx, barHeight, 0x07E0); // Verde
}


/*
@ functie care returneaza un pattern de puncte Braille pentru un caracter dat
*/
uint8_t getBraillePattern(char c) {
    if (c >= 'a' && c <= 'z') return pgm_read_byte(&braille_codification[c - 'a' + 1]);
    if (c >= 'A' && c <= 'Z') return pgm_read_byte(&braille_codification[c - 'A' + 1]);
    if (isDigit(c)) return pgm_read_byte(&braille_codification[c - '0' + 28]);
    switch (c) {
        case '?': return pgm_read_byte(&braille_codification[38]);
        case '!': return pgm_read_byte(&braille_codification[39]);
        case '&': return pgm_read_byte(&braille_codification[40]);
        case ',': return pgm_read_byte(&braille_codification[41]);
        case '_': return pgm_read_byte(&braille_codification[42]);
        case '.': return pgm_read_byte(&braille_codification[43]);
        case '#': return pgm_read_byte(&braille_codification[44]);
        case ';': return pgm_read_byte(&braille_codification[45]);
        case ':': return pgm_read_byte(&braille_codification[46]);
        case '-': return pgm_read_byte(&braille_codification[46]);
        case '"': return pgm_read_byte(&braille_codification[47]);
        case '(': return pgm_read_byte(&braille_codification[48]);
        case ')': return pgm_read_byte(&braille_codification[48]);
        case '/': return pgm_read_byte(&braille_codification[49]);
        case '@': return pgm_read_byte(&braille_codification[50]);
        case '+': return pgm_read_byte(&braille_codification[51]);
        case '*': return pgm_read_byte(&braille_codification[52]);
        default: return 0; // Caracter nevalid sau fără reprezentare Braille
    }
    return 0;
}

/*
@ functie care afiseaza un caracter pe ecran
*/
void tft_print_char(char c, MCUFRIEND_kbv &tft) {

    tft.fillRect(40, 50, 90, 90, 0x0000); // Curățăm zona pentru caracter
    tft.setTextSize(8);
    tft.setTextColor(0xFFFF);
    tft.setCursor(70, 60);
    tft.print(c);

    for (int i = 0; i < 6; i++) {
        uint16_t dotColor = (getBraillePattern(c) & (1 << i)) ? 0xF800 : 0xFFFF; // rosu dacă punctul este activ, alb altfel
        int dotX = 210 + (i / 3) * 30;
        int dotY = 60 + (i % 3) * 30;
        tft.fillCircle(dotX, dotY, 10, dotColor);
    }
}


/*
@ functie care indica faptul ca s-a terminat printarea unui fisier
*/
void done_printing_file(MCUFRIEND_kbv &tft) {

    tft.fillScreen(0x0000);
    tft.setTextSize(4);
    int16_t x_text, y1_text;
    uint16_t w, h;
    tft.getTextBounds("Printare", 0, 0, &x_text, &y1_text, &w, &h);
    tft.setCursor((WIDTH - w) / 2, (HEIGHT - h) / 2 - 40);
    tft.setTextColor(0xFFFF);
    tft.print("Printare");

    tft.getTextBounds("finalizata!", 0, 0, &x_text, &y1_text, &w, &h);
    tft.setCursor((WIDTH - w) / 2, (HEIGHT - h) / 2);
    tft.setTextColor(0xFFFF);
    tft.print("finalizata!");
}


/*
@ eroare la initierea protocolului de usart
*/
void usart_protocol_failed(MCUFRIEND_kbv &tft) {
    tft.fillScreen(0x0000);

    tft.setTextSize(2);
    int16_t x_text, y1_text;
    uint16_t w, h;
    tft.getTextBounds("Eroare la protocolul usart!", 0, 0, &x_text, &y1_text, &w, &h);
    tft.setCursor((WIDTH - w) / 2, (HEIGHT - h) / 2);

    tft.setTextColor(0xF800);
    tft.print("Eroare la protocolul usart!");

    _delay_ms(2000);
}