#include "spi.h"
#include "rcc.h"
#include "nvic.h"
#include "stm32f407xx.h"
#include <stddef.h>

static spi_err_t handle_TXE(SPI_Handle_t * pSPI_Handle);
static spi_err_t handle_RXNE(SPI_Handle_t * pSPI_Handle);
static void handle_OVR(SPI_Handle_t * pSPI_Handle);
static void release_spi_tx(SPI_Handle_t * pSPI_Handle);
static void release_spi_rx(SPI_Handle_t * pSPI_Handle);
/*
    SPI Init and De-init APIs
*/
void SPI_Init(SPI_Handle_t *pSPI_Handle) {
    //Enable the Peripheral Clock
    SPI_Regdef_t *pSPIx = pSPI_Handle->pSPIx;
    SPI_Config_t SPI_cfg = pSPI_Handle->SPI_Config;
    RCC_PeriClockEnable((uint32_t)pSPIx);

    SPI_CR1 cr1;
    cr1.val = pSPIx->CR1;
    SPI_CR2 cr2;
    cr2.val = pSPIx->CR2;

    //Configure SPI as master/slave
    cr1.CR1_Bits.MSTR = SPI_cfg.SPI_DeviceMode;

    //Configure SPI in FD/HD/SIMPLEX mode of communication
    switch(SPI_cfg.SPI_CommMode) {
        case SPI_COMMODE_FD_TX_RX:
        case SPI_COMMODE_TX_ONLY:
            cr1.CR1_Bits.BIDIMODE = 0;
            cr1.CR1_Bits.RXONLY = 0;
            break;
        case SPI_COMMODE_RX_ONLY:
            cr1.CR1_Bits.BIDIMODE = 0;
            cr1.CR1_Bits.RXONLY = 1;
            break;
        case SPI_COMMODE_HD_TX_ONLY:
            cr1.CR1_Bits.BIDIMODE = 1;
            cr1.CR1_Bits.BIDIOE = 1;
            break;
        case SPI_COMMODE_HD_RX_ONLY:
            cr1.CR1_Bits.BIDIMODE = 1;
            cr1.CR1_Bits.BIDIOE = 0;
            break;
        default:
            break;
    }

    //Configure SPI Data Frame Format
    cr1.CR1_Bits.DFF = SPI_cfg.SPI_DFF;

    //Configure SPI Clock Polarity and Clock Phase
    cr1.CR1_Bits.CPOL = SPI_cfg.SPI_CPOL;
    cr1.CR1_Bits.CPHA = SPI_cfg.SPI_CPHA;

    //Configure SPI Slave management
    cr1.CR1_Bits.SSM = SPI_cfg.SPI_SSM;
    if(cr1.CR1_Bits.SSM) {
        cr1.CR1_Bits.SSI = cr1.CR1_Bits.MSTR;
    }
    else {
        cr2.CR2_Bits.SSOE = cr1.CR1_Bits.MSTR;
    }

    //Configure SCLK Speed
    cr1.CR1_Bits.BR = SPI_cfg.SPI_SclkSpeed;
    pSPIx->CR1 = cr1.val;
    pSPIx->CR2 = cr2.val;
}

void SPI_DeInit(SPI_Handle_t *pSPI_Handle) {
    //Reset all Registers of SPI 
    RCC_PeriRst((uint32_t)pSPI_Handle->pSPIx);
    //Disable the SPI Peri clock
    RCC_PeriClockDisable((uint32_t)pSPI_Handle->pSPIx);
}

/*
    SPI Send and receive APIs
*/
spi_err_t SPI_SendData(SPI_Regdef_t *pSPIx, void *pTxBuff, size_t len) {
    SPI_CR1 cr1;
    SPI_SR sr;

    if(!pTxBuff || !pSPIx ) {
        return XFER_FAILED_NULL_BUFF;
    }

    cr1.val = pSPIx->CR1;
    if(cr1.CR1_Bits.DFF == SPI_DFF_16BIT && len%2) {
        return XFER_FAILED_INVALID_DFF;
    }

    uint8_t* p = pTxBuff;
    while(len) {
        do {sr.val = pSPIx->SR;}while(!sr.SR_Bits.TXE);
        
        if(cr1.CR1_Bits.DFF == SPI_DFF_8BIT) {
            pSPIx->DR = *p;
            p++;
            len--;
        }
        else {
            pSPIx->DR = *(uint16_t*)p;
            p +=2;
            len-=2;
        }
    }

    sr.val = pSPIx->SR;
    while(!sr.SR_Bits.TXE) {
        sr.val = pSPIx->SR;
    }
    sr.val = pSPIx->SR;
    while(sr.SR_Bits.BSY) {
        sr.val = pSPIx->SR;
    }

    (void)pSPIx->DR;   /* discard the byte received while sending */
    (void)pSPIx->SR;   /* clears OVR */
    return XFER_NO_ERROR;
}

spi_err_t SPI_RecvData(SPI_Regdef_t *pSPIx, void *pRxBuff, size_t len) {
    SPI_SR sr;
    SPI_CR1 cr1;
    
    if(!pRxBuff || !pSPIx) {
        return XFER_FAILED_NULL_BUFF;
    }
   
    cr1.val = pSPIx->CR1;
    if(cr1.CR1_Bits.DFF == SPI_DFF_16BIT && len%2) {
        return XFER_FAILED_INVALID_DFF;
    }

    uint8_t* p = pRxBuff;
    while(len) {
        do {sr.val = pSPIx->SR;} while(!sr.SR_Bits.TXE);
        pSPIx->DR = 0xFF; // Dummy frame is needed to produce the clock for the slave to send data
        do {sr.val = pSPIx->SR;} while(!sr.SR_Bits.RXNE);
        cr1.val = pSPIx->CR1;
        if(cr1.CR1_Bits.DFF == SPI_DFF_8BIT) {
            *p = (uint8_t)pSPIx->DR & 0xFF;
            p++;
            len--;
        }
        else {
            *(uint16_t*)p = (uint16_t)pSPIx->DR & 0xFFFF;
            p += 2;
            len -= 2; 
        }
    }
    do {sr.val = pSPIx->SR;} while(sr.SR_Bits.BSY);
    return XFER_NO_ERROR;
}

/*
    SPI IRQ Handling APIs
*/
void SPI_IRQConfig(uint8_t IRQNumber, uint8_t IRQPriority, uint8_t EnorDi) {
    //Enable/Disable IRQ using NVIC ISER/ICER
    if(EnorDi) {
        Enable_IRQ(IRQNumber);
    }
    else {
        Disable_IRQ(IRQNumber);
    }

    //Set Priority using NVIC IPR
    Configure_IRQ_Priority(IRQNumber,IRQPriority);
}

void SPI_IRQHandling(SPI_Handle_t *pSPI_Handle) {
    //Check for TXE flag
    SPI_SR sr;
    SPI_CR2 cr2;
    sr.val = pSPI_Handle->pSPIx->SR;
    cr2.val = pSPI_Handle->pSPIx->CR2;
    if(sr.SR_Bits.TXE && cr2.CR2_Bits.TXEIE) {
        //Handle TXE
        handle_TXE(pSPI_Handle);
    }

    sr.val = pSPI_Handle->pSPIx->SR;
    cr2.val = pSPI_Handle->pSPIx->CR2;
    if(sr.SR_Bits.RXNE && cr2.CR2_Bits.RXNEIE) {
        //Handle RXNE
        handle_RXNE(pSPI_Handle);
    }

    sr.val = pSPI_Handle->pSPIx->SR;
    cr2.val = pSPI_Handle->pSPIx->CR2;
    if(sr.SR_Bits.OVR && cr2.CR2_Bits.ERRIE) {
        //Handle Overun Error
        handle_OVR(pSPI_Handle); 
    }
        
}

void SPI_PeripheralControl(SPI_Regdef_t *pSPIx, uint8_t EnorDi) {
    SPI_CR1 cr1;
    cr1.val = pSPIx->CR1;
    cr1.CR1_Bits.SPE = EnorDi;
    pSPIx->CR1 = cr1.val;
}

uint8_t SPI_IsBusy(SPI_Regdef_t *pSPIx) {
    SPI_SR sr;
    sr.val = pSPIx->SR;
    return sr.SR_Bits.BSY;
}

uint8_t SPI_SendDataIT(SPI_Handle_t *pSPI_Handle, uint8_t *pTxBuff, size_t len) {
    if(pSPI_Handle->TxState != SPI_READY) {
        return pSPI_Handle->TxState;
    }
    pSPI_Handle->pTxBuff = pTxBuff;
    pSPI_Handle->TxLen = len;
    pSPI_Handle->TxState = SPI_BUSY_IN_TX;
    SPI_CR2 cr2;
    cr2.val = pSPI_Handle->pSPIx->CR2;
    cr2.CR2_Bits.TXEIE = 1;
    pSPI_Handle->pSPIx->CR2 = cr2.val;
    return pSPI_Handle->TxState ;
}

uint8_t SPI_RecvDataIT(SPI_Handle_t *pSPI_Handle, uint8_t *pRxBuff, size_t len) {
    if(pSPI_Handle->RxState != SPI_READY) {
        return pSPI_Handle->RxState;
    }
    pSPI_Handle->pRxBuff = pRxBuff;
    pSPI_Handle->RxLen = len;
    pSPI_Handle->RxState = SPI_BUSY_IN_RX;
    SPI_CR2 cr2;
    cr2.val = pSPI_Handle->pSPIx->CR2;
    cr2.CR2_Bits.RXNEIE = 1;

    (void)pSPI_Handle->pSPIx->DR; //Discard any junk data in DR after sending the first data byte
    (void)pSPI_Handle->pSPIx->SR; //Clear RXNE flag raise due to junk data byte in DR/
    pSPI_Handle->pSPIx->DR = 0xFF; //Send dummy frame to clock out to slave

    //Flush out the stale data from DR and then set RXNEIE Flag so that
    //no RXNE intr is generated due to stale data.
    pSPI_Handle->pSPIx->CR2 = cr2.val;
    return pSPI_Handle->RxState;
}

static spi_err_t handle_TXE(SPI_Handle_t * pSPI_Handle) {
    size_t Len = pSPI_Handle->TxLen;
    SPI_CR1 cr1;
    if(!pSPI_Handle->pTxBuff) {
        release_spi_tx(pSPI_Handle);
        return XFER_FAILED_NULL_BUFF;
    }

    cr1.val = pSPI_Handle->pSPIx->CR1;
    if(cr1.CR1_Bits.DFF == SPI_DFF_16BIT && Len%2) {
        release_spi_tx(pSPI_Handle);
        return XFER_FAILED_INVALID_DFF;
    }
    uint8_t *p = pSPI_Handle->pTxBuff;
    if(Len) {
        if(pSPI_Handle->SPI_Config.SPI_DFF == SPI_DFF_8BIT) {
            pSPI_Handle->pSPIx->DR = *p;
            p++;
            Len --;
        }
        else {
            pSPI_Handle->pSPIx->DR = *(uint16_t*)p;
            p+=2;
            Len-=2;
        }
    }
    else {
        release_spi_tx(pSPI_Handle);
        return XFER_NO_ERROR;
    }
    pSPI_Handle->pTxBuff = p;
    pSPI_Handle->TxLen = Len;
    return XFER_NO_ERROR;
}

static spi_err_t handle_RXNE(SPI_Handle_t * pSPI_Handle) {
    size_t Len = pSPI_Handle->RxLen;
    SPI_CR1 cr1;

    if(!pSPI_Handle->pRxBuff) {
        release_spi_rx(pSPI_Handle);
        return XFER_FAILED_NULL_BUFF; 
    }

    cr1.val = pSPI_Handle->pSPIx->CR1;
    if(cr1.CR1_Bits.DFF == SPI_DFF_16BIT && Len%2) {
        release_spi_rx(pSPI_Handle);
        return XFER_FAILED_INVALID_DFF;
    }

    uint8_t *p = pSPI_Handle->pRxBuff;
    if(Len) {
        if(pSPI_Handle->SPI_Config.SPI_DFF == SPI_DFF_8BIT) {
            *p = pSPI_Handle->pSPIx->DR & 0xFF;
            p++;
            Len --;
        }
        else {
            *(uint16_t*)p = pSPI_Handle->pSPIx->DR & 0xFFFF;
            p+=2;
            Len-=2;
        }
    }

    if(Len) {
        pSPI_Handle->pSPIx->DR = 0xFF; //Send dummy frame to clock out to slave
    }
    else {
        release_spi_rx(pSPI_Handle);
        return XFER_NO_ERROR;
    }
    pSPI_Handle->RxLen = Len;
    pSPI_Handle->pRxBuff = p;
    return XFER_NO_ERROR;
}

static void handle_OVR(SPI_Handle_t * pSPI_Handle) {
    (void)pSPI_Handle->pSPIx->DR;
    (void)pSPI_Handle->pSPIx->SR;
}

static void release_spi_tx(SPI_Handle_t * pSPI_Handle) {
    
    SPI_CR2 cr2;

    (void)pSPI_Handle->pSPIx->DR; //Discard any junk data in DR
    (void)pSPI_Handle->pSPIx->SR; //Clear overrun flag in SR

    pSPI_Handle->TxState = SPI_READY;
    pSPI_Handle->pTxBuff = NULL;

    cr2.val = pSPI_Handle->pSPIx->CR2;
    cr2.CR2_Bits.TXEIE = 0;
    pSPI_Handle->pSPIx->CR2 = cr2.val;
}

static void release_spi_rx(SPI_Handle_t * pSPI_Handle) {
    
    SPI_CR2 cr2;

    pSPI_Handle->RxState = SPI_READY;
    pSPI_Handle->pRxBuff = NULL;

    cr2.val = pSPI_Handle->pSPIx->CR2;
    cr2.CR2_Bits.RXNEIE = 0;
    pSPI_Handle->pSPIx->CR2 = cr2.val;
}