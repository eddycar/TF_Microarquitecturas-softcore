/*
 ********** DES App V1 **********
 */

#include <stdio.h>
#include "xparameters.h"
#include "platform.h"
#include "xil_printf.h"
#include "xil_io.h"
#include "xil_types.h"
#include "des_mod_ip.h"

// Máscaras para el registro de control (SLV_REG0)
#define MASK_RST         0x01 // Bit 0
#define MASK_ENABLE      0x02 // Bit 1
#define MASK_ENC_DEC_MODE 0x04 // Bit 2 (0=Encriptar, 1=Desencriptar)
#define MASK_DONE           0x01 // Bit 0 del registro de estado

// Fucniones para escribir y leer dato y key de DES
void Write_64Bit(uint64_t data_64, uint32_t offset_L, uint32_t offset_H);
uint64_t Read_64Bit(uint32_t offset_L, uint32_t offset_H);

int main()
{

	// Variables de 64 bits
	uint64_t data_to_process = 0x0123456789ABCDEFULL; // Ejemplo de dato de 64 bits
	uint64_t des_key_input   = 0x0123456789ABCDEFULL; // Ejemplo de clave de 64 bits
	uint64_t data_encrypted_output;

    // Variables de 64 bits
	uint32_t control_value;
	uint32_t status_value;

	init_platform();
	xil_printf("-- Inicio del Algoritmo DES --\r\n");

	// Poner el bit de reset (Bit 0) a '1'
    control_value = MASK_RST;
    DES_MOD_IP_mWriteReg(XPAR_DES_MOD_IP_0_S_AXI_BASEADDR, DES_MOD_IP_S_AXI_SLV_REG0_OFFSET, control_value);
    xil_printf("1. Reset del IP aplicado (SLV_REG0 = 0x%08X)\r\n", control_value);
    
    // Quitar el reset y configurar el modo MASK_ENC_DEC_MODE 0: para Encriptar 1: para Desencriptar
    control_value = 0x00;
    DES_MOD_IP_mWriteReg(XPAR_DES_MOD_IP_0_S_AXI_BASEADDR, DES_MOD_IP_S_AXI_SLV_REG0_OFFSET, control_value);
    xil_printf("2. Reset liberado. Modo Encriptar seleccionado (SLV_REG0 = 0x%08X)\r\n", control_value);

 	// Enviar el dato a codificar/decodificar (64 bits)
    Write_64Bit(data_to_process, DES_MOD_IP_S_AXI_SLV_REG1_OFFSET, DES_MOD_IP_S_AXI_SLV_REG2_OFFSET);
    printf("3. Dato enviado: 0x%016llX\r\n", data_to_process);

	// Enviar la clave DES (64 bits)
	Write_64Bit(des_key_input, DES_MOD_IP_S_AXI_SLV_REG3_OFFSET, DES_MOD_IP_S_AXI_SLV_REG4_OFFSET);
	printf("4. Clave enviada: 0x%016llX\r\n", des_key_input);

    // Activar la señal de 'enable' para iniciar la operación
	control_value = MASK_ENABLE;
	DES_MOD_IP_mWriteReg(XPAR_DES_MOD_IP_0_S_AXI_BASEADDR, DES_MOD_IP_S_AXI_SLV_REG0_OFFSET, control_value);

	// ** Polling del bit "DONE" **
	xil_printf("   -> Esperando finalizacion del hardware (Bit DONE)... \r\n");


	// Bucle de Polling: Leer el registro de estado hasta que el bit DONE se ponga a '1'
	do {
		status_value = DES_MOD_IP_mReadReg(XPAR_DES_MOD_IP_0_S_AXI_BASEADDR, DES_MOD_IP_S_AXI_SLV_REG7_OFFSET);
	} while ((status_value & MASK_DONE) == 0); // Repite mientras el bit DONE sea 0

	xil_printf("   -> Operacion completada. Registro de Estado: 0x%08X\r\n", status_value);
	      

	// Deshabilitar la señal de 'enable'
	// El bit DONE ya está en alto, por lo que el resultado está listo para leer.
	control_value = 0x00;
	DES_MOD_IP_mWriteReg(XPAR_DES_MOD_IP_0_S_AXI_BASEADDR, DES_MOD_IP_S_AXI_SLV_REG0_OFFSET, control_value);
	xil_printf("6. Enable desactivado (SLV_REG0 = 0x%08X)\r\n", control_value);

	// Recepción de Datos de Salida (64 bits) ---
    // Leer el dato codificado/decodificado (64 bits)
	data_encrypted_output = Read_64Bit(DES_MOD_IP_S_AXI_SLV_REG5_OFFSET, DES_MOD_IP_S_AXI_SLV_REG6_OFFSET);
	printf("7. Resultado recibido: 0x%016llX\r\n", data_encrypted_output);

	xil_printf("-- Fin del programa --\r\n");

    cleanup_platform();
    return 0;
}

// Envía un valor de 64 bits al par de registros AXI (L:Low, H:High)
void Write_64Bit(uint64_t data_64, uint32_t offset_L, uint32_t offset_H) {
	uint64_t lsb = (uint64_t)(data_64 & 0xFFFFFFFF); // Parte baja
	uint64_t msb = (uint64_t)(data_64 >> 32);        // Parte alta

// Se escriube MSB primero, luego LSB
    DES_MOD_IP_mWriteReg(XPAR_DES_MOD_IP_0_S_AXI_BASEADDR, offset_H, msb);
    DES_MOD_IP_mWriteReg(XPAR_DES_MOD_IP_0_S_AXI_BASEADDR, offset_L, lsb);
}

// Recibe un valor de 64 bits del par de registros AXI:  SLV_REG7 y SLV_REG6
uint64_t Read_64Bit(uint32_t offset_L, uint32_t offset_H) {
	uint32_t msb, lsb;
	uint64_t result;
    msb = DES_MOD_IP_mReadReg(XPAR_DES_MOD_IP_0_S_AXI_BASEADDR, offset_H);
    lsb = DES_MOD_IP_mReadReg(XPAR_DES_MOD_IP_0_S_AXI_BASEADDR, offset_L);

    // Reconstruir el dato de 64 bits
    result = (uint64_t)msb;
    result = (result << 32) | lsb;

    return result;
}