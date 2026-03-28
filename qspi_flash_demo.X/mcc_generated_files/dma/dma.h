/**
 * DMA Generated Driver Header File
 *
 * @file      dma.h
 * @brief     DMA Controller for QSPI data transfer automation
 * @skipline  Device : dsPIC33AK512MPS512
 *
 * The 8-channel DMA controller is used to automate QSPI data transfers:
 * - Channel 0: Write data to GPIO port (QSPI data out)
 * - Channel 1: Read data from GPIO port (QSPI data in)
 */

#ifndef DMA_H
#define DMA_H

#include <xc.h>
#include <stdint.h>
#include <stdbool.h>

/**
 * @brief DMA channel definitions
 */
typedef enum {
    DMA_CHANNEL_0 = 0,
    DMA_CHANNEL_1,
    DMA_CHANNEL_2,
    DMA_CHANNEL_3,
    DMA_CHANNEL_4,
    DMA_CHANNEL_5,
    DMA_CHANNEL_6,
    DMA_CHANNEL_7
} DMA_CHANNEL;

/**
 * @brief Initialize DMA controller
 */
void DMA_Initialize(void);

/**
 * @brief Configure DMA channel for QSPI write (memory to GPIO)
 * @param channel DMA channel to use
 * @param srcAddr Source address in memory
 * @param length Number of bytes to transfer
 */
void DMA_ConfigureQSPIWrite(DMA_CHANNEL channel, uint8_t *srcAddr, uint16_t length);

/**
 * @brief Configure DMA channel for QSPI read (GPIO to memory)
 * @param channel DMA channel to use
 * @param dstAddr Destination address in memory
 * @param length Number of bytes to transfer
 */
void DMA_ConfigureQSPIRead(DMA_CHANNEL channel, uint8_t *dstAddr, uint16_t length);

/**
 * @brief Start DMA transfer
 * @param channel DMA channel to start
 */
void DMA_ChannelStart(DMA_CHANNEL channel);

/**
 * @brief Stop DMA transfer
 * @param channel DMA channel to stop
 */
void DMA_ChannelStop(DMA_CHANNEL channel);

/**
 * @brief Check if DMA transfer is complete
 * @param channel DMA channel to check
 * @return true if transfer complete
 */
bool DMA_IsTransferComplete(DMA_CHANNEL channel);

/**
 * @brief Trigger software DMA request
 * @param channel DMA channel to trigger
 */
void DMA_SoftwareTrigger(DMA_CHANNEL channel);

#endif /* DMA_H */
