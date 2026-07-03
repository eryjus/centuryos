//===================================================================================================================
//
//  driver.h -- This header contains all of the structures and prototypes for a generic character and block driver
//
//        Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2025-Sep-28   #632     0.0.0   ADCL  Initial version
//
//===================================================================================================================



enum DeviceType {
    DEV_UART = 1,
};


//
// -- This structure defines a Character-based driver
//    -----------------------------------------------
typedef struct CharDriver_t {
    enum DeviceType type;
    uintptr_t hwBase;
    void *specificConfig;
    uint8_t *buffer;
    uint32_t bufferSize;
    uint8_t status;
    void (*Init)(struct CharDriver_t *driver, void *config);
    int (*Write)(struct CharDriver_t *driver, const uint8_t *data, uint32_t len);
    int (*Read)(struct CharDriver_t *driver, uint8_t *data, uint32_t len);
    uint8_t (*GetStatus)(struct CharDriver_t *driver);
} CharDriver_t;



//
// -- This structure defined a Block-based driver
//    -------------------------------------------
typedef struct BlockDriver_t {
    enum DeviceType type;
    uintptr_t hwBase;
    void *specificConfig;
    void *buffer;
    uint32_t bufferSize;
    uint8_t status;
    void (*Init)(struct BlockDriver_t *driver, void *config);
    int (*ReadBlocks)(struct BlockDriver_t *driver, uint32_t startBlock, uint32_t numBlocks, void *data);
    int (*WriteBlocks)(struct BlockDriver_t *driver, uint32_t startBlock, uint32_t numBlocks, const void *data);
    uint8_t (*GetStatus)(struct BlockDriver_t *driver);
} BlockDriver_t;



