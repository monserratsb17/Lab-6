//***************************************************************************
// Universidad del Valle de Guatemala
// IE2023: Programación de Microcontroladores 
// Hardware: ATMEGA328PB
// Created: 24/04/2026
// Descripción: Comunicación UART con ATMEGA328PB
//                 Parte 1: Enviar un carácter al PC
//                 Parte 2: Recibir un carácter del PC y mostrarlo en el PORTB
//***************************************************************************
// PostLab 6
//****************************************************************************/

// Define la frecuencia del reloj del microcontrolador (16MHz)
#define F_CPU 16000000UL  

// Inclusión de bibliotecas necesarias
#include <avr/io.h>        
#include <util/delay.h>    
#include <avr/interrupt.h> 
#include <stdio.h>         

// Declaración de prototipos de funciones 
void initUART (void);           
void writeUART (char caracter);
void writeTextUART (char* texto); 
void asciiVal(void);            
void MenuL0(void);              
void ADC_init(void);            // Inicializa el conversor analógico-digital
uint16_t adcRead(uint8_t);      // Lee un valor del ADC de un canal específico

// Variables globales 
int adcValue1 = 0;        
uint8_t StateAscii = 0;   
uint8_t StatePot = 0; 
char buffLast = '0';      // Último carácter recibido por UART
char buffer[10];          // Convertir valores numéricos a texto
 
// Variable para almacenar caracteres recibidos por interrupción 
volatile char bufferRX;   // Puede cambiar en cualquier momento (por la ISR)


int main(void){ 
    // Inicialización de módulos
    initUART();    
    ADC_init();    
     
    sei();   
	//Puertos D y B como salidas (LEDs)      
    DDRD = 0xFF;
    DDRB = 0xFF;   
    
    MenuL0();      
    PORTD = 0;     
    PORTB = 0;   // Inicializa el puerto B en bajo
    
    // Bucle principal
    while (1){ 
        asciiVal();    
        
        if (StatePot == 1){ 
            adcValue1 = adcRead(5);  // Lee el valor del potenciómetro en el canal 5
            
            // Convierte el valor entero del ADC en una cadena de caracteres
			sprintf(buffer, "%d", adcValue1);
            
            writeTextUART(buffer);
            writeTextUART("\n"); 
            
            _delay_ms(1000); 
        } 
    }     
} 

void initUART(void){ 
    // Configuración de pines Rx (PD0) y Tx (PD1)
    DDRD &= ~(1<<DDD0);  // Rx (entrada)
    DDRD |= (1<<DDD1);   //TX (salida)
   
    // Configuración del registro UCSR0A 
    UCSR0A = 0;                // Limpia el registro 
    UCSR0A |= (1<<U2X0);       // Fast mode
     
    // Configuración del registro UCSR0B 
    UCSR0B = 0;                
    UCSR0B |= (1<<RXCIE0);     // Habilita interrupción de recepción
    UCSR0B |= (1<<RXEN0);      // Habilita recepción
    UCSR0B |= (1<<TXEN0);      // Habilita transmición
     
    UCSR0C = 0;               
    UCSR0C |= (1<<UCSZ01)|(1<<UCSZ00);  // Configura 8 bits de datos 
     
    UBRR0 = 207;               // Valor calculado para 9600 bps con U2X0=1 y F_CPU=16MHz
}

void writeUART(char caracter){
    while(!(UCSR0A & (1<<UDRE0)));
    UDR0 = caracter;
}
     
void writeTextUART(char* texto){ 
    uint8_t i;
    for (i=0; texto[i] != '\0'; i++){
        while(!(UCSR0A&(1<<UDRE0))); 
        // Envía el carácter actual 
        UDR0 = texto[i];  
    } 
}  
 
// Interrupción para la recepción de UART
ISR(USART0_RX_vect){
    bufferRX = UDR0; 
    if(StateAscii >= 1) { 
        PORTB |= (1<<PB5);   
        buffLast = bufferRX; 
    } 
   
    while(!(UCSR0A&(1<<UDRE0)));
    UDR0 = bufferRX;
    
    // Manejo del estado ASCII
    if (StateAscii >= 1){
        StateAscii++;  
        if (StateAscii >= 2){  
            StateAscii = 0;    
            MenuL0();         
        }
    }
    
    // Si se presiona "0" desactivamos el modo potenciómetro
    if (StatePot == 1){
        if (bufferRX == '0'){ 
            StatePot = 0;      
            MenuL0();          
        }
    }
    
    // Opciones del menú
    if (bufferRX == '1'){ 
        if (StateAscii == 0){  // Si estamos en el menú principal
            writeTextUART(". Valor Potenciometro\n");
            writeTextUART("Escribir 0 para volver\n");
            StatePot = 1;      // Activa el modo potenciómetro
        }
    } else if (bufferRX == '2'){
        if (StateAscii == 0){  // Si estamos en el menú principal
            writeTextUART(". Ascci\n");
            writeTextUART("\nEscribe tu código Ascii:\n");
            StateAscii = 1;    
            PORTD = 0;        
            PORTB = 0;        
        }
    }
}

void asciiVal(void) {
    if (buffLast < 0) { 
        buffLast = 0;          // Limite de 0 si es negativo
    } else if (buffLast > 255) { 
        buffLast = 255;        // Limite de 255 si es mayor
    }

    PORTD = (buffLast << 2) & 0xFC;  // Muestra bits 2-7 en PORTD (PD2-PD7)
    PORTB = (buffLast >> 6) & 0x03;  // Muestra bits 6-7 en PORTB (PB0, PB1)
}

/*void asciiVal(void){
    PORTD = buffLast<<2;    // Versión anterior: desplaza los bits 2 posiciones
    PORTB = buffLast>>6;    // Desplaza los bits 6 posiciones a la derecha
}*/

void MenuL0(){
    // Muestra el menú de opciones por el puerto serie
	writeTextUART("\n");
    writeTextUART("\nElige una opción:\n");
    writeTextUART("1. Leer potenciometro\n");
    writeTextUART("2. Enviar Ascii\n");
	writeTextUART("\n");
	writeTextUART("\n");
}

void ADC_init(void)
{
    ADMUX |=  (1<<REFS0);    // REFS0 = 1
    ADMUX &=~ (1<<REFS1);    // REFS1 = 0
    
    ADMUX &=~ (1<<ADLAR);

    // Prescaler del ADC
	// Prescaler = 128, frecuencia ADC = 16MHz/128 = 125kHz
    ADCSRA |= (1<<ADPS0);    // ADPS0 = ADPS1 = ADPS2 = 1a
    ADCSRA |= (1<<ADPS1);    
    ADCSRA |= (1<<ADPS2);    
    
    ADCSRA |= (1<<ADEN);     // Habilita el ADC (ADEN = 1)
}

uint16_t adcRead(uint8_t canal)
{
    canal &= 0b00000111;            // Limita la entrada a canales 0-7
    ADMUX = (ADMUX & 0xF0) | canal; // Conservamos los 4 bit superiores
    ADCSRA |= (1<<ADSC);            
    while(ADCSRA & (1<<ADSC));      
    return ADC;                    
}

