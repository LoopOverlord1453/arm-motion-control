/*
 * satcom.h
 *
 *  Created on: Jul 7, 2026
 *      Author: Kubilay
 */

#ifndef INC_SATCOM_H_
#define INC_SATCOM_H_

#include "main.h"
#include <string.h>

/*
 * =====================================================================
 * NOT: Asagidaki SATCOM_* deger tanimlari (SOF haric) henuz proje
 * genelinde tanimlanmadigi icin PLACEHOLDER olarak birakildi. Gercek
 * protokol degerleri (Header ID, Delimiter, Device ID, Message Type,
 * Command ID listesi vs.) eklendiginde bu bolumu onlarla degistirin.
 * SATCOM_PACKET_SOF = 0x52 dokumantasyonda "Profen ID" olarak verildigi
 * icin sabit deger olarak kullanildi.
 * =====================================================================
 */

/*Paket cerceve (frame) pozisyonlari*/
#define SOF_Pos				(0U)	/*!< 1 byte  >!*/
#define HEADER_ID_Pos		(1U)	/*!< 2 byte  >!*/
#define DELIM1_Pos			(3U)	/*!< 1 byte  >!*/
#define DEVICE_ID_Pos		(4U)	/*!< 1 byte  >!*/
#define DELIM2_Pos			(5U)	/*!< 1 byte  >!*/
#define MSG_TYPE_Pos		(6U)	/*!< 1 byte  >!*/
#define DELIM3_Pos			(7U)	/*!< 1 byte  >!*/
#define CMD_ID_Pos			(8U)	/*!< 1 byte  >!*/
#define DELIM4_Pos			(9U)	/*!< 1 byte  >!*/
#define PROCESS_TYPE_Pos	(10U)	/*!< 1 byte  >!*/
#define DELIM5_Pos			(11U)	/*!< 1 byte  >!*/
#define DATA_LENGTH_Pos		(12U)	/*!< 2 byte  >!*/
#define PAYLOAD_Pos			(14U)	/*!< data_length byte >!*/

#define SATCOM_HEADER_SIZE		(14U)	/*!< payload'dan once gelen sabit header boyutu >!*/
#define SATCOM_CRC_SIZE			(2U)	/*!< paket sonundaki crc boyutu >!*/
#define SATCOM_MAX_PAYLOAD_SIZE	(256U)	/*!< TODO: gercek max chunk/boot paket boyutuna gore ayarlayin >!*/
#define SATCOM_FRAME_BUFFER_SIZE	(SATCOM_HEADER_SIZE + SATCOM_MAX_PAYLOAD_SIZE + SATCOM_CRC_SIZE)

/*Sabit protokol degerleri (fixed framing bytes)*/
#define SATCOM_PACKET_SOF			(0x52U)		/*!< dokumantasyondaki "Profen ID" >!*/
#define SATCOM_HEADER_ID			(0xA5A5U)	/*!< TODO: gercek deger eklenecek >!*/
#define SATCOM_PACKET_DELIMITER		(0x2CU)		/*!< TODO: gercek deger eklenecek >!*/
#define SATCOM_DEVICE_ID			(0x01U)		/*!< TODO: "Kontrol Karti" gercek id degeri >!*/

/*Mesaj tipleri*/
#define SATCOM_MESSAGE_TYPE_REQUEST	(0x01U)	/*!< TODO >!*/
#define SATCOM_MESSAGE_TYPE_RESPONSE	(0x02U)	/*!< TODO >!*/
#define SATCOM_MESSAGE_TYPE_ERROR		(0x03U)	/*!< TODO >!*/

/*Process tipleri*/
#define SATCOM_PROCESS_TYPE_SET_ID		(0x01U)	/*!< TODO >!*/
#define SATCOM_PROCESS_TYPE_GET_ID		(0x02U)	/*!< TODO >!*/

/*Komut ID listesi - TODO: gercek degerler eklenecek*/
#define SATCOM_STATUS_CMD_ID					(0x01U)
#define SATCOM_MODE_CMD_ID						(0x02U)
#define SATCOM_ALARM_CMD_ID					(0x03U)
#define SATCOM_BEAM_COUNTER_CMD_ID				(0x04U)
#define SATCOM_BEAM_STATE_CMD_ID				(0x05U)
#define SATCOM_BEAM_CONFIG_CMD_ID				(0x06U)
#define SATCOM_BEAM_OFFSET_CMD_ID				(0x07U)
#define SATCOM_SOFTWARE_VER_NUM_CMD_ID			(0x08U)
#define SATCOM_BOOTLOADER_START_CMD_ID			(0x09U)
#define SATCOM_BOOTLOADER_CHUNK_CMD_ID			(0x0AU)
#define SATCOM_BOOTLOADER_CHUNK_QUERY_CMD_ID	(0x0BU)
#define SATCOM_BOOTLOADER_CHUNK_REBOOT_CMD_ID	(0x0CU)
#define SATCOM_BOOTLOADER_SOFT_RESET_CMD_ID	(0x0DU)
#define SATCOM_BOOTLOADER_SET_UNIX_TIME_CMD_ID	(0x0EU)
#define SATCOM_CHANGE_CAN_ID_CMD_ID			(0x0FU)
#define SATCOM_CHANGE_CAN_BAUDRATE_CMD_ID		(0x10U)
#define SATCOM_CHANGE_SRC_IP_PORT_CMD_ID		(0x11U)
#define SATCOM_CHANGE_DES_IP_PORT_CMD_ID		(0x12U)

/*Boot Start payload'i icindeki alan boyutlari (dokumandaki siraya gore)*/
#define SATCOM_BOOT_START_CHUNK_SIZE_LEN		(2U)
#define SATCOM_BOOT_START_TOTAL_CHUNK_LEN		(2U)
#define SATCOM_BOOT_START_VERSION_MAJOR_LEN	(1U)
#define SATCOM_BOOT_START_VERSION_MINOR_LEN	(1U)
#define SATCOM_BOOT_START_VERSION_BUILD_LEN	(1U)
#define SATCOM_BOOT_START_APP_CRC_LEN			(4U)
#define SATCOM_BOOT_START_PAYLOAD_SIZE			(SATCOM_BOOT_START_CHUNK_SIZE_LEN + \
												 SATCOM_BOOT_START_TOTAL_CHUNK_LEN + \
												 SATCOM_BOOT_START_VERSION_MAJOR_LEN + \
												 SATCOM_BOOT_START_VERSION_MINOR_LEN + \
												 SATCOM_BOOT_START_VERSION_BUILD_LEN + \
												 SATCOM_BOOT_START_APP_CRC_LEN)	/*11 byte*/

/*Boot Chunk payload'i*/
#define SATCOM_BOOT_CHUNK_NO_LEN				(2U)

/*Reboot payload'i*/
#define SATCOM_REBOOT_SEQ_LEN					(2U)
#define SATCOM_REBOOT_SEQUENCE					(0x1923U)

/*
 * satcom parser durum/hata kodlari
 */
typedef enum
{
	SATCOM_PARSER_OK = 0,
	SATCOM_PARSER_SOF_ID_ERR,
	SATCOM_PARSER_HEADER_ID_ERR,
	SATCOM_PARSER_DELIMITER_ERR,
	SATCOM_PARSER_DEVICE_ID_ERR,
	SATCOM_PARSER_MESSAGE_TYPE_ERR,
	SATCOM_PARSER_CMD_ERR,
	SATCOM_PARSER_PROCESS_TYPE_ERR,
	SATCOM_PARSER_DATA_LEN_ERR,
	SATCOM_PARSER_CRC_ERR,
	SATCOM_PARSER_ERR

}satcom_status_t;

/*
 * satcom paket nesnesi (parser bunu doldurur, handleCommand bundan okur)
 */
struct satcom_frame
{
	uint16_t header_id;
	uint8_t  device_id;
	uint8_t  msg_type;
	uint8_t  cmd_id;
	uint8_t  process_type;
	uint16_t data_length;
	uint8_t  payload[SATCOM_MAX_PAYLOAD_SIZE];
	uint16_t crc;
};

/*satcom parser & command apis*/
satcom_status_t satcom_parser(struct satcom_frame *satcom, uint8_t *data_in, uint16_t len);
void satcom_frame_reset(struct satcom_frame *satcom);
void satcom_handle_command(const struct satcom_frame *satcom);

/*
 * satcom_transmit_package: cevap/hata paketlerini gondermek icin.
 * TODO: UDP katmani hazir oldugunda gercek gonderim fonksiyonuna baglayin
 * (rs485_transmit_package'daki gibi).
 */
void satcom_transmit_package(uint8_t *ptr, uint16_t size);

#endif /* INC_SATCOM_H_ */
