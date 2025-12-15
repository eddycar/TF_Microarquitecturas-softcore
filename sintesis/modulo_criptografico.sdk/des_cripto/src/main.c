
#include "xparameters.h"
#include <stdio.h>
#include "platform.h"
#include "xil_printf.h"
#include "xil_io.h"
#include "des_cripto_ip.h"


// Máscaras para el registro de control (SLV_REG0)
#define MASK_RST         0x01 // Bit 0
#define MASK_ENABLE      0x02 // Bit 1
#define MASK_ENC_DEC_MODE 0x04 // Bit 2 (0=Encriptar, 1=Desencriptar)


void Write_64Bit(u64 data_64, u32 offset_L, u32 offset_H);
u64 Read_64Bit(u32 offset_L, u32 offset_H);


int main()
{
	/*
	 Agregar bit de reset, el bit de enable y el bit de enc_dec_mode
	 * */
	u64 data_to_process = 0x12345678ABCDEFULL; // Ejemplo de dato de 64 bits
	u64 des_key_input   = 0x12345678ABCDEFULL; // Ejemplo de clave de 64 bits
	u64 data_encrypted_output;

	u32 control_value;

    init_platform();
    xil_printf("-- Inicio del Algoritmo DES --\r\n");

    // RESET y Configuración

    // 1. Poner el bit de reset (Bit 0) a '1'
    control_value = MASK_RST;
    DES_CRIPTO_IP_mWriteReg(XPAR_DES_CRIPTO_IP_0_S_AXI_BASEADDR, DES_CRIPTO_IP_S_AXI_SLV_REG0_OFFSET , control_value);
    xil_printf("1. Reset del IP aplicado (SLV_REG0 = 0x%08X)\r\n", control_value);

    // 2. Quitar el reset y configurar el modo (Ej: Encriptar, asumiendo MASK_ENC_DEC_MODE es 0 para Encriptar)
	// El bit de reset debe ir a '0'. El bit de Enable sigue en '0' por ahora.
	// Solo activamos el bit de modo (si se necesita, para este ejemplo asumimos 0 = Encriptar)
	/*control_value = 0x00;
	// Si quisieras DESENCRIPTAR, sería: control_value = MASK_ENC_DEC_MODE;
	DES_CRIPTO_IP_mWriteReg(XPAR_DES_CRIPTO_IP_0_S_AXI_BASEADDR, DES_CRIPTO_IP_S_AXI_SLV_REG0_OFFSET , control_value);
	xil_printf("2. Reset liberado. Modo Encriptar seleccionado (SLV_REG0 = 0x%08X)\r\n", control_value);

    // Envío de Datos de Entrada (64 bits) ---
	// 3. Enviar el dato a codificar/decodificar (64 bits)
	Write_64Bit(data_to_process, XPAR_DES_CRIPTO_IP_0_S_AXI_BASEADDR, DES_CRIPTO_IP_S_AXI_SLV_REG2_OFFSET);
	xil_printf("3. Dato enviado: 0x%016llX\r\n", data_to_process);


	//Enviar la clave DES (64 bits)
	Write_64Bit(des_key_input, DES_CRIPTO_IP_S_AXI_SLV_REG3_OFFSET, DES_CRIPTO_IP_S_AXI_SLV_REG4_OFFSET);
	xil_printf("4. Clave enviada: 0x%016llX\r\n", des_key_input);


	//habilitar y Esperar ---

	// 5. Activar la señal de 'enable' (Bit 1) para iniciar la operación
	// Mantenemos el modo de encriptación (Bit 2 = 0) y activamos el enable (Bit 1 = 1)
	control_value = MASK_ENABLE;
	DES_CRIPTO_IP_mWriteReg(XPAR_DES_CRIPTO_IP_0_S_AXI_BASEADDR, DES_CRIPTO_IP_S_AXI_SLV_REG0_OFFSET , control_value);
	xil_printf("5. Proceso de encriptacion iniciado (SLV_REG0 = 0x%08X)\r\n", control_value);

	// *Aquí se añadiría un retardo o una lectura de un registro de 'done' si existiera*

	//Deshabilitar la señal de 'enable' (Bit 1)
	control_value = 0x00;
	DES_CRIPTO_IP_mWriteReg(XPAR_DES_CRIPTO_IP_0_S_AXI_BASEADDR, DES_CRIPTO_IP_S_AXI_SLV_REG0_OFFSET , control_value);
	xil_printf("6. Proceso finalizado. Enable desactivado (SLV_REG0 = 0x%08X)\r\n", control_value);

	data_encrypted_output = Read_64Bit(DES_CRIPTO_IP_S_AXI_SLV_REG5_OFFSET, DES_CRIPTO_IP_S_AXI_SLV_REG6_OFFSET);
	xil_printf("7. Resultado recibido: 0x%016llX\r\n", data_encrypted_output);

	xil_printf("-- Fin del programa --\r\n");

*/
    cleanup_platform();
    return 0;
}


// --- 2. Funciones de Ayuda para 64 bits ---

// Envía un valor de 64 bits al par de registros AXI (L:Low, H:High)
void Write_64Bit(u64 data_64, u32 offset_L, u32 offset_H) {
    u32 lsb = (u32)(data_64 & 0xFFFFFFFF); // Parte baja
    u32 msb = (u32)(data_64 >> 32);        // Parte alta
    DES_CRIPTO_IP_mWriteReg(XPAR_DES_CRIPTO_IP_0_S_AXI_BASEADDR, offset_H , msb);
    DES_CRIPTO_IP_mWriteReg(XPAR_DES_CRIPTO_IP_0_S_AXI_BASEADDR, offset_L , lsb);
}


// Recibe un valor de 64 bits del par de registros AXI
u64 Read_64Bit(u32 offset_L, u32 offset_H) {
    u32 msb, lsb;
    u64 result;

    msb =  DES_CRIPTO_IP_mReadReg(XPAR_DES_CRIPTO_IP_0_S_AXI_BASEADDR, offset_H);
    lsb =  DES_CRIPTO_IP_mReadReg(XPAR_DES_CRIPTO_IP_0_S_AXI_BASEADDR, offset_L);

    // Reconstruir el dato de 64 bits: (MSB << 32) | LSB
    result = (u64)msb;
    result = (result << 32) | lsb;

    return result;
}
