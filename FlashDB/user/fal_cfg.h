/*
 * FAL configuration for the W25Q64 NOR flash.
 */

#ifndef FAL_CFG_H
#define FAL_CFG_H

#include <stddef.h>

#define FAL_PART_HAS_TABLE_CFG

#define W25Q64_FLASH_NAME "w25q64"
#define W25Q64_KVDB_PART_NAME "fdb_kvdb1"

extern const struct fal_flash_dev nor_flash0;

#define FAL_FLASH_DEV_TABLE \
{                           \
    &nor_flash0             \
}

/*
 * Keep the database in the first 1 MiB of the 8 MiB flash.
 * The remaining space is left unused for future partitions.
 */
#define FAL_PART_TABLE                                                              \
{                                                                                   \
    {0x45503130U, W25Q64_KVDB_PART_NAME, W25Q64_FLASH_NAME, 0U, 1024U * 1024U, 0U}  \
}

#endif /* FAL_CFG_H */
