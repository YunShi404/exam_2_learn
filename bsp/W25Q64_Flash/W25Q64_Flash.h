/*
 * W25Q64 basic driver API.
 *
 * Return value convention:
 *   Read/Write/Erase: number of bytes handled, or -1 on failure.
 *   Init/status/helper functions: 0 on success, -1 on failure.
 */

#ifndef EXAM_2_LEARN_W25Q64_FLASH_H
#define EXAM_2_LEARN_W25Q64_FLASH_H

#include <stdint.h>

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "fdb_def.h"

#define W25Q64_FLASH_SIZE       (8U * 1024U * 1024U)
#define W25Q64_PAGE_SIZE        256U
#define W25Q64_SECTOR_SIZE      4096U

int W25Q64_Init(void);
int W25Q64_ReadJedecId(uint8_t id[3]);
int W25Q64_ReadStatus1(uint8_t *status);
int W25Q64_WriteEnable(void);
int W25Q64_WaitBusy(uint32_t timeout_ms);

int W25Q64_Read(uint32_t address, uint8_t *data, uint32_t length);
int W25Q64_Write(uint32_t address, const uint8_t *data, uint32_t length);
int W25Q64_Erase(uint32_t address, uint32_t length);
#endif /* EXAM_2_LEARN_W25Q64_FLASH_H */
