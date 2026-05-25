#include <util/delay.h>


#include "init.h"
#include "LCD.h"
#include "timers.h"
#include "touch_module.h"
#include "SimpleSd.h"
#include "usart.h"


#define SD_CS_PORT PORTB
#define SD_CS_PIN PB2

//ID ul global al lcd-ului
volatile uint16_t LCD_ID;

//informatrii pentru randare grafica
volatile float continue_pos_y = 0;
volatile float last_continue_pos_y = 0; 
volatile bool increasing = false;
volatile uint8_t fileIndex = 0;

MCUFRIEND_kbv tft;
Touch touch;
SimpleSD sd(SD_CS_PIN);


/*
@ ISR pentru timerul 1, care va fi folosit pentru a anima butonul de start
*/
ISR(TIMER1_COMPA_vect) {
	if (increasing) {
		continue_pos_y += 1;
		if (continue_pos_y >= 15) {
			increasing = false;
		}
	} else {
		continue_pos_y -= 1;
		if (continue_pos_y <= -15) {
			increasing = true;
		}
	}
}


void final_screen() {
	tft.fillScreen(0x0000);
	done_printing_file(tft);
	force_reset();
}

/*
@ functie care se ocup de citirea de pe cardul sd si animarea unei bare de progres
*/
void file_reading_animation(int fileIndex) {
    tft.fillScreen(0x0000);
    tft.setTextSize(2);

    if (sd.openFile(fileIndex)) {
        uint32_t total = sd.getFileSize();
        char c;

        uint8_t protocol_started = usart_protocol_wait_for_syn();
        if (!protocol_started) {
            usart_protocol_failed(tft);
            usart_print_char('R');
            sd.closeFile();
            force_reset();
        }

        while ((c = sd.getNextChar()) != '\0') {
            uint8_t char_transmitted = usart_protocol_wait_for_ack(c);
            if (char_transmitted == 0) {
                usart_protocol_failed(tft);
                sd.closeFile();
                force_reset();
            }
            tft_print_char(c, tft);
            uint8_t progress = (uint8_t)((sd.getFilePos() * 100) / total);
            updateProgressBar(progress, tft);
        }

        // trimite EOT si asteapta ACK
        uint8_t protocol_ended = usart_protocol_wait_for_eot();
        sd.closeFile();
        if (!protocol_ended) {
            usart_protocol_failed(tft);
            force_reset();
        }

    } else {
        open_file_failed(tft);
        force_reset();
    }
}


/*
@ Meniul de selectie a fisierului, care va fi apelat dupa meniul de start
@ va afisa numele a maxim doua fisiere
*/
void selection_menu() {
    char nume1[13], nume2[13];
    uint8_t index = 0;

    tft.fillScreen(0x0000);
    render_file_selection_menu(tft);

    // Configurare inițială pini
    DDRB |= (1 << DDB1) | (1 << DDB2);
    

    while (true) {

        FilePair pair = sd.getNextTwo(index);
        strncpy(nume1, pair.file1, 13);
        strncpy(nume2, pair.file2, 13);

		//randeaza doar numele, restul e static
        ui_render_selection(tft, nume1, nume2);

		int8_t select_screen_press = touch.read_arrows();

		if (select_screen_press == 2) { // am selectat fisierul
			fileIndex = index;
            file_reading_animation(fileIndex);
			final_screen();

		} else if (select_screen_press == 1) { // next
            if (nume2[0] == '\0') continue;
			ui_clear_selection(tft);
			index++;

		} else if (select_screen_press == -1) { // prev
            if (nume1[0] == '\0') continue;
			ui_clear_selection(tft);
			if (index > 0) index--;		
		}

		delay(100); // debounce pentru touch

    }
}



/*
@ meniul de start, care va fi animat folosind timerul 1
@ trebuie sa fie apasat pe ecran ca sa se mearga mai departe
@ daca sunt probleme c cardul sd, se face force reset
*/
void start_menu() {
	init_timer_1();

	while (1) {
		last_continue_pos_y = continue_pos_y;
		tft.fillRect(40, 160, 240, 90, 0x0000);

		render_start_menu(tft, continue_pos_y);
		
		TouchPoint p = touch.readTouch();
		if (p.pressed) {
			break;
		}
	}

	stop_timer_1();

    if (sd.begin()) {
        if (sd.mount()) {
			selection_menu();
        } else {
            mount_failed(tft);
			force_reset();
		}
    } else {
        mount_failed(tft);
		force_reset();
    }
}




int main(void) {

    uint8_t check = sd.begin() && sd.mount();

	init_timer_adc_for_lcd();
	LCD_ID = init_lcd(tft);
    
	stop_watchdog();

	touch.init();
	usart_init();


	start_menu();
	tft.fillScreen(0x0000);

	cli();
	force_reset();
	return 0;
}

