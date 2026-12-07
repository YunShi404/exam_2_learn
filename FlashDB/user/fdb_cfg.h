/*
 * FlashDB configuration for the W25Q64 NOR flash.
 */

#ifndef FDB_CFG_H
#define FDB_CFG_H

/* Enable the key-value database used in this project. */
#define FDB_USING_KVDB

/* Use FAL as the storage abstraction layer. */
#define FDB_USING_FAL_MODE

/*
 * W25Q64 is NOR flash. Its minimum programmable unit is one bit,
 * therefore FlashDB must use a write granularity of 1 bit.
 */
#define FDB_WRITE_GRAN 1

#endif /* FDB_CFG_H */
