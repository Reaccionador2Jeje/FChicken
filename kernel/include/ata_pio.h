#ifndef FCHICKEN_ATA_PIO_H
#define FCHICKEN_ATA_PIO_H

#include <stddef.h>

void ata_pio_init(void);
size_t ata_pio_detected_count(void);

#endif
