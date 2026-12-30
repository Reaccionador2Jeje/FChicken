#ifndef FCHICKEN_ATA_H
#define FCHICKEN_ATA_H
#include <stdint.h>
int ata_identify(uint16_t *data);
int ata_read_sector(uint32_t lba,uint16_t *data);
int ata_write_sector(uint32_t lba,const uint16_t *data);
#endif
