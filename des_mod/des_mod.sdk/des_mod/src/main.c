

/*
 ********** DES App V2 **********
 */

#include <stdio.h>
#include "xparameters.h"
#include "platform.h"
#include "xil_printf.h"
#include "xil_io.h"
#include "xil_types.h"
#include "des_mod_ip.h"

// Máscaras para el registro de control (SLV_REG0)
#define MASK_RST          0x01 // Bit 0
#define MASK_ENABLE       0x02 // Bit 1
#define MASK_MODE_DEC     0x04 // Bit 2 (0=Encriptar, 1=Desencriptar)
#define MASK_DONE         0x01 // Bit 0 del registro de estado

//Fucniones para escribir y leer dato y key de DES
void Write_64Bit(uint64_t data_64, uint32_t offset_L, uint32_t offset_H);
uint64_t Read_64Bit(uint32_t offset_L, uint32_t offset_H);
void uart_read_line(char *buffer, int max_len);
uint64_t hex_to_u64(const char *str);

int main()
{
    init_platform();

    char option;
    char buffer[32];
    uint64_t data64, key64;

    xil_printf("\r\n===== SISTEMA DES POR HARDWARE (Zynq + FPGA) =====\r\n");

    while (1) {

        xil_printf("\r\nSelecciona una opcion:\r\n");
        xil_printf("   e = Encriptar\r\n");
        xil_printf("   d = Desencriptar\r\n");
        xil_printf("   q = Salir\r\n");
        xil_printf("> ");

        option = inbyte();
        outbyte(option);
        xil_printf("\r\n");

        if (option == 'q') break;
        if (option != 'e' && option != 'd') {
            xil_printf("Opcion invalida!\r\n");
            continue;
        }

        //-----------------------------
        // Pedir dato
        //-----------------------------
        xil_printf("Ingresa dato de 64 bits en HEX (sin 0x):\r\n> ");
        uart_read_line(buffer, sizeof(buffer));
        data64 = hex_to_u64(buffer);

        //-----------------------------
        // Pedir clave
        //-----------------------------
        xil_printf("Ingresa clave DES de 64 bits en HEX (sin 0x):\r\n> ");
        uart_read_line(buffer, sizeof(buffer));
        key64 = hex_to_u64(buffer);

        xil_printf("\r\nProcesando...\r\n");

        //--------------------------------
        // 1. Reset
        //--------------------------------
        DES_MOD_IP_mWriteReg(XPAR_DES_MOD_IP_0_S_AXI_BASEADDR,
                             DES_MOD_IP_S_AXI_SLV_REG0_OFFSET,
                             MASK_RST);

        DES_MOD_IP_mWriteReg(XPAR_DES_MOD_IP_0_S_AXI_BASEADDR,
                             DES_MOD_IP_S_AXI_SLV_REG0_OFFSET,
                             (option == 'd') ? MASK_MODE_DEC : 0);

        //--------------------------------
        // 2. Enviar dato y clave
        //--------------------------------
        Write_64Bit(data64,
                    DES_MOD_IP_S_AXI_SLV_REG1_OFFSET,
                    DES_MOD_IP_S_AXI_SLV_REG2_OFFSET);

        Write_64Bit(key64,
                    DES_MOD_IP_S_AXI_SLV_REG3_OFFSET,
                    DES_MOD_IP_S_AXI_SLV_REG4_OFFSET);

        //--------------------------------
        // 3. Enable
        //--------------------------------
        DES_MOD_IP_mWriteReg(XPAR_DES_MOD_IP_0_S_AXI_BASEADDR,
                             DES_MOD_IP_S_AXI_SLV_REG0_OFFSET,
                             MASK_ENABLE | ((option == 'd') ? MASK_MODE_DEC : 0));

        //--------------------------------
        // 4. Esperar DONE
        //--------------------------------
        uint32_t status;
        do {
            status = DES_MOD_IP_mReadReg(XPAR_DES_MOD_IP_0_S_AXI_BASEADDR,
                                         DES_MOD_IP_S_AXI_SLV_REG7_OFFSET);
        } while ((status & MASK_DONE) == 0);

        //--------------------------------
        // 5. Leer resultado
        //--------------------------------
        uint64_t result = Read_64Bit(DES_MOD_IP_S_AXI_SLV_REG5_OFFSET,
                                     DES_MOD_IP_S_AXI_SLV_REG6_OFFSET);

        xil_printf("Resultado (HEX): ");
        Print_64(result);
    }

    xil_printf("Saliendo...\r\n");
    cleanup_platform();
    return 0;
}


// Envía un valor de 64 bits al par de registros AXI (L:Low, H:High)
void Write_64Bit(uint64_t data_64, uint32_t offset_L, uint32_t offset_H) {
	uint64_t lsb = (uint64_t)(data_64 & 0xFFFFFFFF); // Parte baja
	uint64_t msb = (uint64_t)(data_64 >> 32);        // Parte alta

    // Recomendación: Escribir MSB primero, luego LSB, o viceversa, pero ser consistente.
    DES_MOD_IP_mWriteReg(XPAR_DES_MOD_IP_0_S_AXI_BASEADDR, offset_H, msb);
    DES_MOD_IP_mWriteReg(XPAR_DES_MOD_IP_0_S_AXI_BASEADDR, offset_L, lsb);
}

// Recibe un valor de 64 bits del par de registros AXI
uint64_t Read_64Bit(uint32_t offset_L, uint32_t offset_H) {
	uint32_t msb, lsb;
	uint64_t result;
    msb = DES_MOD_IP_mReadReg(XPAR_DES_MOD_IP_0_S_AXI_BASEADDR, offset_H);
    lsb = DES_MOD_IP_mReadReg(XPAR_DES_MOD_IP_0_S_AXI_BASEADDR, offset_L);

    // Reconstruir el dato de 64 bits: (MSB << 32) | LSB
    result = (uint64_t)msb;
    result = (result << 32) | lsb;

    return result;
}

void uart_read_line(char *buffer, int max_len) {
    int i = 0;
    char c;

    while (1) {
        c = inbyte();   // Espera carácter

        if (c == '\r' || c == '\n') {   // Fin de línea
            buffer[i] = 0;
            xil_printf("\r\n");
            break;
        }

        if (i < max_len - 1) {
            buffer[i++] = c;
            outbyte(c); // eco
        }
    }
}

uint64_t hex_to_u64(const char *str) {
    uint64_t val = 0;
    while (*str) {
        char c = *str++;
        uint64_t digit = 0;

        if (c >= '0' && c <= '9')
            digit = c - '0';
        else if (c >= 'A' && c <= 'F')
            digit = c - 'A' + 10;
        else if (c >= 'a' && c <= 'f')
            digit = c - 'a' + 10;

        val = (val << 4) | digit;
    }
    return val;
}

void Print_64(uint64_t value) {
    uint32_t high = (uint32_t)(value >> 32);
    uint32_t low  = (uint32_t)(value & 0xFFFFFFFF);

    xil_printf("0x%08X%08X\r\n", high, low);
}


