#include <avr/io.h>
#include <util/delay.h>


/*
@ strcutura flosita la file streaming
*/
struct FilePair {
    char file1[13];
    char file2[13];
    uint8_t count;
};

class SimpleSD {
private:
    // metadate ale fiserului de careavem nevoie mai departe
    uint8_t _cs_pin;
    uint32_t partitionStart;
    uint32_t rootDirCluster;
    uint8_t sectorsPerCluster;
    uint16_t reservedSectors;
    uint32_t fatSize;

    uint32_t _fileSize;
    uint32_t _filePos;
    uint16_t _sectorPos;
    uint32_t _currentDataSector;

    // helper pentru citit 32 biti
    uint32_t read32(uint8_t* buf, uint16_t offset) {
        return *(uint32_t*)&buf[offset];
    }

    /*
    @ functii pentru comutare spi
    */
    void csLow() { PORTB &= ~(1 << _cs_pin); }
    
    void csHigh() { 
        PORTB |= (1 << _cs_pin); 
        spiTransfer(0xFF); // Impulsuri de ceas necesare pentru eliberare bus
    }
    
    /*
    @ functia de citire spi
    */
    uint8_t spiTransfer(uint8_t data) {
        SPDR = data;
        while (!(SPSR & (1 << SPIF)));
        return SPDR;
    }

    /*
    @ functia de trimitere comenzi
    */
    uint8_t sendCommand(uint8_t cmd, uint32_t arg) {
        uint8_t response, crc = 0x01;
        
        if (cmd == 0) crc = 0x95; 
        if (cmd == 8) crc = 0x87;

        csLow();
        spiTransfer(0x40 | cmd);
        spiTransfer(arg >> 24);
        spiTransfer(arg >> 16);
        spiTransfer(arg >> 8);
        spiTransfer(arg);
        spiTransfer(crc);

        // asteptam raspunsul
        uint16_t timeout = 0;
        do {
            response = spiTransfer(0xFF);
        } while ((response & 0x80) && ++timeout < 1000);
        
        return response;
    }

    /*
    @ functia auxiliara, formateaza numele ca sa fie usor de afisat pe ecran
    */
    void formatName(uint16_t offset, uint8_t* buf, char* dest) {
        uint8_t p = 0;
        // Numele (8 caractere)
        for (uint8_t j = 0; j < 8; j++) {
            if (buf[offset + j] != ' ') dest[p++] = buf[offset + j];
        }
        dest[p++] = '.';
        // Extensia (3 caractere)
        for (uint8_t j = 8; j < 11; j++) {
            if (buf[offset + j] != ' ') dest[p++] = buf[offset + j];
        }
        dest[p] = '\0';
    }

public:
    // constructor
    SimpleSD(uint8_t cs_pin) : _cs_pin(cs_pin) {}

    /*
    @ functia de initializare card sd, trebuie apelata inainte de orice alta operatie
    @
    @ seteaza pinul de CS ca output
    @ trimite comenzi de reset si initializare
    @ se face initializarea la viteza mica si dupa se trece la viteza mare
    @ citeste MBR-ul pentru a obtine informatii despre partitii
    @ returneaza true daca totul a decurs bine, false daca a fost vreo eroare
    @ daca returneaza false, e recomandat un force reset al placii (deconectare alimentare)
    @ daca returneaza true, cardul este pregatit pentru operatii de citire
    */
    bool begin() {
        // init hardware
        DDRB |= (1 << PB3) | (1 << PB5) | (1 << _cs_pin);
        SPCR = (1 << SPE) | (1 << MSTR) | (1 << SPR1) | (1 << SPR0);
        DDRB &= ~(1 << PB4);
        PORTB &= ~(1 << PB4);
        
        csHigh();

        _delay_ms(500); 

        for (uint8_t i = 0; i < 10; i++) spiTransfer(0xFF);

        // CMD0 - Reset
        if (sendCommand(0, 0) != 0x01) { csHigh(); return false; }
        csHigh();
        _delay_ms(10);

        // CMD8 - Verificare voltaj
        sendCommand(8, 0x1AA);
        for(uint8_t i=0; i<4; i++) spiTransfer(0xFF);
        csHigh();

        _delay_ms(10);

        // ACMD41 - Initializare
        uint16_t retry = 5000;
        while (retry--) {
            sendCommand(55, 0); 
            csHigh();
            if (sendCommand(41, 0x40000000) == 0x00) break;
            csHigh();
            _delay_ms(1);
        }
        
        if (retry == 0) return false;

        // Trecem la viteza mare
        SPCR &= ~((1 << SPR1) | (1 << SPR0));
        csHigh();
        return true;
    }

    /*
    @ functia de curatare a sectorului dupa citire, pentru a elibera cardul pentru alte comenzi
    */
    void flushSector(uint16_t bytesRead) {
        // citim restul de octeti pana la 512
        for (uint16_t i = bytesRead; i < 512; i++) {
            spiTransfer(0xFF);
        }
        // citim si cei 2 octeti de CRC obligatorii la finalul oricarui sector
        spiTransfer(0xFF);
        spiTransfer(0xFF);
        
        csHigh();
    }

    /*
    @ functia de citire a unui sector de pe cardul SD
    */
    bool readSector(uint32_t sector, uint8_t* buffer) {
        if (sendCommand(17, sector) != 0x00) { csHigh(); return false; }
        
        // asteptam token-ul de start (0xFE)
        uint16_t timeout = 0xFFFF;
        while (spiTransfer(0xFF) != 0xFE && --timeout);
        if (timeout == 0) { csHigh(); return false; }
        
        for (uint16_t i = 0; i < 512; i++) {
            buffer[i] = spiTransfer(0xFF);
        }
        
        spiTransfer(0xFF); // ignoram CRC
        spiTransfer(0xFF);
        csHigh();
        return true;
    }

    /*
    @ functia de montare a cardului SD
    */
    bool mount() {
        static uint8_t buffer[512]; // static pentru a evita crash-ul de stiva (RAM)
        
        // citim MBR-ul pentru a obtine offset-ul partitiei primare
        if (!readSector(0, buffer)) return false;
        partitionStart = read32(buffer, 0x1BE + 8);

        // citim sectorul de boot al partitiei pentru a obtine informatii despre structura FAT
        if (!readSector(partitionStart, buffer)) return false;
        sectorsPerCluster = buffer[0x0D];
        reservedSectors = *(uint16_t*)&buffer[0x0E];
        fatSize = read32(buffer, 0x24);
        rootDirCluster = read32(buffer, 0x2C);

        return (buffer[510] == 0x55 && buffer[511] == 0xAA); // validare semnatura boot
    }

    /*
    @ functia de obtinere a urmatoarelor doua fisiere din director
    */
    FilePair getNextTwo(uint16_t skipCount) {
        FilePair pair;
        pair.count = 0;
        pair.file1[0] = '\0';
        pair.file2[0] = '\0';

        // calculam unde incepe zona de date si sectorul radacina (Root Directory)
        uint32_t dataStart = partitionStart + reservedSectors + (2 * fatSize);
        uint32_t rootSector = dataStart + (rootDirCluster - 2) * sectorsPerCluster;

        uint16_t foundSoFar = 0;
        bool endOfDir = false;

        // Iteram prin toate sectoarele clusterului curent
        for (uint8_t sec = 0; sec < sectorsPerCluster && !endOfDir; sec++) {
            
            if (sendCommand(17, rootSector + sec) != 0x00) { csHigh(); return pair; }
            while (spiTransfer(0xFF) != 0xFE); // Asteptam start token

            uint16_t bytesProcessed = 0;

            for (uint16_t i = 0; i < 512; i += 32) {
                uint8_t entry[32];
                for (uint8_t j = 0; j < 32; j++) {
                    entry[j] = spiTransfer(0xFF);
                }
                bytesProcessed += 32;

                if (entry[0] == 0x00) { 
                    endOfDir = true; // sfarsit director definitiv
                    break; 
                } 
                if (entry[0] == 0xE5 || (entry[11] & 0x0F)) continue;

                if (foundSoFar >= skipCount) {
                    char* target = (pair.count == 0) ? pair.file1 : pair.file2;
                    
                    uint8_t p = 0;
                    for (uint8_t j = 0; j < 8; j++) {
                        if (entry[j] != ' ') target[p++] = entry[j];
                    }
                    target[p++] = '.';
                    for (uint8_t j = 8; j < 11; j++) {
                        if (entry[j] != ' ') target[p++] = entry[j];
                    }
                    target[p] = '\0';

                    pair.count++;
                    if (pair.count == 2) {
                        endOfDir = true; // Am gasit perechea, putem opri citirea
                        break;
                    }
                }
                foundSoFar++;
            }
            // Curatam restul sectorului curent inainte de a trece la urmatorul (sau de a iesi)
            flushSector(bytesProcessed);
        }

        return pair;
    }


    /*
    @ functia de deschidere a unui fisier pentru citire, pe baza indexului sau in director
    */
    bool openFile(uint16_t targetIndex) {
        // calculam unde incepe zona de date si sectorul radacina
        uint32_t dataStart = partitionStart + reservedSectors + (2 * fatSize);
        uint32_t rootSector = dataStart + (rootDirCluster - 2) * sectorsPerCluster;

        uint32_t startCluster = 0;
        uint16_t found = 0;
        bool endOfDir = false;

        // Iteram prin sectoarele clusterului radacina
        for (uint8_t sec = 0; sec < sectorsPerCluster && !endOfDir && startCluster == 0; sec++) {
            
            if (sendCommand(17, rootSector + sec) != 0x00) { csHigh(); return false; }
            
            uint16_t timeout = 0xFFFF;
            while (spiTransfer(0xFF) != 0xFE && --timeout);
            if (timeout == 0) { csHigh(); return false; }

            uint16_t bytesReadFromRoot = 0;

            for (uint16_t i = 0; i < 512; i += 32) {
                uint8_t entry[32];
                for (uint8_t j = 0; j < 32; j++) {
                    entry[j] = spiTransfer(0xFF);
                }
                bytesReadFromRoot += 32;

                if (entry[0] == 0x00) {
                    endOfDir = true;
                    break;
                }
                if (entry[0] == 0xE5 || (entry[11] & 0x0F)) continue;

                if (found == targetIndex) {
                    uint16_t hi = ((uint16_t)entry[21] << 8) | entry[20];
                    uint16_t lo = ((uint16_t)entry[27] << 8) | entry[26];
                    startCluster = ((uint32_t)hi << 16) | lo;
                    
                    _fileSize = *(uint32_t*)&entry[28];
                    break; // Am gasit fisierul, oprim cautarea
                }
                found++;
            }
            flushSector(bytesReadFromRoot);
        }

        if (startCluster == 0) return false;

        _currentDataSector = dataStart + (startCluster - 2) * sectorsPerCluster;
        
        if (sendCommand(17, _currentDataSector) != 0x00) { 
            csHigh(); 
            return false; 
        }
        
        uint16_t timeout = 0xFFFF;
        while (spiTransfer(0xFF) != 0xFE && --timeout);
        if (timeout == 0) { csHigh(); return false; }

        _filePos = 0;
        _sectorPos = 0;

        return true; 
    }



    /*
    @ functia de citire a urmatorului caracter din fisier
    @ returneaza '\0' daca am ajuns la finalul fisierului sau daca am citit toti cei 512 octeti ai sectorului curent
    @ altfel, returneaza caracterul citit si avanseaza pointerii de citire
    */
    char getNextChar() {
        if (_filePos >= _fileSize || _sectorPos >= 512) return '\0';

        uint8_t c = spiTransfer(0xFF);
        _filePos++;
        _sectorPos++;
        return (char)c;
    }

    /*
    @ functia de inchidere a unui fisier
    */
    void closeFile() {
        flushSector(_sectorPos);
    }

    /*
    @ Gettere pentru progres
    */
    uint32_t getFileSize() { return _fileSize; }
    uint32_t getFilePos() { return _filePos; }



    /*
    @ functia de ejectare a cardului SD
    */
    void eject() {
        // ne asiguram ca CS este HIGH si trimitem ceasuri extra 
        // pentru ca cardul sa termine orice operatiune interna.
        csHigh(); 
        for (uint8_t i = 0; i < 10; i++) {
            spiTransfer(0xFF);
        }

        // resetam variabilele de stare ale partitiei
        partitionStart = 0;
        rootDirCluster = 0;
    }

};