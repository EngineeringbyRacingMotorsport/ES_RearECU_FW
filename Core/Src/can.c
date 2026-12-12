/*
 * can.c
 *
 *  Created on: Jun 25, 2026
 *      Author: oriol
 */

#include <can.h>

extern volatile uint8_t  Bamocar_Configured;
extern volatile uint32_t last_inverter_rx;

void CAN_Init_Custom(FDCAN_HandleTypeDef *hfdcan) {
	FDCAN_FilterTypeDef sFilterConfig;

	// 1. Configuració de filtre per acceptar-ho TOT
	sFilterConfig.IdType = FDCAN_STANDARD_ID;
	sFilterConfig.FilterIndex = 0;
	sFilterConfig.FilterType = FDCAN_FILTER_RANGE;
	sFilterConfig.FilterConfig = FDCAN_FILTER_TO_RXFIFO0;
	sFilterConfig.FilterID1 = 0x000;
	sFilterConfig.FilterID2 = 0x7FF;

	if (HAL_FDCAN_ConfigFilter(hfdcan, &sFilterConfig) != HAL_OK) Error_Handler();

	// 2. Activar la interrupció de la FIFO 0
	if (HAL_FDCAN_ActivateNotification(hfdcan, FDCAN_IT_RX_FIFO0_NEW_MESSAGE, 0) != HAL_OK) Error_Handler();

	// 3. Arrencar el perifèric
	if (HAL_FDCAN_Start(hfdcan) != HAL_OK) Error_Handler();
}

void CAN_Msg_Maker(volatile DICCP_t *DICCP, uint8_t *Msg1, uint8_t *Msg2, uint8_t *Msg3,  uint8_t *Msg4,  uint8_t *Msg5)
{
	Msg1[0] |= ((DICCP->RpSDChvd & 0x01) << 0);
	Msg1[0] |= ((DICCP->RpSDCtsms & 0x01) << 1);
	Msg1[0] |= ((DICCP->RpSDCrsdb & 0x01) << 2);
	Msg1[0] |= ((DICCP->RpSDClsdb & 0x01) << 3);
	Msg1[0] |= ((DICCP->RpSTAbrkledR & 0x01) << 4);
	Msg1[0] |= ((DICCP->RpSTAbrkledG & 0x01) << 5);
	Msg1[0] |= ((DICCP->RpSTAbrkledB & 0x01) << 6);

	Msg1[1] |= ((DICCP->RpSIGlvs & 0x00FF) << 0);
	Msg1[2] |= ((DICCP->RpSIGlvs & 0xFF00) >> 8);

	Msg1[3] |= ((DICCP->RpSHU & 0x00FF) << 0);
	Msg1[4] |= ((DICCP->RpSHU & 0xFF00) >> 8);

	Msg2[0] |= ((DICCP->IpRPM & 0x00FF) << 0);
	Msg2[1] |= ((DICCP->IpRPM & 0xFF00) >> 8);

	Msg2[2] |= ((DICCP->IpI & 0x00FF) << 0);
	Msg2[3] |= ((DICCP->IpI & 0xFF00) >> 8);

	Msg2[4] |= ((DICCP->IpV & 0x00FF) << 0);
	Msg2[5] |= ((DICCP->IpV & 0xFF00) >> 8);

	Msg2[6] |= ((DICCP->IpPar & 0x00FF) << 0);
	Msg2[7] |= ((DICCP->IpPar & 0xFF00) >> 8);

	Msg3[0] |= ((DICCP->IpT_IGBT & 0x00FF) << 0);
	Msg3[1] |= ((DICCP->IpT_IGBT & 0xFF00) >> 8);

	Msg3[2] |= ((DICCP->IpT_Mot & 0x00FF) << 0);
	Msg3[3] |= ((DICCP->IpT_Mot & 0xFF00) >> 8);

	Msg3[4] |= DICCP->IpErrL1;
	Msg3[5] |= DICCP->IpErrH1;
	Msg3[6] |= DICCP->IpErrL2;
	Msg3[7] |= DICCP->IpErrH2;

	Msg4[0] |= ((DICCP->RpANLtempoutinv & 0x00FF) << 0);
	Msg4[1] |= ((DICCP->RpANLtempoutinv & 0xFF00) >> 8);

	Msg4[2] |= ((DICCP->RpANLtempininv & 0x00FF) << 0);
	Msg4[3] |= ((DICCP->RpANLtempininv & 0xFF00) >> 8);

	Msg4[4] |= ((DICCP->RpANLtempinmot & 0x00FF) << 0);
	Msg4[5] |= ((DICCP->RpANLtempinmot & 0xFF00) >> 8);

	Msg4[6] |= ((DICCP->RpANLtempoutmot & 0x00FF) << 0);
	Msg4[7] |= ((DICCP->RpANLtempoutmot & 0xFF00) >> 8);

	Msg5[0] |= ((DICCP->RpANLRRsus & 0x00FF) << 0);
	Msg5[1] |= ((DICCP->RpANLRRsus & 0xFF00) >> 8);

	Msg5[2] |= ((DICCP->RpANLRLsus & 0x00FF) << 0);
	Msg5[3] |= ((DICCP->RpANLRLsus & 0xFF00) >> 8);
}

HAL_StatusTypeDef CAN_Send(FDCAN_HandleTypeDef *hfdcan, uint32_t id, uint8_t *data, uint32_t len) {
	FDCAN_TxHeaderTypeDef txHeader;
	txHeader.Identifier = id;
	txHeader.IdType = FDCAN_STANDARD_ID;
	txHeader.TxFrameType = FDCAN_DATA_FRAME;
	txHeader.DataLength = len;
	txHeader.ErrorStateIndicator = FDCAN_ESI_ACTIVE;
	txHeader.BitRateSwitch = FDCAN_BRS_OFF;
	txHeader.FDFormat = FDCAN_CLASSIC_CAN;
	txHeader.TxEventFifoControl = FDCAN_NO_TX_EVENTS;
	txHeader.MessageMarker = 0;

	//HAL_GPIO_WritePin(GPIOB, SfSUPled_Pin, GPIO_PIN_SET);

	return HAL_FDCAN_AddMessageToTxFifoQ(hfdcan, &txHeader, data);
}


void Inverter_Request_Data(FDCAN_HandleTypeDef *hfdcan, uint8_t regID, uint8_t interval_ms)
{
	FDCAN_TxHeaderTypeDef TxHeader;
	uint8_t TxData[3];

	// Configuración específica para el periférico FDCAN del STM32G4
	TxHeader.Identifier = 0x102;                      // ID estándar del Bamocar (Nodo 1)
	TxHeader.IdType = FDCAN_STANDARD_ID;              // Identificador estándar (11 bits)
	TxHeader.TxFrameType = FDCAN_DATA_FRAME;          // Frame de datos normal
	TxHeader.DataLength = FDCAN_DLC_BYTES_3;          // El Bamocar exige exactamente 3 bytes
	TxHeader.ErrorStateIndicator = FDCAN_ESI_ACTIVE;
	TxHeader.BitRateSwitch = FDCAN_BRS_OFF;           // Sin cambio de velocidad
	TxHeader.FDFormat = FDCAN_CLASSIC_CAN;            // ¡CRÍTICO! Forzar modo CAN Clásico
	TxHeader.TxEventFifoControl = FDCAN_NO_TX_EVENTS;
	TxHeader.MessageMarker = 0;

	// Datos del protocolo Unitek
	TxData[0] = 0x3D;                                 // Comando de lectura
	TxData[1] = regID;                                // Registro solicitado
	TxData[2] = interval_ms;                          // Intervalo cíclico

	// Enviar a la cola de transmisión del FDCAN
	if (HAL_FDCAN_AddMessageToTxFifoQ(hfdcan, &TxHeader, TxData) != HAL_OK)
	{
		// Manejar error de bus si fuera necesario
	}
}

void HAL_FDCAN_RxFifo0Callback(FDCAN_HandleTypeDef *hfdcan, uint32_t RxFifo0ITs)
{
	FDCAN_RxHeaderTypeDef RxHeader;

	uint8_t RxData[8];
	while (HAL_FDCAN_GetRxFifoFillLevel(hfdcan, FDCAN_RX_FIFO0) > 0)
	{
		if (HAL_FDCAN_GetRxMessage(hfdcan, FDCAN_RX_FIFO0, &RxHeader, RxData) != HAL_OK)
		{
			break;
		}
		else if ((RxFifo0ITs & FDCAN_IT_RX_FIFO0_NEW_MESSAGE) != 0)
		{
			if (HAL_FDCAN_GetRxMessage(hfdcan, FDCAN_RX_FIFO0, &RxHeader, RxData) == HAL_OK)
			{
				if(RxHeader.Identifier == 0x100)
				{
					DICCP.FpANLbrake = RxData[2];
				}
				if(RxHeader.Identifier == 0x101)
				{
					DICCP.FpDIGr2d = (RxData[1] >> 5) & 0x01;
					DICCP.FpINTrefrion = (RxData[1] >> 6) & 0x01;
				}
				if (RxHeader.Identifier == 0x103)
				{
					Bamocar_Configured = 1;
					last_inverter_rx = HAL_GetTick();
					if ((RxData[0] & 0xFF) == 0x4A)
					{
						uint16_t raw = (uint16_t)RxData[1] | ((uint16_t)RxData[2] << 8);

						// Taula de calibració per a BaC2 NTC-infin (de -35 °C a 155 °C, pas de 5 °C)
						static const uint16_t adc_lut[] = {
								16245, 16308, 16387, 16487, 16609, 16759, 16938, 17151, 17400, 17688,
								18017, 18387, 18797, 19247, 19733, 20250, 20793, 21357, 21933, 22515,
								23097, 23671, 24232, 24775, 25296, 25792, 26261, 26702, 27114, 27497,
								27851, 28179, 28480, 28757, 29011, 29243, 29456, 29650, 29827
						};

						static const int16_t temp_lut[] = {
								-35, -30, -25, -20, -15, -10,  -5,   0,   5,  10,
								15,  20,  25,  30,  35,  40,  45,  50,  55,  60,
								65,  70,  75,  80,  85,  90,  95, 100, 105, 110,
								115, 120, 125, 130, 135, 140, 145, 150, 155
						};

						uint8_t points = sizeof(adc_lut) / sizeof(adc_lut[0]);
						int16_t temp = temp_lut[0];

						if (raw <= adc_lut[0]) {
							temp = temp_lut[0];
						} else if (raw >= adc_lut[points - 1]) {
							temp = temp_lut[points - 1];
						} else {
							for (uint8_t i = 0; i < points - 1; i++) {
								if (raw >= adc_lut[i] && raw <= adc_lut[i + 1]) {
									// Interpolació lineal entera entre els dos punts més propers
									int32_t x0 = adc_lut[i];
									int32_t x1 = adc_lut[i + 1];
									int32_t y0 = temp_lut[i];
									int32_t y1 = temp_lut[i + 1];

									temp = (int16_t)(y0 + ((int32_t)(raw - x0) * (y1 - y0)) / (x1 - x0));
									break;
								}
							}
						}

						DICCP.IpANLmaxt = temp;
						DICCP.IpT_IGBT  = temp;
					}
					else if ((RxData[0] & 0xFF) == 0x49)
					{
						// 1. Reconstrucció de la dada raw en Little Endian
						uint16_t raw = (uint16_t)RxData[1] | ((uint16_t)RxData[2] << 8);

						// 2. Taula de calibració per a KTY81-2xx (de -35 °C a 155 °C, pas de 5 °C)
						static const uint16_t raw_lut[] = {
								7414,  7687,  7962,  8240,  8520,  8802,  9085,  9369,  9654,  9939,
								10225, 10510, 10795, 11080, 11364, 11646, 11927, 12207, 12485, 12762,
								13036, 13308, 13578, 13846, 14111, 14373, 14633, 14890, 15144, 15391,
								15628, 15852, 16061, 16251, 16421, 16569, 16692, 16789, 16857
						};

						static const int16_t temp_lut[] = {
								-35, -30, -25, -20, -15, -10,  -5,   0,   5,  10,
								15,  20,  25,  30,  35,  40,  45,  50,  55,  60,
								65,  70,  75,  80,  85,  90,  95, 100, 105, 110,
								115, 120, 125, 130, 135, 140, 145, 150, 155
						};

						const uint8_t lut_size = sizeof(raw_lut) / sizeof(raw_lut[0]);
						int32_t temp;

						// 3. Interpolació no lineal segons el tram del valor raw
						if (raw <= raw_lut[0])
						{
							temp = temp_lut[0];
						}
						else if (raw >= raw_lut[lut_size - 1])
						{
							temp = temp_lut[lut_size - 1];
						}
						else
						{
							// Cerca de l'interval corresponent
							uint8_t i = 0;
							while (i < (lut_size - 1) && raw > raw_lut[i + 1])
							{
								i++;
							}

							// Interpolació lineal local entre els dos punts de la corba
							int32_t raw_min = raw_lut[i];
							int32_t raw_max = raw_lut[i + 1];
							int32_t t_min   = temp_lut[i];
							int32_t t_max   = temp_lut[i + 1];

							temp = t_min + (((int32_t)(raw - raw_min) * (t_max - t_min)) / (raw_max - raw_min));
						}

						DICCP.MpANLmaxt = (int16_t)temp;
						DICCP.IpT_Mot   = (int16_t)temp;
					}
					else if ((RxData[0] & 0xFF) == 0x30)
					{
						DICCP.IpRPM = (int16_t)((uint16_t)RxData[1] | ((uint16_t)RxData[2] << 8));
					}
					else if (RxData[0] == 0x8F)           // errores (bytes 1-2) y avisos (bytes 3-4)
					{
						DICCP.IpErrL1 = RxData[1];
						DICCP.IpErrH1 = RxData[2];
						DICCP.IpErrL2 = RxData[3];
						DICCP.IpErrH2 = RxData[4];
					}
				}
			}
		}
	}
}
