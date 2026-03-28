/**
 * DMA Generated Driver Source File
 *
 * @file      dma.c
 * @brief     DMA Controller placeholder for QSPI
 * @skipline  Device : dsPIC33AK512MPS512
 *
 * Note: For this QSPI demo, we use software bit-banging
 * which doesn't require DMA. This file provides stub functions.
 */

#include <xc.h>
#include "../dma.h"

void DMA_Initialize(void)
{
    // DMA not used in this demo
    // Software bit-banging is used for QSPI instead
}

void DMA_ConfigureQSPIWrite(DMA_CHANNEL channel, uint8_t *srcAddr, uint16_t length)
{
    (void)channel;
    (void)srcAddr;
    (void)length;
}

void DMA_ConfigureQSPIRead(DMA_CHANNEL channel, uint8_t *dstAddr, uint16_t length)
{
    (void)channel;
    (void)dstAddr;
    (void)length;
}

void DMA_ChannelStart(DMA_CHANNEL channel)
{
    (void)channel;
}

void DMA_ChannelStop(DMA_CHANNEL channel)
{
    (void)channel;
}

bool DMA_IsTransferComplete(DMA_CHANNEL channel)
{
    (void)channel;
    return true;
}

void DMA_SoftwareTrigger(DMA_CHANNEL channel)
{
    (void)channel;
}
