#include "gpio.h"
#include "spi.h"

GPIO_Handle_t gpio_led, gpio_spi_sck, gpio_spi_miso, gpio_spi_mosi, gpio_spi_nss;
SPI_Handle_t spi_handle;

void gpio_led_init() {
    
    gpio_led.pGPIOx = GPIOD;
    gpio_led.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_NO_12;
    gpio_led.GPIO_PinConfig.GPIO_PinMode = GPIO_MODE_OUT;
    gpio_led.GPIO_PinConfig.GPIO_PinOPType = GPIO_OP_TYPE_PP;
    gpio_led.GPIO_PinConfig.GPIO_PinPuPdControl = GPIO_NO_PUPD;
    gpio_led.GPIO_PinConfig.GPIO_PinSpeed = GPIO_SPEED_FAST;
    GPIO_Init(&gpio_led);
}

void spi_init(uint8_t SSMEnorDi) {
    gpio_spi_sck.pGPIOx = GPIOB;
    gpio_spi_sck.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_NO_13;
    gpio_spi_sck.GPIO_PinConfig.GPIO_PinMode = GPIO_MODE_ALTFN;
    gpio_spi_sck.GPIO_PinConfig.GPIO_PinAltFunMode = GPIO_AF5;
    gpio_spi_sck.GPIO_PinConfig.GPIO_PinOPType = GPIO_OP_TYPE_PP;
    gpio_spi_sck.GPIO_PinConfig.GPIO_PinPuPdControl = GPIO_NO_PUPD;
    gpio_spi_sck.GPIO_PinConfig.GPIO_PinSpeed = GPIO_SPEED_FAST;
    GPIO_Init(&gpio_spi_sck);

    gpio_spi_miso.pGPIOx = GPIOB;
    gpio_spi_miso.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_NO_14;
    gpio_spi_miso.GPIO_PinConfig.GPIO_PinMode = GPIO_MODE_ALTFN;
    gpio_spi_miso.GPIO_PinConfig.GPIO_PinAltFunMode = GPIO_AF5;
    gpio_spi_miso.GPIO_PinConfig.GPIO_PinOPType = GPIO_OP_TYPE_PP;
    gpio_spi_miso.GPIO_PinConfig.GPIO_PinPuPdControl = GPIO_NO_PUPD;
    gpio_spi_miso.GPIO_PinConfig.GPIO_PinSpeed = GPIO_SPEED_FAST;
    GPIO_Init(&gpio_spi_miso);

    gpio_spi_mosi.pGPIOx = GPIOB;
    gpio_spi_mosi.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_NO_15;
    gpio_spi_mosi.GPIO_PinConfig.GPIO_PinMode = GPIO_MODE_ALTFN;
    gpio_spi_mosi.GPIO_PinConfig.GPIO_PinAltFunMode = GPIO_AF5;
    gpio_spi_mosi.GPIO_PinConfig.GPIO_PinOPType = GPIO_OP_TYPE_PP;
    gpio_spi_mosi.GPIO_PinConfig.GPIO_PinPuPdControl = GPIO_NO_PUPD;
    gpio_spi_mosi.GPIO_PinConfig.GPIO_PinSpeed = GPIO_SPEED_FAST;
    GPIO_Init(&gpio_spi_mosi);

    gpio_spi_nss.pGPIOx = GPIOB;
    gpio_spi_nss.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_NO_12;
    if(SSMEnorDi) {
        gpio_spi_nss.GPIO_PinConfig.GPIO_PinMode = GPIO_MODE_OUT;
        gpio_spi_nss.GPIO_PinConfig.GPIO_PinAltFunMode = GPIO_AF0;
        gpio_spi_nss.GPIO_PinConfig.GPIO_PinPuPdControl = GPIO_NO_PUPD;
    }
    else {
        gpio_spi_nss.GPIO_PinConfig.GPIO_PinMode = GPIO_MODE_ALTFN;
        gpio_spi_nss.GPIO_PinConfig.GPIO_PinAltFunMode = GPIO_AF5;
        gpio_spi_nss.GPIO_PinConfig.GPIO_PinPuPdControl = GPIO_PIN_PU;
    }

    gpio_spi_nss.GPIO_PinConfig.GPIO_PinOPType = GPIO_OP_TYPE_PP;
    gpio_spi_nss.GPIO_PinConfig.GPIO_PinSpeed = GPIO_SPEED_FAST;
    GPIO_Init(&gpio_spi_nss);

    spi_handle.pSPIx = SPI2;
    spi_handle.SPI_Config.SPI_DeviceMode = SPI_DEVMODE_MASTER;
    spi_handle.SPI_Config.SPI_CommMode = SPI_COMMODE_FD_TX_RX;
    spi_handle.SPI_Config.SPI_SclkSpeed = SPI_SCLK_SPEED_DIV16;
    spi_handle.SPI_Config.SPI_DFF = SPI_DFF_8BIT;
    spi_handle.SPI_Config.SPI_CPOL = SPI_CPOL_HIGH;
    spi_handle.SPI_Config.SPI_CPHA = SPI_CPHA_HIGH;
    spi_handle.SPI_Config.SPI_SSM = SSMEnorDi;
    SPI_Init(&spi_handle);

    if(SSMEnorDi) {
        GPIO_WriteToOutputPin(gpio_spi_nss.pGPIOx, gpio_spi_nss.GPIO_PinConfig.GPIO_PinNumber, 1);
    }
}

void spi_transfer() {
    uint8_t cmd = 0x80 | 0x2C;
    uint8_t resp = 0x00;
    if(spi_handle.SPI_Config.SPI_SSM) {
        GPIO_WriteToOutputPin(gpio_spi_nss.pGPIOx, gpio_spi_nss.GPIO_PinConfig.GPIO_PinNumber, 0);
    }
        SPI_PeripheralControl(spi_handle.pSPIx, ENABLE);
        SPI_SendData(spi_handle.pSPIx, &cmd, 1);
        SPI_RecvData(spi_handle.pSPIx, &resp, 1);
        SPI_PeripheralControl(spi_handle.pSPIx, DISABLE);

    if(spi_handle.SPI_Config.SPI_SSM) {
        GPIO_WriteToOutputPin(gpio_spi_nss.pGPIOx, gpio_spi_nss.GPIO_PinConfig.GPIO_PinNumber, 1);
    }
        
    if(resp != 0x00) {
        GPIO_WriteToOutputPin(gpio_led.pGPIOx, gpio_led.GPIO_PinConfig.GPIO_PinNumber, 1);
    }
    else {
        GPIO_WriteToOutputPin(gpio_led.pGPIOx, gpio_led.GPIO_PinConfig.GPIO_PinNumber, 0);
    }
}

void spi_deinit() {
    SPI_DeInit(&spi_handle);
    GPIO_DeInit(&gpio_spi_sck);
    GPIO_DeInit(&gpio_spi_miso);
    GPIO_DeInit(&gpio_spi_mosi);
    GPIO_DeInit(&gpio_spi_nss);
}


void spi_test_adxl345_polling() {
    gpio_led_init();
    spi_init(SPI_SSM_DI);
    spi_transfer();
    spi_deinit();
}

void SPI2_IRQHandler(void) {
    SPI_IRQHandling(&spi_handle);
}

/*
    Writes 3 bytes to the ADXL345 offset registers (OFSX, OFSY, OFSZ), reads them
    back and turns the LED on if they match. Expects software slave management.
*/
void spi_transfer_it() {
    uint8_t tx[] = {0x40 | 0x1E, 0x11, 0x22, 0x33}; //Multi-byte write from OFSX
    uint8_t rd_cmd = 0x80 | 0x40 | 0x1E;            //Multi-byte read from OFSX
    uint8_t rx[3] = {0};
    uint8_t clear[] = {0x40 | 0x1E, 0x00, 0x00, 0x00};
    uint8_t nss = gpio_spi_nss.GPIO_PinConfig.GPIO_PinNumber;

    SPI_PeripheralControl(spi_handle.pSPIx, ENABLE);

    //Write only
    GPIO_WriteToOutputPin(gpio_spi_nss.pGPIOx, nss, 0);
    SPI_SendDataIT(&spi_handle, tx, sizeof(tx));
    while(spi_handle.TxState != SPI_READY);
    while(SPI_IsBusy(spi_handle.pSPIx));
    GPIO_WriteToOutputPin(gpio_spi_nss.pGPIOx, nss, 1);

    //Command followed by read
    GPIO_WriteToOutputPin(gpio_spi_nss.pGPIOx, nss, 0);
    SPI_SendDataIT(&spi_handle, &rd_cmd, 1);
    while(spi_handle.TxState != SPI_READY);
    while(SPI_IsBusy(spi_handle.pSPIx));
    SPI_RecvDataIT(&spi_handle, rx, sizeof(rx));
    while(spi_handle.RxState != SPI_READY);
    while(SPI_IsBusy(spi_handle.pSPIx));
    GPIO_WriteToOutputPin(gpio_spi_nss.pGPIOx, nss, 1);

    //Restore the offsets to their reset value
    GPIO_WriteToOutputPin(gpio_spi_nss.pGPIOx, nss, 0);
    SPI_SendDataIT(&spi_handle, clear, sizeof(clear));
    while(spi_handle.TxState != SPI_READY);
    while(SPI_IsBusy(spi_handle.pSPIx));
    GPIO_WriteToOutputPin(gpio_spi_nss.pGPIOx, nss, 1);

    SPI_PeripheralControl(spi_handle.pSPIx, DISABLE);

    uint8_t pass = (rx[0] == tx[1]) && (rx[1] == tx[2]) && (rx[2] == tx[3]);
    GPIO_WriteToOutputPin(gpio_led.pGPIOx, gpio_led.GPIO_PinConfig.GPIO_PinNumber, pass);
}

void spi_test_adxl345_interrupt() {
    gpio_led_init();
    spi_init(SPI_SSM_EN);
    SPI_IRQConfig(SPI2_IRQNO, 5, ENABLE);
    spi_transfer_it();
    SPI_IRQConfig(SPI2_IRQNO, 5, DISABLE);
    spi_deinit();
}

static void spi_cs(uint8_t level) {
    GPIO_WriteToOutputPin(gpio_spi_nss.pGPIOx, gpio_spi_nss.GPIO_PinConfig.GPIO_PinNumber, level);
}

/*
    8-bit polling: write the ADXL345 offset registers (OFSX, OFSY, OFSZ) and read them back.
    Returns 1 on pass.
*/
static uint8_t spi_transfer_8bit() {
    uint8_t tx[] = {0x40 | 0x1E, 0x11, 0x22, 0x33}; //Multi-byte write from OFSX
    uint8_t rd_cmd = 0x80 | 0x40 | 0x1E;            //Multi-byte read from OFSX
    uint8_t rx[3] = {0};
    uint8_t clear[] = {0x40 | 0x1E, 0x00, 0x00, 0x00};

    SPI_PeripheralControl(spi_handle.pSPIx, ENABLE);

    spi_cs(0);
    SPI_SendData(spi_handle.pSPIx, tx, sizeof(tx));
    spi_cs(1);

    spi_cs(0);
    SPI_SendData(spi_handle.pSPIx, &rd_cmd, 1);
    SPI_RecvData(spi_handle.pSPIx, rx, sizeof(rx));
    spi_cs(1);

    spi_cs(0);
    SPI_SendData(spi_handle.pSPIx, clear, sizeof(clear));
    spi_cs(1);

    SPI_PeripheralControl(spi_handle.pSPIx, DISABLE);

    return (rx[0] == tx[1]) && (rx[1] == tx[2]) && (rx[2] == tx[3]);
}

/*
    16-bit polling: same registers. The high byte of each frame goes out first.
    The command takes a whole frame, so the read starts one register early (0x1D)
    and the first register's data is clocked out during the command frame.
    Returns 1 on pass.
*/
static uint8_t spi_transfer_16bit() {
    uint16_t tx[] = {((0x40 | 0x1E) << 8) | 0x44, (0x55 << 8) | 0x66};
    uint16_t rd_cmd = (0x80 | 0x40 | 0x1D) << 8;
    uint16_t rx[2] = {0};                           //0x1E:0x1F, 0x20:0x21
    uint16_t clear[] = {(0x40 | 0x1E) << 8, 0x0000};

    SPI_PeripheralControl(spi_handle.pSPIx, ENABLE);

    spi_cs(0);
    SPI_SendData(spi_handle.pSPIx, tx, sizeof(tx));
    spi_cs(1);

    spi_cs(0);
    SPI_SendData(spi_handle.pSPIx, &rd_cmd, sizeof(rd_cmd));
    SPI_RecvData(spi_handle.pSPIx, rx, sizeof(rx));
    spi_cs(1);

    spi_cs(0);
    SPI_SendData(spi_handle.pSPIx, clear, sizeof(clear));
    spi_cs(1);

    //Odd length must be rejected in 16-bit mode
    spi_err_t odd = SPI_SendData(spi_handle.pSPIx, tx, 3);

    SPI_PeripheralControl(spi_handle.pSPIx, DISABLE);

    return (rx[0] == 0x4455) && ((rx[1] >> 8) == 0x66) && (odd == XFER_FAILED_INVALID_DFF);
}

//LED on PD12 shows the 8-bit result
void spi_test_adxl345_polling_8bit() {
    gpio_led_init();
    spi_init(SPI_SSM_EN);
    uint8_t pass = spi_transfer_8bit();
    GPIO_WriteToOutputPin(gpio_led.pGPIOx, GPIO_PIN_NO_12, pass);
    spi_deinit();
}

//LED on PD13 shows the 16-bit result
void spi_test_adxl345_polling_16bit() {
    gpio_led_init();
    gpio_led.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_NO_13;
    GPIO_Init(&gpio_led);
    spi_init(SPI_SSM_EN);
    spi_handle.SPI_Config.SPI_DFF = SPI_DFF_16BIT;
    SPI_Init(&spi_handle); //Reconfigure while SPI is still disabled
    uint8_t pass = spi_transfer_16bit();
    GPIO_WriteToOutputPin(gpio_led.pGPIOx, GPIO_PIN_NO_13, pass);
    spi_deinit();
}

/*
    16-bit interrupt: same sequence as the 16-bit polling test. Lengths are in bytes.
    Returns 1 on pass.
*/
static uint8_t spi_transfer_it_16bit() {
    uint16_t tx[] = {((0x40 | 0x1E) << 8) | 0x77, (0x88 << 8) | 0x99};
    uint16_t rd_cmd = (0x80 | 0x40 | 0x1D) << 8;    //Read from one register early
    uint16_t rx[2] = {0};                           //0x1D's data is lost in the command frame
    uint16_t clear[] = {(0x40 | 0x1E) << 8, 0x0000};

    SPI_PeripheralControl(spi_handle.pSPIx, ENABLE);

    //Write only
    spi_cs(0);
    SPI_SendDataIT(&spi_handle, (uint8_t *)tx, sizeof(tx));
    while(spi_handle.TxState != SPI_READY);
    while(SPI_IsBusy(spi_handle.pSPIx));
    spi_cs(1);

    //Command followed by read
    spi_cs(0);
    SPI_SendDataIT(&spi_handle, (uint8_t *)&rd_cmd, sizeof(rd_cmd));
    while(spi_handle.TxState != SPI_READY);
    while(SPI_IsBusy(spi_handle.pSPIx));
    SPI_RecvDataIT(&spi_handle, (uint8_t *)rx, sizeof(rx));
    while(spi_handle.RxState != SPI_READY);
    while(SPI_IsBusy(spi_handle.pSPIx));
    spi_cs(1);

    //Restore the offsets to their reset value
    spi_cs(0);
    SPI_SendDataIT(&spi_handle, (uint8_t *)clear, sizeof(clear));
    while(spi_handle.TxState != SPI_READY);
    while(SPI_IsBusy(spi_handle.pSPIx));
    spi_cs(1);

    SPI_PeripheralControl(spi_handle.pSPIx, DISABLE);

    //rx[0] = 0x1E:0x1F, high byte of rx[1] = 0x20
    return (rx[0] == 0x7788) && ((rx[1] >> 8) == 0x99);
}

//LED on PD14 shows the 16-bit interrupt result
void spi_test_adxl345_interrupt_16bit() {
    gpio_led_init();
    gpio_led.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_NO_14;
    GPIO_Init(&gpio_led);
    spi_init(SPI_SSM_EN);
    spi_handle.SPI_Config.SPI_DFF = SPI_DFF_16BIT;
    SPI_Init(&spi_handle); //Reconfigure while SPI is still disabled
    SPI_IRQConfig(SPI2_IRQNO, 5, ENABLE);
    uint8_t pass = spi_transfer_it_16bit();
    SPI_IRQConfig(SPI2_IRQNO, 5, DISABLE);
    GPIO_WriteToOutputPin(gpio_led.pGPIOx, GPIO_PIN_NO_14, pass);
    spi_deinit();
}

void spi_tests() {
    /* spi_test_adxl345_polling();
    spi_test_adxl345_interrupt();
    spi_test_adxl345_polling_8bit();
    spi_test_adxl345_polling_16bit(); */
    spi_test_adxl345_interrupt_16bit();
}
