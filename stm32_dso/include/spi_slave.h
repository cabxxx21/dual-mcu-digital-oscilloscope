#ifndef SPI_SLAVE_H
#define SPI_SLAVE_H

#include <stdint.h>

// SPI1 slave with DMA (Phase 2)
// Pins: PA4 NSS, PA5 SCK, PA6 MISO, PA7 MOSI (AF5), PB0 DATA_READY

void spi1_slave_init(void);
void spi1_slave_arm(uint32_t timebase_idx);  // prepare frame + arm DMA + PB0 high
void spi1_slave_nss_low(void);               // NSS falling: transfer starts
void spi1_slave_nss_high(void);              // NSS rising: transfer ends
uint8_t  spi1_slave_frame_done(void);
uint32_t spi1_slave_rx_count(void);

#endif /* SPI_SLAVE_H */