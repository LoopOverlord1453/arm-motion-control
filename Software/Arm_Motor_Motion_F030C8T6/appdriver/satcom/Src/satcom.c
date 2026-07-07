/*
 * satcom.c
 *
 *  Created on: Jul 7, 2026
 *      Author: Kubilay
 */
#include "satcom.h"
#include "checksum.h"

/*helper function prototypes*/
static void satcom_handle_bootloader_start(const struct satcom_frame *satcom);
static void satcom_handle_bootloader_chunk(const struct satcom_frame *satcom);
static void satcom_handle_reboot(const struct satcom_frame *satcom);
static void satcom_handle_chunk_query(const struct satcom_frame *satcom);

/*
 * satcom_parser
 *
 * Sabit boyutlu header (SOF, Header ID, Device ID, Message Type, Command ID,
 * Process Type, Data Length ve aralarindaki delimiter byte'lari) dogrusal
 * (switch/state-machine yerine) if/else guard-clause zinciri ile alan alan
 * dogrulanir: her satir "gecersizse hata dondur" seklinde erken cikar, bu
 * yuzden ayri bir else govdesine ihtiyac yoktur - dongu/indx ilerletme
 * mantigina da gerek kalmaz (onceki state machine'deki ++indx unutma /
 * kayma bug'larinin kok nedeni de buydu).
 *
 * Alanlar once yerel "rx_packet" nesnesine yazilir; SOF..CRC tamamen
 * dogrulanmadan CAGIRANIN struct'ina (*satcom) HICBIR SEY yazilmaz. Boylece
 * yarim/gecersiz bir paket asla *satcom icine sizmaz - sadece basarili
 * (SATCOM_PARSER_OK) durumda tek seferde depolanir.
 *
 * Payload degisken uzunlukta oldugu icin (data_length'e bagli) header
 * dogrulandiktan sonra tek seferde blok halinde kopyalanir ve CRC kontrolu
 * yapilir; mevcut crc_16() (appdriver/crc16) reuse edilir.
 *
 * NOT: Alanlar arasinda TEK delimiter oldugu varsayildi (SOF,HEADER,DELIM,
 * DEVICE_ID,DELIM,MSG_TYPE,DELIM,CMD_ID,DELIM,PROCESS_TYPE,DELIM,
 * DATA_LENGTH,PAYLOAD,CRC). Gercek protokol byte offsetleri bununla
 * uyusmuyorsa satcom.h'deki *_Pos define'larini guncellemeniz yeterli,
 * asagidaki mantik degismez.
 */
satcom_status_t satcom_parser(struct satcom_frame *satcom, uint8_t *data_in, uint16_t len)
{
	struct satcom_frame rx_packet = {0};
	uint16_t crc_pos;
	uint16_t crc_calc;
	uint16_t crc_recv;

	if((satcom == NULL) || (data_in == NULL) || (len < (SATCOM_HEADER_SIZE + SATCOM_CRC_SIZE)))
	{
		return SATCOM_PARSER_ERR;
	}

	if(data_in[SOF_Pos] != SATCOM_PACKET_SOF)
	{
		return SATCOM_PARSER_SOF_ID_ERR;
	}

	rx_packet.header_id = (uint16_t)((data_in[HEADER_ID_Pos] << 8U) | data_in[HEADER_ID_Pos + 1U]);
	if(rx_packet.header_id != SATCOM_HEADER_ID)
	{
		return SATCOM_PARSER_HEADER_ID_ERR;
	}

	if(data_in[DELIM1_Pos] != SATCOM_PACKET_DELIMITER)
	{
		return SATCOM_PARSER_DELIMITER_ERR;
	}

	if(data_in[DEVICE_ID_Pos] != SATCOM_DEVICE_ID)
	{
		return SATCOM_PARSER_DEVICE_ID_ERR;
	}
	rx_packet.device_id = data_in[DEVICE_ID_Pos];

	if(data_in[DELIM2_Pos] != SATCOM_PACKET_DELIMITER)
	{
		return SATCOM_PARSER_DELIMITER_ERR;
	}

	if( (data_in[MSG_TYPE_Pos] != SATCOM_MESSAGE_TYPE_REQUEST)  &&
		(data_in[MSG_TYPE_Pos] != SATCOM_MESSAGE_TYPE_RESPONSE) &&
		(data_in[MSG_TYPE_Pos] != SATCOM_MESSAGE_TYPE_ERROR) )
	{
		return SATCOM_PARSER_MESSAGE_TYPE_ERR;
	}
	rx_packet.msg_type = data_in[MSG_TYPE_Pos];

	if(data_in[DELIM3_Pos] != SATCOM_PACKET_DELIMITER)
	{
		return SATCOM_PARSER_DELIMITER_ERR;
	}

	if( (data_in[CMD_ID_Pos] != SATCOM_STATUS_CMD_ID) &&
		(data_in[CMD_ID_Pos] != SATCOM_MODE_CMD_ID) &&
		(data_in[CMD_ID_Pos] != SATCOM_ALARM_CMD_ID) &&
		(data_in[CMD_ID_Pos] != SATCOM_BEAM_COUNTER_CMD_ID) &&
		(data_in[CMD_ID_Pos] != SATCOM_BEAM_STATE_CMD_ID) &&
		(data_in[CMD_ID_Pos] != SATCOM_BEAM_CONFIG_CMD_ID) &&
		(data_in[CMD_ID_Pos] != SATCOM_BEAM_OFFSET_CMD_ID) &&
		(data_in[CMD_ID_Pos] != SATCOM_SOFTWARE_VER_NUM_CMD_ID) &&
		(data_in[CMD_ID_Pos] != SATCOM_BOOTLOADER_START_CMD_ID) &&
		(data_in[CMD_ID_Pos] != SATCOM_BOOTLOADER_CHUNK_CMD_ID) &&
		(data_in[CMD_ID_Pos] != SATCOM_BOOTLOADER_CHUNK_QUERY_CMD_ID) &&
		(data_in[CMD_ID_Pos] != SATCOM_BOOTLOADER_CHUNK_REBOOT_CMD_ID) &&
		(data_in[CMD_ID_Pos] != SATCOM_BOOTLOADER_SOFT_RESET_CMD_ID) &&
		(data_in[CMD_ID_Pos] != SATCOM_BOOTLOADER_SET_UNIX_TIME_CMD_ID) &&
		(data_in[CMD_ID_Pos] != SATCOM_CHANGE_CAN_ID_CMD_ID) &&
		(data_in[CMD_ID_Pos] != SATCOM_CHANGE_CAN_BAUDRATE_CMD_ID) &&
		(data_in[CMD_ID_Pos] != SATCOM_CHANGE_SRC_IP_PORT_CMD_ID) &&
		(data_in[CMD_ID_Pos] != SATCOM_CHANGE_DES_IP_PORT_CMD_ID) )
	{
		return SATCOM_PARSER_CMD_ERR;
	}
	rx_packet.cmd_id = data_in[CMD_ID_Pos];

	if(data_in[DELIM4_Pos] != SATCOM_PACKET_DELIMITER)
	{
		return SATCOM_PARSER_DELIMITER_ERR;
	}

	if( (data_in[PROCESS_TYPE_Pos] != SATCOM_PROCESS_TYPE_SET_ID) &&
		(data_in[PROCESS_TYPE_Pos] != SATCOM_PROCESS_TYPE_GET_ID) )
	{
		return SATCOM_PARSER_PROCESS_TYPE_ERR;
	}
	rx_packet.process_type = data_in[PROCESS_TYPE_Pos];

	if(data_in[DELIM5_Pos] != SATCOM_PACKET_DELIMITER)
	{
		return SATCOM_PARSER_DELIMITER_ERR;
	}

	rx_packet.data_length = (uint16_t)((data_in[DATA_LENGTH_Pos] << 8U) | data_in[DATA_LENGTH_Pos + 1U]);

	if( ( (rx_packet.process_type == SATCOM_PROCESS_TYPE_SET_ID) && (rx_packet.data_length == 0U) ) ||
		( (rx_packet.process_type == SATCOM_PROCESS_TYPE_GET_ID) && (rx_packet.data_length != 0U) ) )
	{
		return SATCOM_PARSER_DATA_LEN_ERR;
	}

	if(rx_packet.data_length > SATCOM_MAX_PAYLOAD_SIZE)
	{
		return SATCOM_PARSER_DATA_LEN_ERR;
	}

	/*Toplam paket uzunlugu (header + payload + crc) tam olarak eslesmeli*/
	if(len != (uint16_t)(SATCOM_HEADER_SIZE + rx_packet.data_length + SATCOM_CRC_SIZE))
	{
		return SATCOM_PARSER_DATA_LEN_ERR;
	}

	if(rx_packet.data_length > 0U)
	{
		memcpy(rx_packet.payload, &data_in[PAYLOAD_Pos], rx_packet.data_length);
	}

	crc_pos  = (uint16_t)(SATCOM_HEADER_SIZE + rx_packet.data_length);
	crc_calc = crc_16((const unsigned char*)data_in, (size_t)crc_pos);
	crc_recv = (uint16_t)((data_in[crc_pos] << 8U) | data_in[crc_pos + 1U]);

	if(crc_calc != crc_recv)
	{
		return SATCOM_PARSER_CRC_ERR;
	}
	rx_packet.crc = crc_recv;

	/*Paket tamamen dogrulandi -> caller'in struct'ina tek seferde depola*/
	*satcom = rx_packet;

	return SATCOM_PARSER_OK;
}

void satcom_frame_reset(struct satcom_frame *satcom)
{
	memset(satcom, 0, sizeof(*satcom));
}

/*
 * satcom_handle_command (handleCommand)
 *
 * satcom_parser SATCOM_PARSER_OK dondurdukten sonra caller (ornegin
 * udp_process()/rs485_crc_control benzeri bir yer) tarafindan cagrilir.
 * cmd_id'ye gore ilgili komut handler'ina dispatch eder.
 */
void satcom_handle_command(const struct satcom_frame *satcom)
{
	switch(satcom->cmd_id)
	{
	case SATCOM_BOOTLOADER_START_CMD_ID:
		satcom_handle_bootloader_start(satcom);
		break;

	case SATCOM_BOOTLOADER_CHUNK_CMD_ID:
		satcom_handle_bootloader_chunk(satcom);
		break;

	case SATCOM_BOOTLOADER_CHUNK_REBOOT_CMD_ID:
		satcom_handle_reboot(satcom);
		break;

	case SATCOM_BOOTLOADER_CHUNK_QUERY_CMD_ID:
		satcom_handle_chunk_query(satcom);
		break;

	/*TODO: STATUS / MODE / ALARM / BEAM_* / SOFTWARE_VER / CAN_* / IP_* komutlari eklenecek*/
	default:
		break;
	}
}

/*
 * Boot Baslangic Komutu payload'i (11 byte, MSB->LSB):
 * Chunk Boyutu(2) | Toplam Chunk Sayisi(2) | Ver.Major(1) | Ver.Minor(1) | Ver.Build(1) | Uygulama Toplam CRC(4)
 *
 * NOT: STM32F0 little-endian, protokol ise MSB-first oldugu icin payload
 * uzerine struct/pack ile overlay YAPILMADI - her alan elle (byte shift ile)
 * cikariliyor. Bu, satcom_parser icindeki header_id/data_length okumasiyla
 * ayni yontemdir.
 */
static void satcom_handle_bootloader_start(const struct satcom_frame *satcom)
{
	if(satcom->process_type != SATCOM_PROCESS_TYPE_SET_ID)
	{
		return;
	}

	if(satcom->data_length != SATCOM_BOOT_START_PAYLOAD_SIZE)
	{
		/*TODO: SATCOM_MESSAGE_TYPE_ERROR ile hata cevabi gonder*/
		return;
	}

	uint16_t chunk_size        = (uint16_t)((satcom->payload[0] << 8U) | satcom->payload[1]);
	uint16_t total_chunk_count = (uint16_t)((satcom->payload[2] << 8U) | satcom->payload[3]);
	uint8_t  version_major     = satcom->payload[4];
	uint8_t  version_minor     = satcom->payload[5];
	uint8_t  version_build     = satcom->payload[6];
	uint32_t app_crc           = ((uint32_t)satcom->payload[7] << 24U) |
								  ((uint32_t)satcom->payload[8] << 16U) |
								  ((uint32_t)satcom->payload[9] << 8U)  |
								   (uint32_t)satcom->payload[10];

	(void)chunk_size;
	(void)total_chunk_count;
	(void)version_major;
	(void)version_minor;
	(void)version_build;
	(void)app_crc;

	/*TODO: bootloader_start(chunk_size, total_chunk_count, version_major, version_minor, version_build, app_crc);*/
	/*TODO: basari/hata cevabini satcom_transmit_package ile gonder*/
}

/*
 * Boot Paket Komutu payload'i:
 * Chunk No(2) | Data(N)   -> N = data_length - SATCOM_BOOT_CHUNK_NO_LEN
 */
static void satcom_handle_bootloader_chunk(const struct satcom_frame *satcom)
{
	if(satcom->process_type != SATCOM_PROCESS_TYPE_SET_ID)
	{
		return;
	}

	if(satcom->data_length <= SATCOM_BOOT_CHUNK_NO_LEN)
	{
		/*TODO: hata cevabi gonder - en az chunk no kadar veri olmali*/
		return;
	}

	uint16_t chunk_no       = (uint16_t)((satcom->payload[0] << 8U) | satcom->payload[1]);
	const uint8_t *chunk_data = &satcom->payload[SATCOM_BOOT_CHUNK_NO_LEN];
	uint16_t chunk_data_len  = (uint16_t)(satcom->data_length - SATCOM_BOOT_CHUNK_NO_LEN);

	(void)chunk_no;
	(void)chunk_data;
	(void)chunk_data_len;

	/*TODO: bootloader_write_chunk(chunk_no, chunk_data, chunk_data_len);*/
	/*TODO: basari/hata cevabini satcom_transmit_package ile gonder*/
}

/*
 * Reboot Komutu payload'i:
 * Reboot Sekansi(2) -> sabit 0x1923 olmali (SATCOM_REBOOT_SEQUENCE)
 */
static void satcom_handle_reboot(const struct satcom_frame *satcom)
{
	if(satcom->process_type != SATCOM_PROCESS_TYPE_SET_ID)
	{
		return;
	}

	if(satcom->data_length != SATCOM_REBOOT_SEQ_LEN)
	{
		return;
	}

	uint16_t reboot_sequence = (uint16_t)((satcom->payload[0] << 8U) | satcom->payload[1]);

	if(reboot_sequence != SATCOM_REBOOT_SEQUENCE)
	{
		/*TODO: hatali sekans - hata cevabi gonder*/
		return;
	}

	/*TODO: cevabi gonderdikten sonra NVIC_SystemReset() cagir*/
}

/*
 * Paket Sorgula (Boot Chunk Query) Komutu: payload yok (data_length == 0), GET
 */
static void satcom_handle_chunk_query(const struct satcom_frame *satcom)
{
	if(satcom->process_type != SATCOM_PROCESS_TYPE_GET_ID)
	{
		return;
	}

	/*TODO: hangi chunk'larin eksik/tamam oldugu bilgisini cevap olarak hazirla ve gonder*/
}

/*
 * satcom_transmit_package
 * TODO: UDP katmani (ornegin udp_send/lwIP udp_sendto) hazir oldugunda
 * gercek gonderim koduna baglayin.
 */
void satcom_transmit_package(uint8_t *ptr, uint16_t size)
{
	(void)ptr;
	(void)size;
}
