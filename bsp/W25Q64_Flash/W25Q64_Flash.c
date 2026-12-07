/*
 * W25Q64 driver for STM32H7 OCTOSPI1.
 */

#include "W25Q64_Flash.h"

#include <string.h>

#include "buzzer.h"
#include "fdb_def.h"
#include "flashdb.h"
#include "octospi.h"

#define W25Q64_CMD_READ_STATUS1      0x05U
#define W25Q64_CMD_WRITE_ENABLE      0x06U
#define W25Q64_CMD_READ_DATA         0x03U
#define W25Q64_CMD_PAGE_PROGRAM      0x02U
#define W25Q64_CMD_SECTOR_ERASE      0x20U
#define W25Q64_CMD_READ_JEDEC_ID     0x9FU

#define W25Q64_STATUS1_BUSY          0x01U
#define W25Q64_STATUS1_WEL           0x02U

#define W25Q64_CMD_TIMEOUT_MS        1000U
#define W25Q64_POLL_TIMEOUT_MS       5000U

static void W25Q64_PrepareCommand(OSPI_RegularCmdTypeDef *cmd,
                                  uint8_t instruction)
{
    memset(cmd, 0, sizeof(*cmd));

    cmd->OperationType = HAL_OSPI_OPTYPE_COMMON_CFG;
    cmd->FlashId = HAL_OSPI_FLASH_ID_1;

    cmd->Instruction = instruction;
    cmd->InstructionMode = HAL_OSPI_INSTRUCTION_1_LINE;
    cmd->InstructionSize = HAL_OSPI_INSTRUCTION_8_BITS;
    cmd->InstructionDtrMode = HAL_OSPI_INSTRUCTION_DTR_DISABLE;

    cmd->AddressMode = HAL_OSPI_ADDRESS_NONE;
    cmd->AddressSize = HAL_OSPI_ADDRESS_24_BITS;
    cmd->AddressDtrMode = HAL_OSPI_ADDRESS_DTR_DISABLE;

    cmd->AlternateBytesMode = HAL_OSPI_ALTERNATE_BYTES_NONE;
    cmd->AlternateBytesSize = HAL_OSPI_ALTERNATE_BYTES_8_BITS;
    cmd->AlternateBytesDtrMode = HAL_OSPI_ALTERNATE_BYTES_DTR_DISABLE;

    cmd->DataMode = HAL_OSPI_DATA_NONE;
    cmd->DataDtrMode = HAL_OSPI_DATA_DTR_DISABLE;
    cmd->NbData = 0U;
    cmd->DummyCycles = 0U;

    cmd->DQSMode = HAL_OSPI_DQS_DISABLE;
    cmd->SIOOMode = HAL_OSPI_SIOO_INST_EVERY_CMD;
}

static int W25Q64_PollStatus(uint32_t match, uint32_t mask, uint32_t timeout_ms)
{
    OSPI_RegularCmdTypeDef cmd;
    OSPI_AutoPollingTypeDef polling = {0};

    W25Q64_PrepareCommand(&cmd, W25Q64_CMD_READ_STATUS1);
    cmd.DataMode = HAL_OSPI_DATA_1_LINE;
    cmd.NbData = 1U;

    if (HAL_OSPI_Command(&hospi1, &cmd, W25Q64_CMD_TIMEOUT_MS) != HAL_OK)
    {
        return -1;
    }

    polling.Match = match;
    polling.Mask = mask;
    polling.MatchMode = HAL_OSPI_MATCH_MODE_AND;
    polling.AutomaticStop = HAL_OSPI_AUTOMATIC_STOP_ENABLE;
    polling.Interval = 0x10U;

    if (HAL_OSPI_AutoPolling(&hospi1, &polling, timeout_ms) != HAL_OK)
    {
        return -1;
    }

    return 0;
}

int W25Q64_WaitBusy(uint32_t timeout_ms)
{
    return W25Q64_PollStatus(0U, W25Q64_STATUS1_BUSY, timeout_ms);
}

int W25Q64_ReadStatus1(uint8_t *status)
{
    OSPI_RegularCmdTypeDef cmd;

    if (status == NULL)
    {
        return -1;
    }

    W25Q64_PrepareCommand(&cmd, W25Q64_CMD_READ_STATUS1);
    cmd.DataMode = HAL_OSPI_DATA_1_LINE;
    cmd.NbData = 1U;

    if (HAL_OSPI_Command(&hospi1, &cmd, W25Q64_CMD_TIMEOUT_MS) != HAL_OK)
    {
        return -1;
    }

    if (HAL_OSPI_Receive(&hospi1, status, W25Q64_CMD_TIMEOUT_MS) != HAL_OK)
    {
        return -1;
    }

    return 0;
}

int W25Q64_WriteEnable(void)
{
    OSPI_RegularCmdTypeDef cmd;

    if (W25Q64_WaitBusy(W25Q64_POLL_TIMEOUT_MS) != 0)
    {
        return -1;
    }

    W25Q64_PrepareCommand(&cmd, W25Q64_CMD_WRITE_ENABLE);

    if (HAL_OSPI_Command(&hospi1, &cmd, W25Q64_CMD_TIMEOUT_MS) != HAL_OK)
    {
        return -1;
    }

    return W25Q64_PollStatus(W25Q64_STATUS1_WEL, W25Q64_STATUS1_WEL, 100U);
}

int W25Q64_ReadJedecId(uint8_t id[3])
{
    OSPI_RegularCmdTypeDef cmd;

    if (id == NULL)
    {
        return -1;
    }

    W25Q64_PrepareCommand(&cmd, W25Q64_CMD_READ_JEDEC_ID);
    cmd.DataMode = HAL_OSPI_DATA_1_LINE;
    cmd.NbData = 3U;

    if (HAL_OSPI_Command(&hospi1, &cmd, W25Q64_CMD_TIMEOUT_MS) != HAL_OK)
    {
        return -1;
    }

    if (HAL_OSPI_Receive(&hospi1, id, W25Q64_CMD_TIMEOUT_MS) != HAL_OK)
    {
        return -1;
    }

    return 0;
}

int W25Q64_Init(void)
{
    uint8_t id[3];

    if (W25Q64_ReadJedecId(id) != 0)
    {
        return -1;
    }

    /* W25Q64 JEDEC ID: EF 40 17. */
    if ((id[0] != 0xEFU) || (id[1] != 0x40U) || (id[2] != 0x17U))
    {
        return -1;
    }

    if (W25Q64_WaitBusy(W25Q64_POLL_TIMEOUT_MS) != 0)
    {
        return -1;
    }

    return 0;
}

int W25Q64_Read(uint32_t address, uint8_t *data, uint32_t length)
{
    OSPI_RegularCmdTypeDef cmd;

    if ((data == NULL) && (length != 0U))
    {
        return -1;
    }
    if ((address > W25Q64_FLASH_SIZE) ||
        (length > (W25Q64_FLASH_SIZE - address)))
    {
        return -1;
    }
    if (length == 0U)
    {
        return 0;
    }
    if (W25Q64_WaitBusy(W25Q64_POLL_TIMEOUT_MS) != 0)
    {
        return -1;
    }

    W25Q64_PrepareCommand(&cmd, W25Q64_CMD_READ_DATA);
    cmd.AddressMode = HAL_OSPI_ADDRESS_1_LINE;
    cmd.Address = address;
    cmd.DataMode = HAL_OSPI_DATA_1_LINE;
    cmd.NbData = length;

    if (HAL_OSPI_Command(&hospi1, &cmd, W25Q64_CMD_TIMEOUT_MS) != HAL_OK)
    {
        return -1;
    }
    if (HAL_OSPI_Receive(&hospi1, data, W25Q64_CMD_TIMEOUT_MS) != HAL_OK)
    {
        return -1;
    }

    return (int)length;
}

int W25Q64_Write(uint32_t address, const uint8_t *data, uint32_t length)
{
    OSPI_RegularCmdTypeDef cmd;
    uint32_t remaining = length;
    uint32_t current_address = address;
    uint32_t data_offset = 0U;

    if ((data == NULL) && (length != 0U))
    {
        return -1;
    }
    if ((address > W25Q64_FLASH_SIZE) ||
        (length > (W25Q64_FLASH_SIZE - address)))
    {
        return -1;
    }
    if (length == 0U)
    {
        return 0;
    }

    while (remaining > 0U)
    {
        uint32_t page_remaining =
            W25Q64_PAGE_SIZE - (current_address % W25Q64_PAGE_SIZE);
        uint32_t chunk = (remaining < page_remaining) ? remaining : page_remaining;

        if (W25Q64_WriteEnable() != 0)
        {
            return -1;
        }

        W25Q64_PrepareCommand(&cmd, W25Q64_CMD_PAGE_PROGRAM);
        cmd.AddressMode = HAL_OSPI_ADDRESS_1_LINE;
        cmd.Address = current_address;
        cmd.DataMode = HAL_OSPI_DATA_1_LINE;
        cmd.NbData = chunk;

        if (HAL_OSPI_Command(&hospi1, &cmd, W25Q64_CMD_TIMEOUT_MS) != HAL_OK)
        {
            return -1;
        }
        if (HAL_OSPI_Transmit(&hospi1, (uint8_t *)&data[data_offset],
                              W25Q64_CMD_TIMEOUT_MS) != HAL_OK)
        {
            return -1;
        }
        if (W25Q64_WaitBusy(W25Q64_POLL_TIMEOUT_MS) != 0)
        {
            return -1;
        }

        current_address += chunk;
        data_offset += chunk;
        remaining -= chunk;
    }

    return (int)length;
}

int W25Q64_Erase(uint32_t address, uint32_t length)
{
    OSPI_RegularCmdTypeDef cmd;
    uint32_t current_address = address;
    uint32_t remaining = length;

    if ((address > W25Q64_FLASH_SIZE) ||
        (length > (W25Q64_FLASH_SIZE - address)))
    {
        return -1;
    }
    if (((address % W25Q64_SECTOR_SIZE) != 0U) ||
        ((length % W25Q64_SECTOR_SIZE) != 0U))
    {
        return -1;
    }
    if (length == 0U)
    {
        return 0;
    }

    while (remaining > 0U)
    {
        if (W25Q64_WriteEnable() != 0)
        {
            return -1;
        }

        W25Q64_PrepareCommand(&cmd, W25Q64_CMD_SECTOR_ERASE);
        cmd.AddressMode = HAL_OSPI_ADDRESS_1_LINE;
        cmd.Address = current_address;

        if (HAL_OSPI_Command(&hospi1, &cmd, W25Q64_CMD_TIMEOUT_MS) != HAL_OK)
        {
            return -1;
        }
        if (W25Q64_WaitBusy(W25Q64_POLL_TIMEOUT_MS) != 0)
        {
            return -1;
        }

        current_address += W25Q64_SECTOR_SIZE;
        remaining -= W25Q64_SECTOR_SIZE;
    }

    return (int)length;
}




