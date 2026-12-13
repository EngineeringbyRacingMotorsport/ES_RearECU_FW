/*
 * f2p.c
 *
 *  Created on: Jun 25, 2026
 *      Author: oriol
 */

#include "f2p.h"

void DMA2DICCF(volatile DICCF_t *DICCF, uint32_t *buffer1, uint32_t *buffer2) {
	DICCF->RfANLtempoutinv 	= 	buffer1[0];
	DICCF->RfANLtempininv 	= 	buffer1[1];
	DICCF->RfANLtempinmot 	= 	buffer1[2];
	DICCF->RfANLtempoutmot 	= 	buffer1[3];
	DICCF->RfANLRLsus 		= 	buffer1[4];
	DICCF->RfANLRRsus 		= 	buffer1[5];

	DICCF->RfSHU 			= 	buffer2[0];
	DICCF->RfSIGlvs 		=	buffer2[1];
}

void DIG2DICCF(volatile DICCF_t *DICCF){
	DICCF->RfSDChvd = HAL_GPIO_ReadPin(GPIOB, RfSDChvd_Pin);
	DICCF->RfSDCtsms = HAL_GPIO_ReadPin(GPIOB, RfSDCtsms_Pin);
	DICCF->RfSDClsdb = HAL_GPIO_ReadPin(GPIOB, RfSDClsdb_Pin);
	DICCF->RfSDCrsdb = HAL_GPIO_ReadPin(GPIOB, RfSDCrsdb_Pin);
	DICCF->RfSTAbrkledR = HAL_GPIO_ReadPin(GPIOA, RfSTAbrkledR_Pin);
	DICCF->RfSTAbrkledG = HAL_GPIO_ReadPin(GPIOA, RfSTAbrkledG_Pin);
	DICCF->RfSTAbrkledB = HAL_GPIO_ReadPin(GPIOA, RfSTAbrkledB_Pin);
}

void DICCF2DICCP(volatile DICCF_t *DICCF, volatile DICCP_t *DICCP) {
	DICCP->RpSDChvd = !DICCF->RfSDChvd;
	DICCP->RpSDCtsms = !DICCF->RfSDCtsms;
	DICCP->RpSDClsdb = !DICCF->RfSDClsdb;
	DICCP->RpSDCrsdb = !DICCF->RfSDCrsdb;

	DICCP->RpSTAbrkledR = DICCF->RfSTAbrkledR;
	DICCP->RpSTAbrkledG = DICCF->RfSTAbrkledG;
	DICCP->RpSTAbrkledB = DICCF->RfSTAbrkledB;

	DICCP->RpSIGlvs = ((DICCF->RfSIGlvs*3.3)/4096)*9.195;
	DICCP->RpSHU = ((DICCF->RfSHU*3.3)/4096)/(0.13*100)*1000;

	DICCP->RpANLRRsus = (DICCF->RfANLRRsus*75)/4096;
	DICCP->RpANLRLsus = (DICCF->RfANLRLsus*75)/4096; ;

	DICCP->RpANLtempoutinv = (285.511014f + DICCF->RfANLtempoutinv*(-0.132133629f + DICCF->RfANLtempoutinv*(1.43642903e-05f + DICCF->RfANLtempoutinv*2.09684492e-10f))) / (1.0f + DICCF->RfANLtempoutinv*(8.26813323e-06f + DICCF->RfANLtempoutinv*(-1.47813083e-07f + DICCF->RfANLtempoutinv*2.11592931e-11f)));
	DICCP->RpANLtempininv = (285.511014f + DICCF->RfANLtempininv*(-0.132133629f + DICCF->RfANLtempininv*(1.43642903e-05f + DICCF->RfANLtempininv*2.09684492e-10f))) / (1.0f + DICCF->RfANLtempininv*(8.26813323e-06f + DICCF->RfANLtempininv*(-1.47813083e-07f + DICCF->RfANLtempininv*2.11592931e-11f)));
	DICCP->RpANLtempinmot = (285.511014f + DICCF->RfANLtempinmot*(-0.132133629f + DICCF->RfANLtempinmot*(1.43642903e-05f + DICCF->RfANLtempinmot*2.09684492e-10f))) / (1.0f + DICCF->RfANLtempinmot*(8.26813323e-06f + DICCF->RfANLtempinmot*(-1.47813083e-07f + DICCF->RfANLtempinmot*2.11592931e-11f)));
	DICCP->RpANLtempoutmot = (285.511014f + DICCF->RfANLtempoutmot*(-0.132133629f + DICCF->RfANLtempoutmot*(1.43642903e-05f + DICCF->RfANLtempoutmot*2.09684492e-10f))) / (1.0f + DICCF->RfANLtempoutmot*(8.26813323e-06f + DICCF->RfANLtempoutmot*(-1.47813083e-07f + DICCF->RfANLtempoutmot*2.11592931e-11f)));

	DICCP->IpRPM = DICCF->IfRPM;
	DICCP->IpI = DICCF->IfI;
	DICCP->IpV = DICCF->IfV;
	DICCP->IpPar = DICCF->IfPar;
	DICCP->IpT_IGBT = DICCF->IfT_IGBT;
	DICCP->IpT_Mot = DICCF->IfT_Mot;
	DICCP->IpErrL1 = (DICCF->IfErr & 0xFF);
	DICCP->IpErrH1 = ((DICCF->IfErr >> 8) & 0xFF);
	DICCP->IpErrL2 = ((DICCF->IfErr >> 16) & 0xFF);
	DICCP->IpErrH2 = ((DICCF->IfErr >> 24) & 0xFF);
}
