/*
 * FAL adapter for the project's W25Q64 driver.
 *
 * FlashDB talks to FAL, and FAL calls these four operations. The driver
 * remains responsible for the actual OCTOSPI commands.
 */

#include "fal.h"
#include "W25Q64_Flash.h"

static int fal_w25q64_init(void)
{
    return W25Q64_Init();
}

static int fal_w25q64_read(long offset, uint8_t *buf, size_t size)
{
    if ((offset < 0L) ||
        ((uint32_t)offset > W25Q64_FLASH_SIZE) ||
        (size > (W25Q64_FLASH_SIZE - (uint32_t)offset)))
    {
        return -1;
    }

    return W25Q64_Read((uint32_t)offset, buf, (uint32_t)size);
}

static int fal_w25q64_write(long offset, const uint8_t *buf, size_t size)
{
    if ((offset < 0L) ||
        ((uint32_t)offset > W25Q64_FLASH_SIZE) ||
        (size > (W25Q64_FLASH_SIZE - (uint32_t)offset)))
    {
        return -1;
    }

    return W25Q64_Write((uint32_t)offset, buf, (uint32_t)size);
}

static int fal_w25q64_erase(long offset, size_t size)
{
    if ((offset < 0L) ||
        ((uint32_t)offset > W25Q64_FLASH_SIZE) ||
        (size > (W25Q64_FLASH_SIZE - (uint32_t)offset)))
    {
        return -1;
    }

    return W25Q64_Erase((uint32_t)offset, (uint32_t)size);
}

const struct fal_flash_dev nor_flash0 =
{
    .name = W25Q64_FLASH_NAME,
    .addr = 0U,
    .len = W25Q64_FLASH_SIZE,
    .blk_size = W25Q64_SECTOR_SIZE,
    .ops =
    {
        .init = fal_w25q64_init,
        .read = fal_w25q64_read,
        .write = fal_w25q64_write,
        .erase = fal_w25q64_erase
    },
    .write_gran = 1U
};
